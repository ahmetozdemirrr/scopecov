// scopecov for VS Code: the tests of a scopecov config in the Test Explorer,
// "Run with Coverage" through the scopecov binary, and the result in VS Code's
// own coverage view, per test (ADR 0005). The extension does no analysis: it
// runs `scopecov list` and `scopecov run --json` and maps the report.
import { spawn } from 'node:child_process';
import * as fs from 'node:fs';
import * as path from 'node:path';
import * as vscode from 'vscode';
import {
    FileLines,
    Report,
    addScopeEntry,
    countsOf,
    filesOf,
    ScopeShift,
    lineMap,
    lineSpec,
    outcomesOf,
    parseList,
    relativeTo,
    selectTests,
    shiftScope,
    testTree,
} from './core';

const caseInsensitive = process.platform === 'win32';
const configNames = ['scopecov.yaml', '.scopecov.yaml'];

interface Result {
    status: number;
    stdout: string;
    stderr: string;
}

/** Runs the scopecov binary; stderr goes to onError as it comes. */
function runScopecov(
    binary: string,
    args: string[],
    cwd: string,
    token?: vscode.CancellationToken,
    onError?: (text: string) => void,
): Promise<Result> {
    return new Promise((resolve, reject) => {
        const child = spawn(binary, args, { cwd, windowsHide: true });
        let stdout = '';
        let stderr = '';
        child.stdout.on('data', (data: Buffer) => (stdout += data.toString()));
        child.stderr.on('data', (data: Buffer) => {
            stderr += data.toString();
            onError?.(data.toString());
        });
        const cancel = token?.onCancellationRequested(() => child.kill());
        child.on('error', (error) => {
            cancel?.dispose();
            reject(new Error(`cannot run ${binary}: ${error.message}`));
        });
        child.on('close', (code) => {
            cancel?.dispose();
            resolve({ status: code ?? -1, stdout, stderr });
        });
    });
}

/** The scopecov binary: the setting, the one in the extension, or PATH. */
function binaryPath(context: vscode.ExtensionContext): string {
    const setting = vscode.workspace.getConfiguration('scopecov').get<string>('path');
    if (setting) {
        return setting;
    }
    const bundled = path.join(
        context.extensionPath,
        'bin',
        process.platform === 'win32' ? 'scopecov.exe' : 'scopecov',
    );
    return fs.existsSync(bundled) ? bundled : 'scopecov';
}

/** A workspace folder with a config, and the tests `scopecov list` gave. */
interface Root {
    folder: vscode.WorkspaceFolder;
    config: string;
    prefix: string; // of its test item ids; '' when it is the only root
    names: string[];
    html?: string; // the HTML report of its last run
}

/** The config of each workspace folder that has one. */
function findConfigs(): { folder: vscode.WorkspaceFolder; config: string }[] {
    const found: { folder: vscode.WorkspaceFolder; config: string }[] = [];
    for (const folder of vscode.workspace.workspaceFolders ?? []) {
        const setting = vscode.workspace.getConfiguration('scopecov', folder.uri).get<string>('config');
        const config = (setting ? [setting] : configNames)
            .map((name) => path.resolve(folder.uri.fsPath, name))
            .find((candidate) => fs.existsSync(candidate));
        if (config) {
            found.push({ folder, config });
        }
    }
    return found;
}

/** The languages whose saved edits move the line ranges of the scope. */
const sourceLanguages = ['c', 'cpp', 'cuda-cpp', 'objective-c', 'objective-cpp'];

function pathKey(file: string): string {
    return caseInsensitive ? file.toLowerCase() : file;
}

class ScopeFileCoverage extends vscode.FileCoverage {
    constructor(
        uri: vscode.Uri,
        readonly root: Root,
        readonly file: FileLines,
        readonly report: Report,
        includesTests: vscode.TestItem[],
    ) {
        const counts = countsOf(file);
        super(
            uri,
            new vscode.TestCoverageCount(counts.lines.covered, counts.lines.total),
            counts.outcomes.total
                ? new vscode.TestCoverageCount(counts.outcomes.covered, counts.outcomes.total)
                : undefined,
            counts.functions.total
                ? new vscode.TestCoverageCount(counts.functions.covered, counts.functions.total)
                : undefined,
            includesTests,
        );
    }
}

/** The editor view of a file's coverage; only the lines of testIndex when given. */
function details(coverage: ScopeFileCoverage, testIndex?: number): vscode.FileCoverageDetail[] {
    const result: vscode.FileCoverageDetail[] = [];
    for (const line of coverage.file.lines) {
        const position = new vscode.Position(line.line - 1, 0);
        if (testIndex !== undefined) {
            result.push(new vscode.StatementCoverage(line.tests.includes(testIndex), position));
            continue;
        }
        const branches = outcomesOf(line).map(
            (o) => new vscode.BranchCoverage(o.executed, undefined, o.label),
        );
        result.push(new vscode.StatementCoverage(line.count, position, branches));
    }
    if (testIndex === undefined) {
        for (const f of coverage.file.functions) {
            result.push(
                new vscode.DeclarationCoverage(f.name, f.count, new vscode.Position(f.first_line - 1, 0)),
            );
        }
    }
    return result;
}

/** What a run reported to VS Code. */
export interface Published {
    results: Map<string, 'passed' | 'failed' | 'skipped'>;
    coverage: vscode.FileCoverage[];
    error?: string; // the run failed
}

/** What activate returns; used by the end-to-end test. */
export interface Api {
    onDidPublish: vscode.Event<Published>;
    /** Fires after a save moved line ranges of the scope (or found them deleted). */
    onDidShiftScope: vscode.Event<ScopeShift>;
    refresh(): Promise<void>;
    testIds(): string[];
    details(coverage: vscode.FileCoverage, testName?: string): vscode.FileCoverageDetail[];
}

/** What a run of one root brought. */
interface RootRun {
    root: Root;
    tests: string[] | undefined; // the --test names; undefined: all
    leaves: vscode.TestItem[];
}

class Scopecov implements vscode.Disposable {
    private readonly controller = vscode.tests.createTestController('scopecov', 'scopecov');
    private readonly output = vscode.window.createOutputChannel('scopecov');
    private readonly published = new vscode.EventEmitter<Published>();
    private readonly shifted = new vscode.EventEmitter<ScopeShift>();
    private readonly disposables: vscode.Disposable[] = [
        this.controller,
        this.output,
        this.published,
        this.shifted,
    ];
    private roots: Root[] = [];
    /** The root and test name of each test item; no name for a folder item. */
    private owners = new Map<string, { root: Root; name?: string }>();
    /** The saved text of open source files, to see where their lines went. */
    private readonly saved = new Map<string, string[]>();

    constructor(private readonly context: vscode.ExtensionContext) {
        this.controller.refreshHandler = () => this.refresh();
        const coverage = this.controller.createRunProfile(
            'Run with Coverage',
            vscode.TestRunProfileKind.Coverage,
            (request, token) => this.run(request, token),
            true,
        );
        coverage.loadDetailedCoverage = async (_run, fileCoverage) =>
            details(fileCoverage as ScopeFileCoverage);
        coverage.loadDetailedCoverageForTest = async (_run, fileCoverage, item) => {
            const file = fileCoverage as ScopeFileCoverage;
            const owner = this.owners.get(item.id);
            const index =
                owner?.root === file.root ? file.report.tests.findIndex((t) => t.name === owner.name) : -1;
            return index < 0 ? [] : details(file, index);
        };
        this.controller.createRunProfile(
            'Run',
            vscode.TestRunProfileKind.Run,
            (request, token) => this.run(request, token),
            true,
        );
        const watcher = vscode.workspace.createFileSystemWatcher('**/{scopecov.yaml,.scopecov.yaml}');
        watcher.onDidChange(() => this.refresh());
        watcher.onDidCreate(() => this.refresh());
        watcher.onDidDelete(() => this.refresh());
        vscode.workspace.textDocuments.forEach((document) => this.remember(document));
        this.disposables.push(
            coverage,
            watcher,
            vscode.workspace.onDidChangeWorkspaceFolders(() => this.refresh()),
            vscode.workspace.onDidOpenTextDocument((document) => this.remember(document)),
            vscode.workspace.onDidCloseTextDocument((document) =>
                this.saved.delete(pathKey(document.uri.fsPath)),
            ),
            vscode.workspace.onDidSaveTextDocument((document) => this.shiftScope(document)),
            vscode.commands.registerCommand('scopecov.refresh', () => this.refresh()),
            vscode.commands.registerCommand('scopecov.addSelection', () => this.addSelection()),
            vscode.commands.registerCommand('scopecov.addFunction', () => this.addFunction()),
            vscode.commands.registerCommand('scopecov.openHtml', () => this.openHtml()),
        );
    }

    dispose(): void {
        this.disposables.forEach((d) => d.dispose());
    }

    /** Lists the tests of each config into the Test Explorer, under its folder when there are more. */
    async refresh(): Promise<void> {
        const found = findConfigs();
        const many = found.length > 1;
        this.roots = found.map(({ folder, config }) => ({
            folder,
            config,
            prefix: many ? folder.uri.toString() + '/' : '',
            names: [],
        }));
        const owners = new Map<string, { root: Root; name?: string }>();
        const tops: vscode.TestItem[] = [];
        await Promise.all(
            this.roots.map(async (root) => {
                const result = await runScopecov(
                    binaryPath(this.context),
                    ['list', '--config', root.config],
                    path.dirname(root.config),
                ).catch((error: Error) => ({ status: -1, stdout: '', stderr: error.message }));
                if (result.status !== 0) {
                    this.output.appendLine(result.stderr);
                    const where = many ? ` (${root.folder.name})` : '';
                    vscode.window.showErrorMessage(
                        `scopecov: listing the tests failed${where}. ${firstLine(result.stderr)}`,
                    );
                }
                root.names = result.status === 0 ? parseList(result.stdout) : [];
            }),
        );
        for (const root of this.roots) {
            const uri = vscode.Uri.file(root.config);
            const toItem = (node: ReturnType<typeof testTree>[number]): vscode.TestItem => {
                const item = this.controller.createTestItem(root.prefix + node.name, node.label, uri);
                owners.set(item.id, { root, name: node.name });
                node.children.forEach((child) => item.children.add(toItem(child)));
                return item;
            };
            const items = testTree(root.names).map(toItem);
            if (!many) {
                tops.push(...items);
                continue;
            }
            const folder = this.controller.createTestItem(root.folder.uri.toString(), root.folder.name, uri);
            owners.set(folder.id, { root });
            items.forEach((item) => folder.children.add(item));
            tops.push(folder);
        }
        this.owners = owners;
        this.controller.items.replace(tops);
    }

    private items(): Map<string, vscode.TestItem> {
        const all = new Map<string, vscode.TestItem>();
        const visit = (item: vscode.TestItem) => {
            all.set(item.id, item);
            item.children.forEach(visit);
        };
        this.controller.items.forEach(visit);
        return all;
    }

    /** What to run in each root for request. */
    private plan(request: vscode.TestRunRequest, items: Map<string, vscode.TestItem>): RootRun[] {
        const plans: RootRun[] = [];
        for (const root of this.roots) {
            const mine = (list: readonly vscode.TestItem[]) =>
                list.map((item) => this.owners.get(item.id)).filter((o) => o?.root === root);
            const include = request.include && mine(request.include);
            const exclude = mine(request.exclude ?? []);
            if ((include && include.length === 0) || exclude.some((o) => !o!.name)) {
                continue;
            }
            const tests = selectTests(
                root.names,
                include?.some((o) => !o!.name) ? undefined : include?.map((o) => o!.name!),
                exclude.map((o) => o!.name!),
            );
            if (tests && tests.length === 0) {
                continue;
            }
            const leaves = [...items.values()].filter((item) => {
                const owner = this.owners.get(item.id);
                const name = owner?.name;
                return (
                    owner?.root === root &&
                    name !== undefined &&
                    item.children.size === 0 &&
                    (!tests || tests.some((t) => name === t || name.startsWith(t + '/')))
                );
            });
            plans.push({ root, tests, leaves });
        }
        return plans;
    }

    private async run(request: vscode.TestRunRequest, token: vscode.CancellationToken): Promise<void> {
        if (this.roots.length === 0) {
            await this.refresh();
        }
        if (this.roots.length === 0) {
            vscode.window.showErrorMessage('scopecov: no scopecov.yaml in the workspace.');
            return;
        }
        const run = this.controller.createTestRun(request);
        const items = this.items();
        const plans = this.plan(request, items);
        plans.forEach((plan) => plan.leaves.forEach((item) => run.started(item)));
        const withCoverage = request.profile?.kind !== vscode.TestRunProfileKind.Run;
        const published: Published = { results: new Map(), coverage: [] };
        const stale: string[] = [];
        try {
            for (const plan of plans) {
                if (token.isCancellationRequested) {
                    plan.leaves.forEach((item) => run.skipped(item));
                    continue;
                }
                try {
                    const report = await this.runRoot(run, plan, token);
                    if (!report) {
                        plan.leaves.forEach((item) => run.skipped(item));
                        continue;
                    }
                    stale.push(...this.publish(run, plan, report, items, withCoverage, published));
                } catch (error) {
                    const message = (error as Error).message;
                    this.output.appendLine(message);
                    plan.leaves.forEach((item) => run.errored(item, new vscode.TestMessage(message)));
                    published.error = published.error ? `${published.error}\n${message}` : message;
                }
            }
        } finally {
            run.end();
        }
        if (stale.length > 0) {
            vscode.window.showWarningMessage(
                `scopecov: ${stale.join(', ')} changed after the last build; rebuild, lines may not match.`,
            );
        }
        this.published.fire(published);
    }

    /** Runs the tests of one root; undefined when cancelled. */
    private async runRoot(
        run: vscode.TestRun,
        { root, tests }: RootRun,
        token: vscode.CancellationToken,
    ): Promise<Report | undefined> {
        const storage = this.context.storageUri?.fsPath ?? this.context.globalStorageUri.fsPath;
        fs.mkdirSync(storage, { recursive: true });
        const index = this.roots.indexOf(root);
        const json = path.join(storage, `report-${index}.json`);
        const html = path.join(storage, `report-${index}.html`);
        fs.rmSync(json, { force: true });
        const args = ['run', '--config', root.config, '--json', json, '--html', html];
        (tests ?? []).forEach((name) => args.push('--test', name));
        const result = await runScopecov(binaryPath(this.context), args, path.dirname(root.config), token, (text) =>
            run.appendOutput(text.replace(/\r?\n/g, '\r\n')),
        );
        if (token.isCancellationRequested) {
            return undefined;
        }
        if (result.status !== 0 || !fs.existsSync(json)) {
            throw new Error(result.stderr || `scopecov failed (exit status ${result.status})`);
        }
        run.appendOutput(result.stdout.replace(/\r?\n/g, '\r\n'));
        root.html = html;
        return JSON.parse(fs.readFileSync(json, 'utf8')) as Report;
    }

    /** Reports the results and coverage of one root; returns the stale files. */
    private publish(
        run: vscode.TestRun,
        { root, leaves }: RootRun,
        report: Report,
        items: Map<string, vscode.TestItem>,
        withCoverage: boolean,
        published: Published,
    ): string[] {
        const reported = new Set<string>();
        report.tests.forEach((test) => {
            const item = items.get(root.prefix + test.name);
            if (!item) {
                return;
            }
            reported.add(item.id);
            if (test.status === 0) {
                run.passed(item);
                published.results.set(item.id, 'passed');
            } else {
                run.failed(item, new vscode.TestMessage(`exit status ${test.status}`));
                published.results.set(item.id, 'failed');
            }
        });
        leaves
            .filter((item) => !reported.has(item.id))
            .forEach((item) => {
                run.skipped(item);
                published.results.set(item.id, 'skipped');
            });
        if (!withCoverage) {
            return [];
        }

        const stale: string[] = [];
        for (const file of filesOf(report, caseInsensitive)) {
            const includes = report.tests
                .map((test, index) => ({ test, index }))
                .filter(({ index }) => file.lines.some((l) => l.tests.includes(index)))
                .map(({ test }) => items.get(root.prefix + test.name))
                .filter((item): item is vscode.TestItem => !!item);
            const coverage = new ScopeFileCoverage(vscode.Uri.file(file.path), root, file, report, includes);
            run.addCoverage(coverage);
            published.coverage.push(coverage);
            if (file.stale) {
                stale.push(path.basename(file.path));
            }
        }
        const missing = report.targets.filter((t) => !t.has_data).map((t) => t.label);
        if (missing.length > 0) {
            run.appendOutput(`\r\nno coverage data for: ${missing.join(', ')}\r\n`);
        }
        return stale;
    }

    /** For tests (src/e2e). */
    api(): Api {
        return {
            onDidPublish: this.published.event,
            onDidShiftScope: this.shifted.event,
            refresh: () => this.refresh(),
            testIds: () => [...this.items().keys()],
            details: (coverage, testName) => {
                const file = coverage as ScopeFileCoverage;
                const index =
                    testName === undefined ? undefined : file.report.tests.findIndex((t) => t.name === testName);
                return details(file, index);
            },
        };
    }

    /** Keeps the saved text of a source file that was opened. */
    private remember(document: vscode.TextDocument): void {
        if (document.uri.scheme !== 'file' || !sourceLanguages.includes(document.languageId)) {
            return;
        }
        // The text on disk, not in the editor: the scope's lines are of that.
        fs.promises
            .readFile(document.uri.fsPath, 'utf8')
            .then((text) => this.saved.set(pathKey(document.uri.fsPath), text.split(/\r?\n/)))
            .catch(() => undefined);
    }

    /** After a source file is saved: moves the line ranges of it in every config (ADR 0009). */
    private async shiftScope(document: vscode.TextDocument): Promise<void> {
        const key = pathKey(document.uri.fsPath);
        const before = this.saved.get(key);
        if (!before) {
            this.remember(document);
            return;
        }
        const after = document.getText().split(/\r?\n/);
        this.saved.set(key, after);
        if (before.length === after.length && before.every((line, i) => line === after[i])) {
            return;
        }
        const map = lineMap(before, after);
        for (const root of this.roots) {
            const config = await vscode.workspace.openTextDocument(root.config);
            const shift = shiftScope(
                config.getText(),
                path.dirname(root.config),
                document.uri.fsPath,
                map,
                after.length - before.length,
                caseInsensitive,
            );
            if (shift.moved.length > 0) {
                await this.writeConfig(config, shift.text);
                this.output.appendLine(`moved in ${root.config}: ${shift.moved.join(', ')}`);
                vscode.window.setStatusBarMessage(`scopecov: ${shift.moved.join(', ')}`, 5000);
            }
            if (shift.lost.length > 0) {
                vscode.window.showWarningMessage(
                    `scopecov: the lines of ${shift.lost.join(', ')} were deleted; the scope entry is left as it was.`,
                );
            }
            if (shift.moved.length > 0 || shift.lost.length > 0) {
                this.shifted.fire(shift);
            }
        }
    }

    private async writeConfig(document: vscode.TextDocument, text: string): Promise<void> {
        const edit = new vscode.WorkspaceEdit();
        edit.replace(
            document.uri,
            new vscode.Range(document.positionAt(0), document.positionAt(document.getText().length)),
            text,
        );
        await vscode.workspace.applyEdit(edit);
        await document.save();
    }

    /** The root whose config's folder holds file (the deepest one). */
    private rootOf(file: string): { root: Root; relative: string } | undefined {
        let best: { root: Root; relative: string } | undefined;
        for (const root of this.roots) {
            const relative = relativeTo(path.dirname(root.config), file, caseInsensitive);
            if (relative !== undefined && (!best || relative.length < best.relative.length)) {
                best = { root, relative };
            }
        }
        return best;
    }

    private async addToScope(spec: (relative: string) => string | undefined): Promise<void> {
        const editor = vscode.window.activeTextEditor;
        if (this.roots.length === 0) {
            await this.refresh();
        }
        if (!editor || this.roots.length === 0) {
            vscode.window.showErrorMessage('scopecov: open a source file in a workspace with a scopecov.yaml.');
            return;
        }
        const owner = this.rootOf(editor.document.uri.fsPath);
        if (!owner) {
            vscode.window.showErrorMessage('scopecov: the file is outside the folder of scopecov.yaml.');
            return;
        }
        const entry = spec(owner.relative);
        if (!entry) {
            return;
        }
        const document = await vscode.workspace.openTextDocument(owner.root.config);
        const text = addScopeEntry(document.getText(), entry);
        if (text === undefined) {
            vscode.window.showInformationMessage(`scopecov: ${entry} is already in the scope.`);
            return;
        }
        await this.writeConfig(document, text);
        vscode.window.showInformationMessage(`scopecov: added ${entry} to the scope.`);
    }

    private addSelection(): Promise<void> {
        return this.addToScope((relative) => {
            const selection = vscode.window.activeTextEditor!.selection;
            let last = selection.end.line;
            if (selection.end.character === 0 && last > selection.start.line) {
                last -= 1; // a selection of whole lines ends at the next line's start
            }
            return lineSpec(relative, selection.start.line + 1, last + 1);
        });
    }

    private async addFunction(): Promise<void> {
        const editor = vscode.window.activeTextEditor;
        if (!editor) {
            return;
        }
        const symbols =
            (await vscode.commands.executeCommand<vscode.DocumentSymbol[]>(
                'vscode.executeDocumentSymbolProvider',
                editor.document.uri,
            )) ?? [];
        const kinds = [vscode.SymbolKind.Function, vscode.SymbolKind.Method, vscode.SymbolKind.Constructor];
        let found: vscode.DocumentSymbol | undefined;
        const visit = (list: vscode.DocumentSymbol[]) => {
            for (const symbol of list) {
                if (symbol.range.contains(editor.selection.active)) {
                    if (kinds.includes(symbol.kind)) {
                        found = symbol;
                    }
                    visit(symbol.children);
                }
            }
        };
        visit(symbols);
        if (!found) {
            vscode.window.showWarningMessage(
                'scopecov: no function at the cursor (a C/C++ language extension provides them); use "Add Selection to Coverage Scope".',
            );
            return;
        }
        const name = found.name.replace(/\(.*$/, '');
        await this.addToScope((relative) => `${relative}@${name}`);
    }

    private async openHtml(): Promise<void> {
        const ran = this.roots.filter((root) => root.html && fs.existsSync(root.html));
        if (ran.length === 0) {
            vscode.window.showInformationMessage('scopecov: run the tests with coverage first.');
            return;
        }
        const pick =
            ran.length === 1
                ? ran[0]
                : (
                      await vscode.window.showQuickPick(
                          ran.map((root) => ({ label: root.folder.name, root })),
                          { placeHolder: 'The HTML report of which folder' },
                      )
                  )?.root;
        if (pick) {
            await vscode.env.openExternal(vscode.Uri.file(pick.html!));
        }
    }
}

function firstLine(text: string): string {
    return text.split(/\r?\n/).find((line) => line.trim()) ?? '';
}

export function activate(context: vscode.ExtensionContext): Api {
    const scopecov = new Scopecov(context);
    context.subscriptions.push(scopecov);
    void scopecov.refresh();
    return scopecov.api();
}

export function deactivate(): void {}
