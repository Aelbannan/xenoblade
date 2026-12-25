# Xenoblade decomp fork — agent entry point

Private/downstream Xenoblade Chronicles Wii decompilation fork (byte-matching; the former
split-screen co-op feature effort is parked).

## Lazy-load the skill

**Read `SKILL.md` (`.agents/skills/xenoblade-decomp/SKILL.md` — pi loads this path) only when this task is a
decomp/matching task** — decompiling, byte-matching, editing `src/**`/`libs/**`/`configure.py`, or
running the coop runner / objdiff / DECOMP_MAP targets / MWCC `EQUIVALENT_MATCH` / `FULL_MATCH` work.
It holds the workflow, acceptance policy, and residual routing.

**Skip it for non-decomp asks** (planning, docs, tooling, general repo questions). Your default
state should be "no SKILL.md loaded" — load it on demand, not up front.

## Every task

- **Identity/state:** `tools/coop/targets.json` is the sole source of function identity/state — use
  `targets show/status`, not hand-maintained checklists. `docs/ownership.csv` is legacy.
- **Architecture/legal rules:** `PLAN.md` §§2, 3, 17 (legal boundaries, invariants, matching policy).
  Read other sections only when the task touches that subsystem.

## Goal

The goal is to match the original source shape! No cheating, temporary hacks, or shortcuts just to accomplish your goal. Implement properly, and try to get as close as possible to the original source shape. If you cause any regressions, fix them.

## Always

- Use **`.venv/bin/python3`**, never the system `python3` (system is 3.9 and fails on project syntax).
- **Prefer `hexdiff` over raw `ninja`** — `python3 tools/coop/hexdiff.py <unit> --symbol <sym>` runs
  the build itself and holds the repo-wide lock. Only use
  `ninja`/`configure.py` when hexdiff can't express the operation.
- **Check the unit's compiler version first.** Game code (`kyoshin`, `monolib`) builds with Wii/1.3 since
  2026-12-22 (`44daec33d`); per-object pins are in `configure.py`. The oracle below does not
  support Wii/1.3 and rejects those units; `wii13_capture.py` and the IR dump do. Findings and ruled-out
  lists measured on Wii/1.1 are only hypotheses for 1.3 units: retry the plain source with hexdiff first.
- **Use the compiler oracle before guessing** on regalloc / scheduling / stack-frame / inlining residuals:
  `/Users/ahmed/projects/mwcc-tools` (start with its `README.md` and `docs/oracle.md` — explain a source,
  views, check many inputs, find the first divergence). For Wii/1.1 units use
  `.venv/bin/python3 /Users/ahmed/projects/mwcc-tools/wii_detour/capture.py --unit <full unit> --out-trace /tmp/xb/traces/<slug>.trace --analyze --function <sym> [--schedule]`
  (see `wii_detour/README.md`; the trace also loads into `mwcc-tools serve` for `trace.target`/`trace.search`/`trace.realize`), plus `tools/coop/regalloc_capture.py --backend auto` / `regalloc_explain.py`.
  Diagnostic only — every result must be verified with hexdiff.
- **For game code (Wii/1.3)** use `.venv/bin/python3 tools/coop/wii13_capture.py <unit> -o /tmp/xb/traces/<slug> -f <function>` to see the
  register allocator's view (needs Docker). `docs/wii13_capture.md` also has the rules for swapped operands and swapped registers: read it first.
- **To try several spellings of a function**, use `.venv/bin/python3 tools/coop/variants.py <unit> <spec> -s <symbol>` instead of a
  throwaway script: it compiles every combination outside the tree (headers too) and ranks them by distance to retail. Format: `--help`.
- **In a worktree, run `.venv/bin/python3 tools/coop/precheck.py` before handing over a patch** (`precheck.py baseline` before the first
  edit). It measures every unit your edits changed with the land gate's own comparison, so a shared-header regression shows up early.
- **For frontend-optimizer residuals, Wii/1.3 and Wii/1.1** (a reload retail has and we don't, or the reverse; an
  expression that is or isn't reused; a local that propagation removes; loop transforms), use the
  compiler's own IR dump: `.venv/bin/python3 tools/coop/wii_iro_dump.py <unit> -f <function> --cse`
  (also `--list`, `--phases`, `--phase <pass>`). It shows the IR after every IRO pass and each
  "Replacing common sub". `--diff <variants.py spec>` compares our source with a variant and names the first
  pass where they differ. How to read it: `docs/MWCC_PATTERNS.md` "IR optimizer dump (Wii/1.1 and Wii/1.3)".

## Never (full policy: `SKILL.md` / `PLAN.md` §17)

- **No git except checkpoints.** The working agent runs only the checkpoint commands in
  `CLAUDE.md` (Loop step 4: commit ledgered files, push to origin, ff-merge main). Read-only git
  (status, diff, log, show) is fine. Never checkout, stash, rebase, reset, clean, or force-push.
- Submit LLM-assisted matching upstream; commit `orig/`, `main.dol`, RELs, or disc assets; or decompile to asm/registers outside the §17.6 PS backend.
- Run Dolphin inside the restricted process — its universal binary reports missing NEON, so launch it outside the restricted process.
- Call `objcopy` with a single file operand — GNU objcopy treats a missing output as in-place
  conversion and rewrites the input file (`objcopy -O binary --only-section=.text foo.o` dumps
  `foo.o` raw). Always pass an output; use `tools/coop/lib/objread.py` for reads. Enforced by
  `tools/coop/check_script_hazards.py` and `tools/coop/tests/test_objcopy_hazard.py`.
- **Treat the repo root as sacred** — do not dump scratch files, downloads, binaries, zip archives,
  ad-hoc scripts, notes, or other tmp junk into `/` (e.g. `ninja`, `ninja.zip`, one-off logs).
  Use `/tmp`, a gitignored scratch dir, or delete when done. Leave the root layout unchanged unless
  the task explicitly requires a root-level project file.

## Subagents

- Subagents work in their own worktrees and hand over patches; they never edit, land, commit or push in
  the main tree (`CLAUDE.md`). Read-only help needs no worktree.
- The old wave setup (paseo, pi/DeepSeek waves, `xb-*` role skills) is retired. Use it only if the user asks. Never Codex.

## Checkpoints

- `.venv/bin/python3 -m tools.coop.land.checkpoint` also regenerates the smell reports and ratchets
  the gate baselines. Commit the files it rewrites along with the ledgered files:
  `docs/CODE_SMELLS*.md`, `tools/coop/smell_baseline.json`, and
  `docs/evidence/{faithful,extab}_baseline.json` when changed.
- If the main tree has unledgered edits from someone else, use `checkpoint --isolated` /
  `--isolated --accept` (measures `.scratch/landtree` at the ledgered state; see `docs/land_gate.md`).

## More commands

CI gates, code-smell report, and the pi-harness / coop-runner cheatsheets live in `SKILL.md` (Key
paths, Routing) and `docs/`.
