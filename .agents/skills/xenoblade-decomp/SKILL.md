---
name: xenoblade-decomp
description: >-
  Primary agent workflow for the Xenoblade Chronicles Wii decompilation
  fork. Invoke at the start of tasks in this repository when decompiling,
  matching, editing src/kyoshin or configure.py, running the coop runner,
  objdiff, DECOMP_MAP targets, or MWCC EQUIVALENT_MATCH / FULL_MATCH work.
---

# Xenoblade decompilation

Operational workflow + acceptance policy for this **private/downstream** decomp/matching fork.
Read only the routing doc for the residual you're chasing (see **Routing**).

## Rules that never change

> **Authoritative source for the policy below is `PLAN.md` §17** (and §2 for the fork boundary); this is the session-facing summary — if files ever disagree, PLAN §17 wins.

- **Private fork** — do NOT submit LLM-assisted matching upstream to `xbret/xenoblade`.
- **Source is high-level C/C++ only.** No asm, `register`, or stack tricks outside the
  §17.6 Gekko paired-single backend (see **Policy exceptions**).
- **Acceptance** = `EQUIVALENT_MATCH` (fuzzy ≥ 50% **and** witness-certified equivalence **and**
  split-size fit) **or** `FULL_MATCH` (100% static + split-size fit). Same tier; **prefer
  `FULL_MATCH`** when reachable (cheaper to certify). Unit level always needs 100% code+data.
  `STRUCTURAL` / `CODE_MATCH` / `HIGH_MATCH` are **not** final.
- **no-SMT policy (hard):** the Z3 probe is **disabled** here. Never run `--smt`/`--linked` or
  plain `run.py diff`. The only equivalence path is the **register-renaming witness** inside
  `cycle`/`batch-cycle` (runs by default, no flag). A target the witness can't certify must reach
  `FULL_MATCH` or stay a recorded near-miss.
- **UNIT_RULES freeze (hard):** the §17.6 object-rewrite table
  (`tools/postprocess_reloc_names.py`) is **shrink-only** — `tools/check_unit_rules_frozen.py`
  and CI `unit-rules.yml` fail on new keys, new fields, or changed values, and lint blocks added
  entries. Never add a rule: fix source or record a near-miss. `run.py data diff` compares **raw**
  objects; `--postprocess` is a diagnostic and never counts for promotion. The linked-bytes proof
  fallback refuses units with `UNIT_RULES`. Burn-down handoffs live in `docs/handoff/unit_rules/`.
- **Matching is always possible.** A plateau = the current angle is exhausted, not impossible.
  Angles in order: source/declaration/expression shape → `mw_version`/unit flags → reloc-name drift
  (`functionRelocDiffs=data_value`, `reloc_canon.py`) → register witness → tooling → §17.6 exception. Mark `BLOCKED` only for a
  concrete external/tooling limit. Never say a target is impossible; record the residual + next angle.
- **Never call `objcopy` with one file operand (hard).** GNU objcopy treats a missing output as
  *in-place conversion*: `objcopy -O binary --only-section=.text foo.o` rewrites `foo.o` as a raw
  section dump. That destroyed 86 objects once and read as a ~600-symbol link regression. Always
  pass an explicit output, or use `tools/coop/lib/objread.py` (`section_bytes` / `text_bytes` /
  `require_elf`); `tools/coop/check_script_hazards.py` + `tests/test_objcopy_hazard.py` enforce it
  over `tools/` and `.scratch/`.
- **Callee gate:** if any callee isn't `FULL`/`EQUIVALENT_MATCH`, witness certification closes and
  only `FULL_MATCH` works — push for it, don't default to moving on.
- **`tools/coop/targets.json` is the sole source** of function identity/state — use
  `targets show/status`, never hand-maintained checklists. `docs/ownership.csv` is legacy.

## Glossary

| Term | Meaning |
|------|---------|
| `FULL_MATCH` | 100% static byte match (code + relocs + size); automatic `full-instruction-match` cert, no solver. |
| `EQUIVALENT_MATCH` | Fuzzy ≥ 50% **and** the register-renaming witness certifies equivalence **and** split-size fit. |
| `reg_swap` | Same instructions, different register colors → `docs/register_mapping.md`. |
| `structural` | Opcode/immediate/branch differs → `docs/scheduling.md` / `docs/instruction_selection.md`. |
| `witness` | The register-renaming proof that certifies `EQUIVALENT_MATCH`; runs inside `cycle`/`batch-cycle`. |
| `no-SMT` | Z3 solver is disabled here; never run `--smt`/`--linked`/plain `run.py diff`. |
| `split-size` | Decomp `.text` ≤ retail `splits.txt` budget; gates unit promotion. |
| `callees-accepted` | A safe frontier where every callee is already `EQUIVALENT_MATCH`/`FULL_MATCH`. |
| `policy_exception` | §17.6 allowed escape; must be logged in `attempts.jsonl`. |

## Before you edit

- Read `PLAN.md` §§2, 3, 17 (legal boundaries, invariants, matching loop). Read other sections only
  when the task touches that subsystem.
- `python3 tools/coop/run.py targets show <id>` — confirm identity + current state.
- For MWCC work, search the KB first (below), open the top records, and cite knowledge IDs in the
  cycle hypothesis. Don't repeat a recorded failed experiment without a new reason.

## Setup

```bash
cp tools/coop/coop.example.json coop.json   # first time only
# retail files at orig/<region>/sys/main.dol and orig/<region>/files/rels/*.rel  (default region: us)
python3 tools/coop/run.py status
python3 tools/coop/run.py baseline          # sha1 + configure + ninja
```

Always use `.venv/bin/python3` (venv has 3.13.6; system python 3.9 fails on project syntax).

## Scratch / compiler experiments

All throwaway probes (MWCC behavior, flag comparisons, snippets, decomp.me ctx drafts) live in the
repo-root `.scratch/` (gitignored). Never in `src/**`/`libs/**`/`tools/**`; never commit them.

## Pick a target

```bash
python3 tools/coop/run.py targets list | show <id> | sync-calls
python3 tools/coop/run.py targets claim <id> --owner <agent>   # then release when done
python3 tools/coop/run.py targets claim-smallest --owner <agent> [--num 5]  # quick wins
```

- Skip `buildable=no` until source exists (recover via Ghidra, add `.cpp` to `configure.py`).
- Frontiers (safe for bottom-up): `leaf`, `callees-accepted`, `ready`. Refresh certificates
  leaves-first before expecting a callee frontier:
  `targets recertify --bottom-up` then `harness --selection ready --include-catalog --dry-run`.
- Rerun `sync-calls` after regenerating retail asm / changing the symbol map.

## Decompilation loop

Per target: export retail asm/symbols (**reference only**) → search KB by identity + mismatch →
draft high-level C/C++ in the owning TU → ✱**iterate with `hexdiff`** (fast; `cycle` is the final
gate, ~1s vs 2-3min):

```bash
python3 tools/coop/hexdiff.py <unit> --symbol <mangled> [--brief|--json|--asm|--relocs]
python3 tools/coop/hexdiff.py <unit> --all      # unit triage: one build, per-function table
```

- Verdict marks: `✓` = byte/reloc proof **and** objdiff 100%; `≈` = proof pass, objdiff <100
  (reloc-name drift); `◇` = objdiff 100 but linked-address mismatch (hexdiff); `✗` = both fail.
  `--all` adds an `OBJDIFF` column, `--symbol` adds `objdiff=NN.NN%`, and `--json` carries
  `bytes_match` (old semantics), `full_match`, `match` (alias of `full_match`) and `objdiff_percent`.
- Per-symbol baseline rule: `hexdiff <unit> --all` compares with `build/<region>/report_baseline.json`
  when present (`--baseline PATH` overrides, `--no-baseline` disables). It prints `LOST sym old% ->
  new%` / `GAIN ...` for functions crossing 100% (renames paired by address/resolver) and exits 6
  on any LOST.
- Read the one-line verdict + `reg_swap`/`structural` breakdown.
  After 3 non-improving attempts, record an open-item packet (status/%, size, categories, ruled-out
  hypotheses, exact residual, next 3 experiments) and switch angle.
- **Prefer `hexdiff` over raw `ninja`** — it owns the build + repo-wide lock
  (`build/<region>/.hexdiff.lock`). Only run `ninja`/`configure.py`
  when hexdiff can't express it (e.g. full-tree rebuild). Find symbols with `hexdiff --list`/`--asm`,
  not objdump/grep. No external source hunting (retail asm + MWCC_CASES + codebase only).
- **Acceptance** (only when hexdiff is clean, or an open item is recorded):
  `python3 tools/coop/run.py cycle <id> --hypothesis "..." --next-change "..."` — the witness runs
  inside by default. On FAIL, inspect build/coop-function-diff.json, revise, retry. On PASS the state
  persists in `targets.json`; **release the claim**; don't edit the same function concurrently.
- **Split-size gate** (unit promotion): `python3 tools/coop/run.py size <unit>` — decomp `.text` must
  be ≤ retail `splits.txt` budget. Size overflow blocks TU promotion (not per-function acceptance).
- Batch: `batch-cycle.py` with `--hypothesis-map` / `--default-hypothesis` / `--summary` (no `--linked`).

### pi-harness sessions (no bash)

Structured tools cover the loop: `hexdiff` (→ hexdiff.py), `symbols`, `targets`, `kb` (→ mwcc_kb.py),
`ctx` (→ run.py ctx), plus read/edit/write/grep/find/ls. Hard blocks enforced at tool level: no
`--smt`/`--linked`, no plain `run.py diff`, no git push/revert, no `cycle`/`ninja`/`configure.py`
(harness-owned), no registry writes. The witness is the only equivalence path, run inside `cycle`.

## Symbol recovery (`run.py symbols`)

Run **after** a match (or when investigating `UnkClass_*`/`func_*`), before renaming types:
`symbols list --kind UnkClass | show <addr> | xref <addr> | demangle <sym> | rename-plan <old> <new> | rename-all <old> <new> [--dry-run]`.

- `rename-all` updates symbols + source + `configure.py` + `splits.txt` + file renames. Prefer
  **same-length** names (avoids re-mangling); `--force` for mismatch. `rename-apply` alone = maps only.
- `_Fv`/`_Fi`/`_FUl` suffixes are **uneducated guesses**, never signature evidence — recover the real
  param list from retail usage (`symbols xref`, `hexdiff --asm`).
- Add new namespaces to `KNOWN_NS_PREFIXES` in `tools/symbolrecover/lib/mwcc.py`.

## Logging & evidence

- Append to `docs/evidence/decomp/attempts.jsonl`: `target_id, function, status, instruction_match,
  hypothesis, next_change` (optional `runtime_test`). Append-only history; live state = `targets.json`.
- **Breakthrough?** append it in the same session — **general/reusable** fix → `docs/MWCC_PATTERNS.md`,
  **per-target** record → `docs/MWCC_CASES.md` (don't bury it in attempts.jsonl). After 100%, add
  Dolphin proof when `PLAN.md` requires `BEHAVIOR_VERIFIED`.

  **Use this record format (both files):**

  ```
  ## <symbol/unit> — <residual> → <fix> (<compiler flags>, <result>)
  - Symptom:   what hexdiff shows
  - Cause:     why retail differs
  - Fix:       the concrete change / recipe
  - Result:    FULL_MATCH / EQUIVALENT_MATCH / <n>% near-miss
  - Confidence: repo_proven / hypothesis / negative_result   # general (PATTERNS) only
  - Applies to/a.k.a.: related flags, §17.6 escapes, filenames   # general (PATTERNS) only
  ```

## MWCC knowledge (patterns + cases)

```bash
python3 tools/mwcc_kb.py search "<symbol-or-mismatch-terms>" --kind reference --json
python3 tools/mwcc_kb.py search "<terms>" --kind attempt --json   # and show <id>
```

The SQLite index covers **both** `docs/MWCC_PATTERNS.md` (general) and `docs/MWCC_CASES.md`
(per-target) plus attempts/contributions — one search, either bucket. Search order: exact symbol →
one query per mismatch category → repo-proven patterns → prior attempts. Open full records — don't
act from snippets. Full protocol: `docs/MWCC_PATTERNS.md`.

## Mark a TU matching

```python
Object(Matching, "kyoshin/cf/CfPadTask.cpp"),   # was NonMatching
```
in `configure.py`, then reconfigure and verify `ninja` succeeds (via hexdiff if possible).

## Common mismatch fixes

Fix semantics/types first, then expression order with normal C++ (named locals/helpers,
`if/else`/`switch`, no `goto` chains copied from asm). **No register/stack tricks.**

- signed vs unsigned; wrong struct field width/type.
- branch/switch lowering — natural control flow, not asm-shaped gotos.
- expression order — break into named locals/helpers; no `register`/`asm("rN")`.
- missing `-O4,s` or per-unit `extra_cflags` in `configure.py`; wrong virtual/adjusted-this call.
- relocation target — declare globals via `extern "C"` retail linker names; access as normal objects.
- ABI — real C++ params/structs; never fake `Fv`/`u32* r4` register params.
- templates in headers: use explicit instantiation; check `Ui` vs `Ul` (`unsigned int` on PPC32).
  See `MWCC_CASES` §Template pitfalls. Wrapping the template in `#pragma auto_inline off` now counts
  as a hard smell; out-of-class template members without `inline` aren't auto-inlined anyway.
- unwanted inlining of a same-TU helper: `noinline` / `never_inline` / `DECOMP_DONT_INLINE` /
  `dont_inline` / `auto_inline off` are **hard faithfulness smells**. Find why retail didn't inline,
  checking unit flags first:
  - `-inline noauto` — the most common real cause (CfRes, CfGameManager, LODMemMan, code_804CC2B8…);
    helpers retail *does* fold then need an explicit `inline` keyword;
  - wrong opt level: some retail kyoshin TUs are `-O4,s` (per-function `#pragma optimize_for_size`
    toggles are the tell) — but `-O4,s` on a speed TU costs badly (CfRes 211 → 141), so measure;
  - `-ipa file` folding helpers regardless of order (`-ipa off`);
  - definition order;
  - wrong TU boundary.
  Keep one only with `// noinline-ok: <what was tried>` on the same line.
- forcing a reload with `*(volatile T*)&obj` is a **hard smell** (`volatile`). Real causes: the object
  is genuinely shared (declare the member/global `volatile` at its definition), or the decomp dropped an
  alias (restore the union / second view), or the cast is inert (delete it). Keep one only with
  `// volatile-ok: <why the object is volatile>`. Hardware FIFO writes are not counted.
- `#define name name_hidden` / `name_xxx` macros that hide a conflicting declaration are a **hard smell**
  (`decl_shield`): give the symbol one canonical declaration taken from its definition instead.

## Declaration drift & the `extern "C"` rename shields

One C name = one type. Where a TU's retail-shaped prototype contradicts an included header, the TU
renames the header's symbol for the duration of the `#include` and declares its own copy:

```cpp
#define getPlayer__Q22cf13CfGameManagerFi cfObjectMoveGetPlayer
#include "kyoshin/cf/object/CfObjectMove.hpp"
#undef getPlayer__Q22cf13CfGameManagerFi
```

Convention: `<sym>_<reason>_hidden` (`_void_hidden`, `_typed_hidden`, `_s32_hidden`, `_fixstr_hidden`)
— **34 such lines across 6 TUs today**, plus alias-style variants that skip the suffix
(`CfGameManager.cpp` alone carries 32 define/`#undef` shields — the largest block in the tree). Why
`int`, `unsigned int`, `s32`, `u32` are **four distinct types**, and return type + C/C++ linkage must
match too. Errors surface lazily at the first use site (`10197` illegal function overloading,
`10505` illegal overloading, `10563` identifier redeclared), and the matching build runs
`-maxerrors 1`, so **each clash hides the next** — diagnose a cascade by compiling the TU directly
with `-maxerrors 20`, not via hexdiff/ninja.

**End state:** one declaration per symbol, in the header owned by the TU that defines it; callers
`#include` it. A shield survives only where retail bytes genuinely require another view — with the
retail evidence in the comment (cf. `CfObjectMove.hpp`) — so shields are transitional, never silent.

Convergence path, per symbol:

1. **Census** — `run.py extc scan --json` classifies every `extern "C"` decl against
   `config/<region>/symbols.txt` (retail-exact / retail-drift / invented / member-candidate). It does
   not cluster same-symbol conflicts yet: for the symbol in front of you, `grep -rn "<sym>" src libs`.
2. **Authority = the definition, not the nicer type** — grep the defining TU for its decl;
   `extc header-drift <class>` and `tools/coop/member_check.py` report where a header is contradicted
   by retail asm (param count, static-ness, `void* self`). A "canonical" header can be the stale side
   (`code_802405F4`: header `u32` vs real `u16`).
3. **Fix order** — (a) conflicts no matched function depends on: plain bugs, fix the stale copy;
   (b) spelling-only clusters (`void*` vs `Class*`, `int` vs `s32`) whose definition is accepted: set
   the definition to the true type (a discarded return is free in C++), `hexdiff --symbol` it, then
   delete the caller copies one TU at a time; (c) clusters whose definition is **not** accepted yet
   (e.g. `func_8004B9D4`, HIGH_MATCH): leave them — matching the body may settle the arity;
   (d) ABI clusters (arity / consumed return): first satisfy the authority decl at the call site —
   pass the already-live register (`CfGimmickWarp_TryFire` gained 2 regswaps this way) or nest the
   call; keep a TU-local decl only if the bytes refuse. Block-scope `extern "C"` is ill-formed
   (MWCC 10134) — not an escape hatch.
4. **Keep the edit line-neutral** — `-ipa file` output depends on downstream source *line numbers*, so
   deleting a shield block can shift unrelated functions (CMenuPTGauge: −18 lines flipped
   `func_80187C90` 97.1%→13.5%). Pad with comments to preserve net line count, or re-baseline the
   unit's whole `hexdiff --all` table against pre-edit. **Never** evaluate a header edit on the
   changed symbol alone.
5. **Verify the blast radius** — `-ipa file`/`-inline auto` can flip inlining in a TU that merely
   includes the header: sweep `grep -rl <header> src libs` and re-hexdiff every accepted function
   there. Then note it in `attempts.jsonl` and refresh the CI-checked report via
   `tools/coop/smell_report.py` (`docs/CODE_SMELLS.md`).
6. **Prefer the structural fix** — `void* self` pseudo-imports are usually real members (`extc plan
   <class>`, `member_check.py` N1/N2/N3): a member is declared once in its class, so the conflict
   disappears instead of moving. Retire shields opportunistically while editing a TU you must verify
   anyway; this work is matching-neutral — never a campaign.

Prior art: `MWCC_CASES` "Shield-clearing batch" (+ `UPDATE`/`UPDATE 2`) and the CMenuPTGauge
line-number negative result; `MWCC_PATTERNS` "Cross-header extern \"C\" conflicts" (diagnosis recipe)
and the `getBdatStringColumnValue` rule (copy the definition's spelling verbatim).

## Landing changes (land gate)

Every edit to a gated file lands through `tools/coop/land check` (workflow in
`CLAUDE.md`): whole-tree build + link + snapshot against the last landed baseline; rejects
lost ✓, data-byte drops, extab/link/build regressions and any per-unit rise in hard faithful categories
or ban counters (including the steering shapes `scalar_ptr_alias`, `cast_addr_alias`, `addr_extern`,
`single_use_inline`). The pre-commit hook refuses gated files the gate never passed. Edit any file you
need (hub headers, other units, `config/*/symbols.txt|splits.txt`, `configure.py`, `tools/`). Temporary
✓ loss while working is fine; what lands must be a net gain. Details: `docs/land_gate.md`.

## Policy exceptions

The only allowed escapes from high-level C/C++ are listed in **PLAN.md §17.6**: the `DECOMP_PPC_*`
builtins (`decomp.h`), goto-gate chains, the isolated Gekko
paired-single backend, and the Wii boot-entry vectors (`InitMetroTRK*`). **Read §17.6 for the
authoritative boundaries before using any.** Every use must be logged in `attempts.jsonl` with
`"policy_exception": true`.

**Still forbidden everywhere else:** `register rN`, fake `sp[]`, inline `asm{}`, `asm void`/.s units,
transcribed retail asm, and binary patching / `postprocess_reloc_names.py` (a narrow linker-ADDR16
bake for DOL-split absolutes like `_stack_addr` is the only ok case).

## Do not

- Commit `orig/`, `main.dol`, RELs, or disc assets; submit AI reconstruction upstream.
- Decompile to asm or registers outside the PS backend; micro-manage registers/stack.
- Chase byte-identity via binary patching / instruction insertion.

## Routing — read the doc for the residual you're chasing

| Residual | Read / Tool |
|---|---|
| `reg_swap` (pure color diff) | `docs/register_mapping.md` + `tools/coop/regalloc_capture.py` / `regalloc_explain.py` (below) |
| stack-frame (frame size / `r1` offsets) | Compiler oracle `capture.py --analyze` (`frame`, `layout`) below |
| inlining (size mismatch / missing `bl`) | Compiler oracle `capture.py --analyze` (`inlining` cost/threshold/reason) below |
| reload / reuse / vanished local (frontend optimizer: CSE, copy propagation, loop transforms) | `tools/coop/wii_iro_dump.py` (below) + `MWCC_PATTERNS` "IR optimizer dump (Wii/1.1 and Wii/1.3)" |
| `structural` (scheduling / loop) | `docs/scheduling.md` (`-O4,p` vs `-O4,s`) + `capture.py --analyze --schedule` below |
| `mr`/`addi`/`lbzu` / load selection | `docs/instruction_selection.md` |
| reloc name drift (bytes match, names differ) | `tools/coop/reloc_map.py diff/mine` (detection only — the comparator ignores names; do not chase them) |
| unknown type / name | symbol recovery above |
| plateau ~97-99.9% | `MWCC_CASES` "Quick diagnostic" |
| `#define … _hidden` shield / MWCC 10197+10505 cascade | "Declaration drift" section above + `MWCC_CASES` "Shield-clearing batch" |
| hard matching question | search both via `mwcc_kb.py` (patterns + cases) |

### Compiler oracle (diagnostic only)

**Not available for `Wii/1.3` units**, which is most game code (`kyoshin`, `monolib`) since 2026-12-22: these
tools reject them. There, use hexdiff, `tools/coop/variants.py`, `tools/coop/wii13_capture.py` (registers) and
`tools/coop/wii_iro_dump.py` (frontend optimizer), and treat Wii/1.1 findings as hypotheses.

For `Wii/1.1`, `Wii/1.0a`, and `GC/3.0a5.2` units, inspect MWCC's actual decisions inside the
hardened `mwcc-wii-capture:latest` Docker sandbox (in-process PE detour, no GDB, parallel-safe):

- **Regalloc:** `.venv/bin/python3 tools/coop/regalloc_capture.py <full/unit/path> <symbol>`
  (defaults to `--backend auto`, cached parity check; pair with `tools/coop/regalloc_explain.py` /
  `regalloc_plan.py`).
- **Stack-frame / inlining / scheduling:**
  `.venv/bin/python3 /Users/ahmed/projects/mwcc-tools/wii_detour/capture.py --unit <full/unit/path> --out-trace /tmp/xb/traces/<unit_slug>.trace --analyze [--function <symbol>] [--schedule] [--verify-parity]`
  Prints `oracle.analyze` JSON (`classes`, `frame` r1 local offsets, `layout` band sizes,
  `inlining` cost/threshold/reason, `schedule` with `--schedule`).
- **Search for the source edit that fixes a regalloc residual (Wii/1.1, since 2026-12-10):** a
  `--unit` capture also writes `<prefix>.o/.source/.manifest.json`, so the trace loads into a
  `mwcc-tools serve` session: `trace.load {"load": "/tmp/xb/traces/<slug>"}` →
  `trace.verify` / `trace.target` (wrong vregs vs `build/*/asm`) → `trace.search` (exact
  ordering/coalesce edit, e.g. `move 33 after 34`) → `trace.realize` (candidate source edits).
  mwcc-tools cannot compile Wii/1.1, so check every realize candidate with hexdiff. Inline-asm
  vregs follow `register` declaration order. Details: `wii_detour/README.md`
  ("Wii/1.1: PCode, colouring methods and the converter").
- **Batch near-miss triage (no tree edits):** `tools/coop/trace_triage.py [--min 95] [--unit U]` captures
  each Wii/1.1 unit once and classifies every near-miss (`regalloc-exact`/`-partial`, `size-diff`,
  `nonreg`) into `/tmp/xb/triage/summary.tsv` with search edits and source lines;
  `tools/coop/trace_variants.py` then hexdiffs source-shaped rewrites (declaration moves, declare at
  first use, hoist/narrow/widen, assignment in condition) and logs 100% hits to `variants.jsonl`
  (first run 2026-12-10: 4/183 exact rows, 0/220 partial; all edits restored). Rerun on units you
  touched after landing; read each hit for faithfulness before applying.
- **Frontend optimizer (IRO) dump, Wii/1.1 and Wii/1.3:**
  `.venv/bin/python3 tools/coop/wii_iro_dump.py <unit> --list | -f <function> --cse | --phases | --phase <pass> [--nth N] | --diff <variants.py spec>`
  (`--reuse` skips the recompile, `--verify` compares the object with the stock compiler's; `--diff` names the first
  pass where our source and a variant differ). It
  turns on the compiler's own hidden listing and writes the IR after every IRO pass, plus each
  propagation / dead-assignment / "Replacing common sub" decision, to `/tmp/xb/irodump/<checkout>/<unit>/`.
  Use it when retail reloads a value we reuse (or the reverse) or a local disappears; the
  backend captures above only see code after IRO. First result: Wii/1.1 CSE never merges a
  const-qualified load with a non-const one (`MWCC_PATTERNS` "Unexplained reload").
- **Rules:** diagnostic only — always verify real byte matches with `tools/coop/hexdiff.py` (the
  Docker detour skips `sjiswrap.exe` on non-ASCII source). Pass full unit paths to `--unit`. Never
  modify `build/compilers/`, never run `mwcceppc.exe` on the host outside the normal build, and never attach `lldb`/`gdb` to
  `wibo` on the host. Exception: `wii_iro_dump.py` runs a patched *copy*
  (`build/tools/mwcceppc_wii1[13]_irodump.exe`) through `wibo` exactly like the ninja build; that is allowed.

## Key paths

| Path | Role |
|------|------|
| `tools/coop/targets.json` | Canonical function registry + state (`targets show/status`) |
| `tools/coop/run.py` | Runner CLI (`targets`/`symbols`/`behaviour`/`size`/`cycle`) |
| `tools/coop/hexdiff.py` | Headless hex diff — the iteration tool |
| `tools/coop/reloc_map.py` | Reloc name-drift detection/miner |
| `tools/coop/extc.py` | `extern "C"` decl classifier, header-drift check, member-conversion plan |
| `docs/CODE_SMELLS.md` | Smell backlog (extern "C"/`void*`/`self`/pseudo-member counts — trend to 0); the checkpoint regenerates it and runs the shrink-only per-TU ratchet (`tools/coop/smell_baseline.json`) |
| `tools/coop/land/` | Land gate: `pack` briefs, `check` (run it yourself), ledger + pre-commit `verify-staged` (`docs/land_gate.md`) |
| `tools/coop/batch-cycle.py` | Mass-acceptance after matching |
| `configure.py` | Per-object matching flags / `mw_version` |
| `docs/MWCC_PATTERNS.md` | General/reusable MWCC knowledge + KB protocol + templates |
| `docs/MWCC_CASES.md` | **Per-target** matching records (search via `mwcc_kb.py`) |
| `tools/mwcc_kb.py` | Search patterns + cases + attempt history (SQLite index) |
| `PLAN.md` | Architecture / matching policy (§§2, 3, 17) |
