"""Shrink-only switch jump-table gate (tools/coop/jump_table_gate.py). No build."""

from __future__ import annotations

import struct
import tempfile
import unittest
from pathlib import Path

from tools.coop import jump_table_gate as jg

TEXT, DATA, RELA, SYMTAB, STRTAB, SHSTRTAB = range(1, 7)


def make(path: Path, relocs: list[tuple[int, int, int]]) -> Path:
    """Object with f at 0x0..0x40 and g at 0x40..0x80; *relocs* are (offset, symbol, addend).

    Symbols: 1 = the .text section, 2 = f, 3 = g, 4 = undefined.
    """
    strtab = b"\0f\0g\0u\0"
    shstr = b"\0.text\0.data\0.rela.data\0.symtab\0.strtab\0.shstrtab\0"
    syms = struct.pack(">IIIBBH", 0, 0, 0, 0, 0, 0)
    for name, value, size, info, sec in ((0, 0, 0, 3, TEXT), (1, 0, 0x40, 0x12, TEXT),
                                         (3, 0x40, 0x40, 0x12, TEXT), (5, 0, 0, 0x10, 0)):
        syms += struct.pack(">IIIBBH", name, value, size, info, 0, sec)
    rela = b"".join(struct.pack(">IIi", off, sym << 8 | 1, add) for off, sym, add in relocs)
    bodies = [(b"", 0, 0, 0, 0), (b"\0" * 0x80, 1, 0, 0, 0), (b"\0" * 0x20, 1, 0, 0, 0),
              (rela, 4, SYMTAB, DATA, 12), (syms, 2, STRTAB, 2, 16), (strtab, 3, 0, 0, 0),
              (shstr, 3, 0, 0, 0)]
    names = [0] + [shstr.index(b"\0" + n + b"\0") + 1 for n in
                   (b".text", b".data", b".rela.data", b".symtab", b".strtab", b".shstrtab")]
    blob, headers = b"", b""
    for (body, typ, link, info, ent), name in zip(bodies, names):
        headers += struct.pack(">IIIIIIIIII", name, typ, 0, 0, 0x34 + len(blob), len(body), link, info, 4, ent)
        blob += body
    ehdr = b"\x7fELF" + bytes([1, 2, 1]) + b"\0" * 9
    ehdr += struct.pack(">HHIIIIIHHHHHH", 1, 20, 1, 0, 0, 0x34 + len(blob), 0, 0x34, 0, 0, 40, 7, SHSTRTAB)
    path.write_bytes(ehdr + blob + headers)
    return path


class JumpTablesTest(unittest.TestCase):
    def tables(self, relocs):
        with tempfile.TemporaryDirectory() as d:
            return jg.jump_tables(make(Path(d) / "o.o", relocs))

    def test_function_and_section_relative_targets_agree(self):
        # Retail split objects use f+0x10, MWCC may use .text+0x10.
        want = {"f": [0x10, 0x20], "g": [8]}
        self.assertEqual(self.tables([(0, 2, 0x10), (4, 2, 0x20), (8, 3, 8)]), want)
        self.assertEqual(self.tables([(0, 1, 0x10), (4, 1, 0x20), (8, 1, 0x48)]), want)

    def test_table_order_follows_offsets(self):
        self.assertEqual(self.tables([(4, 2, 0x20), (0, 2, 0x10)]), {"f": [0x10, 0x20]})

    def test_function_pointers_and_externs_are_not_cases(self):
        self.assertEqual(self.tables([(0, 2, 0), (4, 1, 0x40), (8, 4, 0x10)]), {})


class CompareTest(unittest.TestCase):
    def test_swapped_cases_are_wrong(self):
        self.assertEqual(jg.wrong_functions({"f": [4, 8]}, {"f": [8, 4]}, {"f"}), ["f"])
        self.assertEqual(jg.wrong_functions({"f": [4, 8]}, {}, {"f"}), ["f"])
        self.assertEqual(jg.wrong_functions({"f": [4, 8]}, {"f": [4, 8]}, {"f"}), [])

    def test_unmatched_functions_are_ignored(self):
        self.assertEqual(jg.wrong_functions({"f": [4]}, {"f": [8]}, set()), [])

    def test_gate_only_shrinks(self):
        regress, improve = jg.compare({"u": ["a", "b"]}, {"u": ["b", "c"]})
        self.assertEqual((len(regress), len(improve)), (1, 1))
        self.assertEqual(jg.ratchet({"u": ["a", "b"], "v": ["x"]}, {"u": ["b", "c"]}), {"u": ["b"]})


if __name__ == "__main__":
    unittest.main()
