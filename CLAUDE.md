@AGENTS.md

# Orchestrator playbook (Claude)

You are usually the **orchestrator**: you pick units, launch Opus unit lanes (and cheap waves), review
their edits, and land everything through the land gate (`docs/land_gate.md`). Your own context is
the expensive part of the pipeline. Optimise for **few orchestrator turns per landed ✓**.

## Order of work (policy 2026-12-05)

1. **Opus unit lanes are the default unit of work.** One Opus agent owns one whole unit and finishes
   it: matching and code quality (faithful counters to 0) together. Brief:
   `docs/opus_unit_batch_prompt.md`. Lanes may edit any file they need (hub headers, other units,
   `config/*/symbols.txt|splits.txt`, `configure.py`, `tools/`) and fix their own cross-unit,
   header and data/split blockers; they run haiku subagents (Agent tool) for mechanical subtasks.
   Any temporary ✓ loss is fine; the final patch must be a net ✓ gain, with every loss they caused
   retried. Lanes never use git, never land, never steer.
   - Run **4–6 lanes concurrently**; land collected waves in batches.
   - **Register every launched wave in `/tmp/xb/waves/<W>/agents.json`**, or `in_flight_files()`
     cannot see it and another landing may overwrite the lane's files.
   - Hand-written `targets.tsv` rows are fine for picked units (`wave select` filters out large and
     regalloc-only units).
   - A `BLOCKED`/`PARTIAL` result is re-launched as a new lane, not appended to
     `docs/followups_queue.md` (that queue is for genuine cross-cutting items and should shrink).
2. **Mechanical fixes** that no lane owns: run the censuses, verify each candidate against retail,
   and land it as a prestep script (`/tmp/xb/orch/presteps/<TASK>.sh` with `# TOUCHES:` / `# SYMS:`
   and an evidence comment):
   - `python tools/coop/census_fixes.py splits` — US vs JP split ownership. **Probable
     misassignments** need the same section, the same size and the same real symbol in both ranges
     (that is how LYTMATERIAL-SBSS2 was found: +3 ✓ and a forced-section dummy removed). It also
     lists forced-section padding arrays, which are usually a split-owner or data-reconstruction
     problem.
   - `python tools/coop/census_fixes.py sigs` — local re-declarations whose arity disagrees with
     the canonical header or with other TUs (W1-00 shape: a callee declared with too few
     parameters). Fixing one needs the real call-site arguments, so verify with hexdiff, or give it
     to a lane.
   - `python tools/coop/census_unit_rules.py [--write]` — UNIT_RULES entries and fields that are
     byte-identical no-ops. Land `--write` as a prestep, then run
     `tools/check_unit_rules_frozen.py --ratchet`.
3. **Cheap DeepSeek waves** (below) only for narrow cleanup / declaration sweeps; never near-miss matching.

## Wave pipeline (`python -m tools.coop.land wave …`)

```bash
.venv/bin/python3 -m tools.coop.land wave census                # ~5 min, refresh after big landings
.venv/bin/python3 -m tools.coop.land wave select W2 --n 20      # structural targets, one per file
.venv/bin/python3 -m tools.coop.land wave prep W2               # packs + prompts + owned files + originals
#   launch each row: paseo create_agent, provider pi, model from the table, thinking high,
#   prompt = contents of the .prompt file, notifyOnFinish=false (no per-agent turns)
.venv/bin/python3 -m tools.coop.land wave wait W2               # run in background: ONE notification
.venv/bin/python3 -m tools.coop.land wave collect W2            # harvest + auto-screen -> one table
#   read only the 'review' patches in /tmp/xb/plans/<T>.patch; move rejects to plans/held/
.venv/bin/python3 -m tools.coop.land wave record W2 W2-03 hold "reason"   # history for later selection
.venv/bin/python3 -m tools.coop.land wave queue W2 W2-00 W2-05 --out /tmp/xb/orch/batchN.multi
XB_LAND_OWNER=1 .venv/bin/python3 -m tools.coop.land apply /tmp/xb/orch/batchN.multi --log /tmp/xb/orch/batchN.log
```

- **Selection** skips ✓, unpaired functions, functions larger than 0x400 and **register-allocation-only
  residuals** (0 structural diffs). In wave 1 those produced every `BLOCKED regalloc` and most of
  the steering attempts. Functions already tried at the same source sha are skipped too
  (`tools/coop/land/state/wave_history.jsonl`).
- **collect** restores every owned file to its ledgered original, writes the patch, and
  classifies it:
  - `drop` — no change or comment-only;
  - `hold` — any ban/faithful counter rose, so it goes to `plans/held/` automatically;
  - `review` — everything else, with hints (`new static inline`, `new (T*)& cast`,
    `new reinterpret_cast`, `new extern`).
  A `STRAY` row means gated files changed outside the owned sets; resolve it before landing.
- **Review the `review` patches yourself** before queueing them. The gate cannot see:
  - rewrites of SDK/middleware idioms (nw4r, CRI, BTE, MSL, RVL SDK);
  - reorders against a known original;
  - invented helpers;
  - "missing data" fixed with an extern. That is a split problem; fix the split instead.
- Models: hy4-flash-free is dead (410). Cheap waves use `pi` + `opencode-go/deepseek-v4.1-flash`,
  at most 5 concurrent. Matching and design go to Opus unit lanes (`claude-opus-5-5`), which spawn
  their own haiku subagents. Never Codex.
- Workspace `wks_5ac8e57131b986e1`, settings `{"thinkingOptionId":"high"}`, titles ≤ 60 chars.
  Deny permission requests for paths outside the repo or malformed paths.

## Landing and checkpoints

- Only the orchestrator runs `check` / `apply` (`XB_LAND_OWNER=1`), and only on a quiet tree
  (`ledger.unledgered()` empty except the queued plans); the runner aborts otherwise.
- Checkpoint = `.venv/bin/python3 -m tools.coop.land.checkpoint` (build, report compare vs
  `build/us/checkpoints/report_last.json`, link/extab/text-order gates, registry, faithful ratchet, tests;
  `--accept` after the commit), a commit (the pre-commit hook verifies every staged gated file against the
  ledger), `git push origin <branch>`, then `git fetch . <branch>:main && git push origin main`.
  Push only to origin (Aelbannan/xenoblade); never upstream; never force-push. Agents never use git.
- Record genuine cross-cutting follow-ups and user questions in `docs/orchestrator_followups.md`
  (tracked; /tmp/xb is wiped on reboot); unit-level blockers become new lanes instead. Report at
  milestones, not per agent.
- Cheap-orchestrator mode (DeepSeek drives, Opus plans + batch-reviews): `docs/orchestrator_deepseek.md`;
  role skills `xb-orchestrator`, `xb-wave-planner`, `xb-wave-reviewer` in `.agents/skills/`.
