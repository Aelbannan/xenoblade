from __future__ import annotations

import unittest

from tools.coop import wii_iro_dump as wid


def _stock_image(patches) -> bytearray:
    buf = bytearray(max(va - wid.VA_TO_FILE + len(old) for va, old, _ in patches) + 16)
    for va, old, _ in patches:
        off = va - wid.VA_TO_FILE
        buf[off : off + len(old)] = old
    return buf


class PatchTests(unittest.TestCase):
    def test_patches_flip_listing_and_dump_gates(self):
        for version, c in wid.COMPILERS.items():
            with self.subTest(version):
                out = wid.patch_compiler_bytes(bytes(_stock_image(c.patches)), c.patches)
                for va, _, new in c.patches:
                    off = va - wid.VA_TO_FILE
                    self.assertEqual(out[off : off + len(new)], new)

    def test_unexpected_bytes_refuse(self):
        for version, c in wid.COMPILERS.items():
            with self.subTest(version):
                buf = _stock_image(c.patches)
                buf[c.patches[1][0] - wid.VA_TO_FILE] = 0x90
                with self.assertRaises(SystemExit):
                    wid.patch_compiler_bytes(bytes(buf), c.patches)

    def test_versions_do_not_accept_each_others_image(self):
        a, b = wid.COMPILERS["Wii/1.1"], wid.COMPILERS["Wii/1.3"]
        self.assertNotEqual(a.patched, b.patched)
        image = _stock_image(a.patches) + bytes(0x2000)
        with self.assertRaises(SystemExit):
            wid.patch_compiler_bytes(bytes(image), b.patches)

    def test_compiler_is_chosen_by_the_unit(self):
        argv = ["build/tools/wibo", "build/tools/sjiswrap.exe", "build/compilers/Wii/1.3/mwcceppc.exe", "-c", "a.cpp"]
        self.assertEqual(wid.compiler_version(argv), "Wii/1.3")
        argv[2] = "build/compilers/GC/3.0a5.2/mwcceppc.exe"
        with self.assertRaises(SystemExit):
            wid.compiler_version(argv)


class SymbolTests(unittest.TestCase):
    def test_base_names(self):
        for symbol, name in (("__dt__5CViewFv", "__dt"), ("getSplitLine__5CViewCFv", "getSplitLine"),
                             ("isSame__Q22cf8CfObjectFv", "isSame"), ("func_801135C8", "func_801135C8"),
                             ("SetBit<Uc>__FRUcUcb", "SetBit"),
                             ("EneSt_GetSingleton__Fv", "EneSt_GetSingleton")):
            self.assertEqual(wid.base_name(symbol), name)

    def test_repeated_names_pair_in_code_order(self):
        got = wid.match_symbols(["__dt", "run", "__dt#2", "lost"], ["__dt__1AFv", "run__1AFv", "__dt__1BFv"])
        self.assertEqual(got, {"__dt": "__dt__1AFv", "run": "run__1AFv", "__dt#2": "__dt__1BFv"})


def _dump(phase: str, *nodes: str, when: str = "after") -> list[str]:
    return ["-" * 80, f"Dumping function f {when} {phase}", "-" * 80, "", "Flowgraph",
            f"Flowgraph node 0  First = 0, Last = {len(nodes) - 1}", "Succ = ", "Pred = ",
            "MustReach = 0 MustReach1 = 0 SmartMustReach = 0", "LoopDepth = 0", "Dom: 0", *nodes, "", "", ""]


def _load(first: int, name: str) -> list[str]:
    return [f"{first:4d}: Operand {name} <ind> <immind> <reffed>", f"{first + 1:4d}: EINDIRECT {first} <reffed>"]


# x = a->field_4; return x;   with a temporary
def _log(temp: str, dead: bool = False, swapped: bool = False) -> list[str]:
    n = 5 if dead else 0  # an extra statement in front moves every later node number
    head = [*_load(0, "a"), "   2: Operand unused <assigned> <ind> <reffed>", "   3: EINDIRECT 2 <assigned> <reffed>",
            "   4: EASS 3 1"] if dead else []
    add = (n + 1, n + 2) if not swapped else (n + 2, n + 1)
    body = [*_load(n, "a"), f"{n + 2:4d}: Operand 4 <reffed>", f"{n + 3:4d}: EADD {add[0]} {add[1]} <ind> <reffed>",
            f"{n + 4:4d}: EINDIRECT {n + 3} <reffed>", f"{n + 5:4d}: Operand {temp} <assigned> <ind> <reffed>",
            f"{n + 6:4d}: EINDIRECT {n + 5} <assigned> <reffed>", f"{n + 7:4d}: EASS {n + 6} {n + 4}",
            *_load(n + 8, temp), f"{n + 10:4d}: Return {n + 9}"]
    out = ["Starting function f", *_dump("IRO_BuildflowGraph (tick 0)", *head, *body)]
    if dead:
        out.append("Removing dead assignment 4")
        head = ["   4: Nop"]
    return out + _dump(f"IRO_DeadStore (tick {int(dead)})", *head, *body) + _dump("IRO_Delinearize (tick 1)", *head, *body, when="before")


class LogTests(unittest.TestCase):
    def test_reports_belong_to_the_dump_that_follows_them(self):
        lines = _log("@7", dead=True)
        secs = wid.dump_sections(lines)
        self.assertEqual([s.phase for s in secs],
                         ["IRO_BuildflowGraph (tick 0)", "IRO_DeadStore (tick 1)", "before IRO_Delinearize (tick 1)"])
        self.assertEqual([wid.notes(lines, s) for s in secs], [[], ["Removing dead assignment 4"], []])
        self.assertRegex(wid.explained_notes(lines, secs, 1)[0], r"^Removing dead assignment 4 +unused = a$")

    def test_statements_are_expressions(self):
        lines = _log("@7")
        s = wid.dump_sections(lines)[0]
        self.assertEqual(wid.statements(lines[s.head : s.end]), ["@7 = *(a + 4)", "Return @7"])

    def test_statement_kinds(self):
        nodes = [*_load(0, "p"), "   2: Operand 1.5 <reffed>", "   3: Operand Set <reffed>", "   4: Funccall 3(1,2)",
                 *_load(5, "n"), "   7: ELOGNOT 6 <reffed>", "   8: IfNot 7 @12", "   9: Operand tbl <ind>",
                 "  10: Return 9", "  11: Label @12", "  12: Nop", "  13: End"]
        self.assertEqual(wid.statements(nodes), ["Set(p, 1.5)", "IfNot !n goto @12", "Return &tbl", "Label @12", "End"])

    def test_inserted_nodes_keep_dump_order(self):
        nodes = [*_load(40, "p"), "  42: Return 41", "   3: End"]
        self.assertEqual(wid.statements(nodes), ["Return p", "End"])

    def test_number_used_twice_after_unrolling(self):
        nodes = [*_load(1, "a"), "   3: Return 2", *_load(1, "b"), "   3: Return 2"]
        self.assertEqual(wid.statements(nodes), ["Return a", "Return b"])

    def test_switch_cases_do_not_end_the_dump(self):
        lines = _dump("IRO_DeadStore (tick 0)", *_load(0, "x"), "   2: Switch 1", "\t\t          4: @8",
                      "\t\t          6 ...         9: @9", "\t\t    default: @7", "", "", "",
                      "Flowgraph node 1  First = 3, Last = 4", "   3: Label @8", "   4: End")
        lines += ["Removing dead assignment 7", *_dump("IRO_UseDef (tick 0)", "   4: End")]
        a, b = wid.dump_sections(lines)
        self.assertEqual(wid.statements(lines[a.head : a.end]), ["Switch x  4: @8  6 ... 9: @9  default: @7", "Label @8", "End"])
        self.assertEqual(wid.notes(lines, b), ["Removing dead assignment 7"])

    def test_unknown_line_inside_a_dump_is_an_error(self):
        lines = _dump("IRO_DeadStore (tick 0)", "   0: End", "something new", "Flowgraph node 1  First = 1, Last = 1")
        with self.assertRaises(SystemExit):
            wid.dump_sections(lines)


class DiffTests(unittest.TestCase):
    def test_other_numbers_are_no_difference(self):
        self.assertIn("equal after every pass", wid.diff_report(_log("@7"), _log("@912")))

    def test_first_difference_and_convergence(self):
        text = wid.diff_report(_log("@7"), _log("@9", dead=True))
        self.assertIn("First difference: after IRO_BuildflowGraph (tick 0)", text)
        self.assertIn("First pass that changes the difference: IRO_DeadStore (tick 0)", text)
        self.assertIn("At the end (before IRO_Delinearize (tick 1)): equal", text)
        self.assertIn("  + unused = a", text)
        at = wid.diff_report(_log("@7"), _log("@9", dead=True), phase="IRO_DeadStore")
        self.assertRegex(at, r"\+ Removing dead assignment 4 +unused = a")

    def test_operand_order_is_a_difference(self):
        text = wid.diff_report(_log("@7"), _log("@7", swapped=True))
        self.assertIn("  - @7 = *(a + 4)\n  + @7 = *(4 + a)", text)
        self.assertIn("First pass that changes the difference: none", text)

    def test_crossed_temporaries_are_reported(self):
        d = wid.compare_ir(["@1 = a", "@2 = a", "Return @1"], ["@5 = a", "@6 = a", "Return @6"])
        self.assertEqual(d.ops, [("temps", ["Return @1"], ["Return @6"])])

    def test_pass_that_ran_in_one_version_only(self):
        ours = _log("@7")
        extra = ours + _dump("IRO_LoopUnroller (tick 2)", "   0: End")
        self.assertIn("IRO_LoopUnroller (tick 2): only in the variant", wid.diff_report(ours, extra))


if __name__ == "__main__":
    unittest.main()
