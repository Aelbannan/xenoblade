#!/usr/bin/env python3
"""Unit tests for tools/coop/regalloc_capture.py (no Docker required)."""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

COOP_DIR = Path(__file__).resolve().parents[1]
if str(COOP_DIR) not in sys.path:
    sys.path.insert(0, str(COOP_DIR))

import regalloc_capture as rc


SAMPLE_NINJA = """\
ninja_required_version = 1.3
mw_version = Wii/1.1

build build/us/src/monolib/src/work/CWorkControl.o: mwcc_sjis $
    libs/monolib/src/work/CWorkControl.cpp | build/compilers $
    build/tools/wibo build/tools/sjiswrap.exe || pre-compile
  mw_version = Wii/1.1
  cflags = -nodefaults -proc gekko -O4,p -pragma "cats off" $
      -pragma "warn_notinlined off" -i include -i src/ -lang=c++ -O4,s
  basedir = build/us/src/monolib/src/work

build build/us/src/RVL_SDK/src/revolution/os/OS.o: mwcc_sjis $
    libs/RVL_SDK/src/revolution/os/OS.c | build/compilers
  mw_version = Wii/1.0
  cflags = -nodefaults -proc gekko -O4,p

build build/us/src/kyoshin/asm_only.o: as asm/foo.s
  asflags = -mgekko
"""


class RegallocCaptureTests(unittest.TestCase):
    def test_resolve_object_target(self) -> None:
        self.assertEqual(
            rc.resolve_object_target("main/monolib/src/work/CWorkControl"),
            "build/us/src/monolib/src/work/CWorkControl.o",
        )
        self.assertEqual(
            rc.resolve_object_target("monolib/src/work/CWorkControl"),
            "build/us/src/monolib/src/work/CWorkControl.o",
        )
        self.assertEqual(
            rc.resolve_object_target("build/us/src/monolib/src/work/CWorkControl.o"),
            "build/us/src/monolib/src/work/CWorkControl.o",
        )

    def test_parse_ninja_compile_unit_preserves_quoted_pragmas(self) -> None:
        cu = rc.parse_ninja_compile_unit(
            SAMPLE_NINJA, "main/monolib/src/work/CWorkControl"
        )
        self.assertEqual(cu.source, "libs/monolib/src/work/CWorkControl.cpp")
        self.assertEqual(cu.mw_version, "Wii/1.1")
        self.assertEqual(cu.rule, "mwcc_sjis")
        self.assertIn("cats off", cu.cflags)
        self.assertIn("warn_notinlined off", cu.cflags)
        self.assertEqual(cu.cflags[-2:], ["-lang=c++", "-O4,s"])

    def test_parse_ninja_rejects_non_wii_1_1(self) -> None:
        with self.assertRaisesRegex(ValueError, "Wii/1.1"):
            rc.parse_ninja_compile_unit(
                SAMPLE_NINJA, "main/RVL_SDK/src/revolution/os/OS"
            )

    def test_parse_ninja_rejects_non_mwcc_rule(self) -> None:
        with self.assertRaisesRegex(ValueError, "non-MWCC"):
            rc.parse_ninja_compile_unit(SAMPLE_NINJA, "main/kyoshin/asm_only")

    def test_parse_ninja_missing_unit(self) -> None:
        with self.assertRaises(KeyError):
            rc.parse_ninja_compile_unit(SAMPLE_NINJA, "main/kyoshin/DoesNotExist")

    def test_default_output_path(self) -> None:
        path = rc.default_output_path("create__12CWorkControlFP11CWorkThread")
        self.assertEqual(
            path, Path("/tmp/xb/regalloc/create__12CWorkControlFP11CWorkThread.json")
        )

    def test_build_docker_command_hardening_and_args(self) -> None:
        cu = rc.parse_ninja_compile_unit(
            SAMPLE_NINJA, "main/monolib/src/work/CWorkControl"
        )
        cmd = rc.build_docker_command(
            compile_unit=cu,
            symbol="create__12CWorkControlFP11CWorkThread",
            repo_root=Path("/repo/xenoblade"),
            sister_repo=Path("/repo/mwcc-wii-1.1"),
            compiler_path=Path("/repo/xenoblade/build/compilers/Wii/1.1/mwcceppc.exe"),
            work_output_dir=Path("/tmp/xb/regalloc/.work/create"),
        )
        self.assertEqual(cmd[:2], ["docker", "run"])
        self.assertIn("--network", cmd)
        self.assertEqual(cmd[cmd.index("--network") + 1], "none")
        self.assertIn("--read-only", cmd)
        self.assertIn("--cap-drop", cmd)
        self.assertEqual(cmd[cmd.index("--cap-drop") + 1], "ALL")
        self.assertIn("no-new-privileges", cmd)
        self.assertEqual(cmd[cmd.index("--cpus") + 1], "1")
        self.assertEqual(cmd[cmd.index("--memory") + 1], "512m")
        self.assertEqual(cmd[cmd.index("--workdir") + 1], "/work")

        # Verify workspace and compiler are mounted read-only, output read-write.
        mounts = [cmd[i + 1] for i, tok in enumerate(cmd) if tok == "--mount"]
        self.assertTrue(
            any("dst=/candidate/mwcceppc.exe,readonly" in m for m in mounts)
        )
        self.assertTrue(any("dst=/tools,readonly" in m for m in mounts))
        self.assertTrue(any("dst=/work,readonly" in m for m in mounts))
        self.assertTrue(
            any("dst=/output" in m and "readonly" not in m for m in mounts)
        )

        # Verify compiler arguments come after `--` with quoted pragma preserved.
        sep = cmd.index("--")
        compiler_args = cmd[sep + 1 :]
        self.assertIn("cats off", compiler_args)
        self.assertEqual(
            compiler_args[-4:],
            ["-c", "libs/monolib/src/work/CWorkControl.cpp", "-o", "/output/out.o"],
        )

    def test_select_snapshot_from_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            snap_dir = Path(tmp)
            manifest = {
                "functions": [
                    {
                        "capture_index": 1,
                        "captured": True,
                        "function_identity": {
                            "mangled_name": "foo__Fi",
                            "base_name": "foo",
                            "name": "foo__Fi",
                        },
                        "snapshots": [
                            {
                                "register_class": "gpr",
                                "attempt": 1,
                                "before": "coloring-0001-gpr-01-before.json",
                                "after": "coloring-0001-gpr-01-after.json",
                            },
                            {
                                "register_class": "gpr",
                                "attempt": 2,
                                "before": "coloring-0001-gpr-02-before.json",
                                "after": "coloring-0001-gpr-02-after.json",
                            },
                        ],
                    }
                ]
            }
            (snap_dir / "manifest.json").write_text(
                json.dumps(manifest), encoding="utf-8"
            )
            chosen = rc.select_snapshot_from_manifest(snap_dir, "foo__Fi", "gpr")
            self.assertEqual(chosen, snap_dir / "coloring-0001-gpr-02-after.json")


if __name__ == "__main__":
    unittest.main()
