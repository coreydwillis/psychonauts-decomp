from pathlib import Path
import json
import sys
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'contribute/tools'))
sys.path.insert(0, str(ROOT / 'tools'))
import engine_backlog
import triage


def _make_row(va, size=64, name='', status='', obj=''):
    return {'address': f'{va:#010x}', 'size': str(size), 'origin': 'pointer',
            'name': name, 'status': status, 'object': obj}


def _make_rec(va, callers=(), callees=()):
    return {
        'va': va,
        'callers': [{'function_va': c} for c in callers],
        'callees': [{'target_va': t} for t in callees],
    }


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

    def test_triage_precedence_vtable_and_strings(self):
        # 0x401000: vtable (Sound #14) beats strings (Menu #23)
        # 0x401040: conflicting vtable classes (Sound #14 vs Menu #23) -> falls back to string majority (#13)
        # 0x401080: tied strings (1 #13 vs 1 #14) -> remains unassigned
        rows = {
            0x401000: _make_row(0x401000),
            0x401040: _make_row(0x401040),
            0x401080: _make_row(0x401080),
        }
        records = [_make_rec(va) for va in rows]
        evidence = {'functions': {}}
        fake_slots = {
            0x401000: [('EISACTSoundManager', 2)],
            0x401040: [('EISACTSoundManager', 1), ('ELoadGamePage', 1)],
        }
        fake_strings = {
            0x401000: ['InGameMenu', 'MenuUI'],
            0x401040: ['Shader', 'Light', 'InGameMenu'],
            0x401080: ['Shader', 'Sound'],
        }
        with mock.patch.object(triage, 'vtable_slots', return_value=fake_slots), \
             mock.patch.object(triage, 'referenced_strings', side_effect=lambda pe, md, va, sz: fake_strings.get(va, [])):
            res = triage.triage(rows, evidence, records, pe=None, rounds=1)
        self.assertEqual(res[0x401000][0], 14)
        self.assertEqual(res[0x401000][1], 'vtable')
        self.assertEqual(res[0x401040][0], 13)
        self.assertEqual(res[0x401040][1], 'strings')
        self.assertNotIn(0x401080, res)

    def test_triage_propagation_thresholds_exclusions_and_rounds(self):
        # Known audio (#14): 0x402000 (matched), 0x402080 (matched), 0x402100 (matched)
        # Known generic helper (#14 with > MAX_VOTER_CALLERS callers): 0x402200 -> must NOT vote
        # Known NO_VOTE import (#21): 0x402240 -> must NOT vote
        # 0x402040: neighbor-sandwiched between 0x402000 and 0x402080 -> neighbors r1 (#14)
        # 0x402300: calls 0x402000 and 0x402080 (2/2 >= 2/3) -> calls r1 (#14)
        # 0x402340: calls 0x402000 (1 audio) + 0x402200 (generic, excluded) + 0x402240 (NO_VOTE, excluded) -> only 1 vote (<2), stays unassigned
        # 0x402380: calls 0x402040 and 0x402300 (both assigned in r1) -> calls r2 (#14)
        rows = {
            0x402000: _make_row(0x402000, name='SoundA', status='matching', obj='game/sound_lua.cpp'),
            0x402040: _make_row(0x402040),
            0x402080: _make_row(0x402080, name='SoundB', status='matching', obj='game/sound_lua.cpp'),
            0x402100: _make_row(0x402100, name='SoundC', status='matching', obj='game/sound_lua.cpp'),
            0x402200: _make_row(0x402200, name='SoundGeneric', status='matching', obj='game/sound_lua.cpp'),
            0x402240: _make_row(0x402240, name='MSVCR90.dll!free'),
            0x402300: _make_row(0x402300),
            0x402340: _make_row(0x402340),
            0x402380: _make_row(0x402380),
        }
        many_callers = list(range(0x500000, 0x500000 + triage.MAX_VOTER_CALLERS + 5))
        records = [
            _make_rec(0x402000),
            _make_rec(0x402040),
            _make_rec(0x402080),
            _make_rec(0x402100),
            _make_rec(0x402200, callers=many_callers),
            _make_rec(0x402240),
            _make_rec(0x402300, callees=(0x402000, 0x402080)),
            _make_rec(0x402340, callees=(0x402000, 0x402200, 0x402240)),
            _make_rec(0x402380, callees=(0x402040, 0x402300)),
        ]
        evidence = {'functions': {}}
        with mock.patch.object(triage, 'vtable_slots', return_value={}), \
             mock.patch.object(triage, 'referenced_strings', return_value=[]):
            res = triage.triage(rows, evidence, records, pe=None, rounds=2)
        self.assertEqual(res[0x402040][:2], (14, 'neighbors r1'))
        self.assertEqual(res[0x402300][:2], (14, 'calls r1'))
        self.assertNotIn(0x402340, res)
        self.assertEqual(res[0x402380][:2], (14, 'calls r2'))

    def test_rounds_argument_rejects_out_of_range(self):
        with self.assertRaises(SystemExit):
            triage.main(['dummy.exe', '--rounds', '0'])
        with self.assertRaises(SystemExit):
            triage.main(['dummy.exe', '--rounds', '4'])

    def test_manifest_batch_totals_match_entries(self):
        manifest = json.loads((ROOT / engine_backlog.TRIAGE).read_text(encoding='utf-8'))
        rows = engine_backlog.read_map((ROOT / engine_backlog.MAP).read_text(encoding='utf-8'))
        for batch, info in manifest['batches'].items():
            mine = [a for a, e in manifest['entries'].items() if e['batch'] == batch]
            self.assertEqual(info['count'], len(mine), batch)
            self.assertEqual(info['bytes'], sum(int(rows[int(a, 16)]['size']) for a in mine), batch)


if __name__ == '__main__':
    unittest.main()
