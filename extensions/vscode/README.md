# scopecov for VS Code

Run the C/C++ tests of a `scopecov.yaml` from the Test Explorer and see, in
the editor, which lines of the code you chose each test covered: line,
branch and (GCC ≥ 14) condition coverage. The extension calls the `scopecov`
binary and reads its JSON report; it does no analysis of its own and needs no
other extension.

## Use

1. Put a `scopecov.yaml` (or `.scopecov.yaml`) in the workspace folder
   (`docs/config.md` of the scopecov repository).
2. The tests, and their cases for doctest/gtest/catch2, appear in the Test
   Explorer. **Refresh Tests** lists them again; editing the config does too.
3. **Run with Coverage** runs the chosen tests one by one and shows the
   coverage of the scope in VS Code's coverage view. Pick a test in the
   coverage view to see only the lines that test covered. **Run** runs them
   without coverage.
4. Right click in a C/C++ editor: **Add Selection to Coverage Scope** adds the
   selected lines (`file:3-4`), **Add Function at Cursor to Coverage Scope**
   adds the function (`file@name`) to `scope` of the config.
5. **Open Last HTML Report** opens the single-page report of the last run.

If a source file is newer than its build, the run warns: rebuild, the lines
may not match the code.

## Settings

| Setting | Default |
|---|---|
| `scopecov.path` | the binary in the extension, else `scopecov` on PATH |
| `scopecov.config` | `scopecov.yaml` or `.scopecov.yaml` of the first workspace folder |

## Not yet

- Line ranges in the scope are not shifted when the code above them is edited
  (ADR 0009); scope by function name (`file@name`) to be safe.
- Only the first workspace folder with a config is used.

## Develop

```sh
npm ci
npm test                     # unit tests of src/core.ts
npm run e2e -- <workspace> <scopecov binary>
                             # in a downloaded VS Code; the workspace is
                             # build/tests/integration/conditions after ctest
node scripts/package.mjs <scopecov binary> [win32-x64|linux-x64|...]
                             # .vsix with the binary; build it with
                             # -DSCOPECOV_STATIC_RUNTIME=ON
```

License: MIT.
