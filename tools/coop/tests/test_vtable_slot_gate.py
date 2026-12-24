"""Vtable and pointer-table slot gate (tools/coop/vtable_slot_gate.py). No build."""

from __future__ import annotations

import struct
import tempfile
import unittest
from pathlib import Path

from tools.coop import vtable_slot_gate as vg
from tools.coop.lib.objread import Elf, NotAnObjectError, Reloc, Symbol, read_elf

SECTIONS = ["", ".text", ".data", ".rodata", ".bss"]
TEXT, DATA, RODATA, BSS = 1, 2, 3, 4
OBJECT, FUNC = vg.STT_OBJECT, vg.STT_FUNC


def func(name: str, value: int = 0, size: int = 0x10) -> Symbol:
    return Symbol(name, value, size, FUNC, 1, TEXT)


def extern(name: str) -> Symbol:
    return Symbol(name, 0, 0, 0, 1, 0)


def obj(name: str, value: int, size: int, section: int = DATA) -> Symbol:
    return Symbol(name, value, size, OBJECT, 1, section)


def elf(symbols, data=(), text=(), rodata=b"", data_bytes=b"\0" * 0x40) -> Elf:
    """*data* and *text* are (offset, symbol, addend) relocations."""
    rel = lambda rows: [Reloc(o, vg.R_PPC_ADDR32, s, a) for o, s, a in rows]
    return Elf(SECTIONS, [b"", b"\0" * 0x40, data_bytes, rodata, b""], list(symbols),
               {DATA: rel(data), TEXT: rel(text)})


def wrong(retail: Elf, ours: Elf, addresses=None) -> list[tuple[str, int, str, str]]:
    return [tuple(s) for s in vg.compare(retail, ours, lambda: addresses or {})[0]]


class SlotTest(unittest.TestCase):
    def vtable(self, first: str, second: str) -> Elf:
        vt = obj("__vt__1A", 0, 0x10)
        return elf([vt], [(8, extern(first), 0), (12, extern(second), 0)])

    def test_swapped_virtuals_are_wrong(self):
        a, b = "cbRenderBefore__1AFv", "OnFileEvent__1AFv"
        self.assertEqual(wrong(self.vtable(a, b), self.vtable(a, b)), [])
        self.assertEqual(wrong(self.vtable(a, b), self.vtable(b, a)),
                         [("__vt__1A", 8, a, b), ("__vt__1A", 12, b, a)])

    def test_null_slot_is_wrong(self):
        vt = obj("states", 0, 0x10)
        self.assertEqual(wrong(elf([vt], [(8, extern("f"), 0)]), elf([vt])),
                         [("states", 8, "f", "(no pointer)")])

    def test_word_with_the_retail_address_is_the_same_slot(self):
        table = obj("gammaSet", 0, 8)
        retail = elf([table], [(4, extern("etb"), 0xC)])
        ours = elf([table], data_bytes=bytes.fromhex("000000008000a000"))
        known = {"etb": ("extab", 0x80009FF4)}
        self.assertEqual(wrong(retail, ours, known), [])
        self.assertEqual(len(wrong(retail, elf([table]), known)), 1)
        self.assertEqual(len(wrong(retail, ours)), 1)

    def test_section_relative_and_symbol_relative_targets_agree(self):
        f, table = func("f", 0x10), obj("table", 0, 8)
        text = Symbol("", 0, 0, 3, 0, TEXT)
        self.assertEqual(wrong(elf([f, table], [(0, f, 0)]), elf([f, table], [(0, text, 0x10)])), [])

    def test_strings_compare_by_contents(self):
        names = obj("names", 0, 4)
        def make(string: str, text: bytes) -> Elf:
            s = obj(string, 0, len(text), RODATA)
            return elf([names, s], [(0, s, 0)], rodata=text)
        retail = make("lbl_80665AF0", b"/en/\0")
        self.assertEqual(wrong(retail, make("@12", b"/en/\0")), [])
        self.assertEqual(wrong(make("lbl_1", b"/en/\0\0\0\0"), make("@12", b"/en/\0")), [])  # padding
        self.assertEqual(wrong(retail, make("@12", b"/de/\0")), [("names", 0, "lbl_80665AF0", "@12")])

    def test_unnamed_base_lists_compare_recursively(self):
        def make(name: str, base: str) -> Elf:
            rtti, lst = obj("__RTTI__1A", 0, 4), obj(name, 8, 8)
            return elf([rtti, lst], [(0, lst, 0), (8, extern(base), 0)])
        self.assertEqual(wrong(make("lbl_1", "__RTTI__1B"), make("@7", "__RTTI__1B")), [])
        self.assertEqual(wrong(make("lbl_1", "__RTTI__1B"), make("@7", "__RTTI__1C")),
                         [("__RTTI__1A", 0, "lbl_1", "@7")])

    def test_cyclic_tables_terminate(self):
        def make(x: str, y: str) -> Elf:
            a, b, root = obj(x, 0, 4), obj(y, 4, 4), obj("root", 8, 4)
            return elf([a, b, root], [(0, b, 0), (4, a, 0), (8, a, 0)])
        self.assertEqual(wrong(make("lbl_1", "lbl_2"), make("@1", "@2")), [])

    def test_bss_targets_compare_by_place(self):
        table = obj("table", 0, 4)
        def make(name: str, value: int) -> Elf:
            s = obj(name, value, 4, BSS)
            return elf([table, s], [(0, s, 0)])
        self.assertEqual(wrong(make("lbl_1", 8), make("sHelp", 8)), [])
        self.assertEqual(len(wrong(make("lbl_1", 8), make("sHelp", 12))), 1)


class PairingTest(unittest.TestCase):
    def make(self, name: str, target: str, loaded: bool = True) -> Elf:
        f, table = func("f"), obj(name, 0, 4)
        return elf([f, table], [(0, extern(target), 0)], text=[(4, table, 0)] if loaded else [])

    def test_unnamed_table_is_paired_through_the_code_that_loads_it(self):
        self.assertEqual(wrong(self.make("lbl_1", "a"), self.make("@5", "a")), [])
        self.assertEqual(wrong(self.make("lbl_1", "a"), self.make("@5", "b")), [("lbl_1", 0, "a", "b")])

    def test_table_without_a_partner_is_reported(self):
        slots, _n, lone = vg.compare(self.make("lbl_1", "a", False), self.make("@5", "b", False), dict)
        self.assertEqual((slots, lone), ([], ["lbl_1"]))

    def test_table_is_paired_by_its_place_after_the_link(self):
        retail, ours = self.make("lbl_1", "a", False), self.make("@5", "b", False)
        slots, _n, lone = vg.compare(retail, ours, dict, linked=lambda: ours)
        self.assertEqual(([tuple(s) for s in slots], lone), ([("lbl_1", 0, "a", "b")], []))

    def test_compiler_numbers_do_not_pair_tables(self):
        def make(first: str, second: str) -> Elf:
            f, a, b = func("f"), obj(first, 0, 4), obj(second, 4, 4)
            return elf([f, a, b], [(0, extern("x"), 0), (4, extern("y"), 0)], text=[(4, a, 0), (8, b, 0)])
        self.assertEqual(wrong(make("@5", "@6"), make("@6", "@5")), [])

    def test_our_extra_tables_and_switch_tables_are_ignored(self):
        f, jt, weak = func("f", 0, 0x20), obj("jumptable_1", 0, 8), obj("__vt__1W", 8, 8)
        retail = elf([f, jt], [(0, f, 8), (4, f, 12)])
        ours = elf([f, jt, weak], [(0, f, 12), (4, f, 8), (8, extern("x"), 0)])
        self.assertEqual(vg.compare(retail, ours, dict), ([], 0, []))


class ReadElfTest(unittest.TestCase):
    def test_round_trip(self):
        strtab, shstr = b"\0f\0t\0", b"\0.text\0.data\0.rela.data\0.symtab\0.strtab\0.shstrtab\0.bss\0"
        syms = (struct.pack(">IIIBBH", 0, 0, 0, 0, 0, 0) + struct.pack(">IIIBBH", 1, 4, 8, 0x12, 0, 1)
                + struct.pack(">IIIBBH", 3, 0, 4, 0x01, 0, 2))
        rela = struct.pack(">IIi", 4, 1 << 8 | 1, -4) + struct.pack(">IIi", 0, 1 << 8 | 1, 0)
        rows = [(b"", 0, 0, 0, b""), (b"\1" * 12, 1, 0, 0, b".text"), (b"\2" * 8, 1, 0, 0, b".data"),
                (rela, 4, 4, 2, b".rela.data"), (syms, 2, 5, 2, b".symtab"), (strtab, 3, 0, 0, b".strtab"),
                (shstr, 3, 0, 0, b".shstrtab"), (b"", 8, 0, 0, b".bss")]
        blob = headers = b""
        for body, typ, link, info, name in rows:
            at = shstr.index(b"\0" + name + b"\0") + 1 if name else 0
            headers += struct.pack(">IIIIIIIIII", at, typ, 0, 0, 0x34 + len(blob), len(body) or 64, link, info, 4, 0)
            blob += body
        ehdr = b"\x7fELF" + bytes([1, 2, 1]) + b"\0" * 9 + struct.pack(
            ">HHIIIIIHHHHHH", 1, 20, 1, 0, 0, 0x34 + len(blob), 0, 0x34, 0, 0, 40, len(rows), 6)
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "o.o"
            path.write_bytes(ehdr + blob + headers)
            e = read_elf(path)
            path.write_bytes(b"raw dump")
            with self.assertRaises(NotAnObjectError):
                read_elf(path)
        self.assertEqual(e.sections[1:3], [".text", ".data"])
        self.assertEqual((e.bodies[2], e.bodies[7]), (b"\2" * 8, b""))
        f = Symbol("f", 4, 8, FUNC, 1, 1)
        self.assertEqual(e.symbols[1:], [f, Symbol("t", 0, 4, OBJECT, 0, 2)])
        self.assertEqual(e.relocs, {2: [Reloc(0, 1, f, 0), Reloc(4, 1, f, -4)]})


if __name__ == "__main__":
    unittest.main()
