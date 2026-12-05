# Cheap orchestrator loop (DeepSeek drives, Opus plans and reviews)

One wave = **plan (Opus) → cleanup (DeepSeek workers) → batch review (Opus) → land (gate) → checkpoint**.

Since 2026-12-05 matching is done by Opus unit lanes (`docs/opus_unit_batch_prompt.md`, `CLAUDE.md`
"Order of work"); this loop is for cheap cleanup / declaration sweeps. `hy4-flash-free` is dead (410);
DeepSeek v4.1-flash allows at most 5 concurrent agents.

| role | model | skill |
|---|---|---|
| orchestrator | pi `opencode-go/deepseek-v4.1-flash` | `.agents/skills/xb-orchestrator` |
| planner | claude `claude-opus-5-5`, thinking medium | `.agents/skills/xb-wave-planner` (also `.claude/skills/`) |
| workers | pi deepseek-v4.1-flash | none: the generated pack + prompt from `wave prep` |
| reviewer | claude `claude-opus-5-5`, thinking high | `.agents/skills/xb-wave-reviewer` (also `.claude/skills/`) |
| rule curator (only when a shape recurs) | claude `claude-opus-5-5`, thinking high | `.agents/skills/xb-rule-curator` (also `.claude/skills/`) |

Agent spawning needs allow rules in the pi auto classifier
(`~/.pi/agent/extensions/pi-automode-classifier/config.json`: `rules.allow` for
`/Applications/Paseo.app/Contents/Resources/bin/paseo run|send|ls|permit|stop|logs|inspect|wait *`).
Without them, the chat decider denies an Opus or worker launch that another agent authorized ("Create
Unsafe Agents"; W2 test, 2026-11-24). The rules match only the literal path, so the skill never calls
paseo through a variable. Launch it from a normal terminal (outside any restricted process):

```bash
P=/Applications/Paseo.app/Contents/Resources/bin/paseo
$P run --no-wait --provider pi --model opencode-go/deepseek-v4.1-flash --thinking high \
  --workspace wks_5ac8e57131b986e1 --title "orchestrator W2" \
  "Read .agents/skills/xb-orchestrator/SKILL.md and follow it. Wave: W2. Next checkpoint: 23. If your context is ever compacted, re-read that SKILL.md and /tmp/xb/orch/W2.state before doing anything else."
```

To run a wave without letting the orchestrator commit, add "Skip step 7" to the launch message.
`wave select` defaults to the 50–90% structural leverage pool; pass `--mode unit` for 1–3 function unit finishers (≤0x800 unmatched), `--pool survivors` for the legacy 80–99.99% pool, or `--pool plan --plan <json> [--causes a,b]` to select TU-grouped tasks from a diagnosis plan.

## As a Paseo playbook

`.paseo/plugins/playbooks/matching-wave.yaml` runs one wave as a graph, with no manager agent and no
supervisor polling. Each Opus run is a step of its own, the DeepSeek `wave_orchestrator` role does
one plumbing phase per step (following the `xb-orchestrator` skill), and the DeepSeek workers
are still started by `wave launch` / `wave manage`, because they must share one tree.

- Inputs: `wave`, and optionally `targets` (default 30) and `checkpoint` (default 0: the number is
  derived from `git log`, see step 7 of the `xb-orchestrator` skill).
- Start it in the main checkout, `/Users/ahmed/projects/xenoblade`, not in a new workspace.
- Differences from the skill's single-agent run: a failed `check-plan` / `check-review` /
  `check-counter` loops back to a new run of the Opus step (once, then a loop-limit gate) instead of
  a `paseo send`, and a retry sub-wave is reviewed by a new reviewer run.
- Stop conditions become questions to the human. Follow-ups do not open a gate: the checkpoint
  report lists the new ones, and an open gate would hold up the next wave.
- Tool permission requests are not auto-approved (`permissions.on_request: escalate`): `wave manage`
  answers its workers' requests, and any other request waits for the human.
- Checkpoints push `HEAD` to `main` as a fast-forward. If `main` gains a commit of its own (such as
  a merged pull request), merge it into the matching branch before the next checkpoint.

## Why it is split this way

- **Opus makes the two judgement calls.** Wave 1 showed these need judgement: picking targets a cheap
  model can actually finish, and catching compiler steering the land gate cannot see (all 5 wave-1
  holds). Both Opus runs read compact, file-based inputs, so each stays short: 2 runs per wave, plus
  one follow-up message when there are retries.
- **DeepSeek never sees patches.** A cheap model asked to judge faithfulness tends to approve its
  peers' steering.
- **Retries happen once**, and only for blocks that aren't about register allocation. Wave 1 showed
  those are the only retries that pay off.
- **The orchestrator logs each finished step** in `/tmp/xb/orch/<W>.state`. After a compaction it
  re-reads the skill and that file and resumes from the first step not marked done, so it never
  works from a summary of the rules.
