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


if __name__ == "__main__":
    unittest.main()
