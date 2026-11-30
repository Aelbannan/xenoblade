"""Unit tests for tools/coop/rename_from_jp.py."""
from __future__ import annotations

import json
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import mock

from tools.coop import faithful
from tools.coop import rename_from_jp as rfj


def _sym(name: str, sec: str, addr: int, size: int | None = 4, extra: str = "") -> rfj.SymbolEntry:
    parts = ["// type:object"]
    if size is not None:
        parts.append(f"size:0x{size:X}")
    if extra:
        parts.append(extra)
    return rfj.SymbolEntry(
        name=name,
        section=sec,
        addr=addr,
        size=size,
        flags=" ".join(parts),
        line_no=1,
    )


def _write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def _build_fixture(root: Path) -> None:
    """Create a realistic miniature US/EU/JP repo fixture in *root*."""
    _write(
        root / "config" / "us" / "splits.txt",
        "Sections:\n"
        "\t.rodata type:rodata align:32\n"
        "\t.data type:data align:16\n"
        "\t.bss type:bss align:32\n"
        "\t.sdata type:data align:16\n"
        "\n"
        "CriWare/src/mod.c:\n"
        "\t.rodata start:0x80500000 end:0x80500030\n"
        "\t.data start:0x80520000 end:0x80520040\n"
        "\t.bss start:0x805E0000 end:0x805E0020\n"
        "\n"
        "kyoshin/Foo.cpp:\n"
        "\t.data start:0x80521000 end:0x80521040\n"
        "\t.sdata start:0x80661000 end:0x80661020\n"
        "\n"
        "kyoshin/Collide.cpp:\n"
        "\t.bss start:0x805E1000 end:0x805E1020\n",
    )
    _write(
        root / "config" / "jp" / "splits.txt",
        "Sections:\n"
        "\t.rodata type:rodata align:32\n"
        "\t.data type:data align:16\n"
        "\t.bss type:bss align:32\n"
        "\t.sdata type:data align:16\n"
        "\n"
        "CriWare/src/mod.c:\n"
        "\t.rodata start:0x804F0000 end:0x804F0030\n"
        "\t.data start:0x80524000 end:0x80524040\n"
        "\t.bss start:0x805E4000 end:0x805E4020\n"
        "\n"
        "kyoshin/Foo.cpp:\n"
        "\t.data start:0x80525000 end:0x80525040\n"
        "\t.sdata start:0x80664000 end:0x80664020\n"
        "\n"
        "kyoshin/Collide.cpp:\n"
        "\t.bss start:0x805E5000 end:0x805E5020\n",
    )

    _write(
        root / "config" / "us" / "symbols.txt",
        # CriWare/src/mod.c .rodata (c: string, a: unblocked c_ident)
        "lbl_eu_80500000 = .rodata:0x80500000; // type:object size:0x10 data:string\n"
        "lbl_eu_80500010 = .rodata:0x80500010; // type:object size:0x4\n"
        # CriWare/src/mod.c .data (a: c_ident, a: blocked by code collision)
        "lbl_eu_80520000 = .data:0x80520000; // type:object size:0x20\n"
        "lbl_eu_80520020 = .data:0x80520020; // type:object size:0x4\n"
        # CriWare/src/mod.c .bss (anchor + a: c_ident + a: blocked by guard file + anchor)
        "mod_anchor_a = .bss:0x805E0000; // type:object size:0x4\n"
        "lbl_eu_805E0004 = .bss:0x805E0004; // type:object size:0x4\n"
        "lbl_eu_805E0008 = .bss:0x805E0008; // type:object size:0x4\n"
        "mod_anchor_b = .bss:0x805E000C; // type:object size:0x4\n"
        # kyoshin/Foo.cpp .data (b: vtable + b: hierarchy)
        "lbl_eu_80521000 = .data:0x80521000; // type:object size:0x24\n"
        "lbl_eu_80521024 = .data:0x80521024; // type:object size:0x10\n"
        # kyoshin/Foo.cpp .sdata (b: RTTI + b: mangled static)
        "lbl_eu_80661000 = .sdata:0x80661000; // type:object size:0x8\n"
        "lbl_eu_80661008 = .sdata:0x80661008; // type:object size:0x4\n"
        # kyoshin/Collide.cpp .bss (already_in_us + duplicate_jp_target)
        "existing_us_sym = .bss:0x805E1000; // type:object size:0x4\n"
        "lbl_eu_805E1004 = .bss:0x805E1004; // type:object size:0x4\n"
        "lbl_eu_805E1008 = .bss:0x805E1008; // type:object size:0x4\n"
        "lbl_eu_805E100C = .bss:0x805E100C; // type:object size:0x4\n",
    )

    # EU has the same addresses, plus an EU-only collision on mod_build to verify safe skip.
    _write(
        root / "config" / "eu" / "symbols.txt",
        "lbl_eu_80500000 = .rodata:0x80500000; // type:object size:0x10 data:string\n"
        "lbl_eu_80500010 = .rodata:0x80500010; // type:object size:0x4\n"
        "mod_build = .rodata:0x80509999; // type:object size:0x4\n"
        "lbl_eu_80520000 = .data:0x80520000; // type:object size:0x20\n"
        "lbl_eu_80520020 = .data:0x80520020; // type:object size:0x4\n"
        "mod_anchor_a = .bss:0x805E0000; // type:object size:0x4\n"
        "lbl_eu_805E0004 = .bss:0x805E0004; // type:object size:0x4\n"
        "lbl_eu_805E0008 = .bss:0x805E0008; // type:object size:0x4\n"
        "mod_anchor_b = .bss:0x805E000C; // type:object size:0x4\n"
        "lbl_eu_80521000 = .data:0x80521000; // type:object size:0x24\n"
        "lbl_eu_80521024 = .data:0x80521024; // type:object size:0x10\n"
        "lbl_eu_80661000 = .sdata:0x80661000; // type:object size:0x8\n"
        "lbl_eu_80661008 = .sdata:0x80661008; // type:object size:0x4\n"
        "existing_us_sym = .bss:0x805E1000; // type:object size:0x4\n"
        "lbl_eu_805E1004 = .bss:0x805E1004; // type:object size:0x4\n"
        "lbl_eu_805E1008 = .bss:0x805E1008; // type:object size:0x4\n"
        "lbl_eu_805E100C = .bss:0x805E100C; // type:object size:0x4\n",
    )

    _write(
        root / "config" / "jp" / "symbols.txt",
        # CriWare/src/mod.c .rodata
        "mod_ver_str = .rodata:0x804F0000; // type:object size:0x10 scope:local data:string\n"
        "mod_build = .rodata:0x804F0010; // type:object size:0x4 scope:global\n"
        # CriWare/src/mod.c .data
        "mod_vtbl = .data:0x80524000; // type:object size:0x20 scope:global\n"
        "busy_local = .data:0x80524020; // type:object size:0x4 scope:global\n"
        # CriWare/src/mod.c .bss
        "mod_anchor_a = .bss:0x805E4000; // type:object size:0x4 scope:global\n"
        "mod_cb = .bss:0x805E4004; // type:object size:0x4 scope:global\n"
        "mod_guarded = .bss:0x805E4008; // type:object size:0x4 scope:global\n"
        "mod_anchor_b = .bss:0x805E400C; // type:object size:0x4 scope:global\n"
        # kyoshin/Foo.cpp .data
        "__vt__3Foo = .data:0x80525000; // type:object size:0x24 scope:global\n"
        "Foo_hierarchy = .data:0x80525024; // type:object size:0x10 scope:local\n"
        # kyoshin/Foo.cpp .sdata
        "__RTTI__3Foo = .sdata:0x80664000; // type:object size:0x8 scope:weak\n"
        "spInstance__3Foo = .sdata:0x80664008; // type:object size:0x4 scope:global\n"
        # kyoshin/Collide.cpp .bss
        "existing_us_sym = .bss:0x805E5000; // type:object size:0x4 scope:global\n"
        "existing_us_sym = .bss:0x805E5004; // type:object size:0x4 scope:local\n"
        "dup_name = .bss:0x805E5008; // type:object size:0x4 scope:local\n"
        "dup_name = .bss:0x805E500C; // type:object size:0x4 scope:local\n",
    )

    _write(
        root / "objdiff.json",
        json.dumps(
            {
                "units": [
                    {"name": "main/CriWare/src/mod", "metadata": {"source_path": "libs/CriWare/src/mod.c"}},
                    {"name": "main/kyoshin/Foo", "metadata": {"source_path": "src/kyoshin/Foo.cpp"}},
                ]
            }
        ),
    )

    _write(
        root / "libs" / "CriWare" / "src" / "mod.c",
        "/* Note: mod_cb and lbl_eu_80520000 in comment stay intact */\n"
        "const char* msg = \"lbl_eu_80520000\";\n"
        "extern const char lbl_eu_80500000[16];\n"
        "extern const int lbl_eu_80500010;\n"
        "void* lbl_eu_80520000[8];\n"
        "int lbl_eu_80520020;\n"
        "int busy_local;\n"
        "void (*lbl_eu_805E0004)(void);\n"
        "int lbl_eu_805E0008;\n"
        "void* use_mod(void) {\n"
        "    if (lbl_eu_805E0004) lbl_eu_805E0004();\n"
        "    return lbl_eu_80520000 + lbl_eu_80500010 + lbl_eu_80520020 + busy_local;\n"
        "}\n",
    )
    _write(
        root / "src" / "kyoshin" / "Foo.cpp",
        "extern void* lbl_eu_80521000[];\n"
        "extern void* lbl_eu_80521024[];\n"
        "extern void* lbl_eu_80661000[];\n"
        "extern void* lbl_eu_80661008;\n"
        "void* get_foo() { return lbl_eu_80521000[0] ? lbl_eu_80661008 : lbl_eu_80661000[0]; }\n",
    )
    _write(
        root / "tools" / "postprocess_reloc_names.py",
        "UNIT_RULES = {'mod.o': [('lbl_eu_805E0008', 'something')]}\n",
    )


class AlignmentTests(unittest.TestCase):
    def test_same_len_exact_and_string_tolerance(self) -> None:
        u = [
            _sym("lbl_eu_80500000", ".rodata", 0x80500000, 0xD, "data:string"),
            _sym("lbl_eu_80500010", ".rodata", 0x80500010, 0x20),
        ]
        j = [
            _sym("Foo_typestr", ".rodata", 0x804F0000, 0x10, "data:string"),
            _sym("sinTable", ".rodata", 0x804F0010, 0x20),
        ]
        pairs = rfj.align_slice(u, j, (0x80500000, 0x80500030), (0x804F0000, 0x804F0030))
        self.assertEqual([(a.name, b.name, m) for a, b, m in pairs], [("lbl_eu_80500010", "sinTable", "same_len")])

    def test_same_len_single_symbol_requires_relative_offset(self) -> None:
        u = [_sym("lbl_eu_80500004", ".data", 0x80500004, 0x10)]
        j = [_sym("real_tbl", ".data", 0x804F0000, 0x10)]
        self.assertEqual(rfj.align_slice(u, j, (0x80500000, 0x80500020), (0x804F0000, 0x804F0020)), [])
        j_ok = [_sym("real_tbl", ".data", 0x804F0004, 0x10)]
        pairs = rfj.align_slice(u, j_ok, (0x80500000, 0x80500020), (0x804F0000, 0x804F0020))
        self.assertEqual([(a.name, b.name) for a, b, _ in pairs], [("lbl_eu_80500004", "real_tbl")])

    def test_same_len_rejects_non_string_size_mismatch(self) -> None:
        u = [_sym("lbl_eu_80520000", ".data", 0x80520000, 0x10), _sym("lbl_eu_80520010", ".data", 0x80520010, 0x20)]
        j = [_sym("a", ".data", 0x80524000, 0x18), _sym("b", ".data", 0x80524018, 0x20)]
        self.assertEqual(rfj.align_slice(u, j, (0x80520000, 0x80520030), (0x80524000, 0x80524038)), [])

    def test_inverted_anchors_rejected(self) -> None:
        u = [
            _sym("anchor_a", ".bss", 0x805E0000, 4),
            _sym("lbl_eu_805E0004", ".bss", 0x805E0004, 4),
            _sym("anchor_b", ".bss", 0x805E0008, 4),
        ]
        j = [
            _sym("anchor_b", ".bss", 0x805E4000, 4),
            _sym("real_x", ".bss", 0x805E4004, 4),
            _sym("anchor_a", ".bss", 0x805E4008, 4),
        ]
        self.assertEqual(rfj.align_slice(u, j, (0x805E0000, 0x805E000C), (0x805E4000, 0x805E400C)), [])

    def test_anchor_between_and_adjacent_prefix(self) -> None:
        u = [
            _sym("lbl_eu_80518840", ".rodata", 0x80518840, 0x4),
            _sym("@stringBase0", ".rodata", 0x80518844, 0x214, "data:string_table"),
        ]
        j = [
            _sym("lbl_8051BE50", ".rodata", 0x8051BE50, 0x30),
            _sym("mfci_build", ".rodata", 0x8051BE80, 0x4),
            _sym("@stringBase0", ".rodata", 0x8051BE84, 0x214, "data:string_table"),
        ]
        pairs = rfj.align_slice(u, j, (0x80518840, 0x80518A58), (0x8051BE50, 0x8051C098))
        self.assertEqual(
            [(a.name, b.name, m) for a, b, m in pairs],
            [("lbl_eu_80518840", "mfci_build", "anchor_adjacent_prefix")],
        )

    def test_unique_subslice_accepts_unique_boundary_and_rejects_ambiguous(self) -> None:
        # Unique end-anchored subslice
        u = [_sym("lbl_eu_80519744", ".rodata", 0x80519744, 0x4), _sym("lbl_eu_80519748", ".rodata", 0x80519748, 0x8)]
        j = [
            _sym("lbl_8051CD48", ".rodata", 0x8051CD48, 0x3C),
            _sym("adxwiisdk_build", ".rodata", 0x8051CD84, 0x4),
            _sym("lbl_8051CD88", ".rodata", 0x8051CD88, 0x8),
        ]
        pairs = rfj.align_slice(u, j, (0x80519744, 0x80519750), (0x8051CD48, 0x8051CD90))
        self.assertEqual(pairs[0][1].name, "adxwiisdk_build")
        self.assertEqual(pairs[0][2], "unique_subslice_u_in_j")

        # Ambiguous: two shifts match [0x10, 0x10] inside [0x10, 0x10, 0x10]
        u_amb = [_sym("lbl_eu_80520000", ".data", 0x80520000, 0x10), _sym("lbl_eu_80520010", ".data", 0x80520010, 0x10)]
        j_amb = [
            _sym("a", ".data", 0x80524000, 0x10),
            _sym("b", ".data", 0x80524010, 0x10),
            _sym("c", ".data", 0x80524020, 0x10),
        ]
        self.assertEqual(rfj.align_slice(u_amb, j_amb, (0x80520000, 0x80520020), (0x80524000, 0x80524030)), [])

        # Non-boundary mid-shift rejected even when unique
        u_mid = [_sym("lbl_eu_80520000", ".data", 0x80520000, 0x14), _sym("lbl_eu_80520014", ".data", 0x80520014, 0x18)]
        j_mid = [
            _sym("lead", ".data", 0x80524000, 0x4),
            _sym("mid_a", ".data", 0x80524004, 0x14),
            _sym("mid_b", ".data", 0x80524018, 0x18),
            _sym("tail", ".data", 0x80524030, 0x4),
        ]
        self.assertEqual(rfj.align_slice(u_mid, j_mid, (0x80520000, 0x8052002C), (0x80524000, 0x80524034)), [])


class ClassificationAndFilterTests(unittest.TestCase):
    def test_is_real_jp_name(self) -> None:
        for bad in (
            "lbl_80500000",
            "lbl_eu_80500000",
            "func_80039000",
            "fn_80039000",
            "@4183",
            "@stringBase0",
            "@etb_800067FC",
            "float_80665000",
            "double_80518A50",
            "jumptable_8052A0F8",
            "UnkClass_8045F564",
            "DefaultBlackColor_8066B550",
        ):
            self.assertFalse(rfj.is_real_jp_name(bad), bad)
        for good in (
            "mfci_vtbl",
            "__vt__9CProcRoot",
            "__RTTI__9CProcRoot",
            "spInstance__9CProcRoot",
            "bbFunc__Q34nw4r3g3d26@unnamed@g3d_calcview_cpp@",
            "texCoords$2359",
            "@GUARD@instance$5761",
            "@STRING@AcosRad__Q24nw4r4mathFf@0",
            "cf_CfObjectActor_typestr",
            "cf_CfObjectActor_hierarchy",
        ):
            self.assertTrue(rfj.is_real_jp_name(good), good)

    def test_classify_jp_symbol(self) -> None:
        self.assertEqual(rfj.classify_jp_symbol(_sym("mfci_vtbl", ".data", 0, 0x68)), ("a", "c_ident"))
        self.assertEqual(rfj.classify_jp_symbol(_sym("__vt__9CProcRoot", ".data", 0, 0x20)), ("b", "vtable"))
        self.assertEqual(rfj.classify_jp_symbol(_sym("__RTTI__9CProcRoot", ".sdata", 0, 8)), ("b", "rtti"))
        self.assertEqual(rfj.classify_jp_symbol(_sym("CProcRoot_hierarchy", ".data", 0, 0x10)), ("b", "rtti_hierarchy"))
        self.assertEqual(rfj.classify_jp_symbol(_sym("spInstance__9CProcRoot", ".sbss", 0, 4)), ("b", "mangled_cpp_data"))
        self.assertEqual(
            rfj.classify_jp_symbol(_sym("bbFunc__Q34nw4r3g3d26@unnamed@g3d_calcview_cpp@", ".rodata", 0, 0x20)),
            ("b", "mangled_cpp_data"),
        )
        self.assertEqual(rfj.classify_jp_symbol(_sym("texCoords$2359", ".bss", 0, 0x20)), ("b", "local_static"))
        self.assertEqual(rfj.classify_jp_symbol(_sym("@GUARD@instance$5761", ".sbss", 0, 1)), ("b", "local_static"))
        self.assertEqual(rfj.classify_jp_symbol(_sym("class", ".data", 0, 4)), ("b", "other_cpp"))
        self.assertEqual(
            rfj.classify_jp_symbol(_sym("cf_CfObjectActor_typestr", ".rodata", 0, 0x18, "data:string")),
            ("c", "rtti_typestr"),
        )
        self.assertEqual(
            rfj.classify_jp_symbol(_sym("mwsfd_ver_str", ".rodata", 0, 0x54, "data:string")),
            ("c", "string_pool"),
        )
        self.assertEqual(
            rfj.classify_jp_symbol(_sym("@STRING@AcosRad__Q24nw4r4mathFf@0", ".data", 0, 0x28, "data:string")),
            ("c", "string_pool"),
        )


class CodeReplaceTests(unittest.TestCase):
    def test_replace_skips_comments_strings_and_substrings(self) -> None:
        src = (
            "// lbl_eu_80520000 in line comment\n"
            "/* lbl_eu_80520000 in block comment */\n"
            'const char* s = "lbl_eu_80520000 \\"escaped\\"";\n'
            "int lbl_eu_80520000_suffix = 1;\n"
            "int lbl_eu_80520000 = 2;\n"
            "int y = lbl_eu_80520000 + lbl_eu_80520000_suffix;\n"
        )
        out, n = rfj.replace_identifiers_in_code(src, {"lbl_eu_80520000": "mod_vtbl"})
        self.assertEqual(n, 2)
        self.assertIn("// lbl_eu_80520000 in line comment", out)
        self.assertIn("/* lbl_eu_80520000 in block comment */", out)
        self.assertIn('"lbl_eu_80520000 \\"escaped\\""', out)
        self.assertIn("int lbl_eu_80520000_suffix = 1;", out)
        self.assertIn("int mod_vtbl = 2;", out)
        self.assertIn("int y = mod_vtbl + lbl_eu_80520000_suffix;", out)


class EndToEndFixtureTests(unittest.TestCase):
    def test_dry_run_plan_and_apply(self) -> None:
        with TemporaryDirectory() as td:
            root = Path(td).resolve()
            _build_fixture(root)

            us_before = (root / "config" / "us" / "symbols.txt").read_bytes()
            eu_before = (root / "config" / "eu" / "symbols.txt").read_bytes()
            jp_before = (root / "config" / "jp" / "symbols.txt").read_bytes()
            mod_before = (root / "libs" / "CriWare" / "src" / "mod.c").read_bytes()

            json_path = root / "out" / "plan.json"
            ren_path = root / "out" / "renames.txt"

            # 1. Dry-run CLI writes only --json and --rename-out, leaving repo files untouched.
            rc = rfj.main(["--root", str(root), "--json", str(json_path), "--rename-out", str(ren_path), "--quiet"])
            self.assertEqual(rc, 0)
            self.assertEqual((root / "config" / "us" / "symbols.txt").read_bytes(), us_before)
            self.assertEqual((root / "config" / "eu" / "symbols.txt").read_bytes(), eu_before)
            self.assertEqual((root / "config" / "jp" / "symbols.txt").read_bytes(), jp_before)
            self.assertEqual((root / "libs" / "CriWare" / "src" / "mod.c").read_bytes(), mod_before)

            plan = json.loads(json_path.read_text(encoding="utf-8"))
            s = plan["summary"]
            # 10 non-colliding candidates:
            #   a: mod_build (ok), mod_vtbl (ok), busy_local (blocked: code collision),
            #      mod_cb (ok), mod_guarded (blocked: guard file) => 5 (3 applicable, 2 blocked)
            #   b: __vt__3Foo, Foo_hierarchy, __RTTI__3Foo, spInstance__3Foo => 4
            #   c: mod_ver_str => 1
            # Rejected: existing_us_sym (1 already_in_us), dup_name (2 duplicate_jp_target)
            self.assertEqual(s["total_candidates"], 10)
            self.assertEqual(s["by_class"], {"a": 5, "b": 4, "c": 1})
            self.assertEqual(s["class_a_applicable"], 3)
            self.assertEqual(s["class_a_blocked"], 2)
            self.assertEqual(s["rejected"], {"already_in_us": 1, "duplicate_jp_target": 2})

            # Class (b) grouped by unit
            self.assertIn("kyoshin/Foo.cpp", plan["agent_task_candidates_by_unit"])
            self.assertEqual(plan["agent_task_candidates_by_unit"]["kyoshin/Foo.cpp"]["symbol_count"], 4)

            # Rename list contains only applicable class (a) renames
            self.assertEqual(
                set(ren_path.read_text(encoding="utf-8").splitlines()),
                {
                    "lbl_eu_80500010=mod_build",
                    "lbl_eu_80520000=mod_vtbl",
                    "lbl_eu_805E0004=mod_cb",
                },
            )

            # Verify faithful baseline matches faithful.count_smells on mod.c + Foo.cpp
            mod_hard, _ = faithful.count_smells((root / "libs" / "CriWare" / "src" / "mod.c").read_text(), root=root)
            foo_hard, _ = faithful.count_smells((root / "src" / "kyoshin" / "Foo.cpp").read_text(), root=root)
            self.assertEqual(s["faithful_label_baseline"], mod_hard["label"] + foo_hard["label"])

            # 2. Apply mode uses atomic_write_text & symbols_edit_lock, rewrites US/EU & class (a) source only.
            atomic_calls: list[Path] = []
            real_atomic = rfj.atomic_write_text

            def spy_atomic(path: Path, text: str, encoding: str = "utf-8") -> None:
                atomic_calls.append(Path(path))
                real_atomic(path, text, encoding=encoding)

            with mock.patch.object(rfj, "atomic_write_text", side_effect=spy_atomic):
                res = rfj.apply_plan(plan, root, rename_out=ren_path)

            self.assertEqual(res["applied_symbols"], 3)
            self.assertEqual(res["us_symbols_rewritten"], 3)
            # EU had a collision on mod_build, so only 2 EU symbols rewritten and 1 skipped.
            self.assertEqual(res["eu_symbols_rewritten"], 2)
            self.assertEqual(res["eu_skipped_collisions"], ["lbl_eu_80500010=mod_build"])
            self.assertEqual(res["source_files_rewritten"], 1)
            self.assertEqual(res["source_replacements"], 7)

            # JP symbols.txt must NEVER be modified.
            self.assertEqual((root / "config" / "jp" / "symbols.txt").read_bytes(), jp_before)
            # Lock file created in build/.symbols_edit.lock
            self.assertTrue((root / "build" / ".symbols_edit.lock").is_file())
            # Atomic helper used for symbols.txt and source files
            self.assertIn(root / "config" / "us" / "symbols.txt", atomic_calls)
            self.assertIn(root / "config" / "eu" / "symbols.txt", atomic_calls)
            self.assertIn(root / "libs" / "CriWare" / "src" / "mod.c", atomic_calls)

            us_after = (root / "config" / "us" / "symbols.txt").read_text(encoding="utf-8")
            self.assertIn("mod_build = .rodata:0x80500010;", us_after)
            self.assertIn("mod_vtbl = .data:0x80520000;", us_after)
            self.assertIn("mod_cb = .bss:0x805E0004;", us_after)
            # Blocked class (a), class (b), and class (c) must remain untouched in symbols.txt.
            self.assertIn("lbl_eu_80520020 = .data:0x80520020;", us_after)
            self.assertIn("lbl_eu_805E0008 = .bss:0x805E0008;", us_after)
            self.assertIn("lbl_eu_80521000 = .data:0x80521000;", us_after)
            self.assertIn("lbl_eu_80500000 = .rodata:0x80500000;", us_after)

            eu_after = (root / "config" / "eu" / "symbols.txt").read_text(encoding="utf-8")
            self.assertIn("lbl_eu_80500010 = .rodata:0x80500010;", eu_after)
            self.assertIn("mod_vtbl = .data:0x80520000;", eu_after)
            self.assertIn("mod_cb = .bss:0x805E0004;", eu_after)

            mod_after = (root / "libs" / "CriWare" / "src" / "mod.c").read_text(encoding="utf-8")
            self.assertIn("/* Note: mod_cb and lbl_eu_80520000 in comment stay intact */", mod_after)
            self.assertIn('const char* msg = "lbl_eu_80520000";', mod_after)
            self.assertIn("void* mod_vtbl[8];", mod_after)
            self.assertIn("void (*mod_cb)(void);", mod_after)
            self.assertIn("extern const int mod_build;", mod_after)
            # Blocked symbols untouched in source.
            self.assertIn("int lbl_eu_80520020;", mod_after)
            self.assertIn("int lbl_eu_805E0008;", mod_after)

            # Faithful label count in mod.c dropped by exactly 7 (the 7 code replacements; string literal preserved).
            mod_hard_after, _ = faithful.count_smells(mod_after, root=root)
            self.assertEqual(mod_hard["label"] - mod_hard_after["label"], 7)


if __name__ == "__main__":
    unittest.main()
