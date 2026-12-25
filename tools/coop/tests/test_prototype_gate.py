"""Prototype gate (tools/coop/prototype_gate.py). No build and no clang."""

from __future__ import annotations

import contextlib
import io
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools.coop import port_audit, prototype_gate as pg


def unit(rel: str, *sigs: tuple[str, str, str]) -> tuple:
    return rel, True, "", "", (list(sigs), [])


class PrototypeGateTest(unittest.TestCase):
    def run_gate(self, results: list, ppc: bool = True) -> tuple[int, str]:
        out = io.StringIO()
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / "compile_commands.json").write_text("[]")
            with mock.patch.object(pg, "ROOT", Path(tmp)), mock.patch.object(pg, "has_powerpc", return_value=ppc), \
                    mock.patch.object(port_audit, "compile_all", return_value=results), \
                    contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
                return pg.gate("clang"), out.getvalue()

    def test_a_declared_return_type_that_differs_fails(self):
        rc, out = self.run_gate([unit("a.cpp", ("define", "f", "i1(ptr)")), unit("b.cpp", ("declare", "f", "i32(ptr)"))])
        self.assertEqual(rc, 1)
        self.assertIn("f: defined i1(ptr), used as i32(ptr) in b.cpp", out)

    def test_equal_and_undefined_functions_pass(self):
        rc, _ = self.run_gate([unit("a.cpp", ("define", "f", "void()")),
                               unit("b.cpp", ("declare", "f", "void()"), ("declare", "sdk", "i32()"))])
        self.assertEqual(rc, 0)

    def test_units_that_do_not_parse_are_reported_but_do_not_fail(self):
        rc, out = self.run_gate([unit("a.cpp"), ("bad.cpp", False, "", "", None)])
        self.assertEqual(rc, 0)
        self.assertIn("1 of 2 unit(s) compared", out)

    def test_nothing_parsed_fails(self):
        self.assertEqual(self.run_gate([("bad.cpp", False, "", "", None)])[0], 1)

    def test_skips_without_a_powerpc_clang(self):
        rc, out = self.run_gate([], ppc=False)
        self.assertEqual(rc, 0)
        self.assertIn("SKIPPED", out)

    def test_a_missing_clang_has_no_powerpc_target(self):
        self.assertFalse(pg.has_powerpc("/nonexistent/clang"))

    def test_parse_ir_reads_definitions_and_uses(self):
        with tempfile.TemporaryDirectory() as tmp:
            ir = Path(tmp) / "x.ll"
            ir.write_text('define dso_local noundef zeroext i1 @f(ptr noundef %0, i32 noundef %1) #0 {\n'
                          'declare noundef i32 @"g"(float noundef, ptr byval(%struct.V) align 4) #1\n')
            sigs, _ = port_audit.parse_ir(ir)
        self.assertEqual(sigs, [("define", "f", "i1(ptr,i32)"), ("declare", "g", "i32(float,byval)")])


if __name__ == "__main__":
    unittest.main()
