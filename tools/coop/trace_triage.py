#!/usr/bin/env python3
"""Batch register-allocation triage for near-miss functions (Wii/1.1 units).

For every Wii/1.1 unit with functions in a fuzzy-match band (default 95 <= p < 100), this
captures one compiler trace per unit (mwcc-tools wii_detour/capture.py, Docker sandbox), then in
a `mwcc-tools serve` session runs, per function and register class (GPR, FPR, CR):

  trace.target  -> vregs whose register differs from the target asm
  trace.search  -> graph edits that give the target's colours (exact or best)
  trace.realize -> what each edited vreg is in the source (name, kind, lines)

Nothing here edits the tree. Output (default /tmp/xb/triage):
  traces/<slug>.*          the captures (reused on rerun unless --recapture)
  results.jsonl            one record per function
  summary.tsv              one line per function: kind, pct, unit, symbol, edits, vregs

Kinds:
  regalloc-exact    every wrong class has an exact search solution (edits listed)
  regalloc-partial  wrong vregs, but some class has no exact solution
  size-diff         our instruction count differs from the target's (not a pure regalloc issue)
  nonreg            no wrong vregs in any class: the residual is elsewhere (schedule, insns, relocs)
  error             capture/load/target failed (message kept)

Diagnostic only: every suggested edit must be realised in faithful source and verified with
hexdiff + the land gate.

Usage:
  .venv/bin/python3 tools/coop/trace_triage.py [--min 95] [--max 100] [--unit U ...] [--limit N] [-j 4]
"""
from __future__ import annotations

import argparse
import json
import queue
import re
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MWCC_TOOLS = Path("/Users/ahmed/projects/mwcc-tools")
CAPTURE = MWCC_TOOLS / "wii_detour" / "capture.py"
SERVE_BIN = MWCC_TOOLS / "target" / "release" / "mwcc-tools"
CLASSES = ("GPR", "FPR", "CR")

sys.path.insert(0, str(CAPTURE.parent))
from capture import parse_xenoblade_ninja_unit  # noqa: E402


def unit_arg(source_path: str) -> str:
    stem = re.sub(r"\.(c|cpp|cp|cc)$", "", source_path)
    for pre in ("src/", "libs/"):
        if stem.startswith(pre):
            return stem[len(pre):]
    return stem


def select_functions(report: Path, lo: float, hi: float, units: set[str] | None):
    r = json.loads(report.read_text())
    by_unit: dict[str, dict] = {}
    for u in r.get("units", []):
        src = (u.get("metadata") or {}).get("source_path")
        if not src:
            continue
        ua = unit_arg(src)
        if units and ua not in units and u["name"] not in units:
            continue
        fns = []
        for f in u.get("functions", []):
            p = f.get("fuzzy_match_percent", 0.0)
            if lo <= p < hi:
                fns.append({"symbol": f["name"], "pct": round(p, 2), "size": int(f.get("size", 0))})
        if fns:
            by_unit[ua] = {"report_unit": u["name"], "source": src, "functions": fns}
    return by_unit


class Serve:
    def __init__(self):
        self.p = subprocess.Popen([str(SERVE_BIN), "serve"], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        self.q: queue.Queue = queue.Queue()
        threading.Thread(target=self._pump, daemon=True).start()
        self.n = 0

    def _pump(self):
        for line in self.p.stdout:
            try:
                self.q.put(json.loads(line))
            except json.JSONDecodeError:
                pass
        self.q.put(None)

    def call(self, method, params, timeout=300):
        self.n += 1
        rid = self.n
        self.p.stdin.write(json.dumps({"id": rid, "method": method, "params": params}) + "\n")
        self.p.stdin.flush()
        deadline = time.time() + timeout
        while True:
            try:
                d = self.q.get(timeout=max(0.1, deadline - time.time()))
            except queue.Empty:
                raise TimeoutError(f"{method} timed out after {timeout}s")
            if d is None:
                raise RuntimeError("serve exited")
            if d.get("id") not in (rid, None):
                continue
            if "error" in d:
                raise RuntimeError(f"{method}: {d['error'].get('message', d['error'])}")
            if "result" in d:
                return d["result"]

    def close(self):
        try:
            self.p.stdin.close()
            self.p.wait(timeout=10)
        except Exception:
            self.p.kill()


def capture(unit: str, prefix: Path, recapture: bool, timeout: int) -> str | None:
    if not recapture and prefix.with_suffix(".manifest.json").exists():
        return None
    prefix.parent.mkdir(parents=True, exist_ok=True)
    cmd = [sys.executable, str(CAPTURE), "--unit", unit, "--out-trace", str(prefix.with_suffix(".trace")),
           "--timeout", str(timeout)]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout * 3)
    if r.returncode != 0 or not prefix.with_suffix(".manifest.json").exists():
        return (r.stderr or r.stdout).strip().splitlines()[-1:] and (r.stderr or r.stdout).strip().splitlines()[-1] or "capture failed"
    return None


def short_vregs(vregs):
    out = []
    for v in vregs or []:
        if isinstance(v, dict):
            name = v.get("name") or v.get("kind") or "?"
            lines = sorted(set((v.get("defs") or []) + (v.get("uses") or [])))
            out.append(f"%{v.get('vreg', '?')}={name}@L{','.join(map(str, lines[:4]))}")
        else:
            out.append(str(v))
    return out


def triage_function(s: Serve, handle: str, fn: dict, search_iters: int | None) -> dict:
    rec = dict(fn)
    rec["classes"] = {}
    sizes = None
    for cls in CLASSES:
        try:
            t = s.call("trace.target", {"trace": handle, "function": fn["symbol"], "class": cls})["result"]
        except Exception as e:  # function not traced, or class absent
            msg = str(e)
            if cls == "GPR":
                rec["kind"], rec["error"] = "error", msg[:300]
                return rec
            continue
        st = t.get("stats") or {}
        if sizes is None:
            sizes = (st.get("words"), st.get("target_words"))
        wrong = t.get("wrong") or []
        if not wrong:
            continue
        c = {"wrong": wrong}
        sp = {"trace": handle, "function": fn["symbol"], "class": cls, "top": 3}
        if search_iters:
            sp["iterations"] = search_iters
        try:
            sr = s.call("trace.search", sp, timeout=600)["result"]
            exact = sr.get("exact") or []
            c["exact"] = [e["edits"] for e in exact[:3]]
            if not exact and sr.get("best"):
                c["best"] = sr["best"]
            edits = exact[0]["edits"] if exact else (sr["best"][1] if sr.get("best") else None)
            if edits:
                try:
                    rz = s.call("trace.realize", {"trace": handle, "function": fn["symbol"], "class": cls,
                                                  "edits": edits, "limit": 4}, timeout=300)
                    c["vregs"] = rz.get("vregs")
                    c["realize_changes"] = {k: v for k, v in list((rz.get("changes") or {}).items())[:4]}
                    c["realize_skipped"] = rz.get("skipped")
                except Exception as e:
                    c["realize_error"] = str(e)[:300]
        except Exception as e:
            c["search_error"] = str(e)[:300]
        rec["classes"][cls] = c
    rec["words"] = sizes
    if sizes and sizes[0] is not None and sizes[0] != sizes[1]:
        rec["kind"] = "size-diff"
    elif not rec["classes"]:
        rec["kind"] = "nonreg"
    elif all(c.get("exact") for c in rec["classes"].values()):
        rec["kind"] = "regalloc-exact"
    else:
        rec["kind"] = "regalloc-partial"
    return rec


def run_unit(unit: str, info: dict, out: Path, args) -> list[dict]:
    try:
        ver, _, _ = parse_xenoblade_ninja_unit(ROOT, unit)
    except Exception as e:
        return [dict(f, unit=unit, kind="error", error=f"ninja: {e}") for f in info["functions"]]
    if ver != "Wii/1.1":
        return []
    slug = unit.replace("/", "__")
    prefix = out / "traces" / slug
    err = capture(unit, prefix, args.recapture, args.timeout)
    if err:
        return [dict(f, unit=unit, kind="error", error=f"capture: {err}") for f in info["functions"]]
    s = Serve()
    recs = []
    try:
        handle = s.call("trace.load", {"load": str(prefix)}, timeout=600)["trace"]
        for f in info["functions"]:
            r = triage_function(s, handle, f, args.iterations)
            r["unit"] = unit
            r["source"] = info["source"]
            recs.append(r)
    except Exception as e:
        done = {r["symbol"] for r in recs}
        recs += [dict(f, unit=unit, kind="error", error=f"serve: {e}"[:300])
                 for f in info["functions"] if f["symbol"] not in done]
    finally:
        s.close()
    return recs


def summary_line(r: dict) -> str:
    edits, vregs = [], []
    for cls, c in (r.get("classes") or {}).items():
        if c.get("exact"):
            edits.append(f"{cls}:" + ";".join(" ".join(map(str, e)) for e in c["exact"][0]))
            vregs += short_vregs(c.get("vregs"))
            hint = next(iter((c.get("realize_changes") or {}).values()), None)
            if hint:
                vregs.append(f"[try {hint.get('what')}]")
        else:
            edits.append(f"{cls}:wrong={c.get('wrong')}")
    return "\t".join([r.get("kind", "?"), str(r.get("pct")), str(r.get("size")), r["unit"], r["symbol"],
                      " | ".join(edits) or r.get("error", ""), " ".join(vregs)])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--report", type=Path, default=ROOT / "build/us/report.json")
    ap.add_argument("--min", type=float, default=95.0)
    ap.add_argument("--max", type=float, default=100.0)
    ap.add_argument("--unit", action="append", help="Restrict to these units (repeatable)")
    ap.add_argument("--limit", type=int, help="At most N units (largest near-miss byte count first)")
    ap.add_argument("--out", type=Path, default=Path("/tmp/xb/triage"))
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("--timeout", type=int, default=180, help="Per-compile capture timeout (s)")
    ap.add_argument("--iterations", type=int, help="trace.search iterations (default: its own)")
    ap.add_argument("--recapture", action="store_true")
    args = ap.parse_args()

    units = select_functions(args.report, args.min, args.max, set(args.unit) if args.unit else None)
    order = sorted(units, key=lambda u: -sum(f["size"] for f in units[u]["functions"]))
    if args.limit is not None:
        order = order[: args.limit]
    args.out.mkdir(parents=True, exist_ok=True)
    res_path = args.out / "results.jsonl"
    print(f"{len(order)} units, {sum(len(units[u]['functions']) for u in order)} functions", file=sys.stderr)

    all_recs = []
    with ThreadPoolExecutor(max_workers=args.jobs) as ex, res_path.open("w") as fh:
        futs = {ex.submit(run_unit, u, units[u], args.out, args): u for u in order}
        for i, fut in enumerate(as_completed(futs), 1):
            u = futs[fut]
            try:
                recs = fut.result()
            except Exception as e:
                recs = [dict(f, unit=u, kind="error", error=str(e)[:300]) for f in units[u]["functions"]]
            for r in recs:
                fh.write(json.dumps(r) + "\n")
            fh.flush()
            all_recs += recs
            kinds = {}
            for r in recs:
                kinds[r["kind"]] = kinds.get(r["kind"], 0) + 1
            print(f"[{i}/{len(order)}] {u}: {kinds}", file=sys.stderr)

    rank = {"regalloc-exact": 0, "regalloc-partial": 1, "nonreg": 2, "size-diff": 3, "error": 4}
    all_recs.sort(key=lambda r: (rank.get(r["kind"], 9), -(r.get("pct") or 0)))
    with (args.out / "summary.tsv").open("w") as fh:
        fh.write("kind\tpct\tsize\tunit\tsymbol\tedits\tvregs\n")
        for r in all_recs:
            fh.write(summary_line(r) + "\n")
    totals = {}
    for r in all_recs:
        totals[r["kind"]] = totals.get(r["kind"], 0) + 1
    print(f"done: {totals} -> {args.out}/summary.tsv", file=sys.stderr)


if __name__ == "__main__":
    main()
