// Runs the end-to-end suite in a real VS Code:
//   npm run e2e -- <workspace with scopecov.yaml and a coverage build> <scopecov binary>
//                  [<second workspace>]
// The workspace of tests/integration/conditions.cmake (build/tests/integration/
// conditions after ctest) fits; with a second one (build/tests/integration/run)
// the suite runs again with both as the folders of one workspace. VS Code is the one on PATH or $VSCODE_EXECUTABLE;
// it runs with its own profile and no other extensions.
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { runTests } from '@vscode/test-electron';

async function main(): Promise<void> {
    const [workspace, binary, second] = process.argv.slice(2).map((p) => path.resolve(p));
    if (!workspace || !binary) {
        throw new Error('usage: npm run e2e -- <workspace> <scopecov binary> [<second workspace>]');
    }
    fs.mkdirSync(path.join(workspace, '.vscode'), { recursive: true });
    fs.writeFileSync(
        path.join(workspace, '.vscode', 'settings.json'),
        JSON.stringify({ 'scopecov.path': binary }, null, 2),
    );
    const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'scopecov-e2e-'));
    const runIn = (target: string) =>
        runTests({
            vscodeExecutablePath: process.env.VSCODE_EXECUTABLE,
            version: process.env.VSCODE_EXECUTABLE ? undefined : 'stable',
            extensionDevelopmentPath: path.resolve(__dirname, '..', '..'),
            extensionTestsPath: path.resolve(__dirname, 'suite'),
            launchArgs: [
                target,
                '--disable-extensions',
                '--disable-workspace-trust',
                '--skip-welcome',
                '--user-data-dir',
                path.join(profile, 'user'),
                '--extensions-dir',
                path.join(profile, 'extensions'),
            ],
        });
    try {
        await runIn(workspace);
        if (second) {
            // scopecov.path is a window setting: in a multi-root workspace only
            // the workspace file sets it.
            const file = path.join(profile, 'two.code-workspace');
            fs.writeFileSync(
                file,
                JSON.stringify({ folders: [{ path: workspace }, { path: second }], settings: { 'scopecov.path': binary } }),
            );
            await runIn(file);
        }
    } finally {
        fs.rmSync(profile, { recursive: true, force: true });
    }
}

main().catch((error) => {
    console.error(error);
    process.exit(1);
});
