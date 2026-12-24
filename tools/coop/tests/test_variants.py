import tempfile
import unittest
from pathlib import Path

from tools.coop import variants as V
from tools.ppc_equivalence.elf_symbols import FunctionBytes, FunctionRelocation

SPEC = """%% replace
return a == b;
%% with swapped
return b == a;
%% with gone
%% file inc/X.hpp
%% replace
int get();
%% with ref
int& get();
"""


def fn(*words, relocs=()):
    code = b"".join(w.to_bytes(4, "big") for w in words)
    return FunctionBytes(name="f", path=Path("x.o"), code=code, base=0, value=0, size=len(code), section_index=1,
                         section_name=".text", symbol_type=2,
                         relocations=tuple(FunctionRelocation(o, t, "s", 0) for o, t in relocs))


class SpecTest(unittest.TestCase):
    TEXTS = {"a.cpp": "x;\nreturn a == b;\ny;\n", "inc/X.hpp": "int get();\n"}

    def test_axes_are_combined_and_base_comes_first(self):
        todo = V.combine(V.parse_spec(SPEC, "a.cpp"), self.TEXTS)
        self.assertEqual([n for n, _ in todo], ["base", "ref", "swapped", "swapped+ref", "gone", "gone+ref"])
        by = dict(todo)
        self.assertEqual(by["base"], {})
        self.assertEqual(by["swapped+ref"], {"a.cpp": "x;\nreturn b == a;\ny;\n", "inc/X.hpp": "int& get();\n"})
        self.assertEqual(by["gone"], {"a.cpp": "x;\ny;\n"})

    def test_two_axes_in_one_file_do_not_see_each_other(self):
        spec = "%% replace\nA;\n%% with p\nB;\nlonger;\n%% replace\nB;\n%% with q\nC;\n"
        todo = dict(V.combine(V.parse_spec(spec, "a.cpp"), {"a.cpp": "A;\nB;\n"}))
        self.assertEqual(todo["p+q"], {"a.cpp": "B;\nlonger;\nC;\n"})

    def test_bad_specs_are_refused(self):
        for spec in ("", "%% with x\ny\n", "%% replace\na\n", "%% replace\na\n%% with base\nb\n", "%% nope\n",
                     "text\n%% replace\na\n%% with b\nc\n", "%% replace\na\n%% with b\nc\n%% with b\nd\n"):
            with self.assertRaises(SystemExit, msg=spec):
                V.parse_spec(spec, "a.cpp")

    def test_text_must_occur_once_and_not_overlap(self):
        one = V.parse_spec("%% replace\nx;\n%% with b\ny;\n", "a.cpp")
        for text in ("x;\nx;\n", "z;\n"):
            with self.assertRaises(SystemExit):
                V.combine(one, {"a.cpp": text})
        two = V.parse_spec("%% replace\nx;\ny;\n%% with b\n%% replace\ny;\nz;\n%% with c\n", "a.cpp")
        with self.assertRaises(SystemExit):
            V.combine(two, {"a.cpp": "x;\ny;\nz;\n"})


class DistanceTest(unittest.TestCase):
    NOP, BLR = 0x60000000, 0x4E800020

    def test_relocated_fields_are_ignored_but_their_type_is_not(self):
        a = fn(0x3C600000, self.BLR, relocs=[(2, 6)])
        self.assertEqual(V.distance(a, fn(0x3C601234, self.BLR, relocs=[(2, 6)])), 0)
        self.assertEqual(V.distance(a, fn(0x3C600000, self.BLR, relocs=[(2, 4)])), 1)
        self.assertEqual(V.distance(a, fn(0x3C600000, self.BLR)), 1)

    def test_an_insertion_counts_once_and_a_wrong_branch_target_is_never_equal(self):
        a = fn(0x48000008, self.NOP, self.BLR)
        self.assertEqual(V.distance(a, fn(0x4800000C, self.NOP, 0x38600000, self.BLR)), 1)
        self.assertEqual(V.distance(a, fn(0x48000004, self.NOP, self.BLR)), 1)
        self.assertEqual(V.distance(a, None), 3)


class FirstErrorTest(unittest.TestCase):
    WARNING = "#      Warning:\r\n#   (10124) missing EOL\r\n"
    ERROR = "#      12:     return foo;\r\n#    Error:            ^^^\r\n#   (10140) undefined identifier 'foo'\r\n"

    def test_the_error_is_reported_with_its_line_and_not_the_warning_before_it(self):
        self.assertEqual(V.first_error(self.WARNING + self.ERROR), "(10140) undefined identifier 'foo' | 12:     return foo;")

    def test_output_without_an_error_gives_its_first_line(self):
        self.assertEqual(V.first_error("\nwibo: not found\n"), "wibo: not found")
        self.assertEqual(V.first_error(""), "no object")


class OverlayTest(unittest.TestCase):
    def test_only_the_given_file_changes_and_the_repo_is_untouched(self):
        with tempfile.TemporaryDirectory() as d:
            repo, dst = Path(d) / "repo", Path(d) / "tree"
            (repo / "libs/m").mkdir(parents=True)
            (repo / "build").mkdir()
            (repo / "libs/m/X.hpp").write_text("old")
            (repo / "libs/m/Y.hpp").write_text("y")
            dst.mkdir()
            V.build_overlay(dst, repo, {"libs/m/X.hpp": "new"})
            self.assertEqual((dst / "libs/m/X.hpp").read_text(), "new")
            self.assertEqual((dst / "libs/m/Y.hpp").read_text(), "y")
            self.assertTrue((dst / "build").is_symlink())
            self.assertEqual((repo / "libs/m/X.hpp").read_text(), "old")


if __name__ == "__main__":
    unittest.main()
