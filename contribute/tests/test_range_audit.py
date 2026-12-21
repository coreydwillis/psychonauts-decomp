from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
import range_audit

BASE = 0x400000


class FakePE:
    def __init__(self, code):
        self.code = code

    def get_data(self, rva, size):
        return self.code[rva - 0x1000:rva - 0x1000 + size]

    def get_dword_at_rva(self, rva):
        raise ValueError(rva)


def disassembler():
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    return md


class RangeAuditTests(unittest.TestCase):
    def test_branches_are_followed_to_one_return(self):
        # push ebp; mov ebp,esp; test eax,eax; je +2; xor eax,eax; pop ebp; ret; int3
        code = bytes.fromhex('55 8b ec 85 c0 74 02 33 c0 5d c3 cc')
        seen, returns, indirect = range_audit.follow(disassembler(), FakePE(code), BASE, BASE + 0x1000, len(code))
        self.assertEqual(sum(seen.values()), 11)
        self.assertEqual((returns, indirect), (1, 0))

    def test_unreached_tail_is_not_counted(self):
        # ret, then bytes that are only reachable by falling past the ret
        code = bytes.fromhex('c3 90 90 c3')
        seen, returns, _ = range_audit.follow(disassembler(), FakePE(code), BASE, BASE + 0x1000, len(code))
        self.assertEqual((sum(seen.values()), returns), (1, 1))

    def test_direct_callers(self):
        # call +0 at 0x401000 targets 0x401005
        text = bytes.fromhex('e8 00 00 00 00 c3')
        self.assertEqual(range_audit.direct_callers(text, 0x401000, [0x401005]), {0x401005: [0x401000]})

    def test_call_byte_inside_an_immediate_is_not_a_caller(self):
        # mov eax, 0xffffffe8 hides an e8 byte; a real call follows at 0x401005
        text = bytes.fromhex('b8 e8 ff ff ff e8 00 00 00 00 c3')
        hidden = 0x401006 + int.from_bytes(text[2:6], 'little', signed=True)
        targets = [hidden, 0x40100a]
        raw = range_audit.direct_callers(text, 0x401000, targets)
        decoded = range_audit.direct_callers(text, 0x401000, targets, [0x401000])
        self.assertEqual(raw[targets[0]], [0x401001])
        self.assertEqual(decoded[targets[0]], [])
        self.assertEqual(decoded[0x40100a], [0x401005])


if __name__ == '__main__':
    unittest.main()
