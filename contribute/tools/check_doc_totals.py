#!/usr/bin/env python3
"""Verify (or update) live engine matching totals in docs from engine/functions.csv."""
import argparse
import csv
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
CSV_PATH = ROOT / 'engine' / 'functions.csv'

README_FUNC_BADGE_RE = re.compile(
    r'Engine-[0-9]+\.[0-9]+%25%20\([0-9]+%2F[0-9]+\)-orange'
)
README_FUNC_ALT_RE = re.compile(
    r'alt="Engine functions: [0-9]+\.[0-9]+% \([0-9]+/[0-9]+\)"'
)
README_CODE_BADGE_RE = re.compile(
    r'Engine%20code-[0-9]+\.[0-9]+%25-red'
)
README_CODE_ALT_RE = re.compile(
    r'alt="Engine code: [0-9]+\.[0-9]+%"'
)
README_TABLE_RE = re.compile(
    r'\| \*\*Engine\*\* \| [0-9,]+ / [0-9,]+ functions \([0-9]+\.[0-9]+%\), [0-9]+\.[0-9]+% of code \|'
)
RECON_LINE_RE = re.compile(
    r'^Current function map \(`engine/functions\.csv`\): \*\*[0-9,]+ / [0-9,]+ matching functions \([0-9]+\.[0-9]+%\)\*\* and \*\*[0-9,]+ / [0-9,]+ mapped bytes \([0-9]+\.[0-9]+%\)\*\*\.$',
    re.MULTILINE,
)


def compute_totals(csv_path=CSV_PATH):
    matched_entries = 0
    total_entries = 0
    matched_bytes = 0
    total_bytes = 0
    with open(csv_path, newline='', encoding='utf-8') as f:
        for row in csv.DictReader(f):
            size = int(row['size'])
            total_entries += 1
            total_bytes += size
            if row.get('status') == 'matching':
                matched_entries += 1
                matched_bytes += size
    entry_pct = (matched_entries / total_entries * 100.0) if total_entries else 0.0
    byte_pct = (matched_bytes / total_bytes * 100.0) if total_bytes else 0.0
    return dict(
        matched_entries=matched_entries,
        total_entries=total_entries,
        matched_bytes=matched_bytes,
        total_bytes=total_bytes,
        entry_pct=f'{entry_pct:.2f}',
        byte_pct=f'{byte_pct:.2f}',
    )


def expected_snippets(totals):
    me = totals['matched_entries']
    te = totals['total_entries']
    mb = totals['matched_bytes']
    tb = totals['total_bytes']
    ep = totals['entry_pct']
    bp = totals['byte_pct']
    return dict(
        readme_func_badge=f'Engine-{ep}%25%20({me}%2F{te})-orange',
        readme_func_alt=f'alt="Engine functions: {ep}% ({me}/{te})"',
        readme_code_badge=f'Engine%20code-{bp}%25-red',
        readme_code_alt=f'alt="Engine code: {bp}%"',
        readme_table=f'| **Engine** | {me:,} / {te:,} functions ({ep}%), {bp}% of code |',
        recon_line=(
            f'Current function map (`engine/functions.csv`): '
            f'**{me:,} / {te:,} matching functions ({ep}%)** and '
            f'**{mb:,} / {tb:,} mapped bytes ({bp}%)**.'
        ),
    )


def check_or_update(root=ROOT, csv_path=None, update=False):
    csv_file = Path(csv_path) if csv_path else root / 'engine' / 'functions.csv'
    totals = compute_totals(csv_file)
    want = expected_snippets(totals)
    drift = []

    readme = root / 'README.md'
    readme_text = readme.read_text(encoding='utf-8')
    new_readme = readme_text

    for label, pattern, target in (
        ('README.md:engine_func_badge', README_FUNC_BADGE_RE, want['readme_func_badge']),
        ('README.md:engine_func_alt', README_FUNC_ALT_RE, want['readme_func_alt']),
        ('README.md:engine_code_badge', README_CODE_BADGE_RE, want['readme_code_badge']),
        ('README.md:engine_code_alt', README_CODE_ALT_RE, want['readme_code_alt']),
        ('README.md:progress_table', README_TABLE_RE, want['readme_table']),
    ):
        match = pattern.search(new_readme)
        if not match:
            drift.append(dict(check=label, expected=target, actual=None, reason='missing'))
        elif match.group(0) != target:
            drift.append(dict(check=label, expected=target, actual=match.group(0), reason='mismatch'))
            if update:
                new_readme = pattern.sub(target, new_readme, count=1)

    if update and new_readme != readme_text:
        readme.write_text(new_readme, encoding='utf-8')

    recon = root / 'docs' / 'native-reconstruction.md'
    recon_text = recon.read_text(encoding='utf-8')
    match = RECON_LINE_RE.search(recon_text)
    if not match:
        drift.append(dict(check='docs/native-reconstruction.md:current_totals',
                          expected=want['recon_line'], actual=None, reason='missing'))
    elif match.group(0) != want['recon_line']:
        drift.append(dict(check='docs/native-reconstruction.md:current_totals',
                          expected=want['recon_line'], actual=match.group(0), reason='mismatch'))
        if update:
            recon.write_text(RECON_LINE_RE.sub(want['recon_line'], recon_text, count=1), encoding='utf-8')

    boyd = root / 'docs' / 'native-boyd-actions.md'
    if boyd.exists():
        boyd_text = boyd.read_text(encoding='utf-8')
        if 'Match totals remain' in boyd_text:
            drift.append(dict(
                check='docs/native-boyd-actions.md:historical_label',
                expected='historical checkpoint wording',
                actual='Match totals remain',
                reason='unmarked_historical_total',
            ))

    if update:
        # Re-check after applying updates so return status reflects final state.
        return check_or_update(root=root, csv_path=csv_file, update=False)

    return dict(
        schema_version=1,
        source_of_truth='engine/functions.csv',
        totals=totals,
        drift=drift,
        success=not drift,
    )


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--update', action='store_true',
                    help='update README, reconstruction totals and STATUS.md')
    args = ap.parse_args()
    result = check_or_update(root=ROOT, update=args.update)
    from progress_report import report_for_checkout

    report = ROOT / 'STATUS.md'
    expected = report_for_checkout(ROOT)
    if args.update:
        report.write_text(expected, encoding='utf-8')
    elif not report.is_file() or report.read_text(encoding='utf-8') != expected:
        result['drift'].append(dict(check='STATUS.md', reason='stale or missing',
                                    update='python -B contribute/tools/check_doc_totals.py --update'))
        result['success'] = False

    print(json.dumps(result, indent=2))
    return 0 if result['success'] else 1


if __name__ == '__main__':
    sys.exit(main())
