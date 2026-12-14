// Runs inside VS Code (src/e2e/launch.ts) on the workspace of
// tests/integration/conditions.cmake: both.c (a && b) and three doctest cases.
import assert from 'node:assert/strict';
import * as fs from 'node:fs';
import * as path from 'node:path';
import * as vscode from 'vscode';
import type { Api, Published } from '../extension';

function within<T>(promise: Thenable<T>, seconds: number, what: string): Promise<T> {
    return Promise.race([
        Promise.resolve(promise),
        new Promise<T>((_, reject) =>
            setTimeout(() => reject(new Error(`timed out: ${what}`)), seconds * 1000),
        ),
    ]);
}

async function check(name: string, body: () => Promise<void>): Promise<void> {
    try {
        await body();
        console.log(`ok   ${name}`);
    } catch (error) {
        console.log(`FAIL ${name}`);
        throw error;
    }
}

export async function run(): Promise<void> {
    const extension = vscode.extensions.getExtension<Api>('scopecov.scopecov');
    assert.ok(extension, 'extension not loaded');
    const api = await extension.activate();
    const workspace = vscode.workspace.workspaceFolders![0].uri.fsPath;

    await check('the tests of the config are listed', async () => {
        await within(api.refresh(), 60, 'scopecov list');
        assert.deepEqual(api.testIds().sort(), [
            'cases',
            'cases/false true',
            'cases/true false',
            'cases/true true',
        ]);
    });

    let published: Published | undefined;
    await check('Run with Coverage reports results and coverage', async () => {
        const done = new Promise<Published>((resolve) => api.onDidPublish(resolve));
        await vscode.commands.executeCommand('testing.coverageAll');
        published = await within(done, 120, 'the coverage run');
        assert.equal(published.error, undefined);
        assert.deepEqual(Object.fromEntries(published.results), {
            'cases/true true': 'passed',
            'cases/false true': 'passed',
            'cases/true false': 'passed',
        });
        assert.equal(published.coverage.length, 1);
        const file = published.coverage[0];
        assert.equal(path.basename(file.uri.fsPath), 'both.c');
        assert.deepEqual([file.statementCoverage.covered, file.statementCoverage.total], [4, 4]);
        // 4 branch arcs and 4 condition outcomes, all covered.
        assert.deepEqual([file.branchCoverage?.covered, file.branchCoverage?.total], [8, 8]);
        assert.equal(file.includesTests?.length, 3);
    });

    await check('coverage per line and per test', async () => {
        const file = published!.coverage[0];
        const all = api.details(file) as vscode.StatementCoverage[];
        assert.deepEqual(
            all.filter((d) => d instanceof vscode.StatementCoverage).map((d) => [
                (d.location as vscode.Position).line + 1,
                d.executed,
            ]),
            [
                [1, 3],
                [3, 3],
                [4, 1],
                [5, 2],
            ],
        );
        const one = api.details(file, 'cases/true true') as vscode.StatementCoverage[];
        assert.deepEqual(
            one.map((d) => d.executed),
            [true, true, true, false],
        );
    });

    await check('a selection is added to the scope of the config', async () => {
        const config = path.join(workspace, 'scopecov.yaml');
        const before = fs.readFileSync(config, 'utf8');
        const editor = await vscode.window.showTextDocument(
            vscode.Uri.file(path.join(workspace, 'both.c')),
        );
        editor.selection = new vscode.Selection(2, 0, 4, 0); // lines 3-4
        await vscode.commands.executeCommand('scopecov.addSelection');
        const after = fs.readFileSync(config, 'utf8');
        fs.writeFileSync(config, before);
        assert.match(after, /\n  - both\.c\r?\n  - both\.c:3-4\r?\n/);
    });
}
