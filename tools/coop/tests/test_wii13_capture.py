"""The parts of wii13_capture that need neither the compiler nor mwcc-tools."""
import unittest

from tools.coop import wii13_capture as w


class ReadTest(unittest.TestCase):
    def test_register_operand(self):
        insn = w._insn("ra.insn p=before op=3 line=12 ops=000402002d000000 0100000000000000", {3: "lwz"})
        self.assertEqual((insn.name, insn.line), ("lwz", 12))
        self.assertEqual(insn.regs, [(4, 2, 45)])

    def test_created_by(self):
        f = w.Function("f", 1, [], [], [("stmt", 7, [0, 0, 0, 32, 40]), ("peephole", 0, [0, 0, 0, 32, 44]),
                                        ("end", 0, [0, 0, 0, 32, 50])], [], [])
        self.assertEqual(f.created_by(4, 41), "statement at line 7")
        self.assertEqual(f.created_by(4, 44), "peephole")
        self.assertIn("named locals", f.created_by(4, 35))

    def test_select_takes_lowest_free_register(self):
        nodes = {40: {"n": [41, 3]}, 41: {"n": [40, 3]}, 42: {"n": []}}
        r = w.Round(4, nodes, [41, 40, 42], {}, [3, 4])
        self.assertEqual(w.select_model(r), {41: 4, 40: 31, 42: 3})


if __name__ == "__main__":
    unittest.main()
