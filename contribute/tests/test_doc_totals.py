import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'contribute' / 'tools'))

import check_doc_totals  # noqa: E402


def make_fixture_repo(base: Path, matched=2, total=4, mbytes=100, tbytes=400,
                      readme_override=None, recon_override=None, boyd_text=None):
    (base / 'engine').mkdir(parents=True)
    (base / 'docs').mkdir(parents=True)
    rows = ['address,size,origin,name,status,source']
    for i in range(matched):
        rows.append(f'0x0040{i:04x},{mbytes // matched},pointer,fn_{i},matching,game/a.cpp')
    rem_bytes = tbytes - mbytes
    rem_count = total - matched
    for i in range(rem_count):
        rows.append(f'0x0050{i:04x},{rem_bytes // rem_count},pointer,,,' )
    (base / 'engine' / 'functions.csv').write_text('\n'.join(rows) + '\n', encoding='utf-8')

    totals = check_doc_totals.compute_totals(base / 'engine' / 'functions.csv')
    want = check_doc_totals.expected_snippets(totals)

    readme = readme_override if readme_override is not None else (
        f'<img src="https://img.shields.io/badge/{want["readme_func_badge"]}" {want["readme_func_alt"]}>\n'
        f'<img src="https://img.shields.io/badge/{want["readme_code_badge"]}" {want["readme_code_alt"]}>\n'
        f'{want["readme_table"]} Notes |\n'
    )
    (base / 'README.md').write_text(readme, encoding='utf-8')

    recon = recon_override if recon_override is not None else f'# Status\n\n{want["recon_line"]}\n'
    (base / 'docs' / 'native-reconstruction.md').write_text(recon, encoding='utf-8')

    if boyd_text is not None:
        (base / 'docs' / 'native-boyd-actions.md').write_text(boyd_text, encoding='utf-8')


class DocTotalsTests(unittest.TestCase):
    def test_in_sync_passes(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            make_fixture_repo(base, boyd_text='Historical checkpoint at `135c50b`: 3,396 / 304,109.\n')
            res = check_doc_totals.check_or_update(root=base)
            self.assertTrue(res['success'])
            self.assertEqual(res['drift'], [])

    def test_detects_drift_and_updates(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            stale_readme = (
                '<img src="https://img.shields.io/badge/Engine-10.00%25%20(1%2F10)-orange" alt="Engine functions: 10.00% (1/10)">\n'
                '<img src="https://img.shields.io/badge/Engine%20code-5.00%25-red" alt="Engine code: 5.00%">\n'
                '| **Engine** | 1 / 10 functions (10.00%), 5.00% of code | Notes |\n'
            )
            stale_recon = (
                '# Status\n\n'
                'Current function map (`engine/functions.csv`): '
                '**1 / 10 matching functions (10.00%)** and **5 / 100 mapped bytes (5.00%)**.\n'
            )
            make_fixture_repo(base, readme_override=stale_readme, recon_override=stale_recon)

            before = check_doc_totals.check_or_update(root=base, update=False)
            self.assertFalse(before['success'])
            self.assertEqual(len(before['drift']), 6)

            after = check_doc_totals.check_or_update(root=base, update=True)
            self.assertTrue(after['success'])
            self.assertEqual(after['drift'], [])

    def test_flags_unmarked_boyd_historical_total(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            make_fixture_repo(base, boyd_text='Match totals remain **3,396 functions /304,109 mapped bytes**.\n')
            res = check_doc_totals.check_or_update(root=base)
            self.assertFalse(res['success'])
            self.assertTrue(any(d['reason'] == 'unmarked_historical_total' for d in res['drift']))

    def test_real_repo_is_in_sync(self):
        res = check_doc_totals.check_or_update(root=ROOT)
        self.assertTrue(res['success'], msg=f'Drift detected: {res["drift"]}')


if __name__ == '__main__':
    unittest.main()
