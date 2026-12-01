import io
import json
import os
import subprocess
import tempfile
import unittest
from contextlib import redirect_stderr
from pathlib import Path
from unittest import mock

from tools.coop.land import ledger, pack, runner, shapes, wave, wave_ops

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

    def test_launch_respects_trimmed_targets_sel(self):
        # WREG2 scenario: targets.tsv has W9-00..02, but W9-00 was trimmed from targets.sel.tsv.
        self.write_targets([_row(0), _row(1), _row(2)], sel=[_row(1), _row(2)])
        for i in range(3):
            (self.d / f"W9-{i:02d}.prompt").write_text("go\n")
        n = iter(range(10))
        runner = lambda *a: subprocess.CompletedProcess(a, 0, f"id{next(n)}\n", "")
        launched = wave_ops.launch("W9", ds_max=2, runner=runner)
        self.assertEqual([l.split("\t")[0] for l in launched], ["W9-01", "W9-02"])

    def test_launch_from_targets_sel_only(self):
        # Only targets.sel.tsv exists (no targets.tsv).
        (self.d / "targets.sel.tsv").write_text("\t".join(_row(1)) + "\n")
        (self.d / "W9-01.prompt").write_text("go\n")
        runner = lambda *a: subprocess.CompletedProcess(a, 0, "id0\n", "")
        launched = wave_ops.launch("W9", ds_max=2, runner=runner)
        self.assertEqual([l.split("\t")[0] for l in launched], ["W9-01"])

    def test_launch_preserves_planner_trimmed_targets_tsv(self):
        # Opus planner workflow: targets.sel.tsv has 3 rows (hy4), planner trimmed targets.tsv to 2 rows (1 ds).
        self.write_targets([_row(0, "ds"), _row(2, "hy4")], sel=[_row(0), _row(1), _row(2)])
        (self.d / "W9-00.prompt").write_text("go\n")
        (self.d / "W9-02.prompt").write_text("go\n")
        n = iter(range(10))
        runner = lambda *a: subprocess.CompletedProcess(a, 0, f"id{next(n)}\n", "")
        launched = wave_ops.launch("W9", ds_max=2, runner=runner)
        self.assertEqual(
            [(l.split("\t")[0], l.split("\t")[1]) for l in launched],
            [("W9-00", wave.MODELS["ds"]), ("W9-02", wave.MODELS["hy4"])],
        )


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


class PlanPoolTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "src" / "kyoshin").mkdir(parents=True)
        (self.root / "build" / "us").mkdir(parents=True)
        self.hist_path = self.root / "hist.jsonl"
        self.waves_dir = self.root / "waves"
        self.plans_dir = self.root / "plans"
        self.packs_dir = self.root / "packs"
        self.orch_dir = self.root / "orch"
        self.patches = [
            mock.patch.object(wave, "ROOT", self.root),
            mock.patch.object(pack, "ROOT", self.root),
            mock.patch.object(wave, "HISTORY", self.hist_path),
            mock.patch.object(wave, "WAVES", self.waves_dir),
            mock.patch.object(wave, "PLANS", self.plans_dir),
            mock.patch.object(wave, "PACKS", self.packs_dir),
            mock.patch.object(wave_ops, "ORCH", self.orch_dir),
            mock.patch.object(shapes, "HISTORY", self.hist_path),
            mock.patch.object(shapes, "REGISTRY", self.root / "shapes.json"),
            mock.patch.object(shapes, "EXAMPLES", self.root / "examples"),
        ]
        for p in self.patches:
            p.start()

    def tearDown(self):
        for p in self.patches:
            p.stop()
        pack._INCLUDER_CACHE.pop(self.root.resolve(), None)
        self.tmp.cleanup()

    def _mk_unit(self, name: str, cpp: str = "void f() {}\n", hpp: str | None = "class C {};\n"):
        p = self.root / "src" / f"{name}.cpp"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(cpp)
        if hpp is not None:
            p.with_suffix(".hpp").write_text(hpp)
        return p

    def _write_report(self, units: dict[str, list[tuple[str, float]]]) -> Path:
        rep = {
            "units": [
                {
                    "name": f"main/{u}",
                    "functions": [{"name": fn, "fuzzy_match_percent": pct} for fn, pct in fns],
                }
                for u, fns in units.items()
            ]
        }
        p = self.root / "build" / "us" / "report.json"
        p.write_text(json.dumps(rep))
        return p

    def _entry(
        self,
        unit: str,
        symbol: str,
        root_cause: str = "padded_string_array_size",
        *,
        size: int = 100,
        pct: float = 99.5,
        mechanical: bool = False,
        edits: list[dict] | None = None,
        summary: str = "fix data",
        evidence: list[str] | None = None,
    ) -> dict:
        if edits is None:
            edits = [{"file": f"src/{unit}.cpp", "action": f"fix {symbol}"}]
        return {
            "unit": f"main/{unit}",
            "source_path": f"src/{unit}.cpp",
            "symbol": symbol,
            "size": size,
            "pct": pct,
            "root_cause": root_cause,
            "summary": summary,
            "proposed_edits": edits,
            "evidence": evidence if evidence is not None else [],
            "mechanical": mechanical,
        }

    def test_select_skips_matched_mechanical_config_only_and_groups_by_tu(self):
        self._mk_unit("kyoshin/GroupTU", "void fn1() {}\nvoid fn2() {}\nvoid fnDone() {}\n")
        self._mk_unit("kyoshin/SingleTU", "void one() {}\n")
        self._mk_unit("kyoshin/ConfigOnlyTU", "void cfg() {}\n")
        self._mk_unit("kyoshin/MechTU", "void mech() {}\n")
        self._mk_unit("kyoshin/WeakSkipTU", "void weak() {}\n")
        self._mk_unit("kyoshin/PsSkipTU", "void ps() {}\n")
        self._mk_unit("kyoshin/MixedCfgTU", "void flt() {}\n")

        self._write_report({
            "kyoshin/GroupTU": [("fn1", 99.0), ("fn2", 98.0), ("fnDone", 100.0)],
            "kyoshin/SingleTU": [("one", 99.5)],
            "kyoshin/MixedCfgTU": [("flt", 99.2)],
        })
        plan_path = self.root / "plan.json"
        plan_path.write_text(json.dumps({"functions": [
            self._entry("kyoshin/GroupTU", "fn1", "source_data_section_or_def", size=200, pct=99.0),
            self._entry("kyoshin/GroupTU", "fn2", "source_data_section_or_def", size=100, pct=98.0),
            self._entry("kyoshin/GroupTU", "fnDone", "source_data_section_or_def", size=80, pct=99.0),
            self._entry("kyoshin/SingleTU", "one", "duplicate_local_def", size=60, pct=99.5),
            self._entry("kyoshin/ConfigOnlyTU", "cfg", "extern_linkage_or_name_mismatch",
                        edits=[{"file": "config/us/symbols.txt", "action": "rename"}]),
            self._entry("kyoshin/MechTU", "mech", "split_ownership", mechanical=True),
            self._entry("kyoshin/WeakSkipTU", "weak", "weak_string_dedup_and_header_name"),
            self._entry("kyoshin/PsSkipTU", "ps", "ps_asm_sda21_limitation"),
            self._entry("kyoshin/MixedCfgTU", "flt", "wrong_float_literal_value", size=120,
                        edits=[
                            {"file": "src/kyoshin/MixedCfgTU.cpp", "action": "change 1.0f -> 2.0f"},
                            {"file": "config/us/symbols.txt", "action": "already done"},
                        ]),
        ]}))

        picked = wave.select("WP", n=10, pool="plan", plan_path=plan_path, dry=False)
        # GroupTU (2 fns) first, then MixedCfgTU (1 fn, 120B) ahead of SingleTU (1 fn, 60B).
        self.assertEqual([r["unit"] for r in picked], ["kyoshin/GroupTU", "kyoshin/MixedCfgTU", "kyoshin/SingleTU"])
        self.assertEqual(picked[0]["symbol"], "fn1,fn2")  # fnDone skipped (100% in report.json)
        self.assertEqual(picked[0]["structural"], 0)
        self.assertEqual(picked[0]["size"], 300)
        self.assertEqual(picked[0]["pct"], 98.67)

        # targets.tsv has the exact 8-column pipeline format and plan_meta.json is persisted.
        tsv_lines = (self.waves_dir / "WP" / "targets.tsv").read_text().splitlines()
        self.assertEqual(len(tsv_lines), 3)
        self.assertEqual(len(tsv_lines[0].split("\t")), 8)
        meta = json.loads((self.waves_dir / "WP" / wave.PLAN_META).read_text())
        self.assertEqual(set(meta["entries"]["kyoshin/GroupTU"]), {"fn1", "fn2"})

    def test_select_causes_filter(self):
        self._mk_unit("kyoshin/MixTU", "void a() {}\nvoid b() {}\n")
        self._mk_unit("kyoshin/PadTU", "void c() {}\n")
        plan_path = self.root / "plan.json"
        plan_path.write_text(json.dumps({"functions": [
            self._entry("kyoshin/MixTU", "a", "wrong_float_literal_value"),
            self._entry("kyoshin/MixTU", "b", "extern_linkage_or_name_mismatch"),
            self._entry("kyoshin/PadTU", "c", "padded_string_array_size"),
        ]}))

        only_flt = wave.select("WP", pool="plan", plan_path=plan_path,
                               causes=["wrong_float_literal_value"], dry=True)
        self.assertEqual([(r["unit"], r["symbol"]) for r in only_flt], [("kyoshin/MixTU", "a")])

        two = wave.select("WP", pool="plan", plan_path=plan_path,
                          causes=["padded_string_array_size", "extern_linkage_or_name_mismatch"], dry=True)
        self.assertEqual({(r["unit"], r["symbol"]) for r in two},
                         {("kyoshin/MixTU", "b"), ("kyoshin/PadTU", "c")})

    def test_select_hub_and_reserved_exclusion(self):
        # HubEdit proposes editing HubEdit.hpp (>10 includers) -> excluded.
        # HubCppOnly has a hub header (>10 includers) but only edits HubCppOnly.cpp -> selected, header excluded.
        self._mk_unit("kyoshin/HubEdit", '#include "kyoshin/HubEdit.hpp"\nvoid h1() {}\n', "class HubEdit {};\n")
        self._mk_unit("kyoshin/HubCppOnly", '#include "kyoshin/HubCppOnly.hpp"\nvoid h2() {}\n', "class HubCppOnly {};\n")
        for i in range(11):
            self._mk_unit(f"kyoshin/Inc{i}",
                          '#include "kyoshin/HubEdit.hpp"\n#include "kyoshin/HubCppOnly.hpp"\n', hpp=None)

        # Reserved source TUs -> always excluded.
        self._mk_unit("kyoshin/CScnEnvLgtCtrl", "void r1() {}\n")
        self._mk_unit("kyoshin/CCol3", "void r2() {}\n")
        self._mk_unit("kyoshin/CCol4", "void r3() {}\n")
        self._mk_unit("kyoshin/CViewFrame", "void r4() {}\n")

        # CfObject*.hpp is reserved: editing .cpp is allowed (without owning .hpp); editing .hpp is excluded.
        self._mk_unit("kyoshin/CfObjectColl", '#include "kyoshin/CfObjectColl.hpp"\nvoid ok() {}\n',
                      "class CfObjectColl {};\n")
        self._mk_unit("kyoshin/CfObjectBad", '#include "kyoshin/CfObjectBad.hpp"\nvoid bad() {}\n',
                      "class CfObjectBad {};\n")

        plan_path = self.root / "plan.json"
        plan_path.write_text(json.dumps({"functions": [
            self._entry("kyoshin/HubEdit", "h1",
                        edits=[{"file": "src/kyoshin/HubEdit.hpp", "action": "edit hub"}]),
            self._entry("kyoshin/HubCppOnly", "h2",
                        edits=[{"file": "src/kyoshin/HubCppOnly.cpp", "action": "edit cpp only"}]),
            self._entry("kyoshin/CScnEnvLgtCtrl", "r1"),
            self._entry("kyoshin/CCol3", "r2"),
            self._entry("kyoshin/CCol4", "r3"),
            self._entry("kyoshin/CViewFrame", "r4"),
            self._entry("kyoshin/CfObjectColl", "ok",
                        edits=[{"file": "src/kyoshin/CfObjectColl.cpp", "action": "fix extern in cpp"}]),
            self._entry("kyoshin/CfObjectBad", "bad",
                        edits=[{"file": "src/kyoshin/CfObjectBad.hpp", "action": "edit reserved hpp"}]),
        ]}))

        picked = wave.select("WP", n=20, pool="plan", plan_path=plan_path, dry=True)
        self.assertEqual({r["unit"] for r in picked}, {"kyoshin/HubCppOnly", "kyoshin/CfObjectColl"})

        # Verify owned_files drops reserved CfObjectColl.hpp and marks it excluded.
        owned, excl, _ = pack.owned_files("kyoshin/CfObjectColl", root=self.root)
        self.assertEqual(owned, ["src/kyoshin/CfObjectColl.cpp"])
        self.assertEqual(excl, "src/kyoshin/CfObjectColl.hpp")
        self.assertEqual(pack.owned_files("kyoshin/CCol3", root=self.root)[0], [])

    def test_prep_injects_plan_diagnosis_into_pack_and_prompt(self):
        self._mk_unit(
            "kyoshin/CfObjectColl",
            '#include "kyoshin/CfObjectColl.hpp"\nvoid fnA() {}\nvoid fnB() {}\n',
            "class CfObjectColl {};\n",
        )
        self._mk_unit("kyoshin/Solo", "void soloFn() {}\n", "class Solo {};\n")

        plan_path = self.root / "plan.json"
        plan_path.write_text(json.dumps({"functions": [
            self._entry(
                "kyoshin/CfObjectColl", "fnA", "padded_string_array_size",
                summary="Padded string array in CfObjectColl.cpp.",
                edits=[{"file": "src/kyoshin/CfObjectColl.cpp", "action": "Drop [8] padding on sTag."}],
                evidence=["retail .rodata size 6B vs decomp 8B"],
            ),
            self._entry(
                "kyoshin/CfObjectColl", "fnB", "padded_string_array_size",
                summary="Padded string array in CfObjectColl.cpp.",
                edits=[{"file": "src/kyoshin/CfObjectColl.cpp", "action": "Drop [8] padding on sTag."}],
                evidence=["retail .rodata size 6B vs decomp 8B"],
            ),
            self._entry(
                "kyoshin/Solo", "soloFn", "wrong_float_literal_value",
                summary="Wrong float literal 0.001f vs 0.01f.",
                edits=[{"file": "src/kyoshin/Solo.cpp", "action": "Change 0.001f to 0.01f."}],
                evidence=["retail .sdata2 word 0x3c23d70a"],
            ),
        ]}))

        wave.select("WP", n=10, pool="plan", plan_path=plan_path, dry=False)
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", side_effect=lambda u, s: f"DIFF {s}"):
            rows = wave.prep("WP")

        self.assertEqual(len(rows), 2)
        # Task 0 is multi-function CfObjectColl (fnA, fnB).
        pack0 = (self.packs_dir / "WP-00.md").read_text()
        prompt0 = (self.waves_dir / "WP" / "WP-00.prompt").read_text()
        files0 = (self.waves_dir / "WP" / "WP-00.files").read_text().splitlines()
        self.assertEqual(files0, ["src/kyoshin/CfObjectColl.cpp"])
        self.assertIn("reserved header and is READ-ONLY", pack0)
        for text in (pack0, prompt0):
            self.assertIn("padded_string_array_size", text)
            self.assertIn("Drop [8] padding on sTag.", text)
            self.assertIn("retail .rodata size 6B vs decomp 8B", text)
            self.assertIn("Fix the data/declaration, don't touch instruction-generating code;", text)
            self.assertIn("never add an extern to paper over missing data; never forced-section padding.", text)
            self.assertIn("hexdiff", text)
            self.assertIn("✓", text)
        # Identical diagnosis across fnA & fnB is deduplicated to a single heading in the pack.
        self.assertEqual(pack0.count("### `padded_string_array_size`"), 1)

        # Task 1 is single-function Solo.
        pack1 = (self.packs_dir / "WP-01.md").read_text()
        prompt1 = (self.waves_dir / "WP" / "WP-01.prompt").read_text()
        for text in (pack1, prompt1):
            self.assertIn("wrong_float_literal_value", text)
            self.assertIn("Change 0.001f to 0.01f.", text)
            self.assertIn("retail .sdata2 word 0x3c23d70a", text)
            self.assertIn("Fix the data/declaration, don't touch instruction-generating code;", text)
            self.assertIn("✓", text)

    def test_check_plan_small_plan_wave_and_decide_preserves_plan_meta(self):
        self._mk_unit("kyoshin/OnlyOne", "void one() {}\n")
        plan_path = self.root / "plan.json"
        plan_path.write_text(json.dumps({"functions": [
            self._entry("kyoshin/OnlyOne", "one", "wrong_float_literal_value"),
        ]}))
        wave.select("WP", n=10, pool="plan", plan_path=plan_path, dry=False)
        d = self.waves_dir / "WP"
        (d / "plan.md").write_text("kept 1 plan task\n")
        self.assertEqual(wave_ops.check_plan("WP"), [])

        # Retry wave inherits plan_meta.json.
        (d / "hints").mkdir()
        (d / "hints" / "WP-00.md").write_text("try literal 2.0f\n")
        (d / "review.tsv").write_text("WP-00\tretry-ds\tneeds ds\n")
        r = wave_ops.decide("WP")
        self.assertEqual(r["retry_wave"], "WPr")
        self.assertTrue((self.waves_dir / "WPr" / wave.PLAN_META).is_file())

    def test_regalloc_plan_select_zero_structural_and_pack_rules(self):
        self._mk_unit(
            "kyoshin/RegTU",
            "void fnA() {}\nvoid fnMech() {}\nvoid fnCapFail() {}\n",
            "class RegTU {};\n",
        )
        self._write_report({
            "kyoshin/RegTU": [("fnA", 99.1), ("fnMech", 98.5), ("fnCapFail", 97.0)],
        })
        reg_rule = (
            "Honest source only (PLAN.md §17): no `register` keyword, no `asm`, "
            "no fake temporaries whose only purpose is steering registers, no `#pragma`. "
            "Acceptance: ✓ via hexdiff (and no existing ✓ in the unit may regress)."
        )
        plan_path = self.root / "regalloc_plan.json"
        plan_path.write_text(json.dumps({
            "plan_kind": "regalloc",
            "plan_title": "Plan diagnosis (register-allocation residual)",
            "plan_rule": reg_rule,
            "default_skip_causes": ["capture_failed", "ambiguous_web_mapping", "search_limit_exceeded"],
            "functions": [
                self._entry(
                    "kyoshin/RegTU", "fnA", "saved_inline_or_new_temp_obj_vs_local",
                    size=120, pct=99.1, mechanical=False,
                    summary="Order-reachable GPR regalloc diff.",
                    edits=[{"file": "src/kyoshin/RegTU.cpp", "action": "Create `name` after `@1990`."}],
                    evidence=["replay(gpr): select=exact, full_simplify+select=exact"],
                ),
                self._entry(
                    "kyoshin/RegTU", "fnMech", "volatile_named_locals_order",
                    size=64, pct=98.5, mechanical=True,
                ),
                self._entry(
                    "kyoshin/RegTU", "fnCapFail", "capture_failed",
                    size=80, pct=97.0, mechanical=False,
                ),
            ],
        }))

        # Default select picks non-mechanical actionable 0-structural-diff fnA; skips mechanical & default_skip_causes.
        picked = wave.select("WR", n=10, pool="plan", plan_path=plan_path, dry=False)
        self.assertEqual(len(picked), 1)
        self.assertEqual(picked[0]["symbol"], "fnA")
        self.assertEqual(picked[0]["structural"], 0)

        # --include-mechanical picks mechanical entries too.
        with_mech = wave.select("WRM", n=10, pool="plan", plan_path=plan_path, include_mechanical=True, dry=True)
        self.assertEqual(with_mech[0]["symbol"], "fnA,fnMech")

        # prep injects the regalloc honest-source rules (NOT the byte-identical rule) into pack & prompt.
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", side_effect=lambda u, s: f"DIFF {s}"):
            wave.prep("WR")

        pack_md = (self.packs_dir / "WR-00.md").read_text()
        prompt_txt = (self.waves_dir / "WR" / "WR-00.prompt").read_text()
        for text in (pack_md, prompt_txt):
            self.assertIn("Plan diagnosis (register-allocation residual)", text)
            self.assertIn("Honest source only (PLAN.md §17)", text)
            self.assertIn("no `register` keyword", text)
            self.assertIn("no `asm`", text)
            self.assertIn("no fake temporaries", text)
            self.assertIn("no `#pragma`", text)
            self.assertIn("hexdiff", text)
            self.assertIn("✓", text)
            self.assertNotIn("Fix the data/declaration, don't touch instruction-generating code", text)


class InFlightAndDirtyExclusionTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / "src" / "kyoshin").mkdir(parents=True)
        (self.root / "build" / "us").mkdir(parents=True)
        self.census_path = self.root / "census.json"
        self.hist_path = self.root / "hist.jsonl"
        self.waves_dir = self.root / "waves"
        self.plans_dir = self.root / "plans"
        self.packs_dir = self.root / "packs"
        self.ledger_path = self.root / "ledger.jsonl"
        self.patches = [
            mock.patch.object(wave, "ROOT", self.root),
            mock.patch.object(pack, "ROOT", self.root),
            mock.patch.object(wave, "CENSUS", self.census_path),
            mock.patch.object(wave, "HISTORY", self.hist_path),
            mock.patch.object(wave, "WAVES", self.waves_dir),
            mock.patch.object(wave, "PLANS", self.plans_dir),
            mock.patch.object(wave, "PACKS", self.packs_dir),
            mock.patch.object(ledger, "LEDGER", self.ledger_path),
        ]
        for p in self.patches:
            p.start()

    def tearDown(self):
        for p in self.patches:
            p.stop()
        pack._INCLUDER_CACHE.pop(self.root.resolve(), None)
        self.tmp.cleanup()

    def _mk_unit(self, name: str, cpp: str = "void f() {}\n", hpp: str | None = "class C {};\n"):
        p = self.root / "src" / f"{name}.cpp"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(cpp)
        if hpp is not None:
            p.with_suffix(".hpp").write_text(hpp)
        return p

    def test_in_flight_detection_and_collect_marker(self):
        # W_UNLAUNCHED: no agents.json -> not in flight
        (self.waves_dir / "W_UNLAUNCHED").mkdir(parents=True)
        (self.waves_dir / "W_UNLAUNCHED" / "W_UNLAUNCHED-00.files").write_text("src/kyoshin/A.cpp\n")

        # W_DONE_LEGACY: agents.json + summary.tsv -> collected, not in flight
        (self.waves_dir / "W_DONE_LEGACY").mkdir(parents=True)
        (self.waves_dir / "W_DONE_LEGACY" / "agents.json").write_text('{"t": {"id": "1"}}\n')
        (self.waves_dir / "W_DONE_LEGACY" / "summary.tsv").write_text("t\thy4\tdrop\t0\tDONE\t\n")
        (self.waves_dir / "W_DONE_LEGACY" / "W_DONE_LEGACY-00.files").write_text("src/kyoshin/B.cpp\n")

        # W_DONE_MARKER: agents.json + collected.done -> collected, not in flight
        (self.waves_dir / "W_DONE_MARKER").mkdir(parents=True)
        (self.waves_dir / "W_DONE_MARKER" / "agents.json").write_text('{"t": {"id": "2"}}\n')
        (self.waves_dir / "W_DONE_MARKER" / wave.COLLECTED_MARKER).write_text("2026-11-30T12:00:00\n")
        (self.waves_dir / "W_DONE_MARKER" / "W_DONE_MARKER-00.files").write_text("src/kyoshin/C.cpp\n")

        # W_ACTIVE: agents.json and neither marker -> IN FLIGHT
        (self.waves_dir / "W_ACTIVE").mkdir(parents=True)
        (self.waves_dir / "W_ACTIVE" / "agents.json").write_text('{"t": {"id": "3"}}\n')
        (self.waves_dir / "W_ACTIVE" / "W_ACTIVE-00.files").write_text("src/kyoshin/D.cpp\nsrc/kyoshin/D.hpp\n")

        self.assertEqual(wave.in_flight_waves(), ["W_ACTIVE"])
        self.assertEqual(wave.in_flight_waves(exclude="W_ACTIVE"), [])
        self.assertEqual(wave.in_flight_files(), {"src/kyoshin/D.cpp", "src/kyoshin/D.hpp"})

    def test_select_skips_in_flight_and_dirty_files_across_pools(self):
        self._mk_unit("kyoshin/InFlightSrc", "void f1() {}\n")
        self._mk_unit("kyoshin/InFlightHdr", "void f2() {}\n")
        self._mk_unit("kyoshin/DirtySrc", "void f3() {}\n")
        self._mk_unit("kyoshin/CollectedOk", "void f4() {}\n")
        self._mk_unit("kyoshin/CleanOk", "void f5() {}\n")

        # Ledger all initial clean files, then dirty DirtySrc.cpp without ledgering it.
        ledger.record(ledger.tree_hashes(self.root), task="init", ledger=self.ledger_path)
        (self.root / "src" / "kyoshin" / "DirtySrc.cpp").write_text("void f3() { int edited = 1; }\n")

        # Mark InFlightSrc.cpp and InFlightHdr.hpp owned by an in-flight wave W_ACT.
        w_act = self.waves_dir / "W_ACT"
        w_act.mkdir(parents=True)
        (w_act / "agents.json").write_text('{"W_ACT-00": {"id": "a1"}}\n')
        (w_act / "W_ACT-00.files").write_text("src/kyoshin/InFlightSrc.cpp\nsrc/kyoshin/InFlightHdr.hpp\n")

        # Mark CollectedOk.cpp owned by an already-collected wave W_OLD -> must NOT be skipped.
        w_old = self.waves_dir / "W_OLD"
        w_old.mkdir(parents=True)
        (w_old / "agents.json").write_text('{"W_OLD-00": {"id": "a0"}}\n')
        (w_old / "W_OLD-00.files").write_text("src/kyoshin/CollectedOk.cpp\n")
        (w_old / wave.COLLECTED_MARKER).write_text("done\n")

        # 1) Func pool (default inverted)
        self.census_path.write_text(json.dumps({"units": {
            "kyoshin/InFlightSrc": [{"symbol": "f1", "mark": "✗", "objdiff_percent": 75.0, "structural": 2, "retail_size": 100, "unpaired": False}],
            "kyoshin/InFlightHdr": [{"symbol": "f2", "mark": "✗", "objdiff_percent": 75.0, "structural": 2, "retail_size": 100, "unpaired": False}],
            "kyoshin/DirtySrc": [{"symbol": "f3", "mark": "✗", "objdiff_percent": 75.0, "structural": 2, "retail_size": 100, "unpaired": False}],
            "kyoshin/CollectedOk": [{"symbol": "f4", "mark": "✗", "objdiff_percent": 75.0, "structural": 2, "retail_size": 100, "unpaired": False}],
            "kyoshin/CleanOk": [{"symbol": "f5", "mark": "✗", "objdiff_percent": 75.0, "structural": 2, "retail_size": 100, "unpaired": False}],
        }}))
        err_func = io.StringIO()
        with redirect_stderr(err_func):
            picked_func = wave.select("WN1", n=10, dry=True)
        self.assertEqual({r["unit"] for r in picked_func}, {"kyoshin/CollectedOk", "kyoshin/CleanOk"})
        self.assertIn("skipped 3 candidate(s) (2 in-flight [W_ACT], 1 dirty/unledgered)", err_func.getvalue())

        # 2) Unit mode
        err_unit = io.StringIO()
        with redirect_stderr(err_unit):
            picked_unit = wave.select("WN2", n=10, mode="unit", dry=True)
        self.assertEqual({r["unit"] for r in picked_unit}, {"kyoshin/CollectedOk", "kyoshin/CleanOk"})
        self.assertIn("skipped 3 candidate(s) (2 in-flight [W_ACT], 1 dirty/unledgered)", err_unit.getvalue())

        # 3) Plan pool (including skip_matched=False + custom plan_acceptance)
        (self.root / "build" / "us" / "report.json").write_text(json.dumps({"units": [
            {"name": f"main/kyoshin/{u}", "functions": [{"name": fn, "fuzzy_match_percent": 100.0}]}
            for u, fn in (
                ("InFlightSrc", "f1"), ("InFlightHdr", "f2"), ("DirtySrc", "f3"),
                ("CollectedOk", "f4"), ("CleanOk", "f5"),
            )
        ]}))
        plan_path = self.root / "poolflip_plan.json"
        plan_path.write_text(json.dumps({
            "plan_kind": "poolflip",
            "plan_title": "Plan diagnosis (float-pool .sdata2 flip)",
            "plan_rule": "No lost ✓ in the unit; .sdata2 equals retail up to linker padding.",
            "plan_acceptance": "custom poolflip acceptance check",
            "skip_matched": False,
            "functions": [
                {
                    "unit": f"main/kyoshin/{u}",
                    "source_path": f"src/kyoshin/{u}.cpp",
                    "symbol": fn,
                    "size": 100,
                    "pct": 100.0,
                    "root_cause": "pool_flip_extern_sdata2",
                    "summary": f"flip {u}",
                    "proposed_edits": [{"file": f"src/kyoshin/{u}.cpp", "action": "flip lbl -> 1.0f"}],
                    "evidence": ["slot lbl_eu_1 -> 1.0f"],
                    "mechanical": False,
                }
                for u, fn in (
                    ("InFlightSrc", "f1"), ("InFlightHdr", "f2"), ("DirtySrc", "f3"),
                    ("CollectedOk", "f4"), ("CleanOk", "f5"),
                )
            ],
        }))
        err_plan = io.StringIO()
        with redirect_stderr(err_plan):
            picked_plan = wave.select("WP1", n=10, pool="plan", plan_path=plan_path, dry=False)
        self.assertEqual({r["unit"] for r in picked_plan}, {"kyoshin/CollectedOk", "kyoshin/CleanOk"})
        self.assertIn("skipped 3 candidate(s) (2 in-flight [W_ACT], 1 dirty/unledgered)", err_plan.getvalue())

        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", side_effect=lambda u, s: f"DIFF {s}"):
            wave.prep("WP1")
        pack0 = (self.packs_dir / "WP1-00.md").read_text()
        prompt0 = (self.waves_dir / "WP1" / "WP1-00.prompt").read_text()
        self.assertIn("custom poolflip acceptance check", pack0)
        self.assertIn("custom poolflip acceptance check", prompt0)

    def test_collect_writes_marker_and_ignores_other_in_flight_wave_files(self):
        self._mk_unit("kyoshin/WaveA", "void a() {}\n", hpp=None)
        self._mk_unit("kyoshin/WaveB", "void b() {}\n", hpp=None)
        self._mk_unit("kyoshin/StrayFile", "void s() {}\n", hpp=None)

        # Wave B is currently in flight and owns src/kyoshin/WaveB.cpp
        wb = self.waves_dir / "WB"
        wb.mkdir(parents=True)
        (wb / "agents.json").write_text('{"WB-00": {"id": "b1"}}\n')
        (wb / "WB-00.files").write_text("src/kyoshin/WaveB.cpp\n")

        # Wave A is ready to collect
        wa = self.waves_dir / "WA"
        wa.mkdir(parents=True)
        (wa / "agents.json").write_text('{"WA-00": {"id": "a1"}}\n')
        (wa / "targets.tsv").write_text("WA-00\thy4\tkyoshin/WaveA\ta\t90\t1\t40\tsrc/kyoshin/WaveA.cpp\n")
        (wa / "WA-00.files").write_text("src/kyoshin/WaveA.cpp\n")
        orig = wa / "WA-00" / "orig" / "src" / "kyoshin" / "WaveA.cpp"
        orig.parent.mkdir(parents=True)
        orig.write_text("void a() {}\n")
        (wa / "WA-00.result").write_text("DONE WA-00: ok\n")

        # Only WaveB (other in-flight) is unledgered -> NO STRAY row!
        with mock.patch.object(wave.ledger, "unledgered", return_value=["src/kyoshin/WaveB.cpp"]):
            rows = wave.collect("WA")
        self.assertFalse(any(r["task"] == "STRAY" for r in rows))
        self.assertTrue((wa / wave.COLLECTED_MARKER).is_file())
        self.assertEqual(wave.in_flight_waves(), ["WB"])

        # Genuinely stray unledgered file outside both WA and WB IS still reported as STRAY.
        with mock.patch.object(wave.ledger, "unledgered",
                               return_value=["src/kyoshin/WaveB.cpp", "src/kyoshin/StrayFile.cpp"]):
            rows2 = wave.collect("WA")
        stray_rows = [r for r in rows2 if r["task"] == "STRAY"]
        self.assertEqual(len(stray_rows), 1)
        self.assertIn("src/kyoshin/StrayFile.cpp", stray_rows[0]["flags"])
        self.assertNotIn("WaveB.cpp", stray_rows[0]["flags"])


class RenamesPlumbingTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name) / "repo"
        self.root.mkdir()
        self.waves_dir = Path(self.tmp.name) / "waves"
        self.plans_dir = Path(self.tmp.name) / "plans"
        self.packs_dir = Path(self.tmp.name) / "packs"
        self.orch_dir = Path(self.tmp.name) / "orch"
        self.hist_path = Path(self.tmp.name) / "hist.jsonl"
        self.patches = [
            mock.patch.object(wave, "ROOT", self.root),
            mock.patch.object(pack, "ROOT", self.root),
            mock.patch.object(wave, "WAVES", self.waves_dir),
            mock.patch.object(wave, "PLANS", self.plans_dir),
            mock.patch.object(wave, "PACKS", self.packs_dir),
            mock.patch.object(wave, "HISTORY", self.hist_path),
            mock.patch.object(wave_ops, "ORCH", self.orch_dir),
            mock.patch.object(shapes, "HISTORY", self.hist_path),
            mock.patch.object(shapes, "REGISTRY", Path(self.tmp.name) / "shapes.json"),
            mock.patch.object(shapes, "EXAMPLES", Path(self.tmp.name) / "examples"),
        ]
        for p in self.patches:
            p.start()
        pack._INCLUDER_CACHE.clear()
        self.plans_dir.mkdir(parents=True)

    def tearDown(self):
        for p in self.patches:
            p.stop()
        pack._INCLUDER_CACHE.clear()
        self.tmp.cleanup()

    def _mk_unit(self, name: str, cpp: str, hpp: str | None = None):
        cp = self.root / "src" / f"{name}.cpp"
        cp.parent.mkdir(parents=True, exist_ok=True)
        cp.write_text(cpp, encoding="utf-8")
        if hpp is not None:
            hp = self.root / "src" / f"{name}.hpp"
            hp.write_text(hpp, encoding="utf-8")

    def test_queue_fills_renames_and_roundtrips_parse_queue(self):
        (self.plans_dir / "WR-00.patch").write_text("--- src/a.cpp\n+++ src/a.cpp\n")
        (self.plans_dir / "WR-00.renames").write_text(
            "# comment line\n"
            "lbl_eu_80520000=__vt__6CAlpha\n"
            "\n"
            "lbl_eu_80520020=CAlpha_hierarchy  # inline comment\n"
            "lbl_eu_80520000=__vt__6CAlpha\n"  # duplicate deduplicated
        )
        (self.plans_dir / "WR-01.patch").write_text("--- src/b.cpp\n+++ src/b.cpp\n")
        out = Path(self.tmp.name) / "WR.multi"
        wave.queue("WR", ["WR-00", "WR-01"], str(out))

        q_text = out.read_text()
        self.assertEqual(
            q_text,
            "WR-00\tlbl_eu_80520000=__vt__6CAlpha lbl_eu_80520020=CAlpha_hierarchy\t\t\t\n"
            "WR-01\t\t\t\t\n",
        )
        parsed = runner.parse_queue(q_text, str(self.plans_dir))
        self.assertEqual([p.task for p in parsed], ["WR-00", "WR-01"])
        self.assertEqual(
            parsed[0].renames,
            ["lbl_eu_80520000=__vt__6CAlpha", "lbl_eu_80520020=CAlpha_hierarchy"],
        )
        self.assertEqual(
            parsed[0].rename_map(),
            {"lbl_eu_80520000": "__vt__6CAlpha", "lbl_eu_80520020": "CAlpha_hierarchy"},
        )
        self.assertEqual(parsed[1].renames, [])

    def test_collect_preserves_renames_for_review_moves_for_hold_and_drops_for_drop(self):
        self._mk_unit("kyoshin/Good", "int good() { return 2; }\n")
        self._mk_unit("kyoshin/Bad", "void bad(S* s) {\n    const u32* p = &s->flags;\n    if (*p) {}\n}\n")
        self._mk_unit("kyoshin/Noop", "int noop() { return 0; }\n")
        self._mk_unit("kyoshin/BadRen", "int br() { return 2; }\n")

        wd = self.waves_dir / "WR"
        wd.mkdir(parents=True)
        rows_tsv = [
            "WR-00\thy4\tkyoshin/Good\tgood\t90\t1\t32\tsrc/kyoshin/Good.cpp",
            "WR-01\thy4\tkyoshin/Bad\tbad\t90\t1\t32\tsrc/kyoshin/Bad.cpp",
            "WR-02\thy4\tkyoshin/Noop\tnoop\t90\t1\t32\tsrc/kyoshin/Noop.cpp",
            "WR-03\thy4\tkyoshin/BadRen\tbr\t90\t1\t32\tsrc/kyoshin/BadRen.cpp",
        ]
        (wd / "targets.tsv").write_text("\n".join(rows_tsv) + "\n")
        (wd / "targets.sel.tsv").write_text("\n".join(rows_tsv) + "\n")

        origs = {
            "WR-00": ("src/kyoshin/Good.cpp", "int good() { return 1; }\n"),
            "WR-01": ("src/kyoshin/Bad.cpp", "void bad(S* s) { if (s->flags) {} }\n"),
            "WR-02": ("src/kyoshin/Noop.cpp", "int noop() { return 0; }\n"),
            "WR-03": ("src/kyoshin/BadRen.cpp", "int br() { return 1; }\n"),
        }
        for task, (rel, orig_src) in origs.items():
            (wd / f"{task}.files").write_text(rel + "\n")
            o = wd / task / "orig" / rel
            o.parent.mkdir(parents=True, exist_ok=True)
            o.write_text(orig_src, encoding="utf-8")
            (wd / f"{task}.result").write_text(f"DONE {task}: ok\n")

        (self.plans_dir / "WR-00.renames").write_text("lbl_eu_80520000=__vt__5CGood\n")
        (self.plans_dir / "WR-01.renames").write_text("lbl_eu_80520100=__vt__4CBad\n")
        (self.plans_dir / "WR-02.renames").write_text("lbl_eu_80520200=__vt__5CNoop\n")
        (self.plans_dir / "WR-03.renames").write_text("malformed_line_without_equals\n")

        with mock.patch.object(wave.ledger, "unledgered", return_value=[]):
            res = wave.collect("WR")

        by_task = {r["task"]: r for r in res}
        self.assertEqual(by_task["WR-00"]["verdict"], "review")
        self.assertEqual(by_task["WR-01"]["verdict"], "hold")
        self.assertEqual(by_task["WR-02"]["verdict"], "drop")
        self.assertEqual(by_task["WR-03"]["verdict"], "hold")
        self.assertIn("invalid .renames", by_task["WR-03"]["flags"])

        # review: kept in plans/ next to patch
        self.assertTrue((self.plans_dir / "WR-00.patch").is_file())
        self.assertEqual((self.plans_dir / "WR-00.renames").read_text(), "lbl_eu_80520000=__vt__5CGood\n")
        self.assertFalse((self.plans_dir / "held" / "WR-00.renames").exists())
        # hold: moved to plans/held/ next to patch
        self.assertTrue((self.plans_dir / "held" / "WR-01.patch").is_file())
        self.assertEqual((self.plans_dir / "held" / "WR-01.renames").read_text(), "lbl_eu_80520100=__vt__4CBad\n")
        self.assertFalse((self.plans_dir / "WR-01.renames").exists())
        # drop: removed from plans/ and plans/held/ (archived under wave task dir)
        self.assertFalse((self.plans_dir / "WR-02.renames").exists())
        self.assertFalse((self.plans_dir / "held" / "WR-02.renames").exists())
        self.assertTrue((wd / "WR-02" / "WR-02.renames").is_file())
        # malformed .renames: moved to plans/held/ with auto-held patch
        self.assertTrue((self.plans_dir / "held" / "WR-03.renames").is_file())
        self.assertFalse((self.plans_dir / "WR-03.renames").exists())

    def test_decide_moves_held_renames_and_queues_landed_renames(self):
        wd = self.waves_dir / "WD"
        wd.mkdir(parents=True)
        rows = [
            ["WD-00", "hy4", "kyoshin/u0", "fn0__Fv", "90.0", "1", "32", "src/u0.cpp"],
            ["WD-01", "hy4", "kyoshin/u1", "fn1__Fv", "90.0", "1", "32", "src/u1.cpp"],
        ]
        body = "".join("\t".join(r) + "\n" for r in rows)
        (wd / "targets.tsv").write_text(body)
        (wd / "targets.sel.tsv").write_text(body)
        for t in ("WD-00", "WD-01"):
            (self.plans_dir / f"{t}.patch").write_text("--- src/x.cpp\n+++ src/x.cpp\n")
            (wd / t / "final" / "src").mkdir(parents=True)
            (wd / t / "final" / "src" / "x.cpp").write_text("int x;\n")
        (self.plans_dir / "WD-00.renames").write_text(
            "lbl_eu_80520000=__vt__2U0\n__ct__U0=__ct__2U0Fv\n"
        )
        (self.plans_dir / "WD-01.renames").write_text("lbl_eu_80520100=__vt__2U1\n")
        (wd / "shapes").mkdir()
        (wd / "shapes" / "bad-rtti.md").write_text("bad rtti\nextern void* __vt__2U1;\n")
        (wd / "review.tsv").write_text(
            "WD-00\tland\tclean real class\n"
            "WD-01\thold\t[shape:bad-rtti] hand vtable remained\n"
        )

        r = wave_ops.decide("WD")
        self.assertEqual(r["lands"], ["WD-00"])
        self.assertTrue((self.plans_dir / "held" / "WD-01.patch").is_file())
        self.assertTrue((self.plans_dir / "held" / "WD-01.renames").is_file())
        self.assertFalse((self.plans_dir / "WD-01.renames").exists())
        multi_text = (self.orch_dir / "WD.multi").read_text()
        self.assertEqual(
            multi_text,
            "WD-00\tlbl_eu_80520000=__vt__2U0 __ct__U0=__ct__2U0Fv\t\t\t\n",
        )
        plans = runner.parse_queue(multi_text, str(self.plans_dir))
        self.assertEqual(
            plans[0].rename_map(),
            {"lbl_eu_80520000": "__vt__2U0", "__ct__U0": "__ct__2U0Fv"},
        )

    def test_prep_and_pack_inject_pair_alias_and_concrete_renames_path(self):
        self._mk_unit("kyoshin/Alpha", "void __dt__6CAlphaFv() {}\n", "class CAlpha {};\n")
        plan_path = self.root / "rtti.json"
        plan_path.write_text(json.dumps({
            "skip_matched": False,
            "plan_title": "Plan diagnosis (real class / RTTI)",
            "plan_rule": "Do NOT edit `config/`; write renames to `/tmp/xb/plans/<task>.renames`.",
            "functions": [{
                "unit": "main/kyoshin/Alpha",
                "symbol": "__dt__6CAlphaFv",
                "root_cause": "rtti_real_class",
                "summary": "Real class for CAlpha.",
                "proposed_edits": [{"file": "src/kyoshin/Alpha.cpp", "action": "Remove hand vtable."}],
                "evidence": ["write to `/tmp/xb/plans/<task>.renames`"],
                "plan_acceptance": "write `/tmp/xb/plans/<task>.renames` and verify.",
                "renames": [
                    "lbl_eu_80520000=__vt__6CAlpha",
                    "lbl_eu_80520020=__vt__12reslist<3Foo>",
                ],
                "size": 32,
                "pct": 100.0,
            }],
        }))
        wave.select("WR", n=5, pool="plan", plan_path=plan_path, dry=False)
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", return_value="DIFF"):
            wave.prep("WR")

        pack_md = (self.packs_dir / "WR-00.md").read_text()
        prompt_txt = (self.waves_dir / "WR" / "WR-00.prompt").read_text()
        self.assertIn("/tmp/xb/plans/WR-00.renames", pack_md)
        self.assertIn("/tmp/xb/plans/WR-00.renames", prompt_txt)
        self.assertIn("--pair-alias lbl_eu_80520000=__vt__6CAlpha", pack_md)
        self.assertIn("--pair-alias 'lbl_eu_80520020=__vt__12reslist<3Foo>'", pack_md)
        self.assertIn("NEVER edit `config/`", pack_md)


class CollectIdempotencyTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name) / "repo"
        self.root.mkdir()
        self.waves_dir = Path(self.tmp.name) / "waves"
        self.plans_dir = Path(self.tmp.name) / "plans"
        self.packs_dir = Path(self.tmp.name) / "packs"
        self.hist_path = Path(self.tmp.name) / "hist.jsonl"
        self.patches = [
            mock.patch.object(wave, "ROOT", self.root),
            mock.patch.object(pack, "ROOT", self.root),
            mock.patch.object(wave, "WAVES", self.waves_dir),
            mock.patch.object(wave, "PLANS", self.plans_dir),
            mock.patch.object(wave, "PACKS", self.packs_dir),
            mock.patch.object(wave, "HISTORY", self.hist_path),
        ]
        for p in self.patches:
            p.start()
        self.plans_dir.mkdir(parents=True)

    def tearDown(self):
        for p in self.patches:
            p.stop()
        self.tmp.cleanup()

    def _setup_task(self, wd: Path, task: str, unit: str, sym: str, orig_src: str, edited_src: str, result: str = "DONE"):
        rel = f"src/{unit}.cpp"
        src = self.root / rel
        src.parent.mkdir(parents=True, exist_ok=True)
        src.write_text(edited_src, encoding="utf-8")
        (wd / f"{task}.files").write_text(rel + "\n", encoding="utf-8")
        orig = wd / task / "orig" / rel
        orig.parent.mkdir(parents=True, exist_ok=True)
        orig.write_text(orig_src, encoding="utf-8")
        (wd / f"{task}.result").write_text(f"{result} {task}: ok\n", encoding="utf-8")
        return f"{task}\thy4\t{unit}\t{sym}\t90\t1\t32\t{rel}"

    def test_collect_is_idempotent_when_collected_done_exists_and_force_recollects(self):
        wd = self.waves_dir / "WI"
        wd.mkdir(parents=True)
        rows_tsv = [
            self._setup_task(wd, "WI-00", "kyoshin/Good", "good", "int good() { return 1; }\n", "int good() { return 2; }\n"),
            self._setup_task(
                wd, "WI-01", "kyoshin/Held", "held",
                "void held(S* s) { if (s->flags) {} }\n",
                "void held(S* s) {\n    const u32* p = &s->flags;\n    if (*p) {}\n}\n",
            ),
            self._setup_task(wd, "WI-02", "kyoshin/Drop", "drop", "int drop() { return 0; }\n", "int drop() { return 0; }\n"),
        ]
        (wd / "targets.tsv").write_text("\n".join(rows_tsv) + "\n")
        (wd / "targets.sel.tsv").write_text("\n".join(rows_tsv) + "\n")
        (self.plans_dir / "WI-00.renames").write_text("lbl_old=__vt__4Good\n")

        with mock.patch.object(wave.ledger, "unledgered", return_value=[]):
            first = wave.collect("WI")

        self.assertEqual([r["verdict"] for r in first], ["review", "hold", "drop"])
        self.assertTrue((wd / wave.COLLECTED_MARKER).is_file())
        good_patch = (self.plans_dir / "WI-00.patch").read_text()
        held_patch = (self.plans_dir / "held" / "WI-01.patch").read_text()
        good_renames = (self.plans_dir / "WI-00.renames").read_text()
        hist_after_first = self.hist_path.read_text().splitlines()
        summary_after_first = (wd / "summary.tsv").read_text()
        shas_after_first = (wd / "patch_shas.json").read_text()
        self.assertEqual(len(hist_after_first), 3)

        # Second collect without --force must keep patches, renames, classifications, and history intact.
        err = io.StringIO()
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), redirect_stderr(err):
            second = wave.collect("WI")

        self.assertIn("already collected", err.getvalue())
        self.assertEqual([r["verdict"] for r in second], ["review", "hold", "drop"])
        self.assertEqual([r["lines"] for r in second], [r["lines"] for r in first])
        self.assertEqual((self.plans_dir / "WI-00.patch").read_text(), good_patch)
        self.assertEqual((self.plans_dir / "held" / "WI-01.patch").read_text(), held_patch)
        self.assertEqual((self.plans_dir / "WI-00.renames").read_text(), good_renames)
        self.assertEqual(self.hist_path.read_text().splitlines(), hist_after_first)
        self.assertEqual((wd / "summary.tsv").read_text(), summary_after_first)
        self.assertEqual((wd / "patch_shas.json").read_text(), shas_after_first)

        # Explicit --force re-collects from the working tree (which is now restored to orig).
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]):
            forced = wave.collect("WI", force=True)
        self.assertEqual([r["verdict"] for r in forced], ["drop", "drop", "drop"])
        self.assertFalse((self.plans_dir / "WI-00.patch").exists())
        self.assertFalse((self.plans_dir / "held" / "WI-01.patch").exists())
        self.assertEqual(len(self.hist_path.read_text().splitlines()), 6)

    def test_collect_resumes_partial_wave_without_clobbering_existing_patches_or_history(self):
        wd = self.waves_dir / "WP"
        wd.mkdir(parents=True)
        # WP-00 (review), WP-01 (hold), WP-02 (drop) already collected before a crash on WP-03:
        # their tree files are already restored to orig, patches exist for 00/01, no collected.done yet.
        rows_tsv = [
            self._setup_task(wd, "WP-00", "kyoshin/PrevRev", "prevRev", "int a() { return 1; }\n", "int a() { return 1; }\n"),
            self._setup_task(wd, "WP-01", "kyoshin/PrevHold", "prevHold", "void b(S* s) { if (s->flags) {} }\n", "void b(S* s) { if (s->flags) {} }\n"),
            self._setup_task(wd, "WP-02", "kyoshin/PrevDrop", "prevDrop", "int c() { return 0; }\n", "int c() { return 0; }\n"),
            self._setup_task(wd, "WP-03", "kyoshin/Fresh", "fresh", "int d() { return 1; }\n", "int d() { return 42; }\n"),
        ]
        (wd / "targets.tsv").write_text("\n".join(rows_tsv) + "\n")
        (wd / "targets.sel.tsv").write_text("\n".join(rows_tsv) + "\n")

        # Pre-existing harvested artifacts from the crashed first pass:
        prev_rev_patch = "--- src/kyoshin/PrevRev.cpp\n+++ src/kyoshin/PrevRev.cpp\n@@ -1 +1 @@\n-int a() { return 1; }\n+int a() { return 2; }\n"
        prev_hold_patch = "--- src/kyoshin/PrevHold.cpp\n+++ src/kyoshin/PrevHold.cpp\n@@ -1 +1,4 @@\n-void b(S* s) { if (s->flags) {} }\n+void b(S* s) {\n+    const u32* p = &s->flags;\n+    if (*p) {}\n+}\n"
        (self.plans_dir / "WP-00.patch").write_text(prev_rev_patch)
        (self.plans_dir / "WP-00.renames").write_text("lbl_old=__vt__7PrevRev\n")
        (self.plans_dir / "held").mkdir(exist_ok=True)
        (self.plans_dir / "held" / "WP-01.patch").write_text(prev_hold_patch)
        f0 = wd / "WP-00" / "final" / "src" / "kyoshin" / "PrevRev.cpp"
        f0.parent.mkdir(parents=True)
        f0.write_text("int a() { return 2; }\n")
        f1 = wd / "WP-01" / "final" / "src" / "kyoshin" / "PrevHold.cpp"
        f1.parent.mkdir(parents=True)
        f1.write_text("void b(S* s) {\n    const u32* p = &s->flags;\n    if (*p) {}\n}\n")

        # History already contains rows for WP-00, WP-01, WP-02 from the partial pass.
        pre_hist = [
            {"wave": "WP", "task": "WP-00", "unit": "kyoshin/PrevRev", "symbol": "prevRev",
             "result": "DONE WP-00: ok", "verdict": "review", "src_sha": wave._file_sha("src/kyoshin/PrevRev.cpp")},
            {"wave": "WP", "task": "WP-01", "unit": "kyoshin/PrevHold", "symbol": "prevHold",
             "result": "DONE WP-01: ok", "verdict": "hold", "src_sha": wave._file_sha("src/kyoshin/PrevHold.cpp")},
            {"wave": "WP", "task": "WP-02", "unit": "kyoshin/PrevDrop", "symbol": "prevDrop",
             "result": "DONE WP-02: ok", "verdict": "drop", "src_sha": wave._file_sha("src/kyoshin/PrevDrop.cpp")},
        ]
        self.hist_path.write_text("\n".join(json.dumps(r) for r in pre_hist) + "\n")

        with mock.patch.object(wave.ledger, "unledgered", return_value=[]):
            res = wave.collect("WP")

        by_task = {r["task"]: r for r in res}
        self.assertEqual(by_task["WP-00"]["verdict"], "review")
        self.assertIn("renames:1", by_task["WP-00"]["flags"])
        self.assertEqual(by_task["WP-01"]["verdict"], "hold")
        self.assertIn("ban:scalar_ptr_alias +1", by_task["WP-01"]["flags"])
        self.assertEqual(by_task["WP-02"]["verdict"], "drop")
        self.assertEqual(by_task["WP-03"]["verdict"], "review")

        # Existing patches preserved and fresh patch harvested; tree restored for WP-03.
        self.assertEqual((self.plans_dir / "WP-00.patch").read_text(), prev_rev_patch)
        self.assertEqual((self.plans_dir / "WP-00.renames").read_text(), "lbl_old=__vt__7PrevRev\n")
        self.assertEqual((self.plans_dir / "held" / "WP-01.patch").read_text(), prev_hold_patch)
        self.assertTrue((self.plans_dir / "WP-03.patch").is_file())
        self.assertEqual((self.root / "src" / "kyoshin" / "Fresh.cpp").read_text(), "int d() { return 1; }\n")
        self.assertTrue((wd / wave.COLLECTED_MARKER).is_file())

        # History gained ONLY WP-03 (no duplicate bogus drop rows for WP-00/01/02).
        hist_rows = [json.loads(l) for l in self.hist_path.read_text().splitlines()]
        self.assertEqual(len(hist_rows), 4)
        self.assertEqual([r["task"] for r in hist_rows], ["WP-00", "WP-01", "WP-02", "WP-03"])
        self.assertEqual([r["verdict"] for r in hist_rows], ["review", "hold", "drop", "review"])

        # patch_shas.json includes all three patched tasks.
        shas = json.loads((wd / "patch_shas.json").read_text())
        self.assertEqual(set(shas), {"WP-00", "WP-01", "WP-03"})

    def test_prune_wave_history_dry_run_and_apply(self):
        from tools.coop import prune_wave_history

        rows = [
            {"wave": "WUNIT1", "task": "WUNIT1-07", "unit": "u/A", "symbol": "fA", "result": "DONE", "verdict": "review", "src_sha": "aaa"},
            {"wave": "WUNIT1", "task": "WUNIT1-08", "unit": "u/B", "symbol": "fB", "result": "BLOCKED", "verdict": "drop", "src_sha": "bbb"},
            # Bogus second-pass rows for WUNIT1:
            {"wave": "WUNIT1", "task": "WUNIT1-07", "unit": "u/A", "symbol": "fA", "result": "DONE", "verdict": "drop", "src_sha": "aaa"},
            {"wave": "WUNIT1", "task": "WUNIT1-08", "unit": "u/B", "symbol": "fB", "result": "BLOCKED", "verdict": "drop", "src_sha": "bbb"},
            # Legitimate decide row (not a collect row):
            {"wave": "WUNIT1", "task": "WUNIT1-07", "decision": "land", "note": "ok"},
            # Different sha on later wave (must NOT be flagged):
            {"wave": "WUNIT1", "task": "WUNIT1-07", "unit": "u/A", "symbol": "fA", "result": "DONE", "verdict": "drop", "src_sha": "ccc"},
            # Bogus second-pass row in another wave:
            {"wave": "WSTR1", "task": "WSTR1-04", "unit": "u/C", "symbol": "fC", "result": "DONE", "verdict": "review", "src_sha": "ddd"},
            {"wave": "WSTR1", "task": "WSTR1-04", "unit": "u/C", "symbol": "fC", "result": "DONE", "verdict": "drop", "src_sha": "ddd"},
        ]
        orig_text = "\n".join(json.dumps(r) for r in rows) + "\n"
        self.hist_path.write_text(orig_text)

        # Dry-run: finds 3 bogus rows (2 WUNIT1 + 1 WSTR1), writes nothing.
        found_all = prune_wave_history.prune_history(self.hist_path, apply=False)
        self.assertEqual([idx for idx, _, _ in found_all], [3, 4, 8])
        self.assertEqual(self.hist_path.read_text(), orig_text)

        # Filtered to WUNIT1 dry-run: finds only lines 3 and 4.
        found_w = prune_wave_history.prune_history(self.hist_path, wave_filter="WUNIT1", apply=False)
        self.assertEqual([idx for idx, _, _ in found_w], [3, 4])
        self.assertEqual(self.hist_path.read_text(), orig_text)

        # Apply filtered to WUNIT1: removes lines 3 and 4, keeps everything else (including WSTR1 and decide row).
        removed = prune_wave_history.prune_history(self.hist_path, wave_filter="WUNIT1", apply=True)
        self.assertEqual(len(removed), 2)
        remaining = [json.loads(l) for l in self.hist_path.read_text().splitlines()]
        self.assertEqual(len(remaining), 6)
        self.assertEqual(remaining[0]["verdict"], "review")
        self.assertEqual(remaining[1]["verdict"], "drop")
        self.assertEqual(remaining[2]["decision"], "land")
        self.assertEqual(remaining[3]["src_sha"], "ccc")


class HeaderDefinedTargetTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name) / "repo"
        (self.root / "src" / "kyoshin" / "cf").mkdir(parents=True)
        self.waves_dir = Path(self.tmp.name) / "waves"
        self.plans_dir = Path(self.tmp.name) / "plans"
        self.packs_dir = Path(self.tmp.name) / "packs"
        self.hist_path = Path(self.tmp.name) / "hist.jsonl"
        self.patches = [
            mock.patch.object(wave, "ROOT", self.root),
            mock.patch.object(pack, "ROOT", self.root),
            mock.patch.object(wave, "WAVES", self.waves_dir),
            mock.patch.object(wave, "PLANS", self.plans_dir),
            mock.patch.object(wave, "PACKS", self.packs_dir),
            mock.patch.object(wave, "HISTORY", self.hist_path),
            mock.patch.object(shapes, "HISTORY", self.hist_path),
            mock.patch.object(shapes, "REGISTRY", Path(self.tmp.name) / "shapes.json"),
            mock.patch.object(shapes, "EXAMPLES", Path(self.tmp.name) / "examples"),
        ]
        for p in self.patches:
            p.start()
        pack._INCLUDER_CACHE.clear()

    def tearDown(self):
        for p in self.patches:
            p.stop()
        pack._INCLUDER_CACHE.clear()
        self.tmp.cleanup()

    def _mk(self, rel: str, text: str) -> Path:
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8")
        return p

    def test_prep_and_pack_add_non_hub_included_defining_header_and_collect_cleanly(self):
        # Mirror WSTR1-07: CfGameManager.cpp includes hub CfGameManager.hpp (>10 TUs) and
        # non-hub CfGameManagerUnityHelpers.hpp (1 TU) where func_8008372C__Q22cf13CfGameManagerFv lives.
        self._mk("src/kyoshin/cf/CfGameManager.hpp", "namespace cf { class CfGameManager {}; }\n")
        unity_orig = (
            'extern "C" void func_8008372C__Q22cf13CfGameManagerFv(int x) {\n'
            "    if (x) return;\n"
            "}\n"
        )
        self._mk("src/kyoshin/cf/CfGameManagerUnityHelpers.hpp", unity_orig)
        self._mk(
            "src/kyoshin/cf/CfGameManager.cpp",
            '#include "kyoshin/cf/CfGameManager.hpp"\n'
            '#include "kyoshin/cf/CfGameManagerUnityHelpers.hpp"\n'
            "void otherFn() {}\n",
        )
        for i in range(11):
            self._mk(f"src/kyoshin/User{i}.cpp", '#include "kyoshin/cf/CfGameManager.hpp"\n')

        sym = "func_8008372C__Q22cf13CfGameManagerFv"
        files, excl, n_inc = pack.owned_files("kyoshin/cf/CfGameManager", root=self.root, symbols=[sym])
        self.assertEqual(
            files,
            ["src/kyoshin/cf/CfGameManager.cpp", "src/kyoshin/cf/CfGameManagerUnityHelpers.hpp"],
        )
        self.assertEqual(excl, "src/kyoshin/cf/CfGameManager.hpp")
        self.assertEqual(n_inc, 12)

        wd = self.waves_dir / "WH"
        wd.mkdir(parents=True)
        row = f"WH-00\thy4\tkyoshin/cf/CfGameManager\t{sym}\t85.0\t2\t64\tsrc/kyoshin/cf/CfGameManager.cpp\n"
        (wd / "targets.tsv").write_text(row)
        (wd / "targets.sel.tsv").write_text(row)

        err = io.StringIO()
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", return_value="DIFF"), \
             redirect_stderr(err):
            prepped = wave.prep("WH")

        self.assertEqual(prepped[0]["flag"], "")
        self.assertEqual(err.getvalue(), "")
        owned = (wd / "WH-00.files").read_text().splitlines()
        self.assertEqual(
            owned,
            ["src/kyoshin/cf/CfGameManager.cpp", "src/kyoshin/cf/CfGameManagerUnityHelpers.hpp"],
        )
        # Both files are snapshotted in orig/.
        self.assertTrue((wd / "WH-00" / "orig" / "src/kyoshin/cf/CfGameManager.cpp").is_file())
        self.assertEqual(
            (wd / "WH-00" / "orig" / "src/kyoshin/cf/CfGameManagerUnityHelpers.hpp").read_text(),
            unity_orig,
        )
        # Pack shows the actual function body from the unity header.
        pack_md = (self.packs_dir / "WH-00.md").read_text()
        self.assertIn("- src/kyoshin/cf/CfGameManagerUnityHelpers.hpp", pack_md)
        self.assertIn("// Defined in src/kyoshin/cf/CfGameManagerUnityHelpers.hpp", pack_md)
        self.assertIn("if (x) return;", pack_md)

        # Worker legitimately edits the unity header; collect harvests it without STRAY or crash.
        unity_edited = (
            'extern "C" void func_8008372C__Q22cf13CfGameManagerFv(int x) {\n'
            "    if (!x) return;\n"
            "}\n"
        )
        (self.root / "src/kyoshin/cf/CfGameManagerUnityHelpers.hpp").write_text(unity_edited)
        (wd / "WH-00.result").write_text("DONE WH-00: matched (85% -> 100%)\n")
        with mock.patch.object(wave.ledger, "unledgered", return_value=["src/kyoshin/cf/CfGameManagerUnityHelpers.hpp"]):
            collected = wave.collect("WH")

        self.assertFalse(any(r["task"] == "STRAY" for r in collected))
        self.assertEqual(collected[0]["verdict"], "review")
        self.assertIn("CfGameManagerUnityHelpers.hpp", (self.plans_dir / "WH-00.patch").read_text())
        self.assertEqual((self.root / "src/kyoshin/cf/CfGameManagerUnityHelpers.hpp").read_text(), unity_orig)

    def test_prep_flags_target_defined_in_hub_or_reserved_header(self):
        # Hub header (>10 TUs)
        self._mk("src/kyoshin/cf/SharedHelpers.hpp", "void sharedFn() {\n    int x = 1;\n}\n")
        self._mk("src/kyoshin/cf/UnitA.cpp", '#include "kyoshin/cf/SharedHelpers.hpp"\nvoid a() {}\n')
        for i in range(11):
            self._mk(f"src/kyoshin/IncA{i}.cpp", '#include "kyoshin/cf/SharedHelpers.hpp"\n')

        # Custom-threshold hub header (5 TUs > hub_includer_threshold=3)
        self._mk("src/kyoshin/cf/MidHelpers.hpp", "void midFn() {\n    int y = 2;\n}\n")
        self._mk("src/kyoshin/cf/UnitB.cpp", '#include "kyoshin/cf/MidHelpers.hpp"\nvoid b() {}\n')
        for i in range(4):
            self._mk(f"src/kyoshin/IncB{i}.cpp", '#include "kyoshin/cf/MidHelpers.hpp"\n')

        # Reserved non-hub header (CfObject*.hpp, only 1 TU)
        self._mk("src/kyoshin/cf/CfObjectHelper.hpp", "void resFn() {\n    int z = 3;\n}\n")
        self._mk("src/kyoshin/cf/UnitC.cpp", '#include "kyoshin/cf/CfObjectHelper.hpp"\nvoid c() {}\n')

        wd = self.waves_dir / "WF"
        wd.mkdir(parents=True)
        rows = [
            "WF-00\thy4\tkyoshin/cf/UnitA\tsharedFn\t80\t1\t32\tsrc/kyoshin/cf/UnitA.cpp",
            "WF-01\thy4\tkyoshin/cf/UnitB\tmidFn\t80\t1\t32\tsrc/kyoshin/cf/UnitB.cpp",
            "WF-02\thy4\tkyoshin/cf/UnitC\tresFn\t80\t1\t32\tsrc/kyoshin/cf/UnitC.cpp",
        ]
        (wd / "targets.tsv").write_text("\n".join(rows) + "\n")
        (wd / "targets.sel.tsv").write_text("\n".join(rows) + "\n")
        (wd / wave.PLAN_META).write_text(json.dumps({
            "hub_includer_threshold": 3,
            "entries": {},
        }))

        err = io.StringIO()
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", return_value="DIFF"), \
             redirect_stderr(err):
            prepped = wave.prep("WF")

        # None of the hub/reserved headers are added to owned files or orig/.
        self.assertEqual((wd / "WF-00.files").read_text().splitlines(), ["src/kyoshin/cf/UnitA.cpp"])
        self.assertEqual((wd / "WF-01.files").read_text().splitlines(), ["src/kyoshin/cf/UnitB.cpp"])
        self.assertEqual((wd / "WF-02.files").read_text().splitlines(), ["src/kyoshin/cf/UnitC.cpp"])
        self.assertFalse((wd / "WF-00" / "orig" / "src/kyoshin/cf/SharedHelpers.hpp").exists())
        self.assertFalse((wd / "WF-01" / "orig" / "src/kyoshin/cf/MidHelpers.hpp").exists())
        self.assertFalse((wd / "WF-02" / "orig" / "src/kyoshin/cf/CfObjectHelper.hpp").exists())

        # All three tasks are flagged in both returned rows and prep stderr output, plus pack warnings.
        self.assertIn("HUB_DEF:sharedFn->src/kyoshin/cf/SharedHelpers.hpp(12>3)", prepped[0]["flag"])
        self.assertIn("HUB_DEF:midFn->src/kyoshin/cf/MidHelpers.hpp(5>3)", prepped[1]["flag"])
        self.assertIn("RESERVED_DEF:resFn->src/kyoshin/cf/CfObjectHelper.hpp", prepped[2]["flag"])
        self.assertIn("FLAG prep WF-00:", err.getvalue())
        self.assertIn("FLAG prep WF-01:", err.getvalue())
        self.assertIn("FLAG prep WF-02:", err.getvalue())
        self.assertIn("WARNING: target `sharedFn` is defined in hub header", (self.packs_dir / "WF-00.md").read_text())
        self.assertIn("WARNING: target `midFn` is defined in hub header", (self.packs_dir / "WF-01.md").read_text())
        self.assertIn("WARNING: target `resFn` is defined in reserved header", (self.packs_dir / "WF-02.md").read_text())

    def test_header_search_avoids_unrelated_class_inline_false_positive_and_handles_unit_tasks(self):
        self._mk("src/kyoshin/cf/Other.hpp", "class Other {\npublic:\n    void init() { int unrelated = 1; }\n};\n")
        self._mk(
            "src/kyoshin/cf/FooHelpers.hpp",
            "void Foo::init() {\n    int real_init = 2;\n}\n",
        )
        self._mk(
            "src/kyoshin/cf/Foo.cpp",
            '#include "kyoshin/cf/Other.hpp"\n'
            '#include "kyoshin/cf/FooHelpers.hpp"\n'
            "void Foo::inCpp() { int a = 1; }\n",
        )

        files, _, _ = pack.owned_files("kyoshin/cf/Foo", root=self.root, symbols=["inCpp__3FooFv", "init__3FooFv"])
        self.assertEqual(files, ["src/kyoshin/cf/Foo.cpp", "src/kyoshin/cf/FooHelpers.hpp"])
        self.assertNotIn("src/kyoshin/cf/Other.hpp", files)

        with mock.patch.object(pack, "_hexdiff", return_value="DIFF"):
            md = pack.build("kyoshin/cf/Foo", "inCpp__3FooFv,init__3FooFv", "WU-00")
        files_block = md.split("## Files", 1)[1].split("\n\n(only", 1)[0]
        self.assertIn("- src/kyoshin/cf/FooHelpers.hpp", files_block)
        self.assertNotIn("Other.hpp", files_block)
        self.assertIn("// Defined in src/kyoshin/cf/FooHelpers.hpp", md)
        self.assertIn("int real_init = 2;", md)
        self.assertNotIn("int unrelated = 1;", md)

    def test_check_review_rejects_stale_xref_rename_and_accepts_clean_rename(self):
        self._mk("src/a.cpp", "extern void oldSym__3FooFv();\nvoid a() { oldSym__3FooFv(); }\n")
        self._mk("src/other.cpp", "void other() { oldSym__3FooFv(); }\n")
        self._mk("config/us/symbols.txt", "oldSym__3FooFv = .text:0x80001000;\n")
        self._mk("config/eu/symbols.txt", "oldSym__3FooFv = .text:0x80001000;\n")

        wd = self.waves_dir / "WSR"
        wd.mkdir(parents=True)
        self.plans_dir.mkdir(parents=True, exist_ok=True)
        row = "WSR-00\tds\tkyoshin/a\toldSym__3FooFv\t100.0\t0\t32\tsrc/a.cpp\n"
        (wd / "targets.tsv").write_text(row)
        (wd / "targets.sel.tsv").write_text(row)
        (self.plans_dir / "WSR-00.patch").write_text(
            "--- src/a.cpp\n+++ src/a.cpp\n@@ -1,2 +1,2 @@\n"
            "-extern void oldSym__3FooFv();\n-void a() { oldSym__3FooFv(); }\n"
            "+extern void newSym__3FooFi(int);\n+void a() { newSym__3FooFi(0); }\n"
        )
        (self.plans_dir / "WSR-00.renames").write_text("oldSym__3FooFv=newSym__3FooFi\n")
        (wd / "review.tsv").write_text("WSR-00\tland\trename oldSym\n")

        # Dangling ref remains in src/other.cpp -> check_review rejects and names src/other.cpp
        errs = wave_ops.check_review("WSR")
        self.assertTrue(any("stale-xref-rename" in e and "src/other.cpp" in e for e in errs), errs)

        # Once src/other.cpp is updated (no dangling refs left) -> check_review passes
        self._mk("src/other.cpp", "void other() { newSym__3FooFi(0); }\n")
        self.assertEqual(wave_ops.check_review("WSR"), [])

    def test_select_skips_pool_only_diamond_and_picks_first_user_blocker(self):
        self._mk("src/kyoshin/PoolUnit.cpp", "void poolDiamond() {}\nvoid blockerFn() {}\n")
        self._mk("src/kyoshin/OnlyDiamond.cpp", "void onlyDiamond() {}\n")
        self._mk("src/kyoshin/NormalUnit.cpp", "void normalFn() {}\n")
        census = {
            "time": 1.0,
            "errors": {},
            "units": {
                "kyoshin/PoolUnit": [
                    {
                        "symbol": "poolDiamond",
                        "mark": "◇",
                        "objdiff_percent": 100.0,
                        "structural": 1,
                        "reg_swap": 0,
                        "pure_reg_swap": 0,
                        "retail_size": 128,
                        "decomp_size": 128,
                        "unpaired": False,
                        "pool_only": True,
                        "first_user_blocker": "blockerFn",
                    },
                    {
                        "symbol": "blockerFn",
                        "mark": "✗",
                        "objdiff_percent": 99.8,  # above default hi=90, but first-user blocker!
                        "structural": 1,
                        "reg_swap": 0,
                        "pure_reg_swap": 0,
                        "retail_size": 160,
                        "decomp_size": 160,
                        "unpaired": False,
                    },
                ],
                "kyoshin/OnlyDiamond": [
                    {
                        "symbol": "onlyDiamond",
                        "mark": "◇",
                        "objdiff_percent": 100.0,
                        "structural": 1,
                        "reg_swap": 0,
                        "pure_reg_swap": 0,
                        "retail_size": 96,
                        "decomp_size": 96,
                        "unpaired": False,
                        "pool_only": True,
                    },
                ],
                "kyoshin/NormalUnit": [
                    {
                        "symbol": "normalFn",
                        "mark": "✗",
                        "objdiff_percent": 75.0,
                        "structural": 2,
                        "reg_swap": 0,
                        "pure_reg_swap": 0,
                        "retail_size": 120,
                        "decomp_size": 120,
                        "unpaired": False,
                    },
                ],
            },
        }
        cpath = Path(self.tmp.name) / "census.json"
        cpath.write_text(json.dumps(census))

        # func mode: pool-only ◇ skipped even with hi=100; blockerFn (99.8%) selected; OnlyDiamond skipped
        picked_func = wave.select("WFP", n=10, hi=100.0, dry=True, census_path=cpath)
        syms_func = [(p["unit"], p["symbol"]) for p in picked_func]
        self.assertIn(("kyoshin/PoolUnit", "blockerFn"), syms_func)
        self.assertIn(("kyoshin/NormalUnit", "normalFn"), syms_func)
        self.assertNotIn(("kyoshin/PoolUnit", "poolDiamond"), syms_func)
        self.assertNotIn(("kyoshin/OnlyDiamond", "onlyDiamond"), syms_func)

        # unit mode: OnlyDiamond skipped; PoolUnit targets only blockerFn (poolDiamond stripped)
        picked_unit = wave.select("WFP", n=10, mode="unit", dry=True, census_path=cpath)
        by_u = {p["unit"]: p["symbol"] for p in picked_unit}
        self.assertNotIn("kyoshin/OnlyDiamond", by_u)
        self.assertEqual(by_u.get("kyoshin/PoolUnit"), "blockerFn")

        # pool-blocked:<unit> history tag also skips a symbol
        self.hist_path.write_text(
            json.dumps({
                "wave": "WPREV",
                "task": "WPREV-00",
                "unit": "kyoshin/NormalUnit",
                "symbol": "normalFn",
                "result": "PARTIAL pool-blocked:kyoshin/NormalUnit",
                "verdict": "review",
                "src_sha": "different_sha",
            }) + "\n"
        )
        picked_after = wave.select("WFP", n=10, hi=100.0, dry=True, census_path=cpath)
        self.assertNotIn("normalFn", [p["symbol"] for p in picked_after])

    def test_census_and_select_respect_fresher_last_snapshot(self):
        self._mk("src/kyoshin/Alpha.cpp", "void fnDone() {}\nvoid fnTodo() {}\n")
        self._mk("src/kyoshin/Beta.cpp", "void fnBetaDone() {}\n")
        rep_path = self.root / "build" / "us" / "report.json"
        rep_path.parent.mkdir(parents=True, exist_ok=True)
        rep_path.write_text(json.dumps({
            "units": [
                {
                    "name": "main/kyoshin/Alpha",
                    "functions": [
                        {"name": "fnDone", "fuzzy_match_percent": 75.0},
                        {"name": "fnTodo", "fuzzy_match_percent": 70.0},
                    ],
                },
                {
                    "name": "main/kyoshin/Beta",
                    "functions": [{"name": "fnBetaDone", "fuzzy_match_percent": 80.0}],
                },
            ]
        }))
        snap_path = self.root / "tools" / "coop" / "land" / "state" / "last_snapshot.json"
        snap_path.parent.mkdir(parents=True, exist_ok=True)
        snap_path.write_text(json.dumps({
            "units": {
                "main/kyoshin/Alpha": {"fns": {"fnDone": "✓", "fnTodo": "✗"}},
                "main/kyoshin/Beta": {"fns": {"fnBetaDone": "✓"}},
            }
        }))
        # Make snapshot strictly NEWER than report.json
        os.utime(rep_path, (1000.0, 1000.0))
        os.utime(snap_path, (2000.0, 2000.0))

        # 1) wave.census overlays ✓ from fresher last_snapshot.json
        fake_rows = {
            "kyoshin/Alpha": [
                {"symbol": "fnDone", "mark": "✗", "objdiff_percent": 75.0, "structural": 2,
                 "reg_swap": 0, "pure_reg_swap": 0, "retail_size": 64, "decomp_size": 64, "unpaired": False},
                {"symbol": "fnTodo", "mark": "✗", "objdiff_percent": 70.0, "structural": 2,
                 "reg_swap": 0, "pure_reg_swap": 0, "retail_size": 64, "decomp_size": 64, "unpaired": False},
            ],
            "kyoshin/Beta": [
                {"symbol": "fnBetaDone", "mark": "✗", "objdiff_percent": 80.0, "structural": 1,
                 "reg_swap": 0, "pure_reg_swap": 0, "retail_size": 64, "decomp_size": 64, "unpaired": False},
            ],
        }
        with mock.patch.object(wave, "_units", return_value=["kyoshin/Alpha", "kyoshin/Beta"]), \
             mock.patch.object(wave, "_unit_rows", side_effect=lambda u: (u, [dict(r) for r in fake_rows[u]])):
            c_fresh = wave.census(jobs=1, dry=True, report_path=rep_path, snapshot_path=snap_path)
        alpha_marks = {r["symbol"]: r["mark"] for r in c_fresh["units"]["kyoshin/Alpha"]}
        beta_marks = {r["symbol"]: r["mark"] for r in c_fresh["units"]["kyoshin/Beta"]}
        self.assertEqual(alpha_marks, {"fnDone": "✓", "fnTodo": "✗"})
        self.assertEqual(beta_marks, {"fnBetaDone": "✓"})

        # 2) wave.select (func, unit, and plan modes) skips ✓ in fresher last_snapshot.json
        stale_census = {"time": 1.0, "errors": {}, "units": fake_rows}
        cpath = Path(self.tmp.name) / "stale_census.json"
        cpath.write_text(json.dumps(stale_census))
        picked_func = wave.select("WF1", n=10, dry=True, census_path=cpath, report_path=rep_path, snapshot_path=snap_path)
        self.assertEqual([(p["unit"], p["symbol"]) for p in picked_func], [("kyoshin/Alpha", "fnTodo")])

        picked_unit = wave.select("WF2", n=10, mode="unit", dry=True, census_path=cpath, report_path=rep_path, snapshot_path=snap_path)
        self.assertEqual([(p["unit"], p["symbol"]) for p in picked_unit], [("kyoshin/Alpha", "fnTodo")])

        plan_p = Path(self.tmp.name) / "plan.json"
        plan_p.write_text(json.dumps({
            "functions": [
                {"unit": "main/kyoshin/Alpha", "symbol": "fnDone", "root_cause": "r", "size": 64, "pct": 75.0},
                {"unit": "main/kyoshin/Alpha", "symbol": "fnTodo", "root_cause": "r", "size": 64, "pct": 70.0},
                {"unit": "main/kyoshin/Beta", "symbol": "fnBetaDone", "root_cause": "r", "size": 64, "pct": 80.0},
            ]
        }))
        picked_plan = wave.select(
            "WF3", n=10, pool="plan", plan_path=plan_p, dry=True, report_path=rep_path, snapshot_path=snap_path
        )
        self.assertEqual([(p["unit"], p["symbol"]) for p in picked_plan], [("kyoshin/Alpha", "fnTodo")])

        # 3) When report.json is NEWER than last_snapshot.json, snapshot is NOT overlaid
        os.utime(rep_path, (3000.0, 3000.0))
        picked_old_snap = wave.select(
            "WF4", n=10, pool="plan", plan_path=plan_p, dry=True, report_path=rep_path, snapshot_path=snap_path
        )
        syms_old = {p["unit"]: p["symbol"] for p in picked_old_snap}
        self.assertEqual(syms_old["kyoshin/Beta"], "fnBetaDone")
        self.assertIn("fnDone", syms_old["kyoshin/Alpha"])

    def test_prep_supports_hand_appended_targets_and_logs_skipped_rows(self):
        self._mk("src/kyoshin/A.cpp", "void fnA() {}\n")
        self._mk("src/kyoshin/B.cpp", "void fnB() {}\n")
        wd = self.waves_dir / "WH"
        wd.mkdir(parents=True)
        row_a = "WH-00\tds\tkyoshin/A\tfnA\t80.0\t1\t64\tsrc/kyoshin/A.cpp\n"
        row_b = "WH-01\tds\tkyoshin/B\tfnB\t85.0\t1\t64\tsrc/kyoshin/B.cpp\n"
        tsv = wd / "targets.tsv"
        sel = wd / "targets.sel.tsv"

        # Case 1: hand-appended row in targets.tsv (targets.tsv newer than targets.sel.tsv) -> supported!
        sel.write_text(row_a)
        tsv.write_text(row_a + row_b)
        os.utime(sel, (1000.0, 1000.0))
        os.utime(tsv, (2000.0, 2000.0))
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", return_value="DIFF"):
            rows = wave.prep("WH")
        self.assertEqual([r["task"] for r in rows], ["WH-00", "WH-01"])
        self.assertTrue((self.packs_dir / "WH-01.md").is_file())
        self.assertTrue((wd / "WH-01.prompt").is_file())
        self.assertTrue((wd / "WH-01.files").is_file())

        # Case 2: targets.sel.tsv is newer/trimmed -> prep respects trim AND prints why WH-01 was skipped
        os.utime(tsv, (1000.0, 1000.0))
        os.utime(sel, (2000.0, 2000.0))
        err = io.StringIO()
        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", return_value="DIFF"), \
             redirect_stderr(err):
            rows2 = wave.prep("WH")
        self.assertEqual([r["task"] for r in rows2], ["WH-00"])
        self.assertIn("SKIP prep WH-01:", err.getvalue())
        self.assertIn("targets.sel.tsv", err.getvalue())


if __name__ == "__main__":
    unittest.main()
