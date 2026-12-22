#!/usr/bin/env python3
"""Generate or verify docs/native-link-symbols.md for native link readiness (#27)."""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'contribute' / 'tools'))

import engine_backlog  # noqa: E402

OUT_PATH = ROOT / 'docs' / 'native-link-symbols.md'
TODO_RE = re.compile(r'(LUA_FUNCTION(?:_NOSTACK)?_TODO)\((\w+)\)')


def scan_todo_stubs(root=ROOT):
    stubs = {}
    game_dir = root / 'src' / 'game'
    if not game_dir.exists():
        return stubs
    for path in sorted(game_dir.glob('*.cpp')):
        text = path.read_text(encoding='latin-1')
        for m in TODO_RE.finditer(text):
            macro, name = m.group(1), m.group(2)
            key = name if 'NOSTACK' in macro else f'{name}_impl'
            stubs[key] = (path.name, macro)
            stubs[name] = (path.name, macro)
    return stubs


def classify_substitute(row, stubs):
    name = row.get('name', '')
    if '.dll!' in name.lower():
        return 'DLL import'
    if name in engine_backlog.RUNTIME:
        return 'static CRT'
    if name in stubs:
        return f'stub ({stubs[name][1]})'
    return 'original code'


def load_callers(root=ROOT):
    path = root / 'engine' / 'link-callers.json'
    if not path.exists():
        return {}
    data = json.loads(path.read_text(encoding='utf-8'))
    if data.get('schema_version') != 1 or not isinstance(data.get('callers'), dict):
        raise ValueError('invalid link-callers.json schema')
    return data['callers']


def format_callers(addr, row, stubs, callers_map):
    entry = callers_map.get(addr)
    if entry is not None:
        total = entry.get('total_callers', 0)
        named = entry.get('named_callers', [])
        if named:
            return f'{total} ({", ".join(named)})'
        if total > 0:
            return f'{total} (unnamed)'
        if row['name'] in stubs:
            return f'0 (Lua reg in `src/game/{stubs[row["name"]][0]}`)'
        return '0'
    if row['name'] in stubs:
        return f'stub in `src/game/{stubs[row["name"]][0]}`'
    return 'unindexed'


def render_table(root=ROOT):
    rows = engine_backlog.read_map((root / engine_backlog.MAP).read_text(encoding='utf-8'))
    evidence = engine_backlog.load_evidence((root / 'engine' / 'native-evidence.json').read_text(encoding='utf-8'))
    triage = engine_backlog.load_triage(root / engine_backlog.TRIAGE, set(rows))
    stubs = scan_todo_stubs(root)
    callers_map = load_callers(root)

    total_entries = len(rows)
    total_bytes = sum(int(r['size']) for r in rows.values())
    matched_entries = sum(1 for r in rows.values() if r['status'] == 'matching')
    matched_bytes = sum(int(r['size']) for r in rows.values() if r['status'] == 'matching')
    lua_matched = sum(
        1 for r in rows.values()
        if r['status'] == 'matching' and (r.get('object') or r.get('file', '')).startswith('lua/')
    )

    sub_counts = Counter()
    sub_bytes = Counter()
    queue_counts = Counter()
    queue_bytes = Counter()
    named_rows = []

    for va, row in sorted(rows.items()):
        if row['status'] == 'matching':
            continue
        sz = int(row['size'])
        note = evidence.get('functions', {}).get(row['address'], {})
        issue, basis = engine_backlog.classify(va, row, note, triage=triage)
        sub = classify_substitute(row, stubs)
        sub_counts[sub] += 1
        sub_bytes[sub] += sz
        queue_counts[issue] += 1
        queue_bytes[issue] += sz
        if row['name']:
            caller_text = format_callers(row['address'], row, stubs, callers_map)
            named_rows.append((row['address'], row['name'], sz, caller_text, sub, issue))

    lines = [
        '# Native Link Unresolved Symbols & Substitutes (#27)',
        '',
        '> Generated from `engine/functions.csv`, `engine/native-evidence.json`, `engine/triage.json`, `engine/link-callers.json`, and `src/game/*.cpp` by `contribute/tools/native_link_table.py`.',
        '> Re-run `python -B contribute/tools/native_link_table.py --write` after matching, triaging, or stubbing symbols; CI checks this file for drift.',
        '',
        '## Link Readiness Overview',
        '',
        '| Path / Substitute | Entries | Mapped Bytes | Status |',
        '| :--- | ---: | ---: | :--- |',
        f'| **Reconstructed (`matching`)** | {matched_entries:,} / {total_entries:,} | {matched_bytes:,} / {total_bytes:,} | Runs reconstructed C/C++ (includes {lua_matched} Lua 4.0 runtime functions) |',
    ]
    for sub, cnt in sorted(sub_counts.items(), key=lambda kv: (-sub_bytes[kv[0]], kv[0])):
        lines.append(f'| {sub} | {cnt:,} | {sub_bytes[sub]:,} | Unresolved: requires substitute or native match |')

    lines += [
        '',
        '## Unresolved Breakdown by Owning Issue',
        '',
        '| Owning Issue | Subsystem Queue | Unresolved Entries | Mapped Bytes |',
        '| :--- | :--- | ---: | ---: |',
    ]
    for issue, cnt in sorted(queue_counts.items(), key=lambda kv: (-queue_bytes[kv[0]], kv[0])):
        lines.append(f'| #{issue} | {engine_backlog.GROUPS[issue]} | {cnt:,} | {queue_bytes[issue]:,} |')

    lines += [
        '',
        f'## Named Unresolved Symbols ({len(named_rows)} entries)',
        '',
        'Every named unmatched symbol currently referenced in `engine/functions.csv` or stubbed in `src/game/*.cpp`:',
        '',
        '| Address | Symbol | Bytes | Callers | Current Substitute | Owning Issue |',
        '| :--- | :--- | ---: | :--- | :--- | :--- |',
    ]
    for addr, name, sz, caller_text, sub, issue in named_rows:
        safe_name = name.replace('|', '\\|')
        safe_callers = caller_text.replace('|', '\\|')
        lines.append(f'| `{addr}` | `{safe_name}` | {sz:,} | {safe_callers} | {sub} | #{issue} ({engine_backlog.GROUPS[issue]}) |')

    lines.append('')
    return '\n'.join(lines)


def check_or_write(root=ROOT, write=False):
    target = root / 'docs' / 'native-link-symbols.md'
    rendered = render_table(root)
    if write:
        target.write_text(rendered, encoding='utf-8')
        return dict(schema_version=1, action='write', path='docs/native-link-symbols.md', success=True)
    if not target.exists():
        return dict(schema_version=1, action='check', path='docs/native-link-symbols.md',
                    reason='missing', success=False)
    current = target.read_text(encoding='utf-8')
    ok = current == rendered
    return dict(schema_version=1, action='check', path='docs/native-link-symbols.md',
                reason=None if ok else 'drift', success=ok)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--write', action='store_true', help='regenerate docs/native-link-symbols.md')
    args = ap.parse_args()
    res = check_or_write(root=ROOT, write=args.write)
    print(json.dumps(res, indent=2))
    return 0 if res['success'] else 1


if __name__ == '__main__':
    sys.exit(main())
