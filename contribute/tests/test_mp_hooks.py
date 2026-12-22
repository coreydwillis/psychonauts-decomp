import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "contribute" / "tools"))

import check_mp_hooks  # noqa: E402


class MultiplayerHooksTests(unittest.TestCase):
    def _sample_manifest(self, va="0x006aef20"):
        return {
            "schema_version": 1,
            "builds": ["win_steam_gog", "linux_steam_gog", "macos_steam_gog", "recomp", "decomp"],
            "hooks": [
                {
                    "id": "lua_gettop",
                    "category": "Lua",
                    "kind": "function",
                    "matched_in_csv": True,
                    "purpose": "Read stack top",
                    "win_steam_gog": {"value": va, "status": "verified"},
                    "linux_steam_gog": {"value": "pending", "status": "pending"},
                    "macos_steam_gog": {"value": "pending", "status": "pending"},
                    "recomp": {"value": "pending", "status": "pending"},
                    "decomp": {"value": "lua_gettop", "status": "verified"},
                }
            ],
        }

    def test_generate_check_and_drift(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            (base / "engine").mkdir()
            (base / "docs").mkdir()
            (base / "engine" / "functions.csv").write_text(
                "address,size,origin,name,status,object\n"
                "0x006aef20,19,gap,lua_gettop,matching,lua/lapi.c\n",
                encoding="utf-8",
            )
            (base / "engine" / "multiplayer-hooks.json").write_text(
                json.dumps(self._sample_manifest()), encoding="utf-8"
            )
            self.assertFalse(check_mp_hooks.check_or_write(root=base, write=False)["success"])
            self.assertTrue(check_mp_hooks.check_or_write(root=base, write=True)["success"])
            self.assertTrue(check_mp_hooks.check_or_write(root=base, write=False)["success"])
            doc = base / "docs" / "multiplayer-hooks.md"
            doc.write_text(doc.read_text(encoding="utf-8") + "\ndrift\n", encoding="utf-8")
            self.assertEqual(check_mp_hooks.check_or_write(root=base, write=False)["reason"], "drift")

    def test_rejects_unknown_windows_va(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            (base / "engine").mkdir()
            (base / "docs").mkdir()
            (base / "engine" / "functions.csv").write_text(
                "address,size,origin,name,status,object\n"
                "0x006aef20,19,gap,lua_gettop,matching,lua/lapi.c\n",
                encoding="utf-8",
            )
            (base / "engine" / "multiplayer-hooks.json").write_text(
                json.dumps(self._sample_manifest(va="0x00999999")), encoding="utf-8"
            )
            with self.assertRaises(ValueError):
                check_mp_hooks.check_or_write(root=base, write=False)

    def test_real_repo_mp_hooks_are_in_sync(self):
        res = check_mp_hooks.check_or_write(root=ROOT, write=False)
        self.assertTrue(res["success"], msg=f"MP hooks drift: {res}")

    def test_cannot_remove_or_repeat_a_required_column(self):
        for column in ("win_steam_gog", "linux_steam_gog", "decomp"):
            with self.subTest(column=column):
                data = self._sample_manifest()
                data["builds"].remove("linux_steam_gog")
                if column != "linux_steam_gog":
                    data["builds"].insert(1, column)
                with self.assertRaisesRegex(ValueError, "builds must list"):
                    check_mp_hooks.validate_manifest(data, {0x006aef20: {"status": "matching"}})

    def test_rejects_nontext_or_malformed_build_cells(self):
        for cell in ({"status": "verified", "value": 123},
                     {"status": [], "value": "pending"},
                     {"status": "pending", "value": "  "},
                     {"status": "verified", "value": "symbol|another column"}):
            with self.subTest(cell=cell):
                data = self._sample_manifest()
                data["hooks"][0]["linux_steam_gog"] = cell
                with self.assertRaisesRegex(ValueError, "invalid build entry 'linux_steam_gog'"):
                    check_mp_hooks.validate_manifest(data, {0x006aef20: {"status": "matching"}})


if __name__ == "__main__":
    unittest.main()
