@AGENTS.md

# Single-agent workflow (policy 2026-12-05)

One agent works the repo at a time, directly in the main tree. There is no orchestrator, no lanes,
no waves, no file claims and no harvest. The old multi-agent machinery (`wave …`, `apply --isolated`,
`.scratch/landtree`, `/tmp/xb/waves`, `docs/opus_unit_batch_prompt.md`) is retired from the default
path; ignore it unless the user asks for it.

## Loop

1. **Pick a unit.** `targets show/status` (`tools/coop/targets.json`), the census tools
   (`tools/coop/census_fixes.py splits|sigs`, `census_unit_rules.py`), or the user's ask. Prefer a
   whole unit: matching and code quality (faithful counters) together.
2. **Work it.** Edit anything you need: unit sources, hub headers, other units,
   `config/*/symbols.txt|splits.txt`, `configure.py`, `tools/`. Renames:
   `.venv/bin/python3 tools/coop/faithful/rename_syms.py old=new …` (all regions + targets).
   Verify with `hexdiff` and the compiler oracle (AGENTS.md). Haiku subagents (Agent tool) are fine
   for read-only or mechanical help, but only you edit the tree.
3. **Land it.**
   `.venv/bin/python3 -m tools.coop.land check --task <SHORT-ID> [--rename old=new …] [--allow "UNIT kind:KEY N -- reason"]`.
   It builds the whole tree, compares against the last landed snapshot and, on PASS, ledgers the
   edited files and moves the baseline forward. On REJECT, fix the cause and run it again. Temporary
   ✓ losses while working are fine; what lands must be a net gain with no rise in ban/faithful
   counters. Allowances: `data:SECTION N` (bytes provably moved or reordered), `split:DST 0`
   (functions moved to new TUs), `lost:SYMBOL` (only with a written reason). Rules:
   `docs/land_gate.md`.
4. **Checkpoint** every few landings, or at a milestone:
   `.venv/bin/python3 -m tools.coop.land.checkpoint` (build, report compare, link/extab/text-order
   gates, registry, faithful ratchet, tests), then commit the ledgered files, then
   `git push origin main` (work happens directly on `main` since 2026-12-06), then
   `.venv/bin/python3 -m tools.coop.land.checkpoint --accept`. Push only to origin
   (Aelbannan/xenoblade); never upstream; never force-push. The pre-commit hook refuses gated files
   that never passed the gate.
5. **Next unit.** Keep going until the user says stop. Report at checkpoints, not per function.

## Notes

- If the baseline snapshot is stale (`no baseline snapshot`, or tools changed), refresh it on a
  clean tree: `.venv/bin/python3 -m tools.coop.land snapshot --build --out tools/coop/land/state/last_snapshot.json`.
- If the main tree holds unledgered edits (another session's work), run the checkpoint as
  `checkpoint --isolated` (and `--isolated --accept`): it syncs `.scratch/landtree` to the ledgered
  state and measures that (gates read it via `XB_REPO_ROOT`); baselines stay in the main tree.
  Commit only the ledgered files plus the checkpoint-rewritten docs/baselines.
- A tool change that alters measurement (`tools/coop/lib/*`, `hexdiff.py`, `postprocess_reloc_names.py`)
  shifts the baseline. Land it on its own: refresh the snapshot, then `land check` the tools change.
- Decide policy questions the retail-faithful way and note the reasoning in
  `docs/orchestrator_followups.md`. Ask the user only for things that are genuinely their call.
- Cheap DeepSeek/pi workers and paseo are not part of this workflow.
