// Builds a platform .vsix with the scopecov binary inside it.
//
//   node scripts/package.mjs <scopecov binary> [vsce target]
//
// The target defaults to this machine (win32-x64, linux-x64, ...). Build the
// binary with -DSCOPECOV_STATIC_RUNTIME=ON so it needs no compiler runtime.
// Without a binary argument the .vsix has none and uses scopecov on PATH.
import { execFileSync } from 'node:child_process';
import * as fs from 'node:fs';
import * as path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const [binary, target = `${process.platform}-${process.arch}`] = process.argv.slice(2);
const windows = target.startsWith('win32');

const bin = path.join(root, 'bin');
fs.rmSync(bin, { recursive: true, force: true });
if (binary) {
    if (!fs.existsSync(binary)) {
        console.error(`no such file: ${binary}`);
        process.exit(1);
    }
    fs.mkdirSync(bin);
    const copy = path.join(bin, windows ? 'scopecov.exe' : 'scopecov');
    fs.copyFileSync(binary, copy);
    fs.chmodSync(copy, 0o755);
}

const run = (script, args) =>
    execFileSync(process.execPath, [path.join(root, 'node_modules', ...script), ...args], {
        cwd: root,
        stdio: 'inherit',
    });
run(['typescript', 'bin', 'tsc'], ['-p', '.']);
const args = ['package', '--out', `scopecov-${target}.vsix`];
if (binary) {
    args.push('--target', target);
}
run(['@vscode', 'vsce', 'vsce'], args);
