# Land gate (`tools/coop/land`)

The land gate is the only judge for changes to gated files (`src/`, `include/`, `libs/`, `config/`
sources/headers/configs — including `.cp`, `.inc`, and extensionless C/C++ headers under `include/`
and `libs/**/include/` such as `libs/PowerPC_EABI_Support/include/stl/new`, excluding doc/license
files like `README`/`NOTICE`/`MODULE_LICENSE_*` — plus `configure.py`). It measures the whole tree
before and after a change, rejects any regression, records accepted file states in a ledger, and the
pre-commit hook refuses to commit a gated file whose staged content the gate never passed.

Run `land check` from the main tree after each change. `check` judges every unledgered file, so helpers
work in worktrees and hand over patches instead of editing the main tree (`CLAUDE.md`). The `apply`
queue and wave sections below are kept for reference only.

## Commands

```bash
python -m tools.coop.land pack <unit> <symbol> [--task T]     # context brief for one function (agents read this)
python -m tools.coop.land check --task T [--rename o=n …] [--allow A]  # judge pending tree edits, ledger on PASS
python -m tools.coop.land apply Q.multi --log L [--isolated]  # land a queue of plans, bisecting failures
python -m tools.coop.land verify-staged                       # pre-commit hook: staged gated files are ledgered
```

Queue line (`.multi`): `TASK<TAB>RENAMES<TAB>FLAGS<TAB>PRESTEP<TAB>ALLOW`, patch at
`/tmp/xb/plans/TASK.patch` (an empty patch is fine for prestep-only plans). A prestep script declares
the files it edits with `# TOUCHES:` and the symbol addresses with `# SYMS:`, and records its evidence
in a comment.

### Isolated landing (`--isolated`)

By default `apply` builds and gates in-place in the main tree and aborts if any unledgered file sits
outside the current group. Passing `--isolated` (optional `--landtree PATH`, default
`.scratch/landtree`, gitignored) lets the orchestrator land a batch while in-flight matching agents
are actively editing other files in the main tree:

- `.scratch/landtree` keeps its own `build/us/` directory (and `.hexdiff.lock`), its own baseline
  snapshot cache (`<landtree>/build/land_snapshot.json`), and its own hexdiff function-mark cache
  (`<landtree>/build/fn_cache.json`), so isolated builds and measurements never contend with or
  reuse cached state from agents working in the main tree; read-only inputs (`orig/`, `.venv/`,
  `build/{compilers,tools,binutils}`, `docs/`, `coop.json`, and read-only `tools/` entries) are
  symlinked, while `tools/coop/targets.json` is an isolated copy.
- Before gating, `tools/coop/land/isolated.py` syncs tracked/gated files in the landtree to their
  **ledgered** state (reconstructing any dirty main-tree file — including extensionless headers like
  `libs/PowerPC_EABI_Support/include/stl/new` — from `tools/coop/land/state/blobs/` or read-only
  `.git/objects` without invoking `git`). Unchanged files are not rewritten so incremental `ninja`
  in the landtree stays fast after the first build.
- Every snapshot is stamped with `tree` (gated files), `tree_state` (all synced gated + non-gated
  files), `root` (the tree that measured it), and `ban_keys`. Isolated mode never reuses the main
  tree's `state/last_snapshot.json` as its `before` baseline: if `<landtree>/build/land_snapshot.json`
  is absent or does not match the landtree's `root`, `tree`, `tree_state`, and `ban_keys`, it
  measures the baseline directly in the landtree at ledgered state so both `before` and `after` are
  measured in the same isolated tree.
- On `PASS`, every file owned by the group is re-checked against its pre-group ledgered state in the
  main tree before anything is written; if an in-flight agent modified any plan file, the group is
  reverted in the landtree, bisected if needed, and the conflicting plan is skipped and logged as
  `CONFLICT <task>: <files>`. Otherwise the plan's changed files are atomically copied back into the
  main tree, ledgered, and the passing snapshot is saved to `<landtree>/build/land_snapshot.json`
  and published to `tools/coop/land/state/last_snapshot.json` so later `land check` runs stay in
  sync with `last_tree.json`.
- **Config files merge instead of conflicting** (2026-12-05). `config/*/symbols.txt`, `config/*/splits.txt`
  and `configure.py` (`isolated.is_mergeable`) may be dirty in the main tree because a lane owns them.
  A landing that also changes one of them (patch hunks, renames, flags) is merged three-way with `diff3 -m`:
  - base = the ledgered pre-land bytes;
  - ours = the lane's dirty file;
  - theirs = the landed bytes.
  The merged result is written to the main tree (it stays unledgered, still the lane's), and every in-flight
  lane's `orig/` copy of that file is advanced to the landed bytes, so the lane's harvest diff stays only its own edits.
  Overlapping edits, meaning the same lines, still give `CONFLICT`. Each config file still has a single owner:
  another lane that needs an edit there lists it in its `.result`, and the orchestrator folds it into the
  harvest patch.
- Checkpoints (`tools.coop.land.checkpoint`) rebuild `build/us/report.json`. When the main tree holds
  unledgered edits (another session's in-flight work), run `checkpoint --isolated` (and `--isolated --accept`).
  It syncs `.scratch/landtree` to the ledgered state, builds it, and runs every gate there with
  `XB_REPO_ROOT=<landtree>` and cwd set to the landtree. The landtree's `tools/` files are symlinks to the main tree,
  so a gate that took its root from its own `__file__` would measure the main tree. Gate scripts read
  `XB_REPO_ROOT` first (`tools/coop/tests/test_repo_root_env.py` lists them; add any new gate there).
  The report and sdata2 baselines stay in the main tree's `build/us/checkpoints/`. The rewritten
  `docs/CODE_SMELLS*.md` and ratchet baselines land in the main tree through the symlinks. Commit only the
  ledgered files plus those. `CODE_SMELLS_RVL.md`'s excluded `.ctx.c` count reads 0 in isolation
  (untracked dumps are not synced); keep the HEAD copy if that is its only change.
  The old `XB_CHECKPOINT_ROOT` variable only moved the build step and is superseded.

## What one measurement is

A locked full build (`all_source progress`) plus the final link (`link_gate.run_link("us")`, under the
same `hexdiff.lock`), then a whole-tree snapshot:

- per-function marks from `hexdiff --all --json --no-build --no-baseline` (cached per unit in
  `tools/coop/land/state/fn_cache.json` for the main tree or `<landtree>/build/fn_cache.json` for an
  isolated landtree). The key is the decomp/retail object shas, a global key over the tree's
  `splits.txt`/`ldscript.lcf`/`objdiff.json`/`coop.json` and the tool scripts
  `hexdiff.py`/`postprocess_reloc_names.py`/`tools/coop/lib/*.py`, and a per-unit **slice** of
  `symbols.txt` and `targets.json`: the entries named in either object's string table, the
  entries inside the unit's split ranges, and the targets rows owned by the unit. A rename
  therefore re-diffs only the units that can see it (seconds, not the ~4 min of a full re-diff).
  Errored units are never cached. `XB_FN_CACHE_VERIFY=1` re-diffs everything and prints
  `STALE HIT` for any unit whose cached marks or data disagree with a fresh measurement;
- per-section identical data bytes and extab pass/fail (cached on the same per-unit key plus
  `tools/coop/run.py`);
- per-unit and per-unpaired-header hard counts: faithful HARD categories plus `bans.py` counters
  (each file's counts memoized by content hash, and for smells the real-class set, in
  `tools/coop/land/state/text_memo.json`, dropped whenever `faithful.py` or `bans.py` changes);
- link result (missing / multiply-defined names).

Snapshots are stamped with the ban-counter set (`ban_keys`), `tree`, `tree_state`, and `root`; a
baseline taken with another counter set, non-gated file state, or (in `--isolated` mode) another
tree is re-measured rather than reused.

## Rejections

- any function that was ✓ loses ✓ (rename-mapped);
- a whole-tree per-section drop in identical data bytes;
- extab passing → failing; a build failure; a new hexdiff error or missing unit;
- a link regression (new missing / multiply-defined name, or a rise in either count);
- a stale rename reference (`stale-xref-rename`): a `.renames` entry whose old symbol name is still referenced in any gated `src/`/`libs/`/`include/` file (outside comments/strings) or `config/*/symbols.txt` after the plan's patches and renames apply (checked both in `wave check-review` and in `land apply`/`check`);
- a rise in any hard faithful category or ban counter, per unit or unpaired header.

Ban counters (`tools/coop/land/bans.py`, counted with comments and strings masked): `asm`, codegen
`pragma`, `#line`, `uintptr_t`, intrinsics, hand vtables/RTTI, pre-mangled identifiers, byte blobs
(file-scope/section/label arrays or arrays > 8 bytes; tiny local tables ≤ 8 bytes are exempt),
and the steering shapes found in wave-1 review:

| counter | shape |
|---|---|
| `scalar_ptr_alias` | `const u32* p = &self->flags;` — re-reading one scalar through a local pointer |
| `cast_addr_alias` | `Vec* p = (Vec*)&tmp;` — a local seen through another type via a pointer |
| `addr_extern` | `extern T Name_8066B550;` — data under an address-suffixed name (`lbl_` is faithful `label`) |
| `single_use_inline` | new file-local `static inline` helper with exactly one call site (a plausible original helper, named for what it does or mirroring an existing one, may land with an allowance: PLAN.md §17 "Single-use helpers", owner decision 2026-12-06) |
| `premangled_c_decl` | `extern "C" void __ct__13CPcKizunagramFv(T*);` — a hand-mangled C++ name given C linkage (one-line or inside an `extern "C" {}` block; counted with only comments masked) |
| `callcast_view` | `((void (*)(T*))fn)(this);` — a named function called through a cast to another function-pointer type (also `reinterpret_cast<R (*)(…)>(fn)(…)`) |
| `open_coded_inline` | an existing helper hand-expanded at a call site, in one of three compiler-shaped forms: the EH rethrow wrapper `try { *ptr = v; } catch (...) { throw; }` (reslist `push_back` etc. open-coded), a null-guarded *cast* pointer adjust `if (b != nullptr) s = ((T*)b) + 1; else s = nullptr;` (uncast SDK `if (h) t = h->next; else t = NULL;` is not counted), and an XOR of two comparisons `(a >= 0.0f) ^ (b >= 0.0f)` (`CPlane::isDifferentSide` open-coded) |
| `lib_template_respecialize` | a per-TU re-specialization of a shared monolib container template (`reslist`, `_reslist_base`, `_reslist_node[_item]`, `_reslist_iterator`, `resvector`, `fixed_vector`): an explicit class specialization `template<> class __declspec(novtable) _reslist_base<T> {…};`, or an out-of-line member body for one concrete instantiation (`template <> _reslist_base<T>::~_reslist_base() {…}`, `reslist<T>::~reslist() {…}`); generic `template <typename T>` library definitions, explicit instantiations, plain uses, and specializations of other templates are not counted |
| `hand_vptr_store` | a vtable stored into an object by hand through a cast l-value (`*(void**)item = __vt__12CScnItemAnim;`, `*(void**)p = (void*)CScnItemIdVtable;`, `reinterpret_cast<u32*>(p)[0x15] = (u32)__vt__X + 0x24;`) instead of a real ctor/dtor installing the vptr; weighted 3 per compiler/invented vtable (`__vt__…`, `…Vtable…`/`…Vtbl…`) and 1 per retail `lbl_` label, so renaming label stores to compiler vtables or respelling `self->mVtable = lbl_…` as a cast store is a rise; comparisons, reads, named-member stores and float-typed (`*(f32*)p = lbl_…`) stores are not counted |
| `scalar_this_cast` | a scalar (integer/bool/null literal, integer cast, or integer-typed local/parameter/member) cast to a class pointer and used as `this` for a member call (`((CfGameManager*)1)->resetGameFlags()`, `((mpfsys::UnkClass_80471EC8*)billboard->texMap)->setFogIndex()`, `((CLibCri*)slot->handle)->stopStream()`) instead of making the callee a real static/free function taking that parameter; pointer-to-pointer casts and byte-offset pointer arithmetic are not counted |

| `pseudo_member` | a member function written as a C-style free function: a definition named `Owner_name` whose first parameter is a pointer to the owner class (`void CPartyStateWin_StateOpen(CPartyStateWin* win) {…}`, `int CArtsInfo_CalcDmg52(CArtsInfo* artsInfo) {…}`; `cfCam_x(cf::CfCamFollow*)`; owner = `Owner`, `COwner`, or a class whose name contains the prefix, case-insensitive), or a `void*` first parameter when the file names such an owner type (`KyoshinHeap_Free38(void* p)`). The parameter's name does not matter (the `self` smell only sees `self`). Not counted: declarations, calls, `Class::A_b(...)` member definitions, definitions inside a class body, address-suffixed names (faithful `addr_func`), hand-mangled names (`premangled`). Project C++ only: `src/`, `include/`, `libs/monolib/` `.cpp/.hpp/.h/.inc`; C units, generated `*.ctx.c`, and vendored trees (CriWare, RVL SDK, nw4r, MSL/Runtime), where `Prefix_name(T*)` is the real spelling, are exempt. Fix: make it a real member (`extc plan` / `memberize_bulk.py`, `rename_syms.py` for the symbol). A retail-evidenced free function (r3 not an instance per `member_check.py`) may land with `--allow "UNIT hard:ban:pseudo_member +N -- reason"` |
The ratchet is "no rise", so pre-existing hits are tolerated until cleaned up; new ones are rejected.

## Allowances (fifth queue column)

- `unit hard:cat +N -- reason` — a reviewed, documented rise (e.g. an approved regression revert);
- `UNIT lost:SYMBOL 0 -- reason` — a documented ✓ drop for one named function (design-approved real class/header
  landing, user policy 2026-11-22/23; or an Opus unit-lane patch that is a net ✓ gain after the lane tried to
  regain the loss, policy 2026-12-05). Log the regain in `docs/orchestrator_followups.md`. Orchestrator use only.
- `UNIT data:SECTION N -- reason` — a reviewed drop of up to N identical bytes of SECTION (e.g. `.data`) in UNIT, for a
  net-gain lane patch whose real data reconstruction moves bytes (policy 2026-12-05). Orchestrator use only.
- `SRC merge:DST 0 -- reason` — a TU merge: SRC's functions are checked in DST and DST's hard
  baseline is the sum of both. SRC may also be an unpaired-header pseudo-unit (`hdr/src/…hpp`) that
  the patch deletes by inlining it into its only includer DST; its hard counts then move into DST's baseline.
  DST's extab baseline is the AND of DST's and SRC's (an extab mismatch SRC already had is inherited, not new).
- `SRC split:DST 0 -- reason` — a TU split (evidence-backed; one retail split covered several TUs): a function that left SRC may be ✓ in DST, and the hard ratchet compares SRC+DSTs summed as one group. One line per DST.

- `UNIT extab:SYMBOL 0 -- reason` — UNIT's extab/extabindex may stop matching because the exception record of SYMBOL
  changed (user decision 2026-12-23). SYMBOL (pre-rename name) must be unmatched both before and after, so the record
  belongs to code that is not finished; a ✓ function never qualifies. Before using it, check that SYMBOL's record is
  the only one that changed (`tools.coop.lib.data_match.extab_function_diffs`), and say in the reason why the source is
  closer to retail. It does not touch `extab-gate`, which covers completed units only and stays shrink-only.

Every allowance needs a reason after `--`.

## Pointer slots (`run.py vtable-slot-gate`)

A pointer in a data object is a relocation, and its bytes are zero in both objects. The byte comparisons therefore
pass a vtable with swapped slots, a name list that points at the wrong strings, or a table of null pointers.
`tools/coop/vtable_slot_gate.py` compares every slot's target with retail's (about two seconds, no build). A finished
unit must have no difference and there is no baseline; other units are only reported (`--verbose` lists them).

- Two swapped slots: the class declares its virtuals in another order than retail.
- `ours (no pointer)` where retail has a function or an object: a table written as zeros. Define it with the real names.
- `ours (no pointer)` in plain numbers (a gamma or cipher table): the splitter took a number for an address and blanked
  it. Mark the symbol `noreloc` in `symbols.txt` and restore the number in the source.
- `nothing of ours pairs with lbl_…`: a retail table that our object lacks, or a record that `symbols.txt` splits in
  another place than the compiler.

## Prototypes (`run.py prototype-gate`)

A symbol does not hold the return type, and an `extern "C"` symbol holds no type at all, so a caller can use another
prototype than the definition and still link and match. `tools/coop/prototype_gate.py` compiles every unit to LLVM IR for
32-bit PowerPC and compares the two (about 40 seconds, no build). Any difference fails and there is no baseline.

- Fix: declare the function once, in the header of the unit that defines it, and include that.
- Units clang cannot parse are not covered; `--verbose` names them.
- It needs a full LLVM clang (`brew install llvm`). Without one it prints `SKIPPED` and passes.

## Whole image (`run.py link-gate`)

`main.dol` has been byte-identical to retail since 2026-12-24, with units still open: an open unit links retail's split
object. `link-gate` builds `main.dol` and compares its sha1 with `config/us/build.sha1`; the checkpoint runs it. On
failure it prints the first differing address with its owner and the variables most of the differing words refer to.
Usual causes: uninitialised C variables in the order of their first use where retail has them in definition order (they
are written with `= 0` there), and a split border in the middle of an 8-byte group.

## Linked image (`run.py linked-image-gate`)

The object gates cannot see what the linker makes of a unit. `tools/coop/linked_image_gate.py` links the built objects
and compares the image with the retail DOL for every finished unit: size of each section, every word, what each
relocated word points at, and functions or objects of ours that the linker dropped (about twenty seconds). There is no
baseline. The checkpoint runs it, `precheck.py` does not.

- `is stripped: nothing refers to it`: retail refers to it. Look for a call that is missing or goes to another copy, or a
  table written without its pointers.
- `retail points at X, ours …`: the caller uses another function, string or variable, or the first weak copy of an inline
  function comes from another unit than in retail. An inline function defined in a class where retail has none emits such
  a copy.
- `retail has N bytes, our link M`: something in between was kept or dropped; read the unit's rows in the link map (`configure.py --map`).

## Readability counters (`smell_report.py`, `style_scan.py`)

`docs/CODE_SMELLS.md` also counts code that is right but hard to read. The counters cover `src/kyoshin`,
`include/kyoshin` and `libs/monolib`, sources and headers, with comments, strings and preprocessor lines left out.
`land check` does not look at them. `smell_report.py --check` and the checkpoint's `--ratchet` do, against the ceilings in
`tools/coop/smell_baseline.json`. List the hits of a file with `python3 tools/coop/style_scan.py <counter> <path>`.

| counter | counted | not counted |
|---|---|---|
| `dup_block` | lines of a file inside a block of 12 or more equal lines that the same file repeats | blanks, comments, lone braces, includes, forward declarations, tables, a run of one repeated line |
| `dup_tree` | the same over all files together, one ceiling for the tree (row `(whole tree)`) | |
| `bare_case` | `case 7:` labels in a switch with three or more of them; a nested switch counts for itself | |
| `raw_mask` | hex literals with one or two bits set (or cleared: `& 0xFFFB`) next to `&`, `\|`, `&=`, `\|=` | field masks (`0x3`, `0xFF`, `0x70`), a shifted operand (colours, packing, `0x10 << i`), rounding up, enumerators, named constants |
| `temp_name` | declarations of locals and parameters called like `v0`, `t1`, `p2`, `tmp`, `temp`, `arg`, `param`, `var` | loop indices, `i1`/`j1`, coordinates and sizes (`x0`, `f32 w1`), `u0`/`v0` pairs, `f32 d2` (a square), `m01`, `VMArg* arg` (its type), `r3`/`f1` (they have counters) |
| `offset_name` | declarations of members and variables called `field_0x10`, `unk4`, `mField1C`, `_08`, `lbl_8066B550` | uses; functions; `pad_74` |
| `bool_as_int` | `is/has/can/should` functions that return neither `bool` nor `void`; report only, retail decides many of them | |

- A copy that sits in two files raises neither file's `dup_block`, only `dup_tree`. So an edit in one file cannot raise
  the ceiling check of another, not even a better name that makes two blocks equal. Splitting a file leaves `dup_tree` as it is.
- A block moved to another file, or a renamed file, is handled as for the other counters: a new file is registered at its
  counts, a rise in an existing file needs a reviewed entry in `_ceiling_raises`.
- An honest `field_0x10` is still better than an invented name. When padding is split into real members `offset_name` may
  rise: record the raise with that reason.
- A new counter needs no hand-made ceilings. `--check` prints a note while the baseline file does not list it, the next
  `--ratchet` seeds it, and the comparison with the base branch starts once the base branch's report has it.
- The line numbers in "Largest repeated blocks" are those of the last `--write`; they alone never make the report stale.

## Review still matters

The gate catches mechanical regressions; it cannot judge whether a shape is what the original
programmer wrote. Before queueing a harvested patch, read it and hold anything that steers the
compiler (see the pack rules in `tools/coop/land/pack.py`), rewrites a known SDK/middleware idiom, or
reorders against a known original. Held patches go to `/tmp/xb/plans/held/` with a one-line reason.

## Waves and mechanical censuses

`python -m tools.coop.land wave {census,select,prep,wait,collect,record,queue}` runs a low-touch
agent wave: register-allocation-only residuals are never selected, `collect` restores the tree,
writes patches and auto-holds anything that raises a counter. Mechanical fix candidates come from
`tools/coop/census_fixes.py {splits,sigs}` and `tools/coop/census_unit_rules.py`. The orchestrator
workflow is in `CLAUDE.md`.
The cheap-orchestrator steps (`wave launch|manage|check-plan|check-review|decide`,
`tools/coop/land/wave_ops.py`) exit non-zero with `ERROR:` lines so a DeepSeek orchestrator only
follows exit codes.

Rejected-shape loop (`tools/coop/land/shapes.py`, registry `tools/coop/land/shapes.json`): reviewer
holds carry `[shape:<slug>]`; `wave decide` archives held/landed examples under
`state/shape_examples/`. A slug held ≥2 times is listed in every worker pack. A slug held ≥3 times
across ≥2 waves is a `wave shapes --promote` candidate: the `xb-rule-curator` skill turns it into a
`bans.py` counter, and `wave check-counter` accepts the counter only if it rises on every held example
and on no landed one. Slugs the curator marks `"enforceable": false` stay advisory. After each `apply`, `wave gate-alarm W --log L` flags any ban
counter that rejected more than 2 reviewer-approved plans, and records it in `docs/orchestrator_followups.md`;
`REVERTED` log lines carry the category (`hard:<unit>:ban:<key> +N`) for this.

## Matched data in the linked game

objdiff compares objects before the link and counts a data section only when all of it is equal. That leaves out sections
whose retail part ends in alignment padding, and sections where our object still holds something the linker drops. The
checkpoint therefore prints `matched data in the linked game` under `matched_data_percent`: open units count the sections
that `run.py report-credit` proves, finished units count in full because `linked-image-gate` compares them in the image.
The line is missing when one of the two steps failed. `report.json` stays objdiff's own output.
