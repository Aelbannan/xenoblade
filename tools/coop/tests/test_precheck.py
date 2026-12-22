import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools.coop import precheck as P

DEPS = """build/us/include/g3d.mch: #deps 2, deps mtime 1 (VALID)
    include/g3d.pch++
    /repo/libs/res.h

build/us/src/a.o: #deps 2, deps mtime 1 (VALID)
    src/a.cpp
    /repo/build/us/include/g3d.mch

build/us/src/b.o: #deps 2, deps mtime 1 (VALID)
    src/b.cpp
    /repo/libs/res.h

build/us/src/c.o: #deps 1, deps mtime 1 (VALID)
    src/c.cpp
"""


class DepsTest(unittest.TestCase):
    def test_a_header_reaches_units_through_a_precompiled_header(self):
        deps = P.parse_deps(DEPS, Path("/repo"))
        self.assertEqual(P.reached({"libs/res.h"}, deps),
                         {"build/us/include/g3d.mch", "build/us/src/a.o", "build/us/src/b.o"})
        self.assertEqual(P.reached({"src/c.cpp"}, deps), {"build/us/src/c.o"})
        self.assertEqual(P.reached({"src/new.hpp"}, deps), set())


class SeedTest(unittest.TestCase):
    def test_only_entries_measured_the_same_way_are_reused(self):
        cache = {"a": ["OLD:obj:ret:sym", {"f": "m"}], "b": ["OLD:obj:ret:sym", {}], "stale": ["OLDER:obj:ret:sym", {}],
                 "none": [None, {}], "__data__": {"a": ["OLD:obj:ret:sym:run", {}, True], "b": ["OLD:x", {}, True]}}
        self.assertEqual(P.rekey(cache, "OLD", "NEW", {"a", "stale", "none"}),
                         {"a": ["NEW:obj:ret:sym", {"f": "m"}], "__data__": {"a": ["NEW:obj:ret:sym:run", {}, True]}})

    def test_a_unit_whose_settings_differ_is_measured_again(self):
        def tree(root, *units, extra=None):
            (root / "tools/coop/lib").mkdir(parents=True)
            for f in ("coop.json", "tools/coop/hexdiff.py", "tools/coop/lib/x.py"):
                (root / f).write_text("same")
            (root / "objdiff.json").write_text(json.dumps({"v": 1, "units": [
                {"name": n, "base_path": f"{root}/build/{n}.o", "complete": c} for n, c in units], **(extra or {})}))
            return root

        with tempfile.TemporaryDirectory() as d, mock.patch.object(P.snapshot, "_layout_digest", return_value="L"), \
                mock.patch.object(P.snapshot, "_global_key", side_effect=lambda _r, root: root.name):
            one = tree(Path(d) / "one", ("a", True), ("b", False))
            two = tree(Path(d) / "two", ("a", True), ("b", True), ("new", True))
            seed = {"with": P.measured_with(one),
                    "cache": {n: [f"one:{n}", {}] for n in "ab"}}
            self.assertEqual(P.seed_from(seed, P.measured_with(two)), {"a": ["two:a", {}], "__data__": {}})
            other = tree(Path(d) / "other", ("a", True), extra={"v": 2})
            self.assertIsNone(P.seed_from(seed, P.measured_with(other)))
            (two / "tools/coop/lib/x.py").write_text("changed")
            with mock.patch.object(P.snapshot, "_files_key", side_effect=lambda _r, pats, root: str(
                    [f.read_text() for p in pats for f in sorted(root.glob(p))])):
                self.assertNotEqual(P.measured_with(one)["shared"], P.measured_with(two)["shared"])


class RefusalTest(unittest.TestCase):
    def run_main(self, *argv):
        with contextlib.redirect_stderr(io.StringIO()) as err, contextlib.redirect_stdout(io.StringIO()):
            return P.main(list(argv)), err.getvalue()

    def test_baseline_refuses_an_edited_tree(self):
        with mock.patch.object(P, "edited_files", return_value=["src/a.cpp"]), \
                mock.patch.object(P, "measure", side_effect=AssertionError("must not build")):
            rc, err = self.run_main("baseline")
        self.assertEqual(rc, 2)
        self.assertIn("src/a.cpp", err)

    def test_check_refuses_a_missing_or_old_baseline(self):
        with mock.patch.object(P, "measure", side_effect=AssertionError("must not build")):
            with mock.patch.object(P, "BASELINE", Path("/nonexistent/b.json")):
                self.assertEqual(self.run_main("check")[0], 2)
            with mock.patch.object(P, "BASELINE", Path(__file__)), \
                    mock.patch.object(P.snapshot, "load", return_value={"head": "a" * 40}), \
                    mock.patch.object(P, "git", return_value="b" * 40 + "\n"):
                rc, err = self.run_main("check")
        self.assertEqual(rc, 2)
        self.assertIn("aaaaaaaaa", err)


if __name__ == "__main__":
    unittest.main()
