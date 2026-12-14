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
    lineSpec,
    outcomesOf,
    parseList,
    relativeTo,
    selectTests,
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

/** The config file of the first workspace folder that has one. */
function findConfig(): string | undefined {
    const setting = vscode.workspace.getConfiguration('scopecov').get<string>('config');
    for (const folder of vscode.workspace.workspaceFolders ?? []) {
        const names = setting ? [setting] : configNames;
        for (const name of names) {
            const candidate = path.resolve(folder.uri.fsPath, name);
            if (fs.existsSync(candidate)) {
                return candidate;
            }
        }
    }
    return undefined;
}

class ScopeFileCoverage extends vscode.FileCoverage {
    constructor(
        uri: vscode.Uri,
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
    refresh(): Promise<void>;
    testIds(): string[];
    details(coverage: vscode.FileCoverage, testName?: string): vscode.FileCoverageDetail[];
}

class Scopecov implements vscode.Disposable {
    private readonly controller = vscode.tests.createTestController('scopecov', 'scopecov');
    private readonly output = vscode.window.createOutputChannel('scopecov');
    private readonly published = new vscode.EventEmitter<Published>();
    private readonly disposables: vscode.Disposable[] = [this.controller, this.output, this.published];
    private names: string[] = [];
    private config: string | undefined;
    private lastHtml: string | undefined;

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
            const index = file.report.tests.findIndex((t) => t.name === item.id);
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
        this.disposables.push(
            coverage,
            watcher,
            vscode.commands.registerCommand('scopecov.refresh', () => this.refresh()),
            vscode.commands.registerCommand('scopecov.addSelection', () => this.addSelection()),
            vscode.commands.registerCommand('scopecov.addFunction', () => this.addFunction()),
            vscode.commands.registerCommand('scopecov.openHtml', () => this.openHtml()),
        );
    }

    dispose(): void {
        this.disposables.forEach((d) => d.dispose());
    }

    /** Lists the tests of the config into the Test Explorer. */
    async refresh(): Promise<void> {
        this.config = findConfig();
        this.controller.items.replace([]);
        this.names = [];
        if (!this.config) {
            return;
        }
        const result = await runScopecov(
            binaryPath(this.context),
            ['list', '--config', this.config],
            path.dirname(this.config),
        ).catch((error: Error) => ({ status: -1, stdout: '', stderr: error.message }));
        if (result.status !== 0) {
            this.output.appendLine(result.stderr);
            vscode.window.showErrorMessage(`scopecov: listing the tests failed. ${firstLine(result.stderr)}`);
            return;
        }
        this.names = parseList(result.stdout);
        const uri = vscode.Uri.file(this.config);
        const toItem = (node: ReturnType<typeof testTree>[number]): vscode.TestItem => {
            const item = this.controller.createTestItem(node.name, node.label, uri);
            node.children.forEach((child) => item.children.add(toItem(child)));
            return item;
        };
        this.controller.items.replace(testTree(this.names).map(toItem));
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

    private async run(request: vscode.TestRunRequest, token: vscode.CancellationToken): Promise<void> {
        const config = this.config ?? findConfig();
        if (!config) {
            vscode.window.showErrorMessage('scopecov: no scopecov.yaml in the workspace.');
            return;
        }
        const run = this.controller.createTestRun(request);
        const items = this.items();
        const tests = selectTests(
            this.names,
            request.include?.map((item) => item.id),
            (request.exclude ?? []).map((item) => item.id),
        );
        const leaves = [...items.values()].filter(
            (item) => item.children.size === 0 && (!tests || tests.some((t) => item.id === t || item.id.startsWith(t + '/'))),
        );
        leaves.forEach((item) => run.started(item));

        const storage = this.context.storageUri?.fsPath ?? this.context.globalStorageUri.fsPath;
        fs.mkdirSync(storage, { recursive: true });
        const json = path.join(storage, 'report.json');
        const html = path.join(storage, 'report.html');
        fs.rmSync(json, { force: true });
        const args = ['run', '--config', config, '--json', json, '--html', html];
        (tests ?? []).forEach((name) => args.push('--test', name));
        try {
            const result = await runScopecov(
                binaryPath(this.context),
                args,
                path.dirname(config),
                token,
                (text) => run.appendOutput(text.replace(/\r?\n/g, '\r\n')),
            );
            if (token.isCancellationRequested) {
                leaves.forEach((item) => run.skipped(item));
                return;
            }
            if (result.status !== 0 || !fs.existsSync(json)) {
                throw new Error(result.stderr || `scopecov failed (exit status ${result.status})`);
            }
            run.appendOutput(result.stdout.replace(/\r?\n/g, '\r\n'));
            this.lastHtml = html;
            const report = JSON.parse(fs.readFileSync(json, 'utf8')) as Report;
            this.publish(run, report, items, leaves,
                request.profile?.kind !== vscode.TestRunProfileKind.Run);
        } catch (error) {
            const message = (error as Error).message;
            this.output.appendLine(message);
            leaves.forEach((item) => run.errored(item, new vscode.TestMessage(message)));
            this.published.fire({ results: new Map(), coverage: [], error: message });
        } finally {
            run.end();
        }
    }

    private publish(
        run: vscode.TestRun,
        report: Report,
        items: Map<string, vscode.TestItem>,
        leaves: vscode.TestItem[],
        withCoverage: boolean,
    ): void {
        const published: Published = { results: new Map(), coverage: [] };
        report.tests.forEach((test) => {
            const item = items.get(test.name);
            if (!item) {
                return;
            }
            if (test.status === 0) {
                run.passed(item);
                published.results.set(test.name, 'passed');
            } else {
                run.failed(item, new vscode.TestMessage(`exit status ${test.status}`));
                published.results.set(test.name, 'failed');
            }
        });
        leaves
            .filter((item) => !published.results.has(item.id))
            .forEach((item) => {
                run.skipped(item);
                published.results.set(item.id, 'skipped');
            });
        if (!withCoverage) {
            this.published.fire(published);
            return;
        }

        const stale: string[] = [];
        for (const file of filesOf(report, caseInsensitive)) {
            const includes = report.tests
                .map((test, index) => ({ test, index }))
                .filter(({ index }) => file.lines.some((l) => l.tests.includes(index)))
                .map(({ test }) => items.get(test.name))
                .filter((item): item is vscode.TestItem => !!item);
            const coverage = new ScopeFileCoverage(vscode.Uri.file(file.path), file, report, includes);
            run.addCoverage(coverage);
            published.coverage.push(coverage);
            if (file.stale) {
                stale.push(path.basename(file.path));
            }
        }
        if (stale.length > 0) {
            vscode.window.showWarningMessage(
                `scopecov: ${stale.join(', ')} changed after the last build; rebuild, lines may not match.`,
            );
        }
        const missing = report.targets.filter((t) => !t.has_data).map((t) => t.label);
        if (missing.length > 0) {
            run.appendOutput(`\r\nno coverage data for: ${missing.join(', ')}\r\n`);
        }
        this.published.fire(published);
    }

    /** For tests (src/e2e): what the last run reported to VS Code. */
    api(): Api {
        return {
            onDidPublish: this.published.event,
            refresh: () => this.refresh(),
            testIds: () => [...this.items().keys()],
            details: (coverage, testName) => {
                const file = coverage as ScopeFileCoverage;
                const index = testName === undefined ? undefined : file.report.tests.findIndex((t) => t.name === testName);
                return details(file, index);
            },
        };
    }

    private async addToScope(spec: (relative: string) => string | undefined): Promise<void> {
        const editor = vscode.window.activeTextEditor;
        const config = this.config ?? findConfig();
        if (!editor || !config) {
            vscode.window.showErrorMessage('scopecov: open a source file in a workspace with a scopecov.yaml.');
            return;
        }
        const relative = relativeTo(path.dirname(config), editor.document.uri.fsPath, caseInsensitive);
        if (!relative) {
            vscode.window.showErrorMessage('scopecov: the file is outside the folder of scopecov.yaml.');
            return;
        }
        const entry = spec(relative);
        if (!entry) {
            return;
        }
        const document = await vscode.workspace.openTextDocument(config);
        const text = addScopeEntry(document.getText(), entry);
        if (text === undefined) {
            vscode.window.showInformationMessage(`scopecov: ${entry} is already in the scope.`);
            return;
        }
        const edit = new vscode.WorkspaceEdit();
        edit.replace(
            document.uri,
            new vscode.Range(document.positionAt(0), document.positionAt(document.getText().length)),
            text,
        );
        await vscode.workspace.applyEdit(edit);
        await document.save();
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
        if (!this.lastHtml || !fs.existsSync(this.lastHtml)) {
            vscode.window.showInformationMessage('scopecov: run the tests with coverage first.');
            return;
        }
        await vscode.env.openExternal(vscode.Uri.file(this.lastHtml));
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
