from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'contribute/tools'))
import import_audit
import engine_backlog


def row(name, size=6):
    return {'name': name, 'size': str(size)}


class ImportAuditTests(unittest.TestCase):
    def test_thunks_only_count_known_import_slots(self):
        iat = {0x1000: 'kernel32.dll!Sleep', 0x1004: 'msvcr90.dll!memset'}
        data = (b'\xcc\xcc' + b'\xff\x25' + (0x1000).to_bytes(4, 'little')
                + b'\xff\x25' + (0x1004).to_bytes(4, 'little')
                + b'\xff\x25' + (0x2000).to_bytes(4, 'little')      # not an import slot
                + b'\xff\x25\x04')                                  # truncated at the end
        self.assertEqual(import_audit.thunks(iat, 0x400000, data, [0x400000]),
                         {0x400002: 'kernel32.dll!Sleep', 0x400008: 'msvcr90.dll!memset'})

    def test_byte_match_inside_another_instruction_is_rejected(self):
        iat = {0x1000: 'kernel32.dll!Sleep'}
        # mov eax, imm32 whose immediate starts with ff 25 and the slot's low bytes,
        # followed by the slot's high bytes and nops
        data = b'\xb8\xff\x25\x00\x10' + b'\x00\x00\x90\x90'
        self.assertEqual(import_audit.candidates(iat, 0x400000, data), {0x400001: 'kernel32.dll!Sleep'})
        self.assertEqual(import_audit.thunks(iat, 0x400000, data, [0x400000]), {})
        # the same bytes count when decoding is known to start at the candidate
        self.assertEqual(import_audit.thunks(iat, 0x400000, data, [0x400001]),
                         {0x400001: 'kernel32.dll!Sleep'})

    def test_dll_case_is_ignored_but_symbol_case_is_not(self):
        self.assertTrue(import_audit.same_import('d3dx9_40.dll!D3DXCreateBuffer', 'd3dx9_40.dll!D3DXCreateBuffer'))
        self.assertTrue(import_audit.same_import('dsound.dll!ord_1', 'DSOUND.dll!ord_1'))
        self.assertFalse(import_audit.same_import('d3dx9_40.dll!d3dxcreatebuffer', 'd3dx9_40.dll!D3DXCreateBuffer'))
        self.assertFalse(import_audit.same_import('', 'kernel32.dll!Sleep'))

    def test_runtime_names_route_to_imports_queue(self):
        self.assertEqual(engine_backlog.classify(0x6ED480, row('__tmainCRTStartup', 479), {}),
                         (21, 'static runtime'))
        self.assertEqual(engine_backlog.classify(0x6ED06E, row('msvcr90.dll!memset'), {}),
                         (21, 'runtime import'))
        self.assertEqual(engine_backlog.classify(0x6ECCD0, row('d3d9.dll!Direct3DCreate9'), {}),
                         (21, 'DLL import'))
        # an unrelated unnamed row still lands in the first-pass queue
        self.assertEqual(engine_backlog.classify(0x401000, row('', 162), {}), (22, 'unclassified'))

    def test_runtime_tables_agree(self):
        self.assertEqual(set(import_audit.RUNTIME.values()), engine_backlog.RUNTIME)


if __name__ == '__main__':
    unittest.main()
