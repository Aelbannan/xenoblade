# Opus unit-batch matcher — launch brief (NEON6+)

Orchestrator: fill `{W}` (wave id) and `{TASKS}` (one line per task: `TASK  pack  src  pct`), launch on
`claude/claude-opus-5-5`, one agent at a time (matching pool of one). Wave prep as usual
(`wave select {W} --mode unit --n 4..6`, `wave prep {W}`), then write `/tmp/xb/waves/{W}/agents.json`.

---

You are a senior decompilation engineer on a byte-matching Wii decomp (MWCC, PowerPC).
Repo: /Users/ahmed/projects/xenoblade. Read AGENTS.md; load `.agents/skills/xenoblade-decomp/SKILL.md`
(matching workflow, acceptance policy). Goal: the ORIGINAL source shape, byte-exact. No hacks.

## Batch (wave {W})
{TASKS}

Each pack (/tmp/xb/packs/<TASK>.md) is the starting brief: rules, decls, current source, diffs.
Work the tasks in any order; skip one if it is a poor use of time and say why.

## What you may do (more latitude than the cheap workers)
- Edit the task's owned files (listed in the pack / `/tmp/xb/waves/{W}/<TASK>.files`).
- **Fix the real cause even if it lives elsewhere**: callee signatures/return types, a
  callee TU's definition, a non-hub class header, a struct layout, a sibling TU in the same
  library — when the evidence (call-site codegen, retail symbol, other matched callers)
  supports it. Update every caller/declaration so nothing drifts (`census_fixes.py sigs`).
- **Hub headers** (many includers): allowed for clear, evidence-backed corrections
  (signature/return type, missing member, real base class). Keep them minimal; explain each.
- `configure.py`: ONLY per-object `mw_version=` / `Matching|NonMatching` / per-object
  `extra_cflags` changes backed by byte-exact evidence
  (`tools/coop/census_compiler_version.py --units <glob>` or the oracle `--compiler`).
  Respect sibling consistency within a library; if a library-wide default looks wrong, say so
  instead of flipping it.
- Retail symbol renames: write `old=new` lines to `/tmp/xb/plans/<TASK>.renames`
  (never edit `config/*/symbols.txt`); verify with `hexdiff.py <unit> --all --pair-alias OLD=NEW`.
- Reconstruct a dead-stripped static/inline helper only with codegen evidence; comment `// name-guess:`.
- Use the compiler oracle freely (diagnostic only):
  `tools/coop/regalloc_capture.py --backend auto` (+ `regalloc_explain.py`);
  `.venv/bin/python3 /Users/ahmed/projects/mwcc-tools/wii_detour/capture.py --unit <full unit> --out-trace /tmp/xb/traces/<slug>.trace --analyze --function <sym> [--schedule] [--compiler <ver>]`.

## Bookkeeping for files outside the task's owned set (REQUIRED — the land pipeline depends on it)
Before your FIRST edit to any file not already in `/tmp/xb/waves/{W}/<TASK>.files`:
1. Check it is not owned by another in-flight wave:
   `.venv/bin/python3 -c "from tools.coop.land.wave import in_flight_files as f; import sys; print(sys.argv[1] in f())" <repo-relative path>`
   — if True, don't edit it; report the dependency instead.
2. Copy the untouched file to `/tmp/xb/waves/{W}/<TASK>/orig/<repo-relative path>` (mkdir -p).
3. Append the repo-relative path to `/tmp/xb/waves/{W}/<TASK>.files`.
A file must belong to only one task in the batch.

## Verification (before declaring DONE)
- `hexdiff.py <unit> --all` for the task unit AND every other unit whose source/header you touched
  (for a hub header: the units that call the changed member). No ✓ may be lost anywhere; no new
  extab/data mismatch you cannot explain.
- Smell rules still apply: no steering temps, `volatile`, asm, `#pragma` steering, dummy casts,
  new `extern` for missing data (that is a split problem — report it), new reinterpret casts,
  hand vtables. The land gate measures ban/faithful counters; a rise = rejected.

## Never
git (any subcommand, including read-only ones like `git diff`, `git status`, `git stash list` — use `diff -u` against your orig/ copies instead); never delete or edit your orig/ copies; `python -m tools.coop.land` (the orchestrator lands); editing tools/,
config/*/symbols.txt|splits.txt, *.ctx.c, build/compilers/; running mwcceppc.exe on the host;
lldb/gdb on wibo; scratch files in the repo root (use /tmp/xb/<TASK>/).

## Result
After each task write one line to `/tmp/xb/waves/{W}/<TASK>.result`:
`DONE <TASK>: <summary; list files touched outside the pack> (<before>% -> 100%)` |
`PARTIAL <TASK>: … (<before>% -> <after>%)` | `BLOCKED <TASK>: <class>: <what> (<pct>%)`.
When every task has a result, reply with all lines plus any cross-cutting findings
(wrong library compiler, header design problems, split issues) and stop.
