import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'contribute' / 'tools'))

import native_link_table  # noqa: E402


class NativeLinkTableTests(unittest.TestCase):
    def test_generate_and_detect_drift(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            (base / 'engine').mkdir()
            (base / 'docs').mkdir()
            (base / 'src' / 'game').mkdir(parents=True)
            (base / 'engine' / 'functions.csv').write_text(
                'address,size,origin,name,status,object\n'
                '0x00401000,100,pointer,MatchedFn,matching,lua/lapi.c\n'
                '0x00402000,64,gap,Foo_impl,,\n'
                '0x00403000,6,pointer,MSVCR90.dll!free,,\n'
                '0x00404000,40,pointer,_ftol2_sse,,\n',
                encoding='utf-8',
            )
            (base / 'engine' / 'native-evidence.json').write_text(
                json.dumps({'schema_version': 1, 'functions': {}}), encoding='utf-8'
            )
            (base / 'src' / 'game' / 'sample_lua.cpp').write_text(
                'LUA_FUNCTION_TODO(Foo)\n', encoding='latin-1'
            )

            self.assertFalse(native_link_table.check_or_write(root=base, write=False)['success'])
            self.assertTrue(native_link_table.check_or_write(root=base, write=True)['success'])
            self.assertTrue(native_link_table.check_or_write(root=base, write=False)['success'])

            doc = (base / 'docs' / 'native-link-symbols.md').read_text(encoding='utf-8')
            self.assertIn('includes 1 Lua 4.0 runtime functions', doc)
            self.assertIn('`src/game/sample_lua.cpp`', doc)
            self.assertIn('`import table`', doc)
            self.assertIn('`VC++ 2008 CRT`', doc)
            self.assertIn('stub (LUA_FUNCTION_TODO)', doc)
            self.assertIn('DLL import', doc)
            self.assertIn('static CRT', doc)

            (base / 'docs' / 'native-link-symbols.md').write_text(doc + '\nstale\n', encoding='utf-8')
            res = native_link_table.check_or_write(root=base, write=False)
            self.assertFalse(res['success'])
            self.assertEqual(res['reason'], 'drift')

    def test_real_repo_link_table_is_in_sync(self):
        res = native_link_table.check_or_write(root=ROOT, write=False)
        self.assertTrue(res['success'], msg=f'Link table drift: {res}')
        doc = (ROOT / 'docs' / 'native-link-symbols.md').read_text(encoding='utf-8')
        self.assertIn('includes 510 Lua 4.0 runtime functions', doc)


if __name__ == '__main__':
    unittest.main()
