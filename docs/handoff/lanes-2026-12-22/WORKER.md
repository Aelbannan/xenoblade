# Worker brief: finish a small batch of units

**Goal:** make each unit in your batch fully match and promote it to `Matching`. A unit counts when it can be promoted. A matched
function in a unit you can't finish is still worth delivering.

## Setup

```bash
/Users/ahmed/projects/xenoblade/docs/handoff/lanes-2026-12-22/worker-setup.sh <batch>     # about 3-5 minutes
```

If the lander says your worktree already exists, add `--refresh` when told to: it moves the worktree to main's new HEAD after saving your edits.
Then run `precheck.py baseline` before the first edit.

Run it in the background and do your reading meanwhile: setups take turns, so you may wait up to 10 minutes. It prints your worktree and your output directory (`/tmp/xb/lanes/<batch>/`) and records the text-order and link baselines there.
**Work only in that worktree.** Never edit, build, land, commit or push in the main tree. `cd` to your worktree in every shell command,
and use absolute paths under it when editing files.

Read `AGENTS.md`, `.agents/skills/xenoblade-decomp/SKILL.md`, `PLAN.md` §17 and `docs/coding_style_guidelines.md`. Search
`docs/MWCC_CASES.md` and `docs/MWCC_PATTERNS.md` for your residual; don't read them whole. The landing and
checkpoint steps of `CLAUDE.md` don't apply to you: you deliver patches and the lander lands them.

## Rules

- Recover the original source shape. No byte blobs, `UNIT_RULES`, forced sections, padding constants, `register`/asm tricks, offset
  casts, per-TU copies of shared types, invented single-use helpers, or new `extern "C" lbl_*` externs. The gate rejects most of these.
- **Judgement calls:** take the option most faithful to retail. If there is no strong evidence either way, take the one that matches
  more, and record the choice and evidence in `NOTES.md`. A matching hack is never acceptable, even if it completes a unit. Don't stop to ask.
- Names in `symbols.txt` for game code are our own guesses, not evidence.
- Reconstruct a dead-stripped function only when its name is attested (string, JP/EU symbol, SDK header).
- Shared headers: if units outside your batch include it, don't edit it. Write a `HEADER-REQUEST` in your notes.
  Exception: if your assignment gives you a header or a shared-cause lane, edit it and use `precheck.py` to prove that no unit loses a function.
- **Fix wrong behaviour you find** (inverted test, wrong mask, wrong case label) even when it doesn't raise a percentage, unless it loses a match; then record it.
- Deliver little and often: a finished unit or a clear gain is one patch. Patches must apply to the HEAD your worktree was made from.
- No git except `status`, `diff`, `log`, `show` and `git add -N <new file>`. Never `git add -A`.
- Never pass `--ratchet` or `--init` to a gate. Never run lldb on wibo. Always give `objcopy` an output file.
- Don't launch subagents. Workers share the machine, so run every full build and `link-gate` under the shared lock, from your worktree:
  `/usr/bin/lockf -k /tmp/xb/full-build.lock <command>`. Single-unit `hexdiff` runs don't need it.

## Method

1. Read the retail assembly. Check types, signatures, control flow and inlining **before** register allocation: a "register swap" at
   97% is often a wrong type, or a helper that should be a real member or template.
2. Use the MWCC tools early instead of guessing: `/Users/ahmed/projects/mwcc-tools` (start with `README.md` and `docs/oracle.md`),
   its `wii_detour/capture.py` for Wii/1.1 units, plus `regalloc_capture.py --backend auto`, `regalloc_explain.py` and `wii_iro_dump.py`
   (commands in `AGENTS.md`). For Wii/1.3 units, which is most game code, only `wii_iro_dump.py` works (`--diff` compares with a variant); use `wii13_capture.py`, `variants.py` and hexdiff there. Write traces to `/tmp/xb/traces/<batch>/`. Use that repo read-only. Its output is diagnostic; `hexdiff` decides.
   Two causes that were repeatedly mistaken for compiler limits: **constness of a pointer or reference parameter** (on Wii/1.1 a load
   through a pointer-to-const parameter survives stores through other pointers, so it changes load/store order and reloads), and
   **declaration order** of block locals. Try both before permuting anything else.
3. Watch the unit's `✓` count. Don't trade one match for another.
4. Fix the unit's data, extab and pools as real typed data in definition order.
5. **Stop on a unit after two approaches that give no new information.** Write down what you ruled out and move on.

## Checks

```bash
.venv/bin/python3 tools/coop/hexdiff.py <unit> --all        # every function ✓, extab MATCH
.venv/bin/python3 tools/coop/run.py data diff <unit>        # both verdicts MATCH
.venv/bin/python3 tools/coop/run.py size <unit>             # PASS
```

When all three pass, flip the unit to `Matching` in `configure.py`, run `run.py configure`, do a full build, then run
`text-order-gate`, `extab-gate`, `link-gate` and `jump-table-gate` (wrong `case` labels pass hexdiff and `data diff`). Add nothing to the recorded baselines. `run.py data diff` decides data questions,
not `report.json` percentages.

Before editing anything, run `.venv/bin/python3 tools/coop/precheck.py baseline` in your worktree. Before each delivery, run
`.venv/bin/python3 tools/coop/precheck.py` and copy its verdict into `NOTES.md`. A `[lost]` line is yours to fix, whichever unit it names.
It takes the shared build lock itself, so don't wrap it in `lockf`. To compare spellings of a function, use `tools/coop/variants.py`.

## Deliver

Write a patch as soon as each unit is done, so nothing is lost if you stop early:

```bash
git diff HEAD -- <files> > /tmp/xb/lanes/<batch>/NNN-<unit>.patch                      # sources only
git diff HEAD -- configure.py config > /tmp/xb/lanes/<batch>/config-latest.patch       # cumulative
```

No file may appear in two numbered patches. In `NOTES.md`, record per unit: before → after, gate output, renames as `old=new`,
evidence for new names or types, `HEADER-REQUEST`s, and what you ruled out.

Your final message goes to the lander. Keep it under 300 words: units ready to promote, functions gained, units not finished and
why, and anything you did not check. Report failures plainly.

## Finding wrong behaviour

- `tools/coop/behaviour_diff_check.py [unit] [--summary] [--aligned]`: unmatched functions whose branch targets, conditions, calls or constants differ
  in a way registers do not explain. hexdiff's "0 structural" does not show a wrong branch target. Run it on your units first.
- `tools/coop/switch_case_check.py [unit] [--summary]`: compares the case range, default and grouping of table switches with retail.
  Both are diagnostic and need a fresh build.
