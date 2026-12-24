"""Linked image gate (tools/coop/linked_image_gate.py). No build."""

from __future__ import annotations

import unittest

from tools.coop import linked_image_gate as lg
from tools.coop.lib.objread import Elf, Reloc, Symbol

MAP = """.text section layout
  Starting        Virtual
  address  Size   address
  -----------------------
  UNUSED   000010 ........ ........    early A.o 
  00000000 000020 80001000 00000100  1 .text \tA.o 
  00000000 000010 80001000 00000100  4 f \tA.o 
  UNUSED   000008 ........ ........    dropped A.o 
  00000004 000000 80001004 00000104    inner (entry of f) \tA.o 
  00000020 000010 80001020 00000120  1 .text \tA.o 
  00000020 000010 80001020 00000120  4 g \tA.o 

.data section layout
  00000000 000008 80002000 00000200  1 .data \tA.o 
  00000000 000008 80002000 00000200  4 table \tA.o 

Memory map:
"""


class LinkMapTest(unittest.TestCase):
    def test_link_edge(self):
        for outputs in ("", " | build/us/main.elf.MAP"):
            text = ("ldflags = -fp hardware -nodefaults -mapunused\nmw_version = Wii/1.1\n"
                    "rule link\n  command = /x/wibo $\n      /x/$mw_version/mwldeppc.exe $\n      $ldflags -o $out\n"
                    f"build build/us/main.elf{outputs}: link build/us/src/x/A.o $\n    build/us/obj/B.o | $\n"
                    "    build/us/ldscript.lcf build/tools/wibo || post-compile\n  ldflags = $ldflags\n")
            self.assertEqual(lg.link_edge(text), (
                ["build/us/src/x/A.o", "build/us/obj/B.o"], "build/us/ldscript.lcf",
                ["/x/wibo", "/x/Wii/1.1/mwldeppc.exe", "-fp", "hardware", "-nodefaults"]))

    def test_pieces(self):
        a, b, data = lg.parse_link_map(MAP)
        self.assertEqual((a.section, a.address, a.size), (".text", 0x80001000, 0x20))
        self.assertEqual(a.symbols, [("f", 0x80001000, 0x10), ("inner", 0x80001004, 0)])
        self.assertEqual(a.stripped, [("early", 0x10), ("dropped", 8)])
        self.assertEqual((b.symbols, data.section), ([("g", 0x80001020, 0x10)], ".data"))

    def test_namesakes_are_told_apart_by_link_order(self):
        objects = ["build/us/src/x/A.o", "build/us/src/y/A.o"]
        split = {"x/A": {".text": (0, 0x20)}, "y/A": {".text": (0x20, 0x30)}}
        found = lg.assign([lg.Piece("A.o", ".text", 0, 0x20), lg.Piece("A.o", ".text", 0x20, 0x10)],
                          objects, {"y/A": split["y/A"]})
        self.assertEqual(list(found), [("y/A", ".text")])
        self.assertEqual(lg.unit_of("build/us/src/x/A.link.o"), "x/A")


class CompareTest(unittest.TestCase):
    """Unit U: .data at 0x80002000 in retail and 0x80002010 in our link; f and g belong to V."""

    SPLIT = {"U": {".data": (0x80002000, 0x80002008)}, "V": {".text": (0x80001000, 0x80001020)}}
    SYMBOLS = {"table": (".data", 0x80002000), "f": (".text", 0x80001000), "g": (".text", 0x80001010),
               "@5": (".data", 0x80002004)}

    def place(self) -> lg.Retail:
        pieces = {("U", ".data"): lg.Piece("U.o", ".data", 0x80002010, 8, [("table", 0x80002010, 8), ("@5", 0x80002010, 4)]),
                  ("V", ".text"): lg.Piece("V.o", ".text", 0x80001100, 0x20,
                                           [("g", 0x80001100, 0x10), ("f", 0x80001110, 0x10)])}
        return lg.Retail(self.SPLIT, pieces, self.SYMBOLS, {})

    def compare(self, ours: str, retail: str, name: str) -> list[str]:
        relocs = {1: [Reloc(4, lg.R_PPC_ADDR32, Symbol(name, 0, 0, 0, 1, 0), 0)]}
        elf = Elf(["", ".data"], [b"", b"\0" * 8], [], relocs)
        return [f.text for f in lg.compare("U", ".data", bytes.fromhex(ours), bytes.fromhex(retail), elf,
                                           0x80002010, self.place(), [(0, 0)], self.SPLIT["U"]) if f.words]

    def test_a_moved_target_is_the_same_target(self):
        self.assertEqual(self.compare("0000000180001110", "0000000180001000", "f"), [])

    def test_another_target_is_wrong(self):
        self.assertEqual(len(self.compare("0000000180001100", "0000000180001000", "f")), 1)

    def test_a_missing_pointer_is_wrong(self):
        self.assertEqual(len(self.compare("0000000100000000", "0000000180001000", "f")), 1)

    def test_a_plain_word_is_compared(self):
        self.assertEqual(self.compare("0000000280001110", "0000000180001000", "f"),
                         ["retail 00000001, ours 00000002"])

    def test_compiler_numbers_do_not_place_a_target(self):
        self.assertEqual(self.place().ours(0x80002004), [0x80002014])

    def test_a_target_we_do_not_have_is_unknown(self):
        self.assertEqual(self.place().ours(0x80009000), [])


if __name__ == "__main__":
    unittest.main()
