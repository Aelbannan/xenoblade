"""Linker weak-dedup view (tools/coop/lib/weak_dedup.py) on hand-built ELFs."""

from __future__ import annotations

import struct
import tempfile
import unittest
from pathlib import Path

from tools.coop.lib.data_match import check_data_sections
from tools.coop.lib import weak_dedup as W
from tools.coop.lib.weak_dedup import linked_view_for

R_PPC_ADDR32 = 1
LOCAL, GLOBAL, WEAK = 0, 1, 2
FUNC, OBJECT = 2, 1

# This unit owns 0x80001000.. ; another unit owns 0x80000000.. (where retail
# keeps the surviving copies).
RANGES = [("other/Base.cpp", ".text", 0x80000000, 0x80000100),
          ("other/Base.cpp", ".sdata", 0x80600000, 0x80600010),
          ("this/Unit.cpp", ".text", 0x80001000, 0x80001100),
          ("this/Unit.cpp", ".sdata", 0x80601000, 0x80601010)]


def build(path: Path, *, text: bytes, rodata: bytes, sdata: bytes,
          symbols: list[tuple], sdata_relocs: list[tuple[int, str]],
          text_relocs: list[tuple[int, str]] = (), force_active: tuple[str, ...] = ()) -> Path:
    """symbols: (name, section, value, size, bind, type)."""
    names = [".text", ".rodata", ".sdata", ".rela.sdata"]
    names += [".rela.text"] if text_relocs else []
    names += [".comment"] if force_active else []
    names += [".symtab", ".strtab", ".shstrtab"]
    idx = {n: i + 1 for i, n in enumerate(names)}
    shstr = b"\0" + b"".join(n.encode() + b"\0" for n in names)
    shname, off = {}, 1
    for n in names:
        shname[n] = off
        off += len(n) + 1
    strtab, syms, sym_index = b"\0", [b"\0" * 16], {}
    order = sorted(symbols, key=lambda s: s[4] != LOCAL)
    for name, sec, value, size, bind, typ in order:
        sym_index[name] = len(syms)
        syms.append(struct.pack(">IIIBBH", len(strtab), value, size, bind << 4 | typ, 0, idx[sec]))
        strtab += name.encode() + b"\0"
    rela = b"".join(struct.pack(">IIi", o, sym_index[n] << 8 | R_PPC_ADDR32, 0) for o, n in sdata_relocs)
    rela_text = b"".join(struct.pack(">IIi", o, sym_index[n] << 8 | R_PPC_ADDR32, 0) for o, n in text_relocs)
    # MWCC .comment: 0x2C header, then 8 bytes per symbol (byte 5 & 0x08 = force-active).
    comment = b"CodeWarrior".ljust(0x2C, b"\0") + b"".join(
        bytes([0, 0, 0, 4, 0, 0x08 if n in force_active else 0, 0, 0])
        for n in [None] + [name for name, *_ in order])
    blobs = {".text": text, ".rodata": rodata, ".sdata": sdata, ".rela.sdata": rela,
             ".rela.text": rela_text, ".comment": comment,
             ".symtab": b"".join(syms), ".strtab": strtab, ".shstrtab": shstr}
    body, offs = b"", {}
    for n in names:
        body += b"\0" * ((-(0x34 + len(body))) % 4)
        offs[n] = 0x34 + len(body)
        body += blobs[n]
    body += b"\0" * ((-(0x34 + len(body))) % 4)
    shdrs = [b"\0" * 40]
    for n in names:
        typ = {".symtab": 2, ".strtab": 3, ".shstrtab": 3, ".rela.sdata": 4, ".rela.text": 4}.get(n, 1)
        link = idx[".symtab"] if n.startswith(".rela") else (idx[".strtab"] if n == ".symtab" else 0)
        info = idx[n[5:]] if n.startswith(".rela") else 0
        shdrs.append(struct.pack(">IIIIIIIIII", shname[n], typ, 0, 0, offs[n], len(blobs[n]),
                                 link, info, 4, 0))
    ehdr = (b"\x7fELF\x01\x02\x01" + b"\0" * 9
            + struct.pack(">HHIIIIIHHHHHH", 1, 20, 1, 0, 0, 0x34 + len(body), 0, 0x34, 0, 0, 40,
                          len(shdrs), idx[".shstrtab"]))
    path.write_bytes(ehdr + body + b"".join(shdrs))
    return path


def unit_object(path: Path, *, weak_dtor_bind: int = WEAK, rtti_bind: int = WEAK) -> Path:
    """f (this unit) + dtor copy (0x10) in .text; RTTI {name} in .sdata whose
    name string lives in .rodata after this unit's own string."""
    return build(
        path,
        text=b"\x60\0\0\0" * 4 + b"\x4e\x80\x00\x20" * 4,
        rodata=b"Unit\0\0\0\0" + b"Base\0\0\0\0",
        sdata=b"\0" * 4 + b"\0" * 4,
        symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                 ("__dt__4BaseFv", ".text", 0x10, 0x10, weak_dtor_bind, FUNC),
                 ("@1", ".rodata", 0, 5, LOCAL, OBJECT),
                 ("@2", ".rodata", 8, 5, LOCAL, OBJECT),
                 ("__RTTI__4Unit", ".sdata", 0, 4, GLOBAL, OBJECT),
                 ("__RTTI__4Base", ".sdata", 4, 4, rtti_bind, OBJECT)],
        sdata_relocs=[(0, "@1"), (4, "@2")])


class WeakDedupTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.d = Path(self.tmp.name)

    def tearDown(self):
        self.tmp.cleanup()

    # Retail names of what this unit really owns (so they are never link-dead).
    OWN = {"f": 0x80001000, "__RTTI__4Unit": 0x80601000, "keep": 0x80601000}

    def view(self, obj: Path, addrs: dict[str, int]):
        return linked_view_for(obj, RANGES, {**self.OWN, **addrs}, "this/Unit.cpp")

    def test_weak_copy_owned_by_other_unit_is_excluded(self):
        obj = unit_object(self.d / "u.o")
        v = self.view(obj, {"__dt__4BaseFv": 0x80000040})
        self.assertEqual(v.removed.get(".text"), 0x10)
        self.assertTrue(any("__dt__4BaseFv" in n for n in v.excluded))

    def test_weak_copy_retail_keeps_in_unsplit_object_is_excluded(self):
        # Retail address outside every split range (an unassigned auto_* object):
        # still not this unit's copy, so mwld discarded ours.
        obj = unit_object(self.d / "u.o")
        v = self.view(obj, {"__dt__4BaseFv": 0x8FFF0000})
        self.assertEqual(v.removed.get(".text"), 0x10)
        self.assertTrue(any("__dt__4BaseFv" in n and "unsplit" in n for n in v.excluded))

    def test_weak_symbol_retail_places_in_this_unit_is_kept(self):
        obj = unit_object(self.d / "u.o")
        v = self.view(obj, {"__dt__4BaseFv": 0x80001010, "__RTTI__4Base": 0x80601004})
        self.assertEqual(v.excluded, [])
        self.assertEqual(v.path, obj)

    def test_global_symbol_with_same_name_is_kept(self):
        obj = unit_object(self.d / "u.o", weak_dtor_bind=GLOBAL)
        v = self.view(obj, {"__dt__4BaseFv": 0x80000040, "__RTTI__4Base": 0x80601004})
        self.assertEqual(v.excluded, [])

    def test_unreferenced_symbol_with_no_retail_copy_is_dead_stripped(self):
        # Nothing references the dtor copy or the Base RTTI and retail has
        # neither anywhere: mwld garbage-collected them (any binding).
        for bind in (WEAK, GLOBAL, LOCAL):
            obj = unit_object(self.d / f"u{bind}.o", weak_dtor_bind=bind)
            v = self.view(obj, {})
            self.assertEqual(v.removed.get(".text"), 0x10, bind)
            self.assertTrue(any("__dt__4BaseFv" in n and "dead-strip" in n for n in v.excluded))
            self.assertFalse(any(n.startswith(".text f ") for n in v.excluded))
            # Unreferenced data with an unknown name is left alone.
            self.assertNotIn(".sdata", v.removed)
            self.assertNotIn(".rodata", v.removed)

    def test_symbol_referenced_from_retained_data_is_not_dead_stripped(self):
        obj = build(self.d / "u.o", text=b"\x60\0\0\0" * 8, rodata=b"", sdata=b"\0" * 4,
                    symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                             ("helper", ".text", 0x10, 0x10, GLOBAL, FUNC),
                             ("keep", ".sdata", 0, 4, GLOBAL, OBJECT)],
                    sdata_relocs=[(0, "helper")])
        v = self.view(obj, {})
        self.assertEqual(v.excluded, [])
        self.assertEqual(v.path, obj)

    def test_unit_with_an_unspelled_retail_function_is_not_dead_stripped(self):
        # symbols.txt places "mystery" in this unit's .text but the object
        # defines no such name: an unknown decomp name may be that function
        # under another spelling, so nothing is treated as link-dead.
        obj = unit_object(self.d / "u.o")
        v = self.view(obj, {"mystery": 0x80001010})
        self.assertEqual(v.excluded, [])
        self.assertEqual(v.path, obj)

    def test_unit_split_for_data_only_has_no_live_function(self):
        # Runtime/New.cp: splits.txt gives the unit data but no .text, so
        # retail kept none of its functions and an unreferenced one is dead.
        obj = unit_object(self.d / "u.o")
        ranges = [r for r in RANGES if r[:2] != ("this/Unit.cpp", ".text")]
        addrs = {"__RTTI__4Unit": 0x80601000, "__RTTI__4Base": 0x80601004}
        v = linked_view_for(obj, ranges, addrs, "this/Unit.cpp")
        self.assertEqual(v.removed, {".text": 0x20})

    def test_unit_without_any_split_is_not_dead_stripped(self):
        obj = unit_object(self.d / "u.o")
        ranges = [r for r in RANGES if r[0] != "this/Unit.cpp"]
        v = linked_view_for(obj, ranges, {}, "this/Unit.cpp")
        self.assertEqual(v.excluded, [])

    def test_flat_spelling_of_a_retail_name_is_not_dead_stripped(self):
        obj = build(self.d / "u.o", text=b"\x60\0\0\0" * 8, rodata=b"", sdata=b"",
                    symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                             ("g__3BarFv__FP3Bar", ".text", 0x10, 0x10, GLOBAL, FUNC)],
                    sdata_relocs=[])
        self.assertEqual(self.view(obj, {"g__3BarFv": 0x80001010}).excluded, [])

    def class_object(self, name: str, **kw) -> Path:
        """f (retail) + ctor/dtor of a base retail never instantiates: the ctor
        installs vtable ``vt`` (global, .sdata+4), whose slot names the dtor;
        the ctor also reads a local literal."""
        return build(self.d / name, text=b"\x60\0\0\0" * 12, rodata=b"lit\0", sdata=b"\0" * 8,
                     symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                              ("ctor", ".text", 0x10, 0x10, GLOBAL, FUNC),
                              ("dtor", ".text", 0x20, 0x10, GLOBAL, FUNC),
                              ("@1", ".rodata", 0, 4, LOCAL, OBJECT),
                              ("keep", ".sdata", 0, 4, GLOBAL, OBJECT),
                              ("vt", ".sdata", 4, 4, GLOBAL, OBJECT)],
                     sdata_relocs=[(4, "dtor")], text_relocs=[(0x10, "vt"), (0x14, "@1")], **kw)

    # symbols.txt for class_object(): retail has f and keep, nothing else.
    CLASS = {"f": 0x80001000, "keep": 0x80601000}

    def class_view(self, obj: Path, addrs: dict[str, int]):
        return linked_view_for(obj, RANGES, {**self.CLASS, **addrs}, "this/Unit.cpp")

    def test_vtable_only_a_dead_ctor_installs_goes_with_its_dtor(self):
        v = self.class_view(self.class_object("u.o"), {})
        self.assertEqual(v.removed.get(".text"), 0x20)
        self.assertEqual(v.removed.get(".sdata"), 4)
        self.assertTrue(any(".sdata vt " in n for n in v.excluded))
        # Retail keeps the literals of a function it stripped.
        self.assertNotIn(".rodata", v.removed)

    def orphan_vtable_object(self, vt_name: str) -> Path:
        """f and g (both retail) + a global vtable naming g that nothing installs."""
        return build(self.d / "o.o", text=b"\x60\0\0\0" * 8, rodata=b"", sdata=b"\0" * 8,
                     symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                              ("g", ".text", 0x10, 0x10, GLOBAL, FUNC),
                              ("keep", ".sdata", 0, 4, GLOBAL, OBJECT),
                              (vt_name, ".sdata", 4, 4, GLOBAL, OBJECT)],
                     sdata_relocs=[(4, "g")])

    def test_unreferenced_vtable_with_no_retail_copy_is_dropped(self):
        v = self.class_view(self.orphan_vtable_object("__vt__4Base"), {"g": 0x80001010})
        self.assertEqual(v.removed.get(".sdata"), 4)
        self.assertNotIn(".text", v.removed)

    def test_unreferenced_vtable_retail_names_is_kept(self):
        v = self.class_view(self.orphan_vtable_object("__vt__4Base"),
                            {"g": 0x80001010, "__vt__4Base": 0x80601004})
        self.assertEqual(v.excluded, [])

    def test_unreferenced_vtable_retail_may_name_differently_is_kept(self):
        v = self.class_view(self.orphan_vtable_object("__vt__4Base"),
                            {"g": 0x80001010, "lbl_80601004": 0x80601004})
        self.assertEqual(v.excluded, [])

    def test_retail_switch_table_placeholder_does_not_block_the_drop(self):
        # A jumptable_<region>_<addr> retail name stands for a compiler-anonymous @N local.
        v = self.class_view(self.orphan_vtable_object("__vt__4Base"),
                            {"g": 0x80001010, "jumptable_eu_80601004": 0x80601004})
        self.assertEqual(v.removed.get(".sdata"), 4)

    def test_retail_anonymous_local_label_does_not_block_the_drop(self):
        # A retail @N label is a compiler-anonymous local (a string, say): it can
        # never be a global object of this unit spelled differently
        # (CfResObjImpl's @17187 kept cf::CfResImpl's dead vtable and dtor).
        v = self.class_view(self.orphan_vtable_object("__vt__4Base"),
                            {"g": 0x80001010, "@17187": 0x80601004})
        self.assertEqual(v.removed.get(".sdata"), 4)

    def test_retail_scope_local_label_does_not_block_the_drop(self):
        # A retail data label explicitly marked scope:local in symbols.txt (e.g.
        # HBMBase's lbl_8054C8C8 string literals) can never be a global/weak
        # vtable under another name.
        obj = self.orphan_vtable_object("__vt__4Base")
        v = linked_view_for(obj, RANGES, {**self.CLASS, "g": 0x80001010, "lbl_80601004": 0x80601004},
                            "this/Unit.cpp", local_symbols={"lbl_80601004"})
        self.assertEqual(v.removed.get(".sdata"), 4)

    def test_retail_at_prefixed_named_label_still_blocks_the_drop(self):
        v = self.class_view(self.orphan_vtable_object("__vt__4Base"),
                            {"g": 0x80001010, "@LOCAL@f@table": 0x80601004})
        self.assertEqual(v.excluded, [])

    def test_unreferenced_plain_data_with_no_retail_copy_is_kept(self):
        v = self.class_view(self.orphan_vtable_object("table"), {"g": 0x80001010})
        self.assertEqual(v.excluded, [])

    def test_data_retail_may_name_differently_is_not_stripped(self):
        # symbols.txt has an unknown label in this unit's .sdata slice: "vt"
        # may be that object, so it stays and keeps its dtor alive.
        v = self.class_view(self.class_object("u.o"), {"lbl_80601004": 0x80601004})
        self.assertEqual(v.removed.get(".text"), 0x10)
        self.assertTrue(any(".text ctor " in n for n in v.excluded))
        self.assertNotIn(".sdata", v.removed)

    def test_force_active_function_is_a_root(self):
        v = self.class_view(self.class_object("u.o", force_active=("ctor",)), {})
        self.assertEqual(v.excluded, [])

    def test_unreferenced_local_data_is_left_alone(self):
        obj = build(self.d / "u.o", text=b"\x60\0\0\0" * 4, rodata=b"Unit\0\0\0\0", sdata=b"",
                    symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                             ("@1", ".rodata", 0, 5, LOCAL, OBJECT)],
                    sdata_relocs=[])
        self.assertEqual(self.view(obj, {}).excluded, [])

    def test_unused_anonymous_constant_retail_lacks_is_dropped(self):
        def unit(name, rodata, *anon):
            return build(self.d / name, text=b"\x60\0\0\0" * 4, rodata=rodata, sdata=b"\0" * 4,
                         symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                                  ("keep", ".sdata", 0, 4, GLOBAL, OBJECT),
                                  ("@1", ".rodata", 0, 8, LOCAL, OBJECT), *anon],
                         sdata_relocs=[(0, "@1")])

        full = b"Unit\0\0\0\0" + b"\x43\x30\0\0\0\0\0\0"
        obj = unit("u.o", full, ("@2", ".rodata", 8, 8, LOCAL, OBJECT))
        for rodata, removed in ((full[:8], {".rodata": 8}), (full, {})):
            retail = W._retail_sections(unit("r.o", rodata))
            v = linked_view_for(obj, RANGES, self.OWN, "this/Unit.cpp", retail_sections=retail)
            self.assertEqual(v.removed, removed)

    def _unused_unit(self, name, sdata, *extra):
        return build(self.d / name, text=b"\x60\0\0\0" * 4, rodata=b"", sdata=sdata,
                     symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                              ("keep", ".sdata", 0, 4, GLOBAL, OBJECT), *extra],
                     sdata_relocs=[(0, "__FUNCTION__$2")])

    def test_unused_function_name_string_is_dropped_even_with_equal_bytes(self):
        # Both strings are "ref", so only the reference tells them apart.
        obj = self._unused_unit("u.o", b"\0\0\0\0ref\0ref\0",
                                ("__FUNCTION__$1", ".sdata", 4, 4, LOCAL, OBJECT),
                                ("__FUNCTION__$2", ".sdata", 8, 4, LOCAL, OBJECT))
        retail = W._retail_sections(self._unused_unit(
            "r.o", b"\0\0\0\0ref\0", ("__FUNCTION__$2", ".sdata", 4, 4, LOCAL, OBJECT)))
        v = linked_view_for(obj, RANGES, self.OWN, "this/Unit.cpp", retail_sections=retail)
        self.assertEqual(v.removed, {".sdata": 4})
        self.assertTrue(any("__FUNCTION__$1" in n for n in v.excluded))
        # No retail object, no evidence: keep it.
        self.assertEqual(linked_view_for(obj, RANGES, self.OWN, "this/Unit.cpp").excluded, [])

    def test_unused_weak_data_is_dropped_only_when_retail_names_are_known(self):
        obj = self._unused_unit("u.o", b"\0\0\0\0ref\0lit\0",
                                ("__FUNCTION__$2", ".sdata", 4, 4, LOCAL, OBJECT),
                                ("@STRING@unused__1CFv", ".sdata", 8, 4, WEAK, OBJECT))
        known = {"f": 0x80001000, "keep": 0x80601000}
        v = linked_view_for(obj, RANGES, known, "this/Unit.cpp")
        self.assertEqual(v.removed, {".sdata": 4})
        # A retail symbol we do not define may be this very object: keep it.
        v = linked_view_for(obj, RANGES, {**known, "lbl_80601008": 0x80601008}, "this/Unit.cpp")
        self.assertEqual(v.excluded, [])

    def _hole_case(self, retail_sdata: bytes, retail_relocs):
        obj = unit_object(self.d / "u.o")
        retail = build(self.d / "r.o",
                       text=b"\x60\0\0\0" * 4 + b"\x4e\x80\x00\x20" * 4,
                       rodata=b"Unit\0\0\0\0Base\0\0\0\0", sdata=retail_sdata,
                       symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                                ("__dt__4BaseFv", ".text", 0x10, 0x10, WEAK, FUNC),
                                ("@1", ".rodata", 0, 5, LOCAL, OBJECT),
                                ("@2", ".rodata", 8, 5, LOCAL, OBJECT),
                                ("__RTTI__4Unit", ".sdata", 0, 4, GLOBAL, OBJECT)],
                       sdata_relocs=retail_relocs)
        v = linked_view_for(obj, RANGES, {**self.OWN, "__RTTI__4Base": 0x80600004},
                            "this/Unit.cpp", retail_sections=W._retail_sections(retail))
        return retail, v

    def test_weak_data_space_retail_keeps_as_zeros_stays(self):
        retail, v = self._hole_case(b"\0" * 8, [(0, "@1")])
        self.assertEqual(v.removed.get(".sdata"), 0)
        self.assertTrue(any("__RTTI__4Base" in n for n in v.excluded))
        # The bytes stay, the relocation in them does not.
        self.assertEqual(W._retail_sections(v.path).relocs[".sdata"], {(0, R_PPC_ADDR32)})
        self.assertTrue(check_data_sections(retail, v.path).ok)

    def test_space_of_unused_weak_data_stays_where_retail_has_zeros(self):
        # gui::Interface's vtable in HBMBase: nothing refers to it and retail has no copy anywhere.
        def unit(name, symbols, relocs):
            return build(self.d / name, text=b"\x4e\x80\x00\x20" * 4, rodata=b"Unit\0\0\0\0", sdata=b"\0" * 8,
                         symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC), ("@1", ".rodata", 0, 5, LOCAL, OBJECT),
                                  ("table", ".sdata", 0, 4, GLOBAL, OBJECT), *symbols], sdata_relocs=relocs)
        obj = unit("u.o", [("__vt__1I", ".sdata", 4, 4, WEAK, OBJECT)], [(0, "@1"), (4, "f")])
        known = {"f": 0x80001000, "table": 0x80601000}
        for relocs, removed in (([(0, "@1")], 0), ([(0, "@1"), (4, "f")], 4)):
            retail = unit("r.o", [], relocs)
            v = linked_view_for(obj, RANGES, known, "this/Unit.cpp", retail_sections=W._retail_sections(retail))
            self.assertEqual(v.removed.get(".sdata"), removed)

    def test_weak_data_is_cut_when_retail_has_no_hole(self):
        _, relocated = self._hole_case(b"\0" * 8, [(0, "@1"), (4, "@2")])
        self.assertEqual(relocated.removed.get(".sdata"), 4)
        _, shorter = self._hole_case(b"\0" * 4, [(0, "@1")])
        self.assertEqual(shorter.removed.get(".sdata"), 4)
        _, longer = self._hole_case(b"\0" * 12, [(0, "@1")])
        self.assertEqual(longer.removed.get(".sdata"), 4)

    def test_local_behind_a_hole_keeps_its_place(self):
        # A base list only the dropped copy points at, behind the hole (CTaskREvent's .data).
        def obj(name, hole):
            return build(self.d / name,
                         text=b"\x60\0\0\0" * 4, rodata=b"Unit\0\0\0\0",
                         sdata=b"\0" * 4 + hole + b"LIST",
                         symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                                  ("@1", ".rodata", 0, 5, LOCAL, OBJECT),
                                  ("@3", ".sdata", 8, 4, LOCAL, OBJECT),
                                  ("__RTTI__4Unit", ".sdata", 0, 4, GLOBAL, OBJECT),
                                  ("__RTTI__4Base", ".sdata", 4, 4, WEAK, OBJECT)],
                         sdata_relocs=[(0, "@1")] + ([(4, "@3")] if hole == b"COPY" else []))
        ours, retail = obj("u.o", b"COPY"), obj("r.o", b"\0" * 4)
        v = linked_view_for(ours, RANGES, {**self.OWN, "__RTTI__4Base": 0x80600004},
                            "this/Unit.cpp", retail_sections=W._retail_sections(retail))
        self.assertEqual(v.removed.get(".sdata"), 0)
        self.assertTrue(check_data_sections(retail, v.path).ok)

    def test_weak_string_retail_carries_at_its_offset_stays(self):
        # symbols.txt names another unit's copy, yet retail has this unit's bytes too.
        def obj(name, text):
            return build(self.d / name,
                         text=b"\x60\0\0\0" * 4, rodata=b"Unit\0\0\0\0", sdata=text + b"LIST",
                         symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                                  ("@STRING@g__Fv", ".sdata", 0, 4, WEAK, OBJECT),
                                  ("__RTTI__4Unit", ".sdata", 4, 4, GLOBAL, OBJECT)],
                         sdata_relocs=[])
        ours = obj("u.o", b"abc\0")
        symbols = {**self.OWN, "@STRING@g__Fv": 0x80600004}
        for text, removed in ((b"abc\0", 0), (b"abd\0", 4)):
            retail = obj("r.o", text)
            v = linked_view_for(ours, RANGES, symbols, "this/Unit.cpp",
                                retail_sections=W._retail_sections(retail))
            self.assertEqual(v.removed.get(".sdata"), removed)
            self.assertTrue(any("@STRING@g__Fv" in n for n in v.excluded))
            self.assertEqual(check_data_sections(retail, v.path).ok, removed == 0)

    def test_no_retail_evidence_keeps_locals_referenced_only_by_weak_copy(self):
        obj = unit_object(self.d / "u.o")
        v = self.view(obj, {"__RTTI__4Base": 0x80600004})
        # The weak locator's own bytes go; the name string stays until retail
        # evidence says mwld did not keep it.
        self.assertEqual(v.removed.get(".sdata"), 4)
        self.assertNotIn(".rodata", v.removed)

    def test_local_rtti_name_stays_when_retail_carries_its_bytes(self):
        obj = unit_object(self.d / "u.o")
        retail = build(self.d / "r.o",
                       text=b"\x60\0\0\0" * 4 + b"\x4e\x80\x00\x20" * 4,
                       rodata=b"Unit\0\0\0\0Base\0\0\0\0", sdata=b"\0" * 4,
                       symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                                ("__dt__4BaseFv", ".text", 0x10, 0x10, WEAK, FUNC),
                                ("@1", ".rodata", 0, 5, LOCAL, OBJECT),
                                ("@2", ".rodata", 8, 5, LOCAL, OBJECT),
                                ("__RTTI__4Unit", ".sdata", 0, 4, GLOBAL, OBJECT)],
                       sdata_relocs=[(0, "@1")])
        v = linked_view_for(obj, RANGES, {**self.OWN, "__RTTI__4Base": 0x80600004},
                            "this/Unit.cpp", retail_sections=W._retail_sections(retail))
        self.assertEqual(v.removed.get(".sdata"), 4)
        self.assertNotIn(".rodata", v.removed)
        self.assertTrue(check_data_sections(retail, v.path).ok)

    def test_local_data_dropped_only_where_retail_lacks_its_bytes(self):
        # Two deduplicated RTTIs name two adjacent locals; retail kept the
        # first name and the pool after the second one, but not the second
        # name.  Only the second local may be cascaded away.
        obj = build(self.d / "u.o", text=b"\x60\0\0\0" * 4,
                    rodata=b"First\0\0\0Second\0\0POOL", sdata=b"\0" * 12,
                    symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                             ("keep", ".sdata", 0, 4, GLOBAL, OBJECT),
                             ("@1", ".rodata", 0, 8, LOCAL, OBJECT),
                             ("@2", ".rodata", 8, 8, LOCAL, OBJECT),
                             ("@pool", ".rodata", 0x10, 4, LOCAL, OBJECT),
                             ("__RTTI__4First", ".sdata", 4, 4, WEAK, OBJECT),
                             ("__RTTI__4Second", ".sdata", 8, 4, WEAK, OBJECT)],
                    sdata_relocs=[(4, "@1"), (8, "@2")])
        retail = build(self.d / "r.o", text=b"\x60\0\0\0" * 4,
                       rodata=b"First\0\0\0POOL", sdata=b"\0" * 4,
                       symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                                ("keep", ".sdata", 0, 4, GLOBAL, OBJECT),
                                ("@1", ".rodata", 0, 8, LOCAL, OBJECT),
                                ("@pool", ".rodata", 8, 4, LOCAL, OBJECT)],
                       sdata_relocs=[])
        v = linked_view_for(obj, RANGES,
                            {**self.OWN,
                             "__RTTI__4First": 0x80600000,
                             "__RTTI__4Second": 0x80600004},
                            "this/Unit.cpp", retail_sections=W._retail_sections(retail))
        self.assertEqual(v.removed.get(".sdata"), 8)
        self.assertEqual(v.removed.get(".rodata"), 8)
        self.assertFalse(any("@1" in n for n in v.excluded))
        self.assertTrue(any("@2" in n and "retail lacks those bytes at +0x8" in n
                            for n in v.excluded))
        self.assertTrue(check_data_sections(retail, v.path).ok)

    def _dead_pool_case(self, retail_rodata: bytes):
        # f uses "@live"; the dead function g reaches "@a" directly and "@b"
        # only through the pooled base symbol, as MWCC writes it.
        obj = build(self.d / "u.o", text=b"\x60\0\0\0" * 8,
                    rodata=b"AAAA\0\0\0\0BBBB\0\0\0\0LIVE", sdata=b"",
                    symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                             ("g", ".text", 0x10, 0x10, GLOBAL, FUNC),
                             ("...rodata.0", ".rodata", 0, 0, LOCAL, 0),
                             ("@a", ".rodata", 0, 8, LOCAL, OBJECT),
                             ("@b", ".rodata", 8, 8, LOCAL, OBJECT),
                             ("@live", ".rodata", 0x10, 4, LOCAL, OBJECT)],
                    sdata_relocs=[], text_relocs=[(0, "@live"), (0x10, "...rodata.0")])
        retail = build(self.d / "r.o", text=b"\x60\0\0\0" * 4, rodata=retail_rodata, sdata=b"",
                       symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC)], sdata_relocs=[])
        v = linked_view_for(obj, RANGES, {**self.OWN, "f": 0x80001000}, "this/Unit.cpp",
                            retail_sections=W._retail_sections(retail))
        self.assertEqual(v.removed.get(".text"), 0x10)
        self.assertTrue(check_data_sections(retail, v.path).ok)
        return v

    def test_pool_of_a_dead_function_goes_with_it(self):
        self.assertEqual(self._dead_pool_case(b"LIVE").removed.get(".rodata"), 0x10)

    def test_pool_of_a_dead_function_stays_when_retail_carries_it(self):
        v = self._dead_pool_case(b"AAAA\0\0\0\0BBBB\0\0\0\0LIVE")
        self.assertNotIn(".rodata", v.removed)

    def _base_list_case(self, retail_reloc_offsets):
        # A weak RTTI (deduplicated) is the only user of a local 12-byte,
        # all-zero base list relocated at its first word.  Retail has 12 zero
        # bytes at the linked offset too; whether they are the same object
        # depends on where retail relocates them.
        obj = build(self.d / "u.o", text=b"\x60\0\0\0" * 4, rodata=b"",
                    sdata=b"\0" * 20,
                    symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                             ("keep", ".sdata", 0, 4, GLOBAL, OBJECT),
                             ("__RTTI__4Base", ".sdata", 4, 4, WEAK, OBJECT),
                             ("@bases", ".sdata", 8, 12, LOCAL, OBJECT)],
                    sdata_relocs=[(4, "@bases"), (8, "f")])
        retail = build(self.d / "r.o", text=b"\x60\0\0\0" * 4, rodata=b"",
                       sdata=b"\0" * 16,
                       symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                                ("keep", ".sdata", 0, 4, GLOBAL, OBJECT),
                                ("other", ".sdata", 4, 12, GLOBAL, OBJECT)],
                       sdata_relocs=[(o, "f") for o in retail_reloc_offsets])
        return linked_view_for(obj, RANGES, {**self.OWN, "__RTTI__4Base": 0x80600004},
                               "this/Unit.cpp", retail_sections=W._retail_sections(retail))

    def test_local_dropped_when_retail_bytes_match_but_relocs_differ(self):
        # Retail's 12 zero bytes are a vtable {RTTI*, 0, dtor*} (relocated at
        # +0 and +8); ours is a base list relocated at +0 only.  Equal bytes are
        # not evidence: the base list went with the weak RTTI.
        v = self._base_list_case([4, 12])
        self.assertEqual(v.removed.get(".sdata"), 16)
        self.assertTrue(any("@bases" in n for n in v.excluded))

    def test_local_kept_when_retail_bytes_and_relocs_match(self):
        v = self._base_list_case([4])
        self.assertEqual(v.removed.get(".sdata"), 4)
        self.assertFalse(any("@bases" in n for n in v.excluded))

    def test_string_only_an_excluded_symbol_references_is_stripped(self):
        obj = unit_object(self.d / "u.o")
        # This unit's own string (referenced by a kept global) stays.
        retail = build(self.d / "r.o", text=b"\x60\0\0\0" * 4 + b"\x4e\x80\x00\x20" * 4,
                       rodata=b"Unit\0\0\0\0", sdata=b"\0" * 4,
                       symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                                ("__dt__4BaseFv", ".text", 0x10, 0x10, WEAK, FUNC),
                                ("lbl_1", ".rodata", 0, 5, GLOBAL, OBJECT),
                                ("__RTTI__4Unit", ".sdata", 0, 4, GLOBAL, OBJECT)],
                       sdata_relocs=[(0, "lbl_1")])
        v = linked_view_for(obj, RANGES, {**self.OWN, "__RTTI__4Base": 0x80600004},
                            "this/Unit.cpp", retail_sections=W._retail_sections(retail))
        self.assertEqual(v.removed.get(".sdata"), 4)
        self.assertEqual(v.removed.get(".rodata"), 8)  # "Base" + its padding
        self.assertFalse(check_data_sections(retail, obj).ok)
        self.assertTrue(check_data_sections(retail, v.path).ok)

    def test_string_still_used_by_kept_data_is_not_stripped(self):
        obj = build(self.d / "u.o", text=b"\x60\0\0\0" * 4, rodata=b"Base\0\0\0\0",
                    sdata=b"\0" * 8,
                    symbols=[("f", ".text", 0, 0x10, GLOBAL, FUNC),
                             ("@2", ".rodata", 0, 5, LOCAL, OBJECT),
                             ("keep", ".sdata", 0, 4, GLOBAL, OBJECT),
                             ("__RTTI__4Base", ".sdata", 4, 4, WEAK, OBJECT)],
                    sdata_relocs=[(0, "@2"), (4, "@2")])
        v = self.view(obj, {"__RTTI__4Base": 0x80600004})
        self.assertEqual(v.removed.get(".sdata"), 4)
        self.assertNotIn(".rodata", v.removed)


    def test_retail_link_tail_padding(self):
        def obj(name, rodata):
            return build(self.d / name, text=b"\x60\0\0\0", rodata=rodata, sdata=b"",
                         symbols=[("f", ".text", 0, 4, GLOBAL, FUNC)], sdata_relocs=[])
        retail = obj("r.o", b"Unit\0\0\0\0")
        self.assertTrue(check_data_sections(retail, obj("d.o", b"Unit\0")).ok)
        # Non-zero tail bytes are data, not padding.
        self.assertFalse(check_data_sections(obj("r2.o", b"Unit\0\0\0\1"), obj("d2.o", b"Unit\0")).ok)


if __name__ == "__main__":
    unittest.main()


class KeepAlignmentTest(unittest.TestCase):
    """Dropping an object must leave the next one at its own alignment."""

    def fake(self, aligns):
        import struct
        import types
        # symbol tuples: (name, value, size, info, other, shndx); section 1 = .rodata
        syms = [(0, 0, 0, 0, 0, 0),
                (0, 0x0, 0xB, 1, 0, 1),    # kept name string
                (0, 0xC, 0xB, 1, 0, 1),    # dropped
                (0, 0x18, 0x10, 1, 0, 1)]  # string table
        comment = bytearray(b"CodeWarrior".ljust(0x2C, b"\0"))
        comment += bytes(8)
        for a in aligns:
            comment += struct.pack(">I", a) + bytes(4)
        return types.SimpleNamespace(names=["", ".rodata", ".comment"], syms=syms, shnum=3,
                                     contents=[b"", b"", bytes(comment)])

    def test_tail_of_dropped_range_becomes_padding(self):
        ranges, zero = W._keep_alignment(self.fake([4, 4, 8]), {1: [(0xC, 0x18)]})
        # 0x18 would land on 0xC; an 8-aligned object needs 0x10, so 4 bytes stay.
        self.assertEqual(ranges[1], [(0xC, 0x14)])
        self.assertEqual(zero[1], [(0x14, 0x18)])

    def test_leading_padding_of_dropped_object_goes_with_it(self):
        # 0xB-byte kept string, 1 zero pad byte, dropped 8-aligned object at
        # 0xC..0x18, then a 4-aligned string table: mwld packs the table at 0xC.
        f = self.fake([4, 8, 4])
        f.contents[1] = bytes(0x28)
        ranges, zero = W._keep_alignment(f, {1: [(0xC, 0x18)]})
        self.assertEqual(ranges[1], [(0xB, 0x17)])
        self.assertEqual(zero[1], [(0x17, 0x18)])

    def test_already_aligned_object_is_untouched(self):
        ranges, zero = W._keep_alignment(self.fake([4, 4, 4]), {1: [(0xC, 0x18)]})
        self.assertEqual(ranges[1], [(0xC, 0x18)])
        self.assertEqual(zero, {})


class RepackTest(unittest.TestCase):
    """Every object behind a cut is placed at its own alignment, as mwld does."""

    def fake(self, objs, size, typ=OBJECT):
        """objs: (offset, size, alignment); section 1 = .rodata."""
        import types
        syms = [(0, 0, 0, 0, 0, 0)] + [(0, a, n, typ, 0, 1) for a, n, _ in objs]
        comment = b"CodeWarrior".ljust(0x2C, b"\0") + bytes(8)
        comment += b"".join(struct.pack(">I", al) + bytes(4) for *_, al in objs)
        contents = bytearray(size)
        for a, n, _ in objs:
            contents[a:a + n] = b"\xAA" * n
        return types.SimpleNamespace(names=["", ".rodata", ".comment"], syms=syms, shnum=3,
                                     sh=[(0, 0), (0, 1), (0, 1)],
                                     contents=[b"", bytes(contents), comment])

    def test_padding_no_longer_needed_is_removed(self):
        # A 4-byte cut at 0x0: the object at 0x4 moves to 0x0 and the 8-aligned one at 0x20
        # (4 bytes of padding in front) then packs at 0x18, not 0x1C.
        f = self.fake([(0x0, 4, 4), (0x4, 0x18, 4), (0x20, 8, 8)], 0x28)
        cuts, inserts = W._repack(f, {1: [(0x0, 0x4)]})
        self.assertEqual(cuts[1], [(0x0, 0x4), (0x1C, 0x20)])
        self.assertEqual(inserts, {})

    def test_padding_newly_needed_is_inserted(self):
        # The same cut with the 8-aligned object directly behind: it needs 4 new bytes, and the
        # object after it moves along.
        f = self.fake([(0x0, 4, 4), (0x4, 0x14, 4), (0x18, 8, 8), (0x20, 8, 8)], 0x28)
        cuts, inserts = W._repack(f, {1: [(0x0, 0x4)]})
        self.assertEqual(cuts[1], [(0x0, 0x4)])
        self.assertEqual(inserts, {1: [(0x18, 4)]})
        m = W._mapper(cuts[1], inserts[1])
        self.assertEqual([m(o) for o in (0x4, 0x18, 0x20, 0x28)], [0x0, 0x18, 0x20, 0x28])

    def test_nonzero_gap_is_not_removed(self):
        f = self.fake([(0x0, 4, 4), (0x4, 0x18, 4), (0x20, 8, 8)], 0x28)
        raw = bytearray(f.contents[1])
        raw[0x1C:0x20] = b"data"
        f.contents[1] = bytes(raw)
        cuts, inserts = W._repack(f, {1: [(0x0, 0x4)]})
        self.assertEqual(cuts[1], [(0x0, 0x4)])
        self.assertEqual(inserts, {1: [(0x20, 4)]})

    def test_padding_left_for_an_outdated_shift_is_removed(self):
        # The second cut kept 4 bytes at 0x2C because the first one shifted 0x30 by 4.  Packing the
        # object at 0x18 takes that shift back, so the kept bytes are not padding any more.
        f = self.fake([(0x0, 4, 4), (0x4, 0x10, 4), (0x18, 8, 8), (0x20, 0x10, 8), (0x30, 8, 8)], 0x38)
        cuts, inserts = W._repack(f, {1: [(0x0, 0x4), (0x20, 0x2C)]}, {1: [(0x2C, 0x30)]})
        self.assertEqual(cuts[1], [(0x0, 0x4), (0x14, 0x18), (0x20, 0x30)])
        self.assertEqual(inserts, {})

    def test_aligned_cut_changes_nothing(self):
        f = self.fake([(0x0, 8, 8), (0x8, 8, 8), (0x10, 8, 8)], 0x18)
        self.assertEqual(W._repack(f, {1: [(0x0, 0x8)]}), ({1: [(0x0, 0x8)]}, {}))
