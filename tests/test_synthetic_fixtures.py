import math
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import test_action_table  # noqa: E402
import test_cysp_header  # noqa: E402
import test_vector3  # noqa: E402


class SyntheticEngineFixtureTests(unittest.TestCase):
    def test_cysp_synthetic_scenarios_run_without_game_binary(self):
        scenarios = list(test_cysp_header.scenarios())
        self.assertGreaterEqual(len(scenarios), 40)
        valid_count = 0
        invalid_count = 0
        for s in scenarios:
            raw = test_cysp_header.payload(s)
            res = test_cysp_header.expected(s)
            self.assertIsInstance(raw, (bytes, bytearray))
            self.assertIn("result", res)
            self.assertIn("trace", res)
            self.assertEqual(res["trace"][0], ["enter"])
            if res["result"]:
                valid_count += 1
                self.assertEqual(s["magic"], 0x50535943)
                self.assertIn(s["version"], (317, 318, 319))
            else:
                invalid_count += 1
        self.assertGreater(valid_count, 0)
        self.assertGreater(invalid_count, 0)

    def test_action_table_synthetic_builders_and_expected_models(self):
        names = [b"Init", b"Idle", b"Walk", b"Jump"]
        mem, row_addrs = test_action_table.build_table(names)
        packed = test_action_table.get(mem, test_action_table.TABLE)
        self.assertEqual(packed >> 5, len(names))
        self.assertEqual(len(row_addrs), len(names))

        # Case-sensitive lookup and 0xffff miss sentinel
        self.assertEqual(test_action_table.find(names, b"Idle"), 1)
        self.assertEqual(test_action_table.find(names, b"idle"), 0xFFFF)
        self.assertEqual(test_action_table.find(names, b"Missing"), 0xFFFF)

        # Exercise all generated synthetic case lists (table, actor, step, switch)
        table_cases = list(test_action_table.table_cases())
        actor_cases = list(test_action_table.actor_cases())
        steps = list(test_action_table.step_cases())
        switches = list(test_action_table.switch_cases())
        self.assertGreater(len(table_cases), 100)
        self.assertGreater(len(actor_cases), 100)
        self.assertGreater(len(steps), 100)
        self.assertGreater(len(switches), 100)

        for meta, memory, ecx, args, mask, want, trace, want_memory in steps[:50]:
            self.assertEqual(meta["function"], "ELookTrigger::AdvanceStep")
            self.assertEqual(ecx, test_action_table.ACTOR)
            self.assertEqual(len(memory), len(want_memory))
            self.assertIn(want, (0, 1))

        for meta, memory, ecx, args, mask, want, trace, want_memory in switches[:50]:
            self.assertEqual(meta["function"], "ELookTrigger::SwitchAction")
            self.assertEqual(ecx, test_action_table.ACTOR)
            self.assertEqual(len(memory), len(want_memory))
            self.assertIn(want, (0, 1))

    def test_vector3_synthetic_fixtures_and_invariants(self):
        self.assertGreaterEqual(len(test_vector3.VECTORS), 7)
        self.assertGreaterEqual(len(test_vector3.SCALARS), 6)
        for a in test_vector3.VECTORS:
            # Self-distance is zero
            d0 = test_vector3.f32(sum((x - y) ** 2 for x, y in zip(a, a)))
            self.assertEqual(d0, 0.0)
            for b in test_vector3.VECTORS:
                # Cross product anti-symmetry: a x b == -(b x a)
                axb = (
                    test_vector3.f32(a[1] * b[2] - a[2] * b[1]),
                    test_vector3.f32(a[2] * b[0] - a[0] * b[2]),
                    test_vector3.f32(a[0] * b[1] - a[1] * b[0]),
                )
                bxa = (
                    test_vector3.f32(b[1] * a[2] - b[2] * a[1]),
                    test_vector3.f32(b[2] * a[0] - b[0] * a[2]),
                    test_vector3.f32(b[0] * a[1] - b[1] * a[0]),
                )
                neg_bxa = tuple(-c for c in bxa)
                self.assertTrue(test_vector3.close3(axb, neg_bxa))
                # DistanceSq symmetry
                dab = test_vector3.f32(sum((x - y) ** 2 for x, y in zip(a, b)))
                dba = test_vector3.f32(sum((y - x) ** 2 for x, y in zip(a, b)))
                self.assertTrue(math.isclose(dab, dba, rel_tol=1e-5, abs_tol=1e-5))
        for s in test_vector3.SCALARS:
            for v in test_vector3.VECTORS:
                scaled = tuple(test_vector3.f32(s * c) for c in v)
                packed = struct.pack("<3f", *scaled)
                self.assertEqual(len(packed), 12)


if __name__ == "__main__":
    unittest.main()
