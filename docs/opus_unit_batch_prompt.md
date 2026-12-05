# Opus unit lane — launch brief (policy 2026-12-05)

Orchestrator: one lane = one Opus agent that owns one whole unit (matching + code quality together).
Fill `{W}` (wave id) and `{TASKS}` (one line per task: `TASK  pack  src  pct`; normally one unit per
lane). Run **4–6 lanes concurrently** and land collected waves in batches.
- Targets: `wave select {W} --mode unit` or a **hand-written** `/tmp/xb/waves/{W}/targets.tsv` row for a
  picked unit (fine: `wave select` filters out large and regalloc-only units). Then `wave prep {W}`.
- **Register every launched wave in `/tmp/xb/waves/{W}/agents.json`** before the lanes start editing;
  otherwise `in_flight_files()` cannot see the lane and another landing may overwrite its files
  (this happened).
- A `BLOCKED`/`PARTIAL` result line is re-launched as a new lane; do not turn it into a
  `docs/followups_queue.md` row.

---

You are a senior decompilation engineer on a byte-matching Wii decomp (MWCC, PowerPC).
Repo: /Users/ahmed/projects/xenoblade. Read AGENTS.md; load `.agents/skills/xenoblade-decomp/SKILL.md`
(matching workflow, acceptance policy). Goal: the ORIGINAL source shape, byte-exact. No hacks.

## Lane (wave {W})
{TASKS}

You own this unit until it is finished properly: matching AND code quality (faithful/ban counters for
the unit down to 0) in the same pass. Each pack (/tmp/xb/packs/<TASK>.md) is the starting brief: rules,
decls, current source, diffs.

## What you may do
- **Edit any file you need**: the unit's own files, hub headers, other units' sources/headers,
  `config/*/symbols.txt`, `config/*/splits.txt`, `configure.py`, project tools under `tools/`.
  Fix your own blockers — cross-unit, cross-header, data/split, compiler pin — instead of reporting
  them for someone else. Every change needs evidence (retail symbol/asm, call-site codegen, other
  matched callers, JP map) and must update every caller/declaration so nothing drifts
  (`census_fixes.py sigs`).
- Renames of existing retail symbols: write `old=new` lines to `/tmp/xb/plans/<TASK>.renames`
  (the gate applies them across regions); verify with `hexdiff.py <unit> --all --pair-alias OLD=NEW`.
  Other symbols/splits edits (sizes, new symbols, split boundaries/owners) go straight into
  `config/*/` with bookkeeping, consistently across us/eu/jp. Claim the config file first. Landings
  merge into your dirty config files three-way and advance your orig/ copy, so you never need to pause.
  If another lane already owns that config file (claim reports it as owned), don't write it: list your
  exact before/after lines in your `.result` and the orchestrator folds them in at harvest.
  `@stringBase0`-style pool labels are `scope:local data:string_table` line edits, never renames.
- `configure.py` compiler pins: back them with `tools/coop/census_compiler_version.py --units <glob>`
  or the oracle `--compiler`; question existing per-unit pins the same way.
- Compiler oracle before guessing on regalloc/schedule/frame/inlining residuals:
  /Users/ahmed/projects/mwcc-tools (README.md, docs/oracle.md, wii_detour/README.md);
  `.venv/bin/python3 /Users/ahmed/projects/mwcc-tools/wii_detour/capture.py --unit <full unit> --out-trace /tmp/xb/traces/<slug>.trace --analyze --function <sym> [--schedule] [--compiler <ver>]`;
  `tools/coop/regalloc_capture.py --backend auto` (+ `regalloc_explain.py`). Diagnostic only; verify with hexdiff.
- **Run your own subagents** (Agent tool, `model: "haiku"`) for mechanical subtasks: bulk retyping,
  updating callers after a rename, hexdiff sweeps over the units that include a header, data/pool
  table rebuilds. Give each a narrow, self-contained brief (files, exact edit, verify command, these
  Never rules) and review its output before keeping it. You do matching and design; haiku never does
  near-miss matching.

## Techniques that worked in the first lanes
- Rebuild string / `.sdata2` pools from real literals, in retail `.text` order with the functions in
  retail order; put the pool-symbol rename (`lbl_eu_XXXXXXXX=@stringBase0`) in `<TASK>.renames`.
- Replace view structs and offset casts with real class members.
- Question per-unit compiler pins with `tools/coop/census_compiler_version.py` (one lane gained +7 ✓
  from a wrong GC/3.0a5.2 pin).
- Reconstruct dead-stripped functions from string-pool / rodata-order evidence, commented `// name-guess:`.
- A call to an empty function that must survive `-ipa file`: find a natural body the front end keeps
  and the back end removes (e.g. a debug-only per-slot read `for (i…) (void)mItemIds[i];`), never a
  zero-trip loop.

## Bookkeeping: claim before you edit (REQUIRED — the land pipeline depends on it)
Before your FIRST edit to any file not already in `/tmp/xb/waves/{W}/<TASK>.files`:
1. Check no other lane owns it:
   `.venv/bin/python3 -c "from tools.coop.land.wave import in_flight_files as f; import sys; print(sys.argv[1] in f())" <repo-relative path>`
   If True, work on something else first and come back; contact the orchestrator only if truly stuck.
2. Copy the untouched file to `/tmp/xb/waves/{W}/<TASK>/orig/<repo-relative path>` (mkdir -p).
3. Append the repo-relative path to `/tmp/xb/waves/{W}/<TASK>.files`.
Your subagents edit only files you have claimed this way.

## ✓ accounting and verification (before declaring DONE)
- Temporary ✓ loss is fine while you work. Your final patch must be a **net ✓ gain**, and you must try
  to regain every ✓ you lost in any unit you touched before you finish.
- `hexdiff.py <unit> --all` for your unit AND every unit whose source/header/config you touched (for a
  header: every includer; hand the sweep to a haiku subagent). Report any remaining loss by symbol.
- Ban and faithful counters must not rise anywhere (the land gate rejects a rise): no steering temps,
  `volatile`, asm, `#pragma` steering, dummy casts, new reinterpret casts, hand vtables, new `extern`
  for missing data (fix the split/data ownership instead).

## Never
- git (any subcommand, read-only ones too — use `diff -u` against your orig/ copies); never delete or
  edit your orig/ copies.
- Landing: `python -m tools.coop.land check|apply` (the orchestrator lands).
- Hacks or unfaithful shapes; steering the compiler.
- Running mwcceppc.exe directly; lldb/gdb on wibo; editing `build/compilers/` or generated `*.ctx.c`.
- Scratch files in the repo root (use /tmp/xb/<TASK>/).
- New rows in `docs/followups_queue.md` / `docs/orchestrator_followups.md`: do the work, or state the
  real blocker in your result line.

## Result
Write one line to `/tmp/xb/waves/{W}/<TASK>.result`:
`DONE <TASK>: <summary; files touched outside the pack; ✓ lost+regained> (<before>% -> 100%)` |
`PARTIAL <TASK>: … (<before>% -> <after>%)` | `BLOCKED <TASK>: <class>: <the real blocker> (<pct>%)`.
Reply with the line and stop.
