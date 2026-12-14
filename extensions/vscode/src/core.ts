// The parts of the extension that do not need VS Code: the test tree, which
// tests to run, the JSON report (docs/json-report.md) and editing the scope
// of a config file. Tested with node:test (src/test).

/** The JSON report of `scopecov run --json` (format 1). */
export interface Report {
    format: number;
    tests: { name: string; status: number }[];
    targets: ReportTarget[];
}

export interface Ratio {
    covered: number;
    total: number;
}

export interface ReportTarget {
    label: string;
    path: string;
    has_data: boolean;
    stale?: boolean;
    summary: { lines: Ratio; branches: Ratio; functions: Ratio; conditions?: Ratio };
    lines: ReportLine[];
    functions: { name: string; first_line: number; last_line: number; count: number }[];
}

export interface ReportLine {
    line: number;
    count: number;
    branches: number[];
    conditions?: { outcomes: number; covered: number; not_true: number[]; not_false: number[] }[];
    tests: number[];
}

/** A test of `scopecov list`, with its cases ("entry/case") as children. */
export interface TestNode {
    name: string; // what `--test` takes
    label: string;
    children: TestNode[];
}

/** The tree of the names `scopecov list` printed, in order. */
export function testTree(names: string[]): TestNode[] {
    const roots: TestNode[] = [];
    const byName = new Map<string, TestNode>();
    for (const name of names) {
        const slash = name.indexOf('/');
        if (slash < 0) {
            if (!byName.has(name)) {
                const node = { name, label: name, children: [] };
                byName.set(name, node);
                roots.push(node);
            }
            continue;
        }
        const entry = name.slice(0, slash);
        let parent = byName.get(entry);
        if (!parent) {
            parent = { name: entry, label: entry, children: [] };
            byName.set(entry, parent);
            roots.push(parent);
        }
        parent.children.push({ name, label: name.slice(slash + 1), children: [] });
    }
    return roots;
}

/** The names `scopecov list` printed, one per line. */
export function parseList(output: string): string[] {
    return output.split(/\r?\n/).filter((line) => line.length > 0);
}

/**
 * The `--test` names for a run of include (all tests when undefined) without
 * exclude; undefined means "no --test": every test.
 */
export function selectTests(
    all: string[],
    include: string[] | undefined,
    exclude: string[],
): string[] | undefined {
    const covers = (name: string, picked: string) => name === picked || name.startsWith(picked + '/');
    if (exclude.length === 0) {
        return include;
    }
    const chosen = include ?? all;
    return all.filter(
        (name) => chosen.some((p) => covers(name, p)) && !exclude.some((p) => covers(name, p)),
    );
}

/** Lines of the targets of one file, merged (two targets may share a file). */
export interface FileLines {
    path: string;
    stale: boolean;
    lines: ReportLine[];
    functions: ReportTarget['functions'];
}

function samePath(a: string, b: string, caseInsensitive: boolean): boolean {
    return caseInsensitive ? a.toLowerCase() === b.toLowerCase() : a === b;
}

/** The report's targets with data, grouped by file. */
export function filesOf(report: Report, caseInsensitive: boolean): FileLines[] {
    const files: FileLines[] = [];
    for (const target of report.targets) {
        if (!target.has_data) {
            continue;
        }
        let file = files.find((f) => samePath(f.path, target.path, caseInsensitive));
        if (!file) {
            file = { path: target.path, stale: false, lines: [], functions: [] };
            files.push(file);
        }
        file.stale = file.stale || !!target.stale;
        for (const line of target.lines) {
            if (!file.lines.some((l) => l.line === line.line)) {
                file.lines.push(line);
            }
        }
        for (const f of target.functions) {
            if (!file.functions.some((g) => g.name === f.name && g.first_line === f.first_line)) {
                file.functions.push(f);
            }
        }
    }
    for (const file of files) {
        file.lines.sort((a, b) => a.line - b.line);
    }
    return files;
}

/** One branch arc or condition outcome of a line, for the editor. */
export interface Outcome {
    label: string;
    executed: number | boolean;
}

/** The branch arcs and condition outcomes of a line. */
export function outcomesOf(line: ReportLine): Outcome[] {
    const outcomes: Outcome[] = line.branches.map((count, i) => ({
        label: `branch ${i}`,
        executed: count,
    }));
    line.conditions?.forEach((decision, d) => {
        const prefix = line.conditions!.length > 1 ? `decision ${d}, ` : '';
        for (let c = 0; c < decision.outcomes / 2; ++c) {
            outcomes.push({
                label: `${prefix}condition #${c} true`,
                executed: !decision.not_true.includes(c),
            });
            outcomes.push({
                label: `${prefix}condition #${c} false`,
                executed: !decision.not_false.includes(c),
            });
        }
    });
    return outcomes;
}

/** Covered and total lines and outcomes of a file, as VS Code counts them. */
export function countsOf(file: FileLines): { lines: Ratio; outcomes: Ratio; functions: Ratio } {
    const lines = { covered: file.lines.filter((l) => l.count > 0).length, total: file.lines.length };
    const all = file.lines.flatMap(outcomesOf);
    const outcomes = {
        covered: all.filter((o) => (typeof o.executed === 'number' ? o.executed > 0 : o.executed))
            .length,
        total: all.length,
    };
    const functions = {
        covered: file.functions.filter((f) => f.count > 0).length,
        total: file.functions.length,
    };
    return { lines, outcomes, functions };
}

/** A scope entry for lines first..last (1-based) of file, as `--target` takes it. */
export function lineSpec(file: string, first: number, last: number): string {
    return first === last ? `${file}:${first}` : `${file}:${first}-${last}`;
}

/** A scalar for the config's YAML subset; quoted when plain would not parse. */
function yamlScalar(text: string): string {
    // A comma would split a flow list ([a, b]): quote it.
    if (/^[A-Za-z0-9_./\\:@+-]+$/.test(text) && !/^[-:@]/.test(text)) {
        return text;
    }
    return '"' + text.replace(/\\/g, '\\\\').replace(/"/g, '\\"') + '"';
}

/**
 * The config text with spec added to its scope list, keeping the rest as it
 * is: appended to a block list (at its indentation) or a flow list, or a new
 * scope key at the end. undefined when spec is already there.
 */
export function addScopeEntry(text: string, spec: string): string | undefined {
    const eol = text.includes('\r\n') ? '\r\n' : '\n';
    const lines = text.split(/\r?\n/);
    const value = yamlScalar(spec);
    const keyAt = lines.findIndex((line) => /^scope\s*:/.test(line));
    if (keyAt < 0) {
        while (lines.length > 0 && lines[lines.length - 1].trim() === '') {
            lines.pop();
        }
        lines.push('scope:', `  - ${value}`, '');
        return lines.join(eol);
    }
    const rest = lines[keyAt].replace(/^scope\s*:/, '').replace(/\s+#.*$/, '').trim();
    if (rest.startsWith('[')) {
        const inner = rest.slice(1, rest.lastIndexOf(']')).trim();
        const items = inner === '' ? [] : inner.split(',').map((s) => s.trim());
        if (items.includes(value) || items.includes(spec)) {
            return undefined;
        }
        items.push(value);
        lines[keyAt] = `scope: [${items.join(', ')}]`;
        return lines.join(eol);
    }
    // The block: the lines after the key up to the next top-level line.
    let end = keyAt + 1;
    let indent = '  ';
    let last = keyAt;
    for (; end < lines.length; ++end) {
        const line = lines[end];
        if (line.trim() === '' || line.trimStart().startsWith('#')) {
            continue;
        }
        if (!/^\s/.test(line) && !line.startsWith('-')) {
            break;
        }
        const item = /^(\s*)-\s+(.*?)\s*(#.*)?$/.exec(line);
        if (item) {
            if (last === keyAt) {
                indent = item[1];
            }
            if (item[2] === value || item[2] === spec) {
                return undefined;
            }
        }
        last = end;
    }
    lines.splice(last + 1, 0, `${indent}- ${value}`);
    return lines.join(eol);
}

/** The relative path of file from dir, with '/', or undefined when outside. */
export function relativeTo(dir: string, file: string, caseInsensitive: boolean): string | undefined {
    const norm = (p: string) => p.replace(/\\/g, '/').replace(/\/+$/, '');
    const d = norm(dir);
    const f = norm(file);
    const prefix = d + '/';
    const starts = caseInsensitive
        ? f.toLowerCase().startsWith(prefix.toLowerCase())
        : f.startsWith(prefix);
    return starts ? f.slice(prefix.length) : undefined;
}
