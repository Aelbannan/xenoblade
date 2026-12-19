"""Unit tests for the sdata2 literal pipeline's pure value layer."""
from __future__ import annotations

import importlib.util
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[3]
TOOL = ROOT / "tools" / "coop" / "faithful" / "float_literals.py"

_spec = importlib.util.spec_from_file_location("xb_float_literals", TOOL)
fl = importlib.util.module_from_spec(_spec)
sys.modules[_spec.name] = fl
_spec.loader.exec_module(fl)


def f32_bits(value: float) -> int:
    return struct.unpack(">I", struct.pack(">f", value))[0]


def f64_bits(value: float) -> int:
    return struct.unpack(">Q", struct.pack(">d", value))[0]


class ClassificationTests(unittest.TestCase):
    def test_plain_float_and_double(self) -> None:
        half = fl.classify(f32_bits(0.5), 4, "float")
        self.assertEqual(half.kind, fl.KIND_FLOAT)
        self.assertEqual(half.spelling, "0.5f")
        self.assertTrue(half.replaceable)

        three = fl.classify(f64_bits(3.0), 8, "double")
        self.assertEqual(three.kind, fl.KIND_DOUBLE)
        self.assertEqual(three.spelling, "3.0")
        self.assertTrue(three.replaceable)

    def test_shared_zero_and_one(self) -> None:
        for bits, size, kind in (
            (0x00000000, 4, "float"),
            (0x3F800000, 4, "float"),
            (0x0000000000000000, 8, "double"),
            (0x3FF0000000000000, 8, "double"),
        ):
            with self.subTest(bits=bits):
                value = fl.classify(bits, size, kind)
                self.assertEqual(value.kind, fl.KIND_SHARED)
                self.assertFalse(value.replaceable)
                self.assertIn("0.0/1.0", value.reason)

    def test_magic_doubles_are_not_literals(self) -> None:
        for bits in (0x4330000080000000, 0x4330000000000000):
            with self.subTest(bits=hex(bits)):
                value = fl.classify(bits, 8, "double")
                self.assertEqual(value.kind, fl.KIND_MAGIC)
                self.assertIsNone(value.spelling)
                self.assertIn("cast", value.reason)

    def test_nan_and_inf_stay_named(self) -> None:
        for bits, size, kind in (
            (0x7FC00000, 4, "float"),
            (0xFF800000, 4, "float"),
            (0x7FF8000000000000, 8, "double"),
            (0x7FF0000000000000, 8, "double"),
        ):
            with self.subTest(bits=hex(bits)):
                value = fl.classify(bits, size, kind)
                self.assertEqual(value.kind, fl.KIND_NONFINITE)
                self.assertFalse(value.replaceable)

    def test_unsupported_metadata(self) -> None:
        self.assertEqual(fl.classify(0x3F800000, 4, "string").kind, fl.KIND_UNSUPPORTED)
        self.assertEqual(fl.classify(0, 2, "float").kind, fl.KIND_UNSUPPORTED)


class LiteralSpellingTests(unittest.TestCase):
    def test_shortest_float_round_trips(self) -> None:
        cases = {
            0x3DCCCCCD: "0.1f",
            0x4048F5C3: "3.14f",
            0x3E8F5C29: "0.28f",
            0x80000000: "-0.0f",
            0x3F000000: "0.5f",
            0x42C80000: "100.0f",
        }
        for bits, spelling in cases.items():
            with self.subTest(bits=hex(bits)):
                got = fl.float_spelling(bits)
                self.assertEqual(got, spelling)
                self.assertEqual(f32_bits(float(got[:-1])), bits)

    def test_shortest_double_round_trips(self) -> None:
        for value in (0.5, 3.0, 3.6, 4503599627370496.0, 1e-7):
            with self.subTest(value=value):
                bits = f64_bits(value)
                got = fl.double_spelling(bits)
                self.assertEqual(f64_bits(float(got)), bits)
                self.assertFalse(got.endswith("f"))

    def test_integer_values_get_a_decimal_point(self) -> None:
        self.assertEqual(fl.float_spelling(f32_bits(10.0)), "10.0f")
        self.assertEqual(fl.double_spelling(f64_bits(10.0)), "10.0")


class WriteScopeTests(unittest.TestCase):
    def test_writable_paths_only_source_and_own_header(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td).resolve()
            src = root / "Unit.cpp"
            hdr = root / "Unit.hpp"
            other = root / "Other.cpp"
            for path in (src, hdr, other):
                path.write_text("")
            unit = SimpleNamespace(name="main/Unit", source_path=src, target_path=root / "Unit.o")
            with patch.object(fl, "ROOT", root), \
                 patch.object(fl, "header_index", return_value={"Unit": [hdr]}), \
                 patch.object(fl, "pick_header", return_value=hdr):
                paths = fl.writable_paths(unit)
            self.assertEqual(set(paths), {src, hdr})
            self.assertNotIn(other, paths)

    def test_foreign_path_is_rejected(self) -> None:
        src = Path("/repo/Unit.cpp")
        foreign = Path("/repo/CfCam.cpp")
        with self.assertRaisesRegex(ValueError, "outside the --unit scope"):
            fl.assert_writable([foreign], [src])

    def test_dry_run_never_calls_atomic_write(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td).resolve()
            src = root / "Unit.cpp"
            src.write_text("extern const f32 lbl_eu_11111111;\nvoid f() { (void)lbl_eu_11111111; }\n")
            unit = SimpleNamespace(name="main/Unit", source_path=src,
                                   target_path=root / "retail.o")
            value = fl.LabelValue(fl.KIND_FLOAT, f32_bits(0.5), 4, "0.5f", 0.5, ".sdata2")
            with patch.object(fl, "ROOT", root), \
                 patch.object(fl, "load_config", return_value=SimpleNamespace(region="us")), \
                 patch.object(fl, "Project", return_value=SimpleNamespace(resolve_unit=lambda _u: unit)), \
                 patch.object(fl, "header_index", return_value={}), \
                 patch.object(fl, "read_values", return_value={"lbl_eu_11111111": value}), \
                 patch.object(fl, "find_other_users", return_value=set()), \
                 patch.object(fl, "atomic_write_text", side_effect=AssertionError("dry-run wrote")):
                self.assertEqual(fl.main(["--unit", "main/Unit", "--dry-run"]), 0)


class DeclarationRemovalTests(unittest.TestCase):
    def test_only_sdata2_externs_with_no_remaining_refs_are_removed(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            src = Path(td) / "Unit.cpp"
            src.write_text(
                "extern char lbl_eu_80527154[];\n"
                "extern const f32 lbl_eu_DEADBEEF;\n"
                "extern const f32 lbl_eu_CAFEBABE;\n"
                "float f() { return lbl_eu_DEADBEEF + lbl_eu_CAFEBABE; }\n"
            )
            values = {
                "lbl_eu_80527154": fl.LabelValue(fl.KIND_UNSUPPORTED, 0, 0xC, section=".data"),
                "lbl_eu_DEADBEEF": fl.LabelValue(
                    fl.KIND_FLOAT, f32_bits(1.5), 4, "1.5f", 1.5, ".sdata2"),
                "lbl_eu_CAFEBABE": fl.LabelValue(
                    fl.KIND_SHARED, f32_bits(0.0), 4, section=".sdata2"),
            }
            scan = fl.scan_source([src], values, ["f"], set())
            decls = {e.label for e in scan.edits if e.kind == "decl"}
            self.assertNotIn("lbl_eu_80527154", decls)  # not .sdata2
            self.assertNotIn("lbl_eu_CAFEBABE", decls)  # reference survives
            self.assertIn("lbl_eu_DEADBEEF", decls)     # converted, zero refs left


class ComparisonUseTests(unittest.TestCase):
    def test_equality_comparison_is_a_use(self) -> None:
        # `lbl == x` once matched DEFINITION_RE (`=`): the use was skipped
        # while its block-scope declaration was deleted, breaking the build.
        with tempfile.TemporaryDirectory() as td:
            src = Path(td) / "Unit.cpp"
            src.write_text(
                "bool f(float a) {\n"
                "    extern const float lbl_eu_DEADBEEF;\n"
                "    return lbl_eu_DEADBEEF == a;\n"
                "}\n"
            )
            values = {"lbl_eu_DEADBEEF": fl.LabelValue(
                fl.KIND_FLOAT, f32_bits(0.8), 4, "0.8f", 0.8, ".sdata2")}
            scan = fl.scan_source([src], values, ["f"], set())
            after = fl.render(scan.texts, scan.edits)[src]
            self.assertNotIn("lbl_eu_DEADBEEF", after)
            self.assertIn("return 0.8f == a;", after)


class PoolDefinitionTests(unittest.TestCase):
    def test_converted_pool_definition_is_deleted(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            src = Path(td) / "Unit.cpp"
            src.write_text(
                "struct Sdata2_Unit {\n    float a;\n};\n"
                "__declspec(section \".sdata2\") const Sdata2_Unit sdata2_Unit = { 0.5f };\n"
                "#define lbl_eu_11111111 sdata2_Unit.a\n"
                "float f() { return lbl_eu_11111111; }\n"
            )
            values = {"lbl_eu_11111111": fl.LabelValue(
                fl.KIND_FLOAT, f32_bits(0.5), 4, "0.5f", 0.5, ".sdata2")}
            scan = fl.scan_source([src], values, ["f"], set())
            defs = [e for e in scan.edits if e.kind == "defn"]
            self.assertTrue(defs)
            for edit in scan.edits:
                self.assertIsNotNone(edit.start)
                self.assertIsNotNone(edit.end)
                self.assertIsNotNone(edit.old)
            after = fl.render(scan.texts, scan.edits)[src]
            self.assertNotIn("lbl_eu_11111111", after)
            self.assertNotIn("sdata2_Unit", after)
            self.assertNotIn("Sdata2_Unit", after)
            self.assertIn("return 0.5f;", after)


class ExternCBlockTests(unittest.TestCase):
    @staticmethod
    def _scan(src: str, kinds: dict[str, str]) -> tuple[str, fl.ScanResult]:
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / "Unit.cpp"
            path.write_text(src)
            values = {
                name: fl.LabelValue(kind, 0x3F000000, 4, "0.5f", 0.5, ".sdata2")
                for name, kind in kinds.items()
            }
            scan = fl.scan_source([path], values, ["f"], set())
            return fl.render(scan.texts, scan.edits)[path], scan

    def test_one_line_extern_c_block_is_not_rewritten_into_a_literal(self) -> None:
        # Regression: EXTERN_DECL_RE cannot see past the `{`, so the label in
        # `extern "C" { extern const float lbl; }` used to become `0.5f`,
        # leaving invalid C++ (`extern const float 0.5f;`).
        after, scan = self._scan(
            'extern "C" { extern const float lbl_eu_8066AAC0; }\n'
            "float f() { return lbl_eu_8066AAC0; }\n",
            {"lbl_eu_8066AAC0": fl.KIND_FLOAT},
        )
        self.assertEqual(after, "float f() { return 0.5f; }\n")
        self.assertEqual([e.kind for e in scan.edits], ["literal", "decl"])

    def test_linkage_blocks_drop_definitions_and_keep_foreign_declarations(self) -> None:
        after, _scan = self._scan(
            'extern "C" {\nextern const float lbl_eu_8066AAC4;\n}\n'
            'extern "C" { void keep(); extern const float lbl_eu_8066AAC8; }\n'
            'extern "C" { const float lbl_eu_8066AAD0 = 1.5f; }\n'
            "float f() { return lbl_eu_8066AAC4 + lbl_eu_8066AAC8 + lbl_eu_8066AAD0; }\n",
            {n: fl.KIND_FLOAT for n in
             ("lbl_eu_8066AAC4", "lbl_eu_8066AAC8", "lbl_eu_8066AAD0")},
        )
        self.assertNotIn("extern \"C\" { }", after)
        self.assertNotIn("float 0.5f", after)
        self.assertIn('extern "C" { void keep(); }', after)
        self.assertIn("const float lbl_eu_8066AAD0 = 1.5f;", after)
        self.assertIn("return 0.5f + 0.5f + 0.5f;", after)

    def test_one_line_block_with_two_labels_is_removed_once(self) -> None:
        after, scan = self._scan(
            'extern "C" { extern const float lbl_eu_8066AAE0; '
            'extern const float lbl_eu_8066AAE4; }\n'
            "float f() { return lbl_eu_8066AAE0 + lbl_eu_8066AAE4; }\n",
            {n: fl.KIND_FLOAT for n in ("lbl_eu_8066AAE0", "lbl_eu_8066AAE4")},
        )
        self.assertEqual(after, "float f() { return 0.5f + 0.5f; }\n")
        self.assertEqual(sum(1 for e in scan.edits if e.kind == "decl"), 1)

    def test_non_replaceable_linkage_declaration_survives(self) -> None:
        after, scan = self._scan(
            'extern "C" { extern const float lbl_eu_8066AAD8; }\n'
            "float f() { return lbl_eu_8066AAD8; }\n",
            {"lbl_eu_8066AAD8": fl.KIND_SHARED},
        )
        self.assertIn('extern "C" { extern const float lbl_eu_8066AAD8; }', after)
        self.assertEqual([e.kind for e in scan.edits], [])


if __name__ == "__main__":
    unittest.main()


class SlotGateAndRevertTests(unittest.TestCase):
    """FLDIAG: retail-slot gate, whole-label reverts, attribution."""

    def _edit(self, label, kind, fns=()):
        return fl.Edit(Path("x.cpp"), 0, 0, "", "", label, kind, tuple(fns))

    def test_label_group_takes_whole_label_and_pool(self) -> None:
        edits = [self._edit("lbl_a", "literal", ["f"]), self._edit("lbl_a", "decl"),
                 self._edit("lbl_b", "literal", ["g"]), self._edit("lbl_c", "defn")]
        self.assertEqual(fl._label_group(edits, {"lbl_a"}), {0, 1})
        edits.append(self._edit("lbl_a", "defn"))
        self.assertEqual(fl._label_group(edits, {"lbl_a"}), {0, 1, 4})

    def test_pick_reverts_attributed_and_unattributed(self) -> None:
        edits = [self._edit("lbl_lo", "literal", ["f"]), self._edit("lbl_hi", "literal", ["g"]),
                 self._edit("lbl_hi", "decl")]
        offs = {"lbl_lo": (0x0, 4), "lbl_hi": (0x10, 4)}
        self.assertEqual(fl.pick_reverts(["f"], edits, offs), {0})
        # Nothing attributable: drop only the highest-offset label, never everything.
        self.assertEqual(fl.pick_reverts(["unrelated"], edits, offs), {1, 2})

    def test_misplaced_labels_requires_compiler_symbol_at_retail_slot(self) -> None:
        retail = struct.pack(">ff", 0.5, 2.0)
        offs = {"lbl_ok": (0, 4), "lbl_moved": (4, 4)}
        slots = {0: (4, "@12"), 8: (4, "@13")}
        decomp = struct.pack(">fff", 0.5, 1.0, 2.0)
        with patch.object(fl, "decomp_slots", return_value=(slots, decomp)):
            self.assertEqual(fl.misplaced_labels(set(offs), offs, retail, Path("o")), {"lbl_moved"})
        # A hand-defined (non-@) symbol at the right offset is not a converted literal.
        with patch.object(fl, "decomp_slots", return_value=({0: (4, "hand")}, decomp)):
            self.assertEqual(fl.misplaced_labels({"lbl_ok"}, offs, retail, Path("o")), {"lbl_ok"})

    def test_promote_shared_refuses_cross_unit_labels(self) -> None:
        one = fl.LabelValue(fl.KIND_SHARED, f32_bits(1.0), 4)
        vals = {"lbl_mine": one, "lbl_theirs": one}
        refused = fl.promote_shared(vals, {"lbl_theirs"})
        self.assertEqual(set(refused), {"lbl_theirs"})
        self.assertEqual(vals["lbl_mine"].kind, fl.KIND_FLOAT)
        self.assertEqual(vals["lbl_theirs"].kind, fl.KIND_SHARED)

    def test_declspec_is_not_a_function_name(self) -> None:
        code = '__declspec(section ".sdata2") const float k = 1.0f;\nvoid realFunc(void) {\n}\n'
        names = [n for _, _, n in fl._function_spans(code, [])]
        self.assertNotIn(("__declspec",), names)
        self.assertIn(("realFunc",), names)

    def test_proof_rows(self) -> None:
        rows = fl.proof_rows({"functions": [
            {"symbol": "f", "present": True, "mismatch": 3, "relocation_errors": [1, 2],
             "retail_size": 0x10, "decomp_size": 0x14},
            {"symbol": "g", "present": False}]})
        self.assertEqual(rows, {"f": (3, 2, 4)})
