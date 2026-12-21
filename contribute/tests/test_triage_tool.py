from pathlib import Path
import json
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'contribute/tools'))
sys.path.insert(0, str(ROOT / 'tools'))
import engine_backlog
import triage


class TriageToolTests(unittest.TestCase):
    def test_class_routes(self):
        route = lambda name: triage.first_route(triage.CLASS_ROUTES, name)[0]
        self.assertEqual(route('EParticleAffectorEntity'), 13)   # particles before affectors
        self.assertEqual(route('EJointAnimAffector'), 7)
        self.assertEqual(route('ELoadGamePage'), 23)
        self.assertEqual(route('ETKControlHandler'), 15)
        self.assertEqual(route('EISACTSoundManager'), 14)
        self.assertEqual(route('EWin32StreamingFile'), 9)
        self.assertEqual(route('ETriggerSphere'), 12)
        self.assertEqual(route('EPlayerEntity'), 11)
        self.assertIsNone(route('PCGameApp'))

    def test_string_routes_record_the_keyword(self):
        self.assertEqual(triage.first_route(triage.STRING_ROUTES, 'InGameMenu'), (23, 'Menu'))
        self.assertEqual(triage.first_route(triage.STRING_ROUTES, 'stats.rank'), (15, 'stats.'))
        self.assertEqual(triage.first_route(triage.STRING_ROUTES, 'nothing here'), (None, None))

    def test_object_routes(self):
        self.assertEqual(triage.object_queue('game/sound_lua.cpp'), 14)
        self.assertEqual(triage.object_queue('lua/lapi.c'), 8)
        self.assertIsNone(triage.object_queue('game/unknown.cpp'))

    def test_manifest_batch_totals_match_entries(self):
        manifest = json.loads((ROOT / engine_backlog.TRIAGE).read_text(encoding='utf-8'))
        rows = engine_backlog.read_map((ROOT / engine_backlog.MAP).read_text(encoding='utf-8'))
        for batch, info in manifest['batches'].items():
            mine = [a for a, e in manifest['entries'].items() if e['batch'] == batch]
            self.assertEqual(info['count'], len(mine), batch)
            self.assertEqual(info['bytes'], sum(int(rows[int(a, 16)]['size']) for a in mine), batch)


if __name__ == '__main__':
    unittest.main()
