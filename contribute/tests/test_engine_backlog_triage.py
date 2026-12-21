import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'contribute' / 'tools'))

import engine_backlog  # noqa: E402


class EngineBacklogTriageTests(unittest.TestCase):
    def test_valid_triage_routes_unclassified_entry(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / 'triage.json'
            p.write_text(json.dumps({
                'schema_version': 1,
                'entries': {
                    '0x00418c80': {
                        'issue': 13,
                        'batch': 'batch-01',
                        'basis': 'caller_cluster',
                        'evidence': 'called by DrawLine_impl',
                    }
                },
            }), encoding='utf-8')
            triage = engine_backlog.load_triage(p, {0x00418C80})
            row = {'address': '0x00418c80', 'size': '64', 'origin': 'pointer', 'name': '', 'status': ''}
            issue, basis = engine_backlog.classify(0x00418C80, row, {}, triage=triage)
            self.assertEqual(issue, 13)
            self.assertEqual(basis, 'triage:batch-01:caller_cluster')

    def test_rejects_unknown_address_or_invalid_issue(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / 'triage.json'
            p.write_text(json.dumps({
                'schema_version': 1,
                'entries': {
                    '0x00999999': {
                        'issue': 13, 'batch': 'batch-01',
                        'basis': 'caller_cluster', 'evidence': 'x',
                    }
                },
            }), encoding='utf-8')
            with self.assertRaises(ValueError):
                engine_backlog.load_triage(p, {0x00418C80})

            p.write_text(json.dumps({
                'schema_version': 1,
                'entries': {
                    '0x00418c80': {
                        'issue': 22, 'batch': 'batch-01',
                        'basis': 'caller_cluster', 'evidence': 'x',
                    }
                },
            }), encoding='utf-8')
            with self.assertRaises(ValueError):
                engine_backlog.load_triage(p, {0x00418C80})

    def test_real_triage_manifest_is_valid(self):
        rows = engine_backlog.read_map((ROOT / engine_backlog.MAP).read_text(encoding='utf-8'))
        triage = engine_backlog.load_triage(ROOT / engine_backlog.TRIAGE, set(rows))
        self.assertGreaterEqual(len(triage), 250)


if __name__ == '__main__':
    unittest.main()
