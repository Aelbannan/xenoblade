import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools.coop.land import pack, shapes, wave, wave_ops

COLS = wave_ops.COLS


def _row(i, model="hy4"):
    return [f"W9-{i:02d}", model, f"kyoshin/u{i}", f"fn{i}__Fv", "90.0", "2", "64", f"src/u{i}.cpp"]


class _Env(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        t = Path(self.tmp.name)
        self.patches = [mock.patch.object(wave, "WAVES", t / "waves"), mock.patch.object(wave, "PLANS", t / "plans"),
                        mock.patch.object(wave, "HISTORY", t / "hist.jsonl"), mock.patch.object(wave_ops, "ORCH", t / "orch"),
                        mock.patch.object(shapes, "HISTORY", t / "hist.jsonl"), mock.patch.object(shapes, "REGISTRY", t / "shapes.json"),
                        mock.patch.object(shapes, "EXAMPLES", t / "examples")]
        for p in self.patches:
            p.start()
        self.d = wave.WAVES / "W9"
        self.d.mkdir(parents=True)
        wave.PLANS.mkdir()

    def tearDown(self):
        for p in self.patches:
            p.stop()
        self.tmp.cleanup()

    def write_targets(self, rows, sel=None):
        body = lambda rs: "".join("\t".join(r) + "\n" for r in rs)
        (self.d / "targets.tsv").write_text(body(rows))
        (self.d / "targets.sel.tsv").write_text(body(sel if sel is not None else rows))


class CheckPlanTests(_Env):
    def test_ok(self):
        self.write_targets([_row(i) for i in range(12)])
        (self.d / "plan.md").write_text("dropped: none\n")
        self.assertEqual(wave_ops.check_plan("W9"), [])

    def test_errors(self):
        sel = [_row(i) for i in range(12)]
        rows = [_row(i, "ds") for i in range(8)] + [_row(20)]
        rows[0][3] = "other__Fv"
        rows.append(_row(9, "opus"))
        self.write_targets(rows, sel)
        (self.d / "hints").mkdir()
        (self.d / "hints" / "W9-55.md").write_text("x\n")
        errs = "\n".join(wave_ops.check_plan("W9"))
        for frag in ("W9-20: not in the selection", "W9-00: unit/symbol/src changed", "model 'opus'",
                     "more than 6 ds rows", "hint W9-55.md has no target row", "plan.md missing"):
            self.assertIn(frag, errs)


class ReviewDecideTests(_Env):
    def setUp(self):
        super().setUp()
        self.write_targets([_row(i) for i in range(4)])
        for i in range(4):
            (wave.PLANS / f"W9-{i:02d}.patch").write_text("--- a\n")

    def test_check_review_errors(self):
        (self.d / "review.tsv").write_text("W9-00\tland\tok\nW9-01\tmaybe\tx\nW9-02\tretry-ds\tneeds sig\nW9-03\thold\tbad\n")
        errs = "\n".join(wave_ops.check_review("W9"))
        self.assertIn("decision 'maybe'", errs)
        self.assertIn("retry-ds without hints/W9-02.md", errs)
        self.assertIn("W9-03: hold reason must start with [shape:<slug>]", errs)

    def test_decide(self):
        (self.d / "hints").mkdir()
        (self.d / "hints" / "W9-02.md").write_text("callee takes 2 args\n")
        (self.d / "review.tsv").write_text(
            "W9-00\tland\tclean\nW9-01\thold\t[shape:self-view] const u32* view\nW9-02\tretry-ds\tsig\nW9-03\tdrop\tnone\n")
        self.assertTrue(any("needs shapes/self-view.md" in e for e in wave_ops.check_review("W9")))
        (self.d / "shapes").mkdir()
        (self.d / "shapes" / "self-view.md").write_text("re-reading a member through a local pointer\nconst u32* p = &self->flags;\n")
        for t in ("W9-00", "W9-01"):
            (self.d / t / "final" / "src").mkdir(parents=True)
            (self.d / t / "final" / "src" / "a.cpp").write_text("x\n")
        r = wave_ops.decide("W9")
        self.assertEqual(shapes.registry()["self-view"]["desc"], "re-reading a member through a local pointer")
        self.assertTrue((shapes.EXAMPLES / "held" / "W9" / "W9-01" / "final" / "src" / "a.cpp").is_file())
        self.assertTrue((shapes.EXAMPLES / "landed" / "W9" / "W9-00").is_dir())
        self.assertEqual(r["lands"], ["W9-00"])
        self.assertEqual((wave_ops.ORCH / "W9.multi").read_text(), "W9-00\t\t\t\t\n")
        self.assertTrue((wave.PLANS / "held" / "W9-01.patch").is_file())
        self.assertFalse((wave.PLANS / "W9-02.patch").exists())
        self.assertEqual(r["retry_wave"], "W9r")
        rt = (wave.WAVES / "W9r" / "targets.tsv").read_text().split("\t")
        self.assertEqual(rt[:2], ["W9-02", "ds"])
        self.assertTrue((wave.WAVES / "W9r" / "hints" / "W9-02.md").is_file())
        decisions = [json.loads(l)["decision"] for l in wave.HISTORY.read_text().splitlines()]
        self.assertEqual(decisions, ["land", "hold", "hold", "drop"])

    def test_decide_flags_reviewer_edited_patch(self):
        import hashlib
        (self.d / "patch_shas.json").write_text(json.dumps(
            {f"W9-{i:02d}": hashlib.sha1(b"--- a\n").hexdigest() for i in range(4)}))
        (wave.PLANS / "W9-00.patch").write_text("--- a\n(one hunk stripped)\n")
        (self.d / "review.tsv").write_text("W9-00\tland\tok\nW9-01\tland\tok\nW9-02\tdrop\tx\nW9-03\tdrop\tx\n")
        r = wave_ops.decide("W9")
        self.assertEqual(r["edited"], ["W9-00"])
        self.assertEqual(r["symbols"]["W9-01"], "fn1__Fv")
        notes = [json.loads(l).get("note") for l in wave.HISTORY.read_text().splitlines()]
        self.assertEqual(notes[0], "ok (patch edited by reviewer)")

    def test_history_tolerates_decision_lines(self):
        wave.HISTORY.write_text(json.dumps({"wave": "W8", "task": "W8-00", "unit": "u", "symbol": "f", "src_sha": "x"})
                                + "\n" + json.dumps({"wave": "W8", "task": "W8-00", "decision": "drop", "note": ""}) + "\n")
        self.assertEqual(list(wave._history()), [("u", "f")])

    def test_retry_wave_may_not_retry(self):
        (wave.WAVES / "W9r").mkdir()
        (wave.WAVES / "W9r" / "targets.tsv").write_text("\t".join(_row(0, "ds")) + "\n")
        (wave.WAVES / "W9r" / "review.tsv").write_text("W9-00\tretry-ds\tagain\n")
        self.assertTrue(any("decision 'retry-ds'" in e for e in wave_ops.check_review("W9r")))


class ShapeLoopTests(_Env):
    def hold(self, wave_, task, slug):
        wave.record(wave_, task, "hold", f"[shape:{slug}] why")

    def example(self, kind, wave_, task, orig, final):
        for sub, text in (("orig", orig), ("final", final)):
            f = shapes.EXAMPLES / kind / wave_ / task / sub / "src" / "a.cpp"
            f.parent.mkdir(parents=True, exist_ok=True)
            f.write_text(text)

    def test_tiers_and_pack_section(self):
        shapes.save_registry({"self-view": {"desc": "member via local pointer", "example": "const u32* p = &self->f;",
                                            "counter": None}})
        self.hold("W1", "W1-00", "self-view")
        self.assertEqual(shapes.pack_section(), "")  # one hold: not yet advisory
        self.hold("W1", "W1-03", "self-view")
        self.assertIn("**self-view** (rejected 2x)", shapes.pack_section())
        t = shapes.tally()["self-view"]
        self.assertEqual(shapes.status("self-view", t, shapes.registry()), "advisory")
        self.hold("W2r", "W2-05", "self-view")
        t = shapes.tally()["self-view"]
        self.assertEqual((t["count"], t["waves"]), (3, {"W1", "W2"}))
        self.assertEqual(shapes.status("self-view", t, shapes.registry()), "promote")
        shapes.save_registry({"self-view": {"desc": "d", "example": "", "counter": None, "enforceable": False}})
        self.assertEqual(shapes.status("self-view", t, shapes.registry()), "advisory")

    def test_check_counter(self):
        view = "void f(S* self) {\n    const u32* p = &self->flags;\n}\n"
        shapes.save_registry({"self-view": {"desc": "d", "example": "", "counter": "scalar_ptr_alias"}})
        self.hold("W1", "W1-00", "self-view")
        self.example("held", "W1", "W1-00", "void f(S* self) {}\n", view)
        self.example("landed", "W1", "W1-02", "int a;\n", "int b;\n")
        self.assertEqual(shapes.check_counter("self-view"), [])
        self.example("landed", "W1", "W1-04", "int a;\n", view)
        self.assertTrue(any("false positive" in e for e in shapes.check_counter("self-view")))
        shapes.save_registry({"self-view": {"desc": "d", "example": "", "counter": "no_such"}})
        self.assertTrue(any("not a bans.py counter" in e for e in shapes.check_counter("self-view")))


class GateAlarmTests(unittest.TestCase):
    def test_counts_ban_rejections_per_counter(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        log, fu = Path(tmp.name) / "a.log", Path(tmp.name) / "fu.md"
        log.write_text("GROUP 0 (4): T1 T2 T3 T4\n"
                       "REVERTED T1: hard:main/a:ban:self_view +1; lost:main/a\n"
                       "REVERTED T2: hard:main/b:ban:self_view +2\n"
                       "REVERTED T3: hard:main/c:ban:self_view +1; hard:main/c:label +1\n"
                       "REVERTED T4: lost:main/d\n"
                       "APPLIED OK T5\n")
        self.assertEqual(wave_ops.gate_alarm(log), {"self_view": ["T1", "T2", "T3"]})
        self.assertEqual(wave_ops.gate_alarm(log, max_rejects=3), {})
        fu.write_text("# Follow-ups\n")
        wave_ops.record_alarm("W9", wave_ops.gate_alarm(log), fu)
        self.assertIn("- W9: ban:self_view rejected 3 plans (T1, T2, T3)", fu.read_text())


class PermissionTests(unittest.TestCase):
    R = str(wave.ROOT)

    def c(self, cmd):
        return wave_ops.classify_permission({"agentId": "a1", "id": "r1", "request": {"input": {"command": cmd}}})[0]

    def test_allow_in_repo(self):
        self.assertEqual(self.c(f"cd {self.R} && .venv/bin/python3 tools/coop/hexdiff.py u --symbol f 2>/dev/null"), "allow")
        self.assertEqual(self.c("cat /tmp/xb/packs/W2-01.md"), "allow")

    def test_deny(self):
        for cmd in ("git status", f"cd {self.R}; git diff", "cat /etc/passwd", "ls ~/Documents",
                    f"cat {self.R}/../secret", "rm -rf /tmp/xb/W2-01", "XB_LAND_OWNER=1 python -m tools.coop.land apply q",
                    f"vim {self.R}/src/a.ctx.c"):
            self.assertEqual(self.c(cmd), "deny", cmd)
        self.assertEqual(wave_ops.classify_permission({"agentId": "a", "id": "r"})[0], "deny")

    def test_handle_only_our_agents(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        with mock.patch.object(wave, "WAVES", Path(tmp.name)):
            (Path(tmp.name) / "W9").mkdir()
            (Path(tmp.name) / "W9" / "agents.json").write_text(json.dumps({"W9-00": {"id": "abc123", "model": "hy4", "started": 0}}))
            pending = [{"agentId": "abc123", "id": "r1", "request": {"command": "git log"}},
                       {"agentId": "zzz999", "id": "r2", "request": {"command": "cat /etc/hosts"}}]
            calls = []

            def runner(*args):
                calls.append(args)
                out = json.dumps(pending) if args[:2] == ("permit", "ls") else ""
                return subprocess.CompletedProcess(args, 0, out, "")
            log = wave_ops.handle_permissions("W9", runner)
        self.assertEqual(calls[1], ("permit", "deny", "abc123", "r1"))
        self.assertEqual(len(calls), 2)  # the foreign agent's request is left alone
        self.assertIn("git", log[0])


class LaunchTests(_Env):
    def test_throttles_ds_and_is_idempotent(self):
        self.write_targets([_row(0), _row(1, "ds"), _row(2, "ds"), _row(3, "ds"), _row(4)])
        for i in range(5):
            (self.d / f"W9-{i:02d}.prompt").write_text("go\n")
        n = iter(range(100))
        runner = lambda *a: subprocess.CompletedProcess(a, 0, f"id{next(n)}\n", "")
        first = wave_ops.launch("W9", ds_max=2, runner=runner)
        self.assertEqual([l.split("\t")[0] for l in first], ["W9-00", "W9-01", "W9-02", "W9-04"])
        self.assertEqual(wave_ops.launch("W9", ds_max=2, runner=runner), [])
        (self.d / "W9-01.result").write_text("DONE\n")
        self.assertEqual([l.split("\t")[0] for l in wave_ops.launch("W9", ds_max=2, runner=runner)], ["W9-03"])


class SelectAndUnitModeTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "src" / "kyoshin").mkdir(parents=True)
        self.census_path = self.root / "census.json"
        self.hist_path = self.root / "hist.jsonl"
        self.waves_dir = self.root / "waves"
        self.plans_dir = self.root / "plans"
        self.patches = [
            mock.patch.object(wave, "ROOT", self.root),
            mock.patch.object(pack, "ROOT", self.root),
            mock.patch.object(wave, "CENSUS", self.census_path),
            mock.patch.object(wave, "HISTORY", self.hist_path),
            mock.patch.object(wave, "WAVES", self.waves_dir),
            mock.patch.object(wave, "PLANS", self.plans_dir),
        ]
        for p in self.patches:
            p.start()

    def tearDown(self):
        for p in self.patches:
            p.stop()
        pack._INCLUDER_CACHE.pop(self.root.resolve(), None)
        self.tmp.cleanup()

    def _mk_unit(self, name: str, cpp: str = "void f() {}\n", hpp: str | None = "class Foo {};\n"):
        p = self.root / "src" / f"{name}.cpp"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(cpp)
        if hpp is not None:
            p.with_suffix(".hpp").write_text(hpp)
        return p

    def test_symbol_class_parsing(self):
        self.assertEqual(wave._symbol_class("foo__Q22cf13CfGameManagerFv"), "cf::CfGameManager")
        self.assertEqual(wave._symbol_class("__ct__5CProcFPCc"), "CProc")
        self.assertEqual(wave._symbol_class("__dt__8CDesktopFv"), "CDesktop")
        self.assertEqual(wave._symbol_class("foo__Fv"), "")
        self.assertEqual(wave._symbol_class("GXSetCPUFifo"), "")
        self.assertEqual(wave._symbol_class("f__Q24nw4r21@unnamed@g3d_xsi_cpp@Fv"), "")

    def test_inverted_pool_leverage_and_survivors_pool(self):
        self._mk_unit("kyoshin/Wall")
        self._mk_unit("kyoshin/LowDensity")
        self._mk_unit("kyoshin/HighDensity")
        self._mk_unit("kyoshin/RegOnly")
        self._mk_unit("kyoshin/TooBig")
        self._mk_unit("kyoshin/Tried")
        self._mk_unit("kyoshin/Unpaired")

        tried_sha = wave._file_sha("src/kyoshin/Tried.cpp")
        self.hist_path.write_text(json.dumps({
            "wave": "W1", "task": "W1-00", "unit": "kyoshin/Tried",
            "symbol": "triedFn", "src_sha": tried_sha,
        }) + "\n")

        self.census_path.write_text(json.dumps({"units": {
            # 95% survivor wall: excluded from default 50-90%, included in --pool survivors
            "kyoshin/Wall": [{"symbol": "wallFn", "mark": "✗", "objdiff_percent": 95.0, "structural": 1, "retail_size": 80, "unpaired": False}],
            # Low structural density: 600B / 6 st = 100 B/st (even at lower 70%)
            "kyoshin/LowDensity": [{"symbol": "lowDensFn", "mark": "✗", "objdiff_percent": 70.0, "structural": 6, "retail_size": 600, "unpaired": False}],
            # Higher % (88%) but higher density: 40B / 2 st = 20 B/st
            "kyoshin/HighDensity": [{"symbol": "highDensFn", "mark": "✗", "objdiff_percent": 88.0, "structural": 2, "retail_size": 40, "unpaired": False}],
            # Regalloc-only (structural 0): excluded in both pools
            "kyoshin/RegOnly": [{"symbol": "regFn", "mark": "✗", "objdiff_percent": 85.0, "structural": 0, "retail_size": 200, "unpaired": False}],
            # Over 0x400 size cap: excluded
            "kyoshin/TooBig": [{"symbol": "bigFn", "mark": "✗", "objdiff_percent": 70.0, "structural": 5, "retail_size": 0x404, "unpaired": False}],
            # Already tried at same sha: excluded
            "kyoshin/Tried": [{"symbol": "triedFn", "mark": "✗", "objdiff_percent": 75.0, "structural": 4, "retail_size": 300, "unpaired": False}],
            # Unpaired: excluded
            "kyoshin/Unpaired": [{"symbol": "unpFn", "mark": "?", "objdiff_percent": 75.0, "structural": 2, "retail_size": 200, "unpaired": True}],
        }}))

        picked = wave.select("W10", n=10, dry=True)
        self.assertEqual([r["symbol"] for r in picked], ["lowDensFn", "highDensFn"])
        self.assertFalse((self.waves_dir / "W10").exists())  # dry=True writes nothing

        survivors = wave.select("W10", n=10, pool="survivors", dry=True)
        self.assertEqual([r["symbol"] for r in survivors], ["wallFn", "highDensFn"])

    def test_leverage_ranks_completion_and_shared_class(self):
        # All three units have identical density (200B / 4 st = 50 B/st) and identical % (75%).
        # CloseDone has 1 remaining fn; SharedA/SharedB/SharedC share class CShared (2 peers each)
        # while Lone has no peers and 5 remaining fns.
        self._mk_unit("kyoshin/CloseDone")
        self._mk_unit("kyoshin/SharedA")
        self._mk_unit("kyoshin/SharedB")
        self._mk_unit("kyoshin/SharedC")
        self._mk_unit("kyoshin/Lone")

        def _filler(n):
            return [{"symbol": f"fill{i}", "mark": "✗", "objdiff_percent": 40.0, "structural": 5, "retail_size": 100, "unpaired": False} for i in range(n)]

        self.census_path.write_text(json.dumps({"units": {
            "kyoshin/CloseDone": [{"symbol": "closeFn", "mark": "✗", "objdiff_percent": 75.0, "structural": 4, "retail_size": 200, "unpaired": False}],
            "kyoshin/SharedA": [{"symbol": "a__7CSharedFv", "mark": "✗", "objdiff_percent": 75.0, "structural": 4, "retail_size": 200, "unpaired": False}] + _filler(4),
            "kyoshin/SharedB": [{"symbol": "b__7CSharedFv", "mark": "✗", "objdiff_percent": 75.0, "structural": 4, "retail_size": 200, "unpaired": False}] + _filler(4),
            "kyoshin/SharedC": [{"symbol": "c__7CSharedFv", "mark": "✗", "objdiff_percent": 75.0, "structural": 4, "retail_size": 200, "unpaired": False}] + _filler(4),
            "kyoshin/Lone": [{"symbol": "loneFn", "mark": "✗", "objdiff_percent": 75.0, "structural": 4, "retail_size": 200, "unpaired": False}] + _filler(4),
        }}))

        picked = [r["symbol"] for r in wave.select("W11", n=10, dry=True)]
        # CloseDone (1 rem -> 3x boost) first, then SharedA/B/C (class peers boost) ahead of Lone (5 rem, 0 peers).
        self.assertEqual(picked[0], "closeFn")
        self.assertEqual(picked[-1], "loneFn")
        self.assertEqual(set(picked[1:4]), {"a__7CSharedFv", "b__7CSharedFv", "c__7CSharedFv"})

    def test_unit_mode_selection_and_collect_per_symbol_history(self):
        self._mk_unit("kyoshin/OneLeft", "void a() {}\n")
        self._mk_unit("kyoshin/TwoLeft", "void b1() {}\nvoid b2() {}\n")
        self._mk_unit("kyoshin/OneDense", "void d() {}\n")
        self._mk_unit("kyoshin/FourLeft")
        self._mk_unit("kyoshin/HugeUnit")
        self._mk_unit("kyoshin/UnpairedUnit")
        self._mk_unit("kyoshin/RegUnit")

        self.census_path.write_text(json.dumps({"units": {
            "kyoshin/OneLeft": [
                {"symbol": "done", "mark": "✓", "objdiff_percent": 100.0, "structural": 0, "retail_size": 100, "unpaired": False},
                {"symbol": "a", "mark": "✗", "objdiff_percent": 75.0, "structural": 4, "retail_size": 200, "unpaired": False},
            ],
            "kyoshin/TwoLeft": [
                {"symbol": "b1", "mark": "✗", "objdiff_percent": 80.0, "structural": 3, "retail_size": 120, "unpaired": False},
                {"symbol": "b2", "mark": "✗", "objdiff_percent": 60.0, "structural": 5, "retail_size": 200, "unpaired": False},
            ],
            # 1-left unit with awful diff density (100 diffs in 200B) should rank below clean TwoLeft
            "kyoshin/OneDense": [
                {"symbol": "d", "mark": "✗", "objdiff_percent": 35.0, "structural": 100, "retail_size": 200, "unpaired": False},
            ],
            "kyoshin/FourLeft": [
                {"symbol": f"c{i}", "mark": "✗", "objdiff_percent": 80.0, "structural": 2, "retail_size": 40, "unpaired": False}
                for i in range(4)
            ],
            "kyoshin/HugeUnit": [
                {"symbol": "h1", "mark": "✗", "objdiff_percent": 80.0, "structural": 5, "retail_size": 0x804, "unpaired": False},
            ],
            "kyoshin/UnpairedUnit": [
                {"symbol": "u1", "mark": "?", "objdiff_percent": None, "structural": 1, "retail_size": 80, "unpaired": True},
            ],
            "kyoshin/RegUnit": [
                {"symbol": "r1", "mark": "✗", "objdiff_percent": 95.0, "structural": 0, "retail_size": 80, "unpaired": False},
            ],
        }}))

        picked = wave.select("WU", n=10, mode="unit")
        self.assertEqual([r["unit"] for r in picked], ["kyoshin/OneLeft", "kyoshin/TwoLeft", "kyoshin/OneDense"])
        self.assertEqual(picked[1]["symbol"], "b1,b2")
        self.assertEqual(picked[1]["size"], 320)

        # Simulate collect on WU and confirm per-symbol history entries are written.
        d = self.waves_dir / "WU"
        for r in picked:
            task = r["task"]
            (d / f"{task}.files").write_text(r["src"] + "\n")
            orig = d / task / "orig" / r["src"]
            orig.parent.mkdir(parents=True, exist_ok=True)
            orig.write_text((self.root / r["src"]).read_text())
            (d / f"{task}.result").write_text(f"PARTIAL {task}: matched b1\n")
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]):
            wave.collect("WU")
        hist_syms = [(json.loads(l)["unit"], json.loads(l)["symbol"]) for l in self.hist_path.read_text().splitlines()]
        self.assertEqual(
            hist_syms,
            [("kyoshin/OneLeft", "a"), ("kyoshin/TwoLeft", "b1"), ("kyoshin/TwoLeft", "b2"), ("kyoshin/OneDense", "d")],
        )
        # Re-selecting at the same source sha skips all tried units now.
        self.assertEqual(wave.select("WU2", n=10, mode="unit", dry=True), [])

    def test_hub_header_transitive_and_lib_header_ownership(self):
        # Direct hub (>10 TUs) + transitive hub (via umbrella header included by >10 TUs)
        cpp = '#include "Hub.hpp"\n\nvoid fnA() {\n    int x = 1;\n}\n\nvoid fnB() {\n    int y = 2;\n}\n'
        hpp = "class Hub {\npublic:\n    int mVal;\n    void fnA();\n    void fnB();\n};\n"
        self._mk_unit("kyoshin/Hub", cpp, hpp)
        self._mk_unit("kyoshin/TransHub", '#include "kyoshin/TransHub.hpp"\n', "class TransHub {};\n")
        (self.root / "src" / "kyoshin" / "Umbrella.hpp").write_text('#include "kyoshin/TransHub.hpp"\n')
        for i in range(11):
            self._mk_unit(f"kyoshin/User{i}", '#include "kyoshin/Hub.hpp"\n#include "kyoshin/Umbrella.hpp"\n', hpp=None)

        # Non-hub library unit under libs/monolib/src/... with header under libs/monolib/include/monolib/...
        lib_cpp = self.root / "libs" / "monolib" / "src" / "core" / "OwnLib.cpp"
        lib_hpp = self.root / "libs" / "monolib" / "include" / "monolib" / "core" / "OwnLib.hpp"
        lib_cpp.parent.mkdir(parents=True, exist_ok=True)
        lib_hpp.parent.mkdir(parents=True, exist_ok=True)
        lib_cpp.write_text('#include "monolib/core/OwnLib.hpp"\nvoid g() {}\n')
        lib_hpp.write_text("class OwnLib {};\n")

        files, hub_hdr, n_inc = pack.owned_files("kyoshin/Hub", root=self.root)
        self.assertEqual(files, ["src/kyoshin/Hub.cpp"])
        self.assertEqual(hub_hdr, "src/kyoshin/Hub.hpp")
        self.assertEqual(n_inc, 12)

        t_files, t_hub, t_inc = pack.owned_files("kyoshin/TransHub", root=self.root)
        self.assertEqual(t_files, ["src/kyoshin/TransHub.cpp"])
        self.assertEqual(t_hub, "src/kyoshin/TransHub.hpp")
        self.assertEqual(t_inc, 12)

        l_files, l_hub, l_inc = pack.owned_files("monolib/src/core/OwnLib", root=self.root)
        self.assertEqual(l_files, ["libs/monolib/src/core/OwnLib.cpp", "libs/monolib/include/monolib/core/OwnLib.hpp"])
        self.assertIsNone(l_hub)
        self.assertEqual(l_inc, 0)

        with mock.patch.object(pack, "_hexdiff", side_effect=lambda u, s: f"DIFF {s}"):
            md = pack.build("kyoshin/Hub", "fnA,fnB", "WU-00")
        # Hub header excluded from ## Files list, marked read-only, class decl + includes shown once.
        files_block = md.split("## Files", 1)[1].split("\n\n(only", 1)[0]
        self.assertIn("- src/kyoshin/Hub.cpp", files_block)
        self.assertNotIn("Hub.hpp", files_block)
        self.assertIn("READ-ONLY", md)
        self.assertIn("BLOCKED <class>: <what>", md)
        self.assertEqual(md.count("Includes of src/kyoshin/Hub.cpp:"), 1)
        self.assertEqual(md.count("## Class / header declarations"), 1)
        self.assertIn("class Hub {", md)
        self.assertIn("## Function 1/2: `fnA`", md)
        self.assertIn("## Function 2/2: `fnB`", md)
        self.assertIn("DIFF fnA", md)
        self.assertIn("DIFF fnB", md)
        # Prompt also states the 2-file ownership and BLOCKED rule.
        self.assertIn("BLOCKED {task}: <class>: <what>", wave.PROMPT)
        self.assertIn("non-hub header", wave.PROMPT)


if __name__ == "__main__":
    unittest.main()
