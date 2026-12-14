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

/**
 * Runs of unexecuted lines, as [first, last]; a run ends at an executed line
 * only, so that lines without code do not split it (as the terminal report).
 */
export function uncoveredRuns(lines: ReportLine[]): [number, number][] {
    const runs: [number, number][] = [];
    let open: [number, number] | undefined;
    for (const line of lines) {
        if (line.count > 0) {
            open = undefined;
        } else if (open) {
            open[1] = line.line;
        } else {
            open = [line.line, line.line];
            runs.push(open);
        }
    }
    return runs;
}

/** "83%", or "-" for 0/0. */
export function percentOf(ratio: Ratio): string {
    return ratio.total === 0 ? '-' : `${Math.floor((ratio.covered * 1000) / ratio.total) / 10}%`;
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

/**
 * Where each line of before went in after: index i holds the new 0-based
 * index of old line i, or -1 when it was deleted or changed. A longest common
 * subsequence of lines between the common head and tail; when that middle is
 * too large to compare, its old lines count as changed.
 */
export function lineMap(before: string[], after: string[], limit = 4_000_000): number[] {
    const map = new Array<number>(before.length).fill(-1);
    let head = 0;
    while (head < before.length && head < after.length && before[head] === after[head]) {
        map[head] = head;
        ++head;
    }
    let tail = 0;
    while (
        tail < before.length - head &&
        tail < after.length - head &&
        before[before.length - 1 - tail] === after[after.length - 1 - tail]
    ) {
        map[before.length - 1 - tail] = after.length - 1 - tail;
        ++tail;
    }
    const n = before.length - head - tail;
    const m = after.length - head - tail;
    if (n === 0 || m === 0 || n * m > limit) {
        return map;
    }
    // table[i][j]: LCS length of before[head+i..] and after[head+j..].
    const width = m + 1;
    const table = new Int32Array((n + 1) * width);
    for (let i = n - 1; i >= 0; --i) {
        for (let j = m - 1; j >= 0; --j) {
            table[i * width + j] =
                before[head + i] === after[head + j]
                    ? table[(i + 1) * width + j + 1] + 1
                    : Math.max(table[(i + 1) * width + j], table[i * width + j + 1]);
        }
    }
    for (let i = 0, j = 0; i < n && j < m; ) {
        if (before[head + i] === after[head + j]) {
            map[head + i] = head + j;
            ++i;
            ++j;
        } else if (table[(i + 1) * width + j] >= table[i * width + j + 1]) {
            ++i;
        } else {
            ++j;
        }
    }
    return map;
}

/** Lines first..last (1-based) moved by map: the span of the lines kept, or undefined. */
export function shiftRange(
    first: number,
    last: number,
    map: number[],
    added: number,
): [number, number] | undefined {
    let low = Infinity;
    let high = -Infinity;
    for (let line = first; line <= last; ++line) {
        // Lines past the end of the old file (a config ahead of it) move with its end.
        const moved = line <= map.length ? map[line - 1] + 1 : line + added;
        if (moved > 0) {
            low = Math.min(low, moved);
            high = Math.max(high, moved);
        }
    }
    return low === Infinity ? undefined : [low, high];
}

/** A YAML scalar as written (raw), its value and the comment after it. */
function readScalar(raw: string): { value: string; comment: string } {
    const quote = raw[0];
    if (quote === '"' || quote === "'") {
        let value = '';
        let i = 1;
        for (; i < raw.length; ++i) {
            const c = raw[i];
            if (quote === "'" && c === "'" && raw[i + 1] === "'") {
                value += "'";
                ++i;
            } else if (quote === '"' && c === '\\' && i + 1 < raw.length) {
                value += raw[++i];
            } else if (c === quote) {
                break;
            } else {
                value += c;
            }
        }
        return { value, comment: raw.slice(i + 1) };
    }
    const hash = /\s#/.exec(raw);
    const end = hash ? hash.index : raw.length;
    return { value: raw.slice(0, end).trim(), comment: raw.slice(end) };
}

/** The items of a flow list "[a, b]" as written, commas in quotes kept. */
function flowItems(inner: string): string[] {
    const items: string[] = [];
    let current = '';
    let quote = '';
    for (let i = 0; i < inner.length; ++i) {
        const c = inner[i];
        if (quote) {
            current += c;
            if (quote === '"' && c === '\\' && i + 1 < inner.length) {
                current += inner[++i];
            } else if (c === quote) {
                quote = '';
            }
        } else if (c === '"' || c === "'") {
            quote = c;
            current += c;
        } else if (c === ',') {
            items.push(current.trim());
            current = '';
        } else {
            current += c;
        }
    }
    if (current.trim() !== '' || items.length > 0) {
        items.push(current.trim());
    }
    return items;
}

/** A flow list "[...]" and the comment after it, or undefined. */
function readFlow(raw: string): { items: string[]; comment: string } | undefined {
    if (!raw.startsWith('[')) {
        return undefined;
    }
    let quote = '';
    for (let i = 1; i < raw.length; ++i) {
        const c = raw[i];
        if (quote) {
            if (quote === '"' && c === '\\') {
                ++i;
            } else if (c === quote) {
                quote = '';
            }
        } else if (c === '"' || c === "'") {
            quote = c;
        } else if (c === ']') {
            return { items: flowItems(raw.slice(1, i)), comment: raw.slice(i + 1) };
        }
    }
    return undefined;
}

/** The path of a scope file, absolute with '/', from the config's directory. */
function scopePath(dir: string, file: string): string {
    const slashed = file.replace(/\\/g, '/');
    const joined = /^([A-Za-z]:)?\//.test(slashed) ? slashed : dir.replace(/\\/g, '/') + '/' + slashed;
    const parts: string[] = [];
    for (const part of joined.split('/')) {
        if (part === '..' && parts.length > 1) {
            parts.pop();
        } else if (part !== '.' && !(part === '' && parts.length > 0)) {
            parts.push(part);
        }
    }
    return parts.join('/');
}

/** A range list "10-20,42" (no spaces, as the core takes it), or undefined. */
function readRanges(text: string): [number, number][] | undefined {
    const ranges: [number, number][] = [];
    for (const part of text.split(',')) {
        const m = /^(\d+)(?:-(\d+))?$/.exec(part);
        if (!m) {
            return undefined;
        }
        ranges.push([Number(m[1]), Number(m[2] ?? m[1])]);
    }
    return ranges;
}

const rangeText = ([first, last]: [number, number]) => (first === last ? `${first}` : `${first}-${last}`);

/** What shiftScope did. */
export interface ScopeShift {
    text: string; // the new config text
    moved: string[]; // "old -> new" per changed entry
    lost: string[]; // entries whose lines were all deleted; left as they were
}

/**
 * The config text with the line ranges of source moved by map (lineMap from
 * the old to the new text of source), for scope entries of the forms
 * "FILE:RANGES[@FUNCTIONS]" and {file, lines}. dir is the config's directory;
 * the rest of the text stays as it is.
 */
export function shiftScope(
    text: string,
    dir: string,
    source: string,
    map: number[],
    added: number,
    caseInsensitive: boolean,
): ScopeShift {
    const eol = text.includes('\r\n') ? '\r\n' : '\n';
    const lines = text.split(/\r?\n/);
    const result: ScopeShift = { text, moved: [], lost: [] };
    const target = source.replace(/\\/g, '/');
    const isSource = (file: string) => samePath(scopePath(dir, file), target, caseInsensitive);

    // New ranges for old ones; undefined when none is left or nothing moved.
    const shift = (ranges: [number, number][], label: string): [number, number][] | undefined => {
        const kept = ranges
            .map(([first, last]) => shiftRange(first, last, map, added))
            .filter((r): r is [number, number] => !!r);
        if (kept.length === 0) {
            result.lost.push(label);
            return undefined;
        }
        return kept.map(rangeText).join(',') === ranges.map(rangeText).join(',') ? undefined : kept;
    };
    // A "FILE:RANGES[@FUNCTIONS]" item (as written) moved, or undefined. Its
    // quoting stays: only digits change, so a plain block item stays plain.
    const shiftSpec = (raw: string, inFlow: boolean): string | undefined => {
        const { value } = readScalar(raw);
        const at = value.lastIndexOf('@');
        const spec = at < 0 ? value : value.slice(0, at);
        const colon = spec.lastIndexOf(':');
        const ranges = colon < 0 ? undefined : readRanges(spec.slice(colon + 1));
        if (!ranges || !isSource(spec.slice(0, colon))) {
            return undefined;
        }
        const kept = shift(ranges, value);
        if (!kept) {
            return undefined;
        }
        const moved = spec.slice(0, colon + 1) + kept.map(rangeText).join(',') + (at < 0 ? '' : value.slice(at));
        result.moved.push(`${value} -> ${moved}`);
        if (raw.startsWith('"') || raw.startsWith("'")) {
            return '"' + moved.replace(/\\/g, '\\\\').replace(/"/g, '\\"') + '"';
        }
        return inFlow ? yamlScalar(moved) : moved;
    };

    const keyAt = lines.findIndex((line) => /^scope\s*:/.test(line));
    if (keyAt < 0) {
        return result;
    }
    const after = lines[keyAt].replace(/^scope\s*:\s*/, '');
    const flow = readFlow(after);
    if (flow) {
        const items = flow.items.map((raw) => shiftSpec(raw, true) ?? raw);
        lines[keyAt] = `scope: [${items.join(', ')}]${flow.comment}`;
    }
    for (let i = keyAt + 1; !flow && i < lines.length; ++i) {
        const line = lines[i];
        if (line.trim() !== '' && !line.trimStart().startsWith('#') && !/^\s/.test(line) && !line.startsWith('-')) {
            break;
        }
        const item = /^(\s*-\s+)(.*)$/.exec(line);
        if (!item) {
            continue;
        }
        if (!/^[A-Za-z_]+\s*:(\s|$)/.test(item[2])) {
            const moved = shiftSpec(item[2], false);
            if (moved) {
                lines[i] = item[1] + moved + readScalar(item[2]).comment;
            }
            continue;
        }
        // A mapping: its keys start at the column of the first one.
        const column = item[1].length;
        let end = i + 1;
        while (
            end < lines.length &&
            (lines[end].trim() === '' || /^\s*#/.test(lines[end]) || /^\s*/.exec(lines[end])![0].length >= column)
        ) {
            ++end;
        }
        const keys = new Map<string, number>();
        for (let k = i; k < end; ++k) {
            const key = /^\s*(?:-\s+)?([A-Za-z_]+)\s*:/.exec(lines[k]);
            if (key && (k === i || /^\s*/.exec(lines[k])![0].length === column)) {
                keys.set(key[1], k);
            }
        }
        const fileAt = keys.get('file');
        const linesAt = keys.get('lines');
        const value = (k: number) => lines[k].slice(lines[k].indexOf(':') + 1).trimStart();
        if (fileAt === undefined || linesAt === undefined || !isSource(readScalar(value(fileAt)).value)) {
            i = end - 1;
            continue;
        }
        const file = readScalar(value(fileAt)).value;
        const listed = readFlow(value(linesAt));
        // The list items: [line index or -1, raw text]; a block list below the key.
        const rows: [number, string][] = listed
            ? listed.items.map((raw) => [-1, raw])
            : [];
        if (!listed) {
            for (let k = linesAt + 1; k < end; ++k) {
                const entry = /^\s*-\s+(.*)$/.exec(lines[k]);
                if (entry && /^\s*/.exec(lines[k])![0].length > column) {
                    rows.push([k, entry[1]]);
                }
            }
        }
        const ranges = readRanges(rows.map(([, raw]) => readScalar(raw).value).join(','));
        if (!ranges) {
            i = end - 1;
            continue;
        }
        const old = `${file}:${ranges.map(rangeText).join(',')}`;
        const kept = shift(ranges, old);
        if (kept) {
            result.moved.push(`${old} -> ${file}:${kept.map(rangeText).join(',')}`);
            if (listed) {
                const head = lines[linesAt].slice(0, lines[linesAt].indexOf(':') + 1);
                lines[linesAt] = `${head} [${kept.map(rangeText).join(', ')}]${listed.comment}`;
            } else {
                const prefix = /^(\s*-\s+)/.exec(lines[rows[0][0]])![1];
                const removed = rows[rows.length - 1][0] - rows[0][0] + 1;
                lines.splice(rows[0][0], removed, ...kept.map((r) => prefix + rangeText(r)));
                end += kept.length - removed;
            }
        }
        i = end - 1;
    }
    if (result.moved.length > 0) {
        result.text = lines.join(eol);
    }
    return result;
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
