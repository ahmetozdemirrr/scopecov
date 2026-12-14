// Runs the end-to-end suite in a real VS Code:
//   npm run e2e -- <workspace with scopecov.yaml and a coverage build> <scopecov binary>
// The workspace of tests/integration/conditions.cmake (build/tests/integration/
// conditions after ctest) fits. VS Code is the one on PATH or $VSCODE_EXECUTABLE;
// it runs with its own profile and no other extensions.
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { runTests } from '@vscode/test-electron';

async function main(): Promise<void> {
    const [workspace, binary] = process.argv.slice(2).map((p) => path.resolve(p));
    if (!workspace || !binary) {
        throw new Error('usage: npm run e2e -- <workspace> <scopecov binary>');
    }
    fs.mkdirSync(path.join(workspace, '.vscode'), { recursive: true });
    fs.writeFileSync(
        path.join(workspace, '.vscode', 'settings.json'),
        JSON.stringify({ 'scopecov.path': binary }, null, 2),
    );
    const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'scopecov-e2e-'));
    try {
        await runTests({
            vscodeExecutablePath: process.env.VSCODE_EXECUTABLE,
            version: process.env.VSCODE_EXECUTABLE ? undefined : 'stable',
            extensionDevelopmentPath: path.resolve(__dirname, '..', '..'),
            extensionTestsPath: path.resolve(__dirname, 'suite'),
            launchArgs: [
                workspace,
                '--disable-extensions',
                '--disable-workspace-trust',
                '--skip-welcome',
                '--user-data-dir',
                path.join(profile, 'user'),
                '--extensions-dir',
                path.join(profile, 'extensions'),
            ],
        });
    } finally {
        fs.rmSync(profile, { recursive: true, force: true });
    }
}

main().catch((error) => {
    console.error(error);
    process.exit(1);
});
