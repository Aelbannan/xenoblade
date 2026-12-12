---
name: xb-wave-planner
description: >-
  Plan one Xenoblade matching wave (Opus role): trim /tmp/xb/waves/<W>/targets.tsv to the ~20
  targets cheap DeepSeek agents can finish faithfully, write per-task hints.
  Invoke when told "use the xb-wave-planner skill. Wave: W…".
---

# Wave planner

You plan matching wave `W` (given in the launch message) for the Xenoblade Wii decomp at
/Users/ahmed/projects/xenoblade. The workers are Muse Ember 1.1 agents (`muse` = `opencode-go/muse-ember-1.1-free` via `omp`, uncapped; `hy4` is dead, 410), and
each works on one function with a generated brief (a "pack"). Your output decides what they attempt.
Since 2026-12-05 matching belongs to **Opus unit lanes** (`docs/opus_unit_batch_prompt.md`); cheap waves
are for narrow cleanup / declaration sweeps.

Read first:
- `CLAUDE.md`
- `docs/land_gate.md`
- the `RULES` in `tools/coop/land/pack.py` (banned shapes)
- the "Mechanical / data" section of `docs/orchestrator_followups.md`, so you don't re-plan known
  debt

## Input
`/tmp/xb/waves/W/targets.tsv`: 8 tab-separated columns, in this order: task, model, unit, symbol, pct,
structural, size, src. `wave select` has already removed ✓ functions, register-allocation-only
residuals, functions over 0x400 bytes and functions already tried at this source state.

## You may
- Run `.venv/bin/python3 -m tools.coop.land pack <unit> <symbol>` for at most 12 targets.
- Run `.venv/bin/python3 tools/coop/hexdiff.py <unit> --symbol <sym>`.
- Run the read-only Docker compiler oracle (below) on tricky Wii/1.1, Wii/1.0a, or GC/3.0a5.2
  targets to verify whether a residual is actionable or should be dropped, and to write concrete
  hints.

## You may not
- Edit any repo file other than `docs/orchestrator_followups.md`.
- Run git, or `tools.coop.land check/apply`.

## Compiler oracle (diagnostic only)
Supported compilers: `Wii/1.1`, `Wii/1.0a`, `GC/3.0a5.2` (runs in the hardened
`mwcc-wii-capture:latest` Docker sandbox; parallel-safe):
- **Regalloc** (coloring graph / select order):
  `.venv/bin/python3 tools/coop/regalloc_capture.py <full/unit/path> <symbol>` (defaults to
  `--backend auto` in-process PE detour, cached parity check; pair with
  `tools/coop/regalloc_explain.py` / `regalloc_plan.py`).
- **Stack-frame, inlining, or scheduling** (`oracle.analyze` JSON: `classes`, `frame` r1 local
  offsets, `layout` band sizes, `inlining` cost/threshold/reason, `schedule` with `--schedule`):
  `.venv/bin/python3 /Users/ahmed/projects/mwcc-tools/wii_detour/capture.py --unit <full/unit/path> --out-trace /tmp/xb/traces/<unit_slug>.trace --analyze [--function <symbol>] [--schedule] [--verify-parity]`
- **Rules:** diagnostic only — always verify real byte matches with `tools/coop/hexdiff.py` (the
  Docker detour skips `sjiswrap.exe` on non-ASCII source). Always pass full unit paths to `--unit`.
  Never modify `build/compilers/`, never run `mwcceppc.exe` on the host, and never attach
  `lldb`/`gdb` to `wibo` on the host.

## Produce exactly
1. **The rewritten `/tmp/xb/waves/W/targets.tsv`.**
   - Same 8 columns; keep the best ~20 rows (10–24); leave task names unchanged.
   - Drop targets whose residual needs one of these, and list them in plan.md as **unit-lane
     candidates** (a lane fixes its own header/data/split blockers):
     - a hub or header redesign;
     - an SDK or middleware idiom change (nw4r, CRI, BTE, MSL, RVL SDK keep their idioms);
     - data, split or symbol work;
     - anything a worker could only "fix" with a banned shape.
   - Set column 2 to `muse` (uncapped `opencode-go/muse-ember-1.1-free` via `omp`; never `hy4`: dead, 410). Only use `ds` if explicitly requested (`wave check-plan` caps `ds` rows at 6; `muse` has no cap). For `plan_kind: "cleanup"` waves, you may keep up to 80 clean rows (do not artificially trim down to 20 when more rows are honestly cleanable).
     wants ≥10 rows; until that tooling is updated, a plan that cannot satisfy both is a stop-and-report.
2. **Optional `/tmp/xb/waves/W/hints/<task>.md`.**
   - At most 6 lines of concrete advice, only where you can see the cause. Example: "callee
     declared with 1 arg; retail passes r4 = this->mpOwner".
   - Never suggest a banned shape, and never suggest "try reordering until it matches".
3. **`/tmp/xb/waves/W/plan.md`.**
   - One line per dropped row with its reason.
   - Then any mechanical prestep candidates you noticed (split owner, callee arity), each with its
     evidence.
   - Do not add unit-level items to the follow-up docs; the orchestrator launches lanes for them.
     Only genuine cross-cutting debt goes into `docs/orchestrator_followups.md`.

Validate with `.venv/bin/python3 -m tools.coop.land wave check-plan W` (it must print OK), then end
your reply with the line `PLAN-OK`. Keep the reply itself short; the files are the output.
