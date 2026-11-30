"""Tests for the compiler-oracle section emitted by tools.coop.land.pack."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools.coop.land import pack, shapes, wave


REGALLOC_DIFF = """\
foo__3FooFv: 80.0% | 0 structural | 2 reg_swap | 0x28/0x28 PASS | objdiff=96.00%
function: foo__3FooFv
  +0x0000  0x80640000  lwz r3, 0(r4)                             0x80A40000  lwz r5, 0(r4)
  +0x0004  0x7C631B78  or r3, r3, r3                             0x7CA32B78  or r3, r5, r5
  +0x0008  0x4E800020  bclr 20, 0                                0x4E800020  bclr 20, 0
"""

STACK_FRAME_DIFF = """\
frameFn__3FooFv: 60.0% | 0 structural | 4 reg_swap | 0x20/0x20 PASS | objdiff=92.00%
function: frameFn__3FooFv
  +0x0000  0x9421FFE0  stwu sp, -32(sp)                          0x9421FFD0  stwu sp, -48(sp)
  +0x0004  0x93E1001C  stw r31, 28(sp)                           0x93E1002C  stw r31, 44(sp)
  +0x0008  0x80610008  lwz r3, 8(sp)                             0x80610010  lwz r3, 16(sp)
  +0x000c  0x38210020  addi sp, sp, 32                           0x38210030  addi sp, sp, 48
  +0x0010  0x4E800020  bclr 20, 0                                0x4E800020  bclr 20, 0
"""

LOCAL_SP_OFFSET_DIFF = """\
localSp__3FooFv: 80.0% | 0 structural | 1 reg_swap | 0x18/0x18 PASS | objdiff=95.00%
function: localSp__3FooFv
  +0x0000  0x9421FFE0  stwu sp, -32(sp)                          0x9421FFE0  stwu sp, -32(sp)
  +0x0004  0x80610008  lwz r3, 8(sp)                             0x80610010  lwz r3, 16(sp)
  +0x0008  0x38210020  addi sp, sp, 32                           0x38210020  addi sp, sp, 32
  +0x000c  0x4E800020  bclr 20, 0                                0x4E800020  bclr 20, 0
"""

INLINING_DIFF = """\
inlineFn__3FooFv: 50.0% | 4 structural | 3 reg_swap | 0x20/0x10 PASS | objdiff=62.50%
function: inlineFn__3FooFv
WARNING: size mismatch — retail=0x20 decomp=0x10

  +0x0000  0x80630004  lwz r3, 4(r3)                             0x48000001  bl 0x00001200
  +0x0004  0x38630001  addi r3, r3, 1                            0x4E800020  bclr 20, 0
  +0x0008  0x90640004  stw r3, 4(r4)
  +0x000c  0x4E800020  bclr 20, 0
"""

SCHED_SAME_MNEM_DIFF = """\
eventStart__FP10_sVMThread: 95.9% | 0 structural | 2 reg_swap | 0x14/0x14 PASS | objdiff=99.76%
function: eventStart__FP10_sVMThread
  +0x0000  0x38800001  li r4, 1                                  0x3BC00002  li r30, 2
  +0x0004  0x3BC00002  li r30, 2                                 0x38800001  li r4, 1
  +0x0008  0x4E800020  bclr 20, 0                                0x4E800020  bclr 20, 0
"""

SCHED_DIFF_MNEM_DIFF = """\
schedFn__3FooFv: 66.7% | 2 structural | 0 reg_swap | 0x0c/0x0c PASS | objdiff=90.00%
function: schedFn__3FooFv
  +0x0000  0x80640000  lwz r3, 0(r4)                             0x38A50001  addi r5, r5, 1
  +0x0004  0x38A50001  addi r5, r5, 1                            0x80640000  lwz r3, 0(r4)
  +0x0008  0x4E800020  bclr 20, 0                                0x4E800020  bclr 20, 0
"""

PLAIN_STRUCTURAL_DIFF = """\
branchFn__3FooFv: 55.0% | 6 structural | 1 reg_swap | 0x30/0x20 PASS | objdiff=70.00%
function: branchFn__3FooFv
WARNING: size mismatch — retail=0x30 decomp=0x20

  +0x0000  0x2C030000  cmpi cr0, 0, r3, 0                        0x38600000  li r3, 0
  +0x0004  0x41820008  bc 12, 2, 0x0000000c                      0x4E800020  bclr 20, 0
  +0x0008  0x38600001  li r3, 1
  +0x000c  0x4E800020  bclr 20, 0
"""

MATCHED_DIFF = """\
okFn__3FooFv: 100.0% | 0 structural | 0 reg_swap | 0x08/0x08 PASS | objdiff=100.00%
function: okFn__3FooFv
  +0x0000  0x38600000  li r3, 0                                  0x38600000  li r3, 0
  +0x0004  0x4E800020  bclr 20, 0                                0x4E800020  bclr 20, 0
"""


class PackOracleSectionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "src" / "kyoshin" / "cf").mkdir(parents=True)
        (self.root / "src" / "kyoshin" / "cf" / "Foo.cpp").write_text(
            "void Foo::foo() {}\nvoid Foo::frameFn() {}\nvoid Foo::inlineFn() {}\n"
        )
        (self.root / "src" / "kyoshin" / "cf" / "Foo.hpp").write_text("class Foo {};\n")
        self.waves_dir = self.root / "waves"
        self.plans_dir = self.root / "plans"
        self.packs_dir = self.root / "packs"
        self.hist_path = self.root / "hist.jsonl"
        self.patches = [
            mock.patch.object(pack, "ROOT", self.root),
            mock.patch.object(wave, "ROOT", self.root),
            mock.patch.object(wave, "WAVES", self.waves_dir),
            mock.patch.object(wave, "PLANS", self.plans_dir),
            mock.patch.object(wave, "PACKS", self.packs_dir),
            mock.patch.object(wave, "HISTORY", self.hist_path),
            mock.patch.object(shapes, "HISTORY", self.hist_path),
            mock.patch.object(shapes, "REGISTRY", self.root / "shapes.json"),
            mock.patch.object(shapes, "EXAMPLES", self.root / "examples"),
        ]
        for p in self.patches:
            p.start()

    def tearDown(self) -> None:
        for p in self.patches:
            p.stop()
        pack._INCLUDER_CACHE.pop(self.root.resolve(), None)
        self.tmp.cleanup()

    def test_classify_residuals(self) -> None:
        self.assertEqual(pack.classify_oracle_residuals(REGALLOC_DIFF), ("regalloc",))
        self.assertEqual(pack.classify_oracle_residuals(STACK_FRAME_DIFF), ("stack_frame",))
        self.assertEqual(pack.classify_oracle_residuals(LOCAL_SP_OFFSET_DIFF), ("stack_frame",))
        self.assertEqual(pack.classify_oracle_residuals(INLINING_DIFF), ("inlining",))
        self.assertEqual(pack.classify_oracle_residuals(SCHED_SAME_MNEM_DIFF), ("scheduling",))
        self.assertEqual(pack.classify_oracle_residuals(SCHED_DIFF_MNEM_DIFF), ("scheduling",))
        self.assertEqual(pack.classify_oracle_residuals(PLAIN_STRUCTURAL_DIFF), ())
        self.assertEqual(pack.classify_oracle_residuals(MATCHED_DIFF), ())

    def test_regalloc_pack_has_regalloc_oracle(self) -> None:
        with mock.patch.object(pack, "_hexdiff", return_value=REGALLOC_DIFF):
            md = pack.build("kyoshin/cf/Foo", "foo__3FooFv", "W1-00")
        self.assertIn("## Compiler oracle (diagnostic only)", md)
        self.assertIn(".venv/bin/python3 tools/coop/regalloc_capture.py kyoshin/cf/Foo foo__3FooFv", md)
        self.assertIn("tools/coop/regalloc_explain.py --unit-filter kyoshin/cf/Foo", md)
        self.assertIn("Diagnostic only", md)
        self.assertIn("tools/coop/hexdiff.py", md)
        self.assertNotIn("wii_detour/capture.py", md)

    def test_stack_frame_pack_has_capture_analyze(self) -> None:
        with mock.patch.object(pack, "_hexdiff", return_value=STACK_FRAME_DIFF):
            md = pack.build("kyoshin/cf/Foo", "frameFn__3FooFv", "W1-01")
        self.assertIn("## Compiler oracle (diagnostic only)", md)
        self.assertIn(
            f".venv/bin/python3 {pack.ORACLE_CAPTURE_SCRIPT} "
            "--unit kyoshin/cf/Foo --out-trace /tmp/xb/traces/kyoshin_cf_Foo.trace "
            "--analyze --function frameFn__3FooFv",
            md,
        )
        self.assertNotIn("--schedule", md)
        self.assertNotIn("regalloc_capture.py", md)
        self.assertIn("Diagnostic only", md)
        self.assertIn("tools/coop/hexdiff.py", md)

    def test_inlining_pack_has_capture_analyze(self) -> None:
        with mock.patch.object(pack, "_hexdiff", return_value=INLINING_DIFF):
            md = pack.build("kyoshin/cf/Foo", "inlineFn__3FooFv", "W1-02")
        self.assertIn("## Compiler oracle (diagnostic only)", md)
        self.assertIn(
            f".venv/bin/python3 {pack.ORACLE_CAPTURE_SCRIPT} "
            "--unit kyoshin/cf/Foo --out-trace /tmp/xb/traces/kyoshin_cf_Foo.trace "
            "--analyze --function inlineFn__3FooFv",
            md,
        )
        self.assertNotIn("--schedule", md)
        self.assertNotIn("regalloc_capture.py", md)

    def test_scheduling_pack_adds_schedule_flag(self) -> None:
        with mock.patch.object(pack, "_hexdiff", return_value=SCHED_DIFF_MNEM_DIFF):
            md = pack.build("kyoshin/cf/Foo", "schedFn__3FooFv", "W1-03")
        self.assertIn("## Compiler oracle (diagnostic only)", md)
        self.assertIn(
            f".venv/bin/python3 {pack.ORACLE_CAPTURE_SCRIPT} "
            "--unit kyoshin/cf/Foo --out-trace /tmp/xb/traces/kyoshin_cf_Foo.trace "
            "--analyze --function schedFn__3FooFv --schedule",
            md,
        )
        self.assertNotIn("regalloc_capture.py", md)

    def test_plain_structural_and_matched_omit_oracle_section(self) -> None:
        for diff in (PLAIN_STRUCTURAL_DIFF, MATCHED_DIFF):
            with mock.patch.object(pack, "_hexdiff", return_value=diff):
                md = pack.build("kyoshin/cf/Foo", "foo__3FooFv", "W1-04")
            self.assertNotIn("## Compiler oracle", md)

    def test_unit_pack_combines_per_symbol_commands(self) -> None:
        diffs = {"foo__3FooFv": REGALLOC_DIFF, "inlineFn__3FooFv": INLINING_DIFF}
        with mock.patch.object(pack, "_hexdiff", side_effect=lambda u, s: diffs[s]):
            md = pack.build("kyoshin/cf/Foo", "foo__3FooFv,inlineFn__3FooFv", "WU-00")
        self.assertEqual(md.count("## Compiler oracle (diagnostic only)"), 1)
        self.assertIn("regalloc_capture.py kyoshin/cf/Foo foo__3FooFv", md)
        self.assertIn("--analyze --function inlineFn__3FooFv", md)

    def test_cleanup_task_omits_oracle_section(self) -> None:
        diag = [{"symbol": "foo__3FooFv", "root_cause": "cleanup_labels", "target_counters": ["label"]}]
        with mock.patch.object(pack, "_hexdiff", return_value=REGALLOC_DIFF):
            md_diag = pack.build("kyoshin/cf/Foo", "foo__3FooFv", "WC-00", diagnosis=diag)
            md_arg = pack.build("kyoshin/cf/Foo", "foo__3FooFv", "WC-01", target_counters=["ban:premangled"])
            md_unit = pack.build(
                "kyoshin/cf/Foo", "foo__3FooFv,frameFn__3FooFv", "WC-02", diagnosis=diag,
            )
        self.assertNotIn("## Compiler oracle", md_diag)
        self.assertNotIn("## Compiler oracle", md_arg)
        self.assertNotIn("## Compiler oracle", md_unit)

    def test_wave_prep_wires_oracle_and_skips_cleanup_pool(self) -> None:
        # Cleanup wave (plan_kind=cleanup / target_counters) omits oracle section.
        w_clean = self.waves_dir / "WCLN"
        w_clean.mkdir(parents=True)
        (w_clean / "targets.tsv").write_text(
            "WCLN-00\thy4\tkyoshin/cf/Foo\tfoo__3FooFv\t100.0\t0\t40\tsrc/kyoshin/cf/Foo.cpp\n"
        )
        (w_clean / wave.PLAN_META).write_text(json.dumps({
            "plan_kind": "cleanup",
            "target_counters": ["label"],
            "entries": {
                "kyoshin/cf/Foo": {
                    "foo__3FooFv": {
                        "unit": "kyoshin/cf/Foo",
                        "symbol": "foo__3FooFv",
                        "root_cause": "cleanup_labels",
                        "target_counters": ["label"],
                    }
                }
            },
        }))

        # Regular matching wave includes oracle section for regalloc/frame residuals.
        w_match = self.waves_dir / "WMATCH"
        w_match.mkdir(parents=True)
        (w_match / "targets.tsv").write_text(
            "WMATCH-00\thy4\tkyoshin/cf/Foo\tframeFn__3FooFv\t92.0\t0\t32\tsrc/kyoshin/cf/Foo.cpp\n"
        )

        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", side_effect=lambda u, s: REGALLOC_DIFF if "foo" in s else STACK_FRAME_DIFF):
            wave.prep("WCLN")
            wave.prep("WMATCH")

        clean_md = (self.packs_dir / "WCLN-00.md").read_text()
        match_md = (self.packs_dir / "WMATCH-00.md").read_text()
        self.assertNotIn("## Compiler oracle", clean_md)
        self.assertIn("## Compiler oracle (diagnostic only)", match_md)
        self.assertIn("--unit kyoshin/cf/Foo", match_md)
        self.assertIn("--analyze --function frameFn__3FooFv", match_md)


if __name__ == "__main__":
    unittest.main()
