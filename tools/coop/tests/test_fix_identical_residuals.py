#!/usr/bin/env python3
"""Unit tests for tools/coop/fix_identical_residuals.py."""
from __future__ import annotations

import io
import json
import shutil
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

from tools.coop import fix_identical_residuals as mod

REPO_ROOT = Path(__file__).resolve().parents[3]


def _copy_real_configs(dst: Path) -> None:
    for rel in (
        "config/us/symbols.txt",
        "config/eu/symbols.txt",
        "config/us/splits.txt",
        "config/us/config.yml",
    ):
        src = REPO_ROOT / rel
        out = dst / rel
        out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, out)


class FixIdenticalResidualsTest(unittest.TestCase):
    # The fixtures are the live configs, so some entries may already be applied
    # (the fixer has landed); only the plan total and "nothing missing" are stable.
    def _assert_total(self, counts, total) -> None:
        self.assertEqual(counts["missing"], 0)
        self.assertEqual(counts["changed"] + counts["already_applied"], total)

    def test_dry_run_default_does_not_modify_files(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            _copy_real_configs(root)
            before = {
                rel: (root / rel).read_bytes()
                for rel in (
                    "config/us/symbols.txt",
                    "config/eu/symbols.txt",
                    "config/us/splits.txt",
                    "config/us/config.yml",
                )
            }
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = mod.main(["--root", str(root), "--json"])
            self.assertEqual(rc, 0)
            payload = json.loads(buf.getvalue())
            self.assertEqual(payload["mode"], "dry-run")
            self._assert_total(payload["counts"], 68)
            self.assertEqual(payload["files_written"], [])
            for rel, content in before.items():
                self.assertEqual((root / rel).read_bytes(), content)

    def test_apply_and_idempotency_on_temp_copy(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            _copy_real_configs(root)

            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = mod.main(["--root", str(root), "--apply", "--json"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["mode"], "apply")
            self._assert_total(p1["counts"], 68)
            self.assertLessEqual(
                set(p1["files_written"]),
                {
                    "config/eu/symbols.txt",
                    "config/us/config.yml",
                    "config/us/splits.txt",
                    "config/us/symbols.txt",
                },
            )

            # Spot-check key mutations in each file
            us_syms = (root / "config/us/symbols.txt").read_text(encoding="utf-8")
            eu_syms = (root / "config/eu/symbols.txt").read_text(encoding="utf-8")
            us_splits = (root / "config/us/splits.txt").read_text(encoding="utf-8")
            us_yml = (root / "config/us/config.yml").read_text(encoding="utf-8")

            self.assertIn("@stringBase0 = .rodata:0x8051399C; // type:object size:0x3C scope:local data:string_table", us_syms)
            self.assertIn("@stringBase0 = .rodata:0x8051399C; // type:object size:0x3C scope:local data:string_table", eu_syms)
            self.assertIn("@1254 = .sdata2:0x80665DF8; // type:object size:0x4 align:4 data:float", us_syms)
            self.assertIn("lbl_80552AFC = .data:0x8054F41C; // type:object size:0x29 scope:local align:4 data:string", us_syms)
            self.assertIn("coefTable__Q44nw4r3snd6detail19BiquadFilterBpf1024 = .rodata:0x8051F4F8; // type:object size:0x3A2", us_syms)
            self.assertIn("lbl_eu_806634E0 = .sdata:0x806634E0; // type:object size:0x1 data:string", us_syms)
            self.assertIn("\t.sbss       start:0x80663D38 end:0x80663D40", us_splits)
            self.assertIn("\t.bss        start:0x80575820 end:0x80575858", us_splits)
            self.assertIn("\t.data       start:0x8056aac0 end:0x8056aad0", us_splits)
            self.assertIn("\t.data       start:0x8056aad0 end:0x8056aae8", us_splits)
            self.assertIn("- source: .text:0x80464F94\n  type: ha\n  target: '@LOCAL@fixedtables__FP15z_inflate_state@lenfix'", us_yml)

            # Pure LF preserved
            for rel in ("config/us/symbols.txt", "config/eu/symbols.txt", "config/us/splits.txt", "config/us/config.yml"):
                self.assertNotIn(b"\r\n", (root / rel).read_bytes())

            # Second --apply is a strict no-op (idempotent)
            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = mod.main(["--root", str(root), "--apply", "--json"])
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["counts"], {"changed": 0, "already_applied": 68, "missing": 0})
            self.assertEqual(p2["files_written"], [])

    def test_category_filter_only_touches_requested_category(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            _copy_real_configs(root)

            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = mod.main(["--root", str(root), "--category", "config_yml", "--apply", "--json"])
            self.assertEqual(rc, 0)
            payload = json.loads(buf.getvalue())
            self._assert_total(payload["counts"], 1)
            self.assertLessEqual(set(payload["files_written"]), {"config/us/config.yml"})

    def test_missing_entries_report_nonzero_without_corruption(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "config/us").mkdir(parents=True)
            yml = root / "config/us/config.yml"
            yml.write_text("# empty config\n", encoding="utf-8")

            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = mod.main(["--root", str(root), "--category", "config_yml", "--apply", "--json"])
            self.assertEqual(rc, 1)
            payload = json.loads(buf.getvalue())
            self.assertEqual(payload["counts"], {"changed": 0, "already_applied": 0, "missing": 1})
            self.assertEqual(payload["files_written"], [])
            self.assertEqual(yml.read_text(encoding="utf-8"), "# empty config\n")

    def test_stringbase_helper_preserves_existing_flags(self) -> None:
        src = (
            "lbl_eu_8051399C = .rodata:0x8051399C; // type:object size:0x3C scope:local\n"
            "other_sym = .rodata:0x805139D8; // type:object size:0x10\n"
        )
        out, recs = mod._apply_stringbase_text(src, "config/us/symbols.txt")
        self.assertIn(
            "@stringBase0 = .rodata:0x8051399C; // type:object size:0x3C scope:local data:string_table\n",
            out,
        )
        self.assertIn("other_sym = .rodata:0x805139D8; // type:object size:0x10\n", out)
        changed = [r for r in recs if r.status == "changed"]
        self.assertEqual(len(changed), 1)
        # Re-running is idempotent
        out2, recs2 = mod._apply_stringbase_text(out, "config/us/symbols.txt")
        self.assertEqual(out2, out)
        self.assertEqual(sum(1 for r in recs2 if r.status == "already_applied"), 1)


if __name__ == "__main__":
    unittest.main()
