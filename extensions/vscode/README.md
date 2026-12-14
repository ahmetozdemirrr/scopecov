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

The scopecov icon in the Activity Bar opens the **Coverage Scope** view: each
target of the last coverage run with its percentages, and under it the lines
not executed and the lines with branch or condition outcomes not covered; a
click opens the code there. Its toolbar runs every test with coverage, opens
the HTML report or the config, and lists the tests again.

If a source file is newer than its build, the run warns: rebuild, the lines
may not match the code.

When you save a source file, the line ranges of it in the scope move with the
code: insert two lines above `file:10-20` and it becomes `file:12-22`. The
extension compares the saved text with the text of the last save (a line
diff). Changes made outside VS Code, such as a `git checkout`, move nothing;
there the stale-build warning is the guard, and function scopes
(`file@name`) need no moving. If all lines of an entry are deleted, it is
left as it was and a warning names it.

In a workspace of several folders, each folder with a config gets its own
node in the Test Explorer and runs with its own config.

## Settings

| Setting | Default |
|---|---|
| `scopecov.path` | the binary in the extension, else `scopecov` on PATH |
| `scopecov.config` | `scopecov.yaml` or `.scopecov.yaml` of each workspace folder |

## Develop

```sh
npm ci
npm test                     # unit tests of src/core.ts
npm run e2e -- <workspace> <scopecov binary> [<second workspace>]
                             # in a downloaded VS Code; after ctest the
                             # workspaces are build/tests/integration/conditions
                             # and build/tests/integration/run
node scripts/package.mjs <scopecov binary> [win32-x64|linux-x64|...]
                             # .vsix with the binary; build it with
                             # -DSCOPECOV_STATIC_RUNTIME=ON
```

License: MIT.
