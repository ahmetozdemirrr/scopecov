import assert from 'node:assert/strict';
import { test } from 'node:test';
import {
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
} from '../core';

test('testTree: entries with their cases', () => {
    const tree = testTree(parseList('all\r\ncases/positive\r\ncases/a, b\r\n\r\n'));
    assert.deepEqual(
        tree.map((n) => [n.name, n.children.map((c) => [c.name, c.label])]),
        [
            ['all', []],
            ['cases', [['cases/positive', 'positive'], ['cases/a, b', 'a, b']]],
        ],
    );
});

test('selectTests: include, exclude, everything', () => {
    const all = ['all', 'cases/a', 'cases/b'];
    assert.equal(selectTests(all, undefined, []), undefined);
    assert.deepEqual(selectTests(all, ['cases'], []), ['cases']);
    assert.deepEqual(selectTests(all, ['cases'], ['cases/a']), ['cases/b']);
    assert.deepEqual(selectTests(all, undefined, ['cases']), ['all']);
});

const report: Report = {
    format: 1,
    tests: [
        { name: 'a', status: 0 },
        { name: 'b', status: 1 },
    ],
    targets: [
        {
            label: 'x.c@f',
            path: 'C:/p/x.c',
            has_data: true,
            stale: true,
            summary: {
                lines: { covered: 1, total: 2 },
                branches: { covered: 1, total: 2 },
                functions: { covered: 1, total: 1 },
            },
            lines: [
                {
                    line: 3,
                    count: 2,
                    branches: [2, 0],
                    conditions: [{ outcomes: 4, covered: 3, not_true: [], not_false: [1] }],
                    tests: [0, 1],
                },
                { line: 5, count: 0, branches: [], tests: [] },
            ],
            functions: [{ name: 'f', first_line: 2, last_line: 6, count: 2 }],
        },
        {
            label: 'x.c:5-9',
            path: 'c:/p/X.c',
            has_data: true,
            summary: {
                lines: { covered: 1, total: 2 },
                branches: { covered: 0, total: 0 },
                functions: { covered: 0, total: 0 },
            },
            lines: [
                { line: 5, count: 0, branches: [], tests: [] },
                { line: 9, count: 1, branches: [], tests: [1] },
            ],
            functions: [],
        },
        {
            label: 'y.c',
            path: 'C:/p/y.c',
            has_data: false,
            summary: {
                lines: { covered: 0, total: 0 },
                branches: { covered: 0, total: 0 },
                functions: { covered: 0, total: 0 },
            },
            lines: [],
            functions: [],
        },
    ],
};

test('filesOf: targets of one file merged, files without data left out', () => {
    const files = filesOf(report, true);
    assert.equal(files.length, 1);
    assert.deepEqual(
        files[0].lines.map((l) => l.line),
        [3, 5, 9],
    );
    assert.equal(files[0].stale, true);
    assert.equal(filesOf(report, false).length, 2);
});

test('outcomesOf and countsOf: branches and condition outcomes', () => {
    const file = filesOf(report, true)[0];
    assert.deepEqual(
        outcomesOf(file.lines[0]).map((o) => [o.label, o.executed]),
        [
            ['branch 0', 2],
            ['branch 1', 0],
            ['condition #0 true', true],
            ['condition #0 false', true],
            ['condition #1 true', true],
            ['condition #1 false', false],
        ],
    );
    assert.deepEqual(countsOf(file), {
        lines: { covered: 2, total: 3 },
        outcomes: { covered: 4, total: 6 },
        functions: { covered: 1, total: 1 },
    });
});

test('addScopeEntry: block list keeps its indentation and line endings', () => {
    const text = 'build:\r\n  dir: b\r\nscope:\r\n    - a.c   # first\r\n\r\n    - b.c\r\ncollect:\r\n  jobs: 2\r\n';
    assert.equal(
        addScopeEntry(text, 'src/c.c:3-9'),
        'build:\r\n  dir: b\r\nscope:\r\n    - a.c   # first\r\n\r\n    - b.c\r\n    - src/c.c:3-9\r\ncollect:\r\n  jobs: 2\r\n',
    );
    assert.equal(addScopeEntry(text, 'b.c'), undefined);
});

test('addScopeEntry: same-column list, flow list, no scope yet', () => {
    assert.equal(addScopeEntry('scope:\n- a.c\n', 'b.c@f'), 'scope:\n- a.c\n- b.c@f\n');
    assert.equal(addScopeEntry('scope: [a.c] # x\nb: 1\n', 'b.c'), 'scope: [a.c, b.c]\nb: 1\n');
    assert.equal(addScopeEntry('scope: []\n', 'b.c'), 'scope: [b.c]\n');
    assert.equal(addScopeEntry('build:\n  dir: b\n\n', 'a.c'), 'build:\n  dir: b\nscope:\n  - a.c\n');
    assert.equal(addScopeEntry('scope:\n  - a.c\n', 'my file.c:1-2,5'), 'scope:\n  - a.c\n  - "my file.c:1-2,5"\n');
});

test('lineSpec and relativeTo', () => {
    assert.equal(lineSpec('a.c', 4, 4), 'a.c:4');
    assert.equal(lineSpec('a.c', 4, 9), 'a.c:4-9');
    assert.equal(relativeTo('C:\\p', 'c:\\P\\src\\a.c', true), 'src/a.c');
    assert.equal(relativeTo('/p', '/P/src/a.c', false), undefined);
    assert.equal(relativeTo('/p', '/pp/a.c', false), undefined);
});
