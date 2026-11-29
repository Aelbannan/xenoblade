# Register-allocation-only residuals: mechanism, rules, capture verdict (2026-11-29)

Scope: the 371 near-miss functions whose only residual is register allocation. These are the
`regalloc_only` (41) and exclusive `regalloc_permutation_partial` (330) entries in
`docs/evidence/residuals/residuals_2026-11-29.json.gz`.
Candidate list: `/tmp/xb/residuals/regalloc_rules.tsv`, with a copy in
`docs/evidence/residuals/regalloc_rules_2026-11-29.tsv`.
Scratch tools are in `.scratch/regalloc/`:
- `extract.py` computes the features;
- `probe.py` compiles a scratch copy of a TU with the unit's real flags and diffs one symbol
  against retail;
- `try.sh` / `variant.py` swap in one function body.

**Status: incomplete.** Probing stopped at 23:13 because every wibo/MWCC launch on the machine
now hangs (see §5). **No function was proved at 100%.** The rules below are hypotheses. Each
one rests on the confirmed allocator mechanism (§2) plus the probes listed in §3, which were
mostly negative.

## 1. Rules table

| rule | diff signature (how to recognise it) | candidates | lever (honest source change) | status |
|---|---|---:|---|---|
| R1 operand order | the only diff is one commutative op with swapped sources (`add r0,r31,r3` vs `add r0,r3,r31`) | 10 | swap the operands in source. The call order must stay the same, so split the expression into named results if needed | untested (probe TU hung) |
| R2 saved pair birth order | exactly one saved-GPR pair swapped (usually r30↔r31) | 56 | change which web is born later. The later-numbered vreg is colored first and claims r31. Seen in `new (heap) T(name, p)` + `const char* name` locals (CWorkControl::create, CWorkRoot::initialize), in inline-callee params vs locals (MemManager::allocate_ex / allocate_array_ex via inlined allocate_tail), and in a hoisted constant 0 vs a loop address temp (MakeCrystal_ReleaseAnimObj) | **unresolved**: declaration-order probes had no effect (§3) |
| R3 saved band rotation | 2+ saved pairs, chains like r26→r27→…→r31 | 42 | order of local declarations / object webs (register_mapping.md Rule A). Not reached on Wii in this pass | untested |
| R4a r0 exclusion | volatile swap that involves r0 | 53 | r0 can't be a base register. Which web gets r0 follows from which is colored first, which follows from birth order. Lever: expression evaluation order and constant-CSE first use | untested |
| R4b volatile eval order | volatile swap among r3–r12 only | 101 | evaluation order of subexpressions. The later-born temp is colored first and takes the lowest free register. Lever: lhs/rhs order, call-argument order | partly probed (TagProcCompareIds, §3) |
| R5 FPR eval order | f-register swaps | 55 | same as R4b for FPRs (see register_mapping.md "FPR free-slot fill") | untested |
| R6 mixed-pool liveness | one web flips between the volatile and saved pools | 39 | the live range crosses a call in one build and not the other. This is a statement-order / liveness change, not a coloring order | untested |
| X not pure regalloc | the alignment has inserts/deletes (CSE reload vs reuse, schedule) | 15 | reclassify; send through the normal matching flow | classifier false positive |

Confidence in the TSV: `medium` = single-pair signature, `low` = multi-pair or mixed.

## 2. Mechanism (confirmed in the Wii/1.1 binary this session)

Simplify is `0x005B92F0`. I disassembled it fully for this pass; the disassembly isn't saved,
but `/tmp/xb_dis.py` regenerates it.
- It walks the node array at `[0x77647C]` (stride 0x20) **in ascending vreg order**, from
  `bound[class]` (32) to `nextvirt[class]` (`0x77B834`).
- Each node with degree (`+0x16`) below the available count (`0x5B6570`) is pushed onto a
  LIFO list. The push marks it `+0x14 |= 2` and lowers its neighbours' degree by 1, or by 2 for
  a paired node (`0x200`). The sweep repeats while it makes progress.
- If nodes are stuck, it picks the minimum `cost(+0xC)/degree` as the spill candidate. Flags
  `0x80` and `0x400` give fixed scores. Then it sweeps again.
- `0x592FB0` reorders the stack by `+0x1A` only when the class is GPR **and** option byte
  `0x7727B9` is set (the same option gates the r8–r23 subrange in `0x5930A0`). Our outputs show
  plain lowest-free choices, so that option is off for this project.

Select (`0x5B9120`) pops the most recently pushed node first. Each node takes the lowest free
volatile bit (`0x5930A0`). If none is free, it claims a saved register from r31 downward
(`0x5B6380`).

**Consequence (the one law every rule depends on):** in a function small enough that every
node is low-degree, the stack top holds the highest-numbered vreg. **The later-born web is
colored first.** In the volatile pool it gets the lowest free register (r0/r3…). In the saved
pool it claims r31.

So for an identical interference graph, the residual is decided entirely by vreg numbering.
Numbering is set at lowering and preallocation, so source shape is the only honest lever, and
`register`/asm steering is never needed. In larger functions, high-degree webs are colored
first regardless of birth order (register_mapping.md "Dead-register reuse"). There the lever is
a web's degree or liveness, not its order.

## 3. Probe evidence (Wii/1.1, real unit flags)

- **TagProcCompareIds** (24 B). Retail loads `*b` first into r4 and computes `*b - *a`.
  - `*b != *a` and `*b == *a ? 0 : 1` reproduce the load order and colors exactly.
  - What remains is the `subf` operand order (rhs−lhs).
  - `(*a - *b) != 0` evaluates rhs first.
  - Across 18 variants (`!=`, `-`, ternary, if/return, typed as s32/u32/int), the best result
    was 1 instruction off.
  - Conclusion: for comparisons, evaluation order is lhs first; for `-`, it is rhs first. The
    `subf` source order is a separate lowering fact. The likely original is an inline
    `operator!=` / wrapper. Not tried.
- **CWorkControl::create**. These had no effect on the r30↔r31 swap: reordering the
  declaration of `name` and the result; separate assignment; `&lbl[0x6C]`; a block-scoped name.
  Folding `name` into the call moves the materialisation after the call (worse). So `name` is
  numbered by its def, not its declaration.
- **MemManager allocate_ex / allocate_array_ex**. The swap comes from the inlined
  `allocate_tail`. Swapping that inline's local order breaks the standalone `allocate_tail`,
  which currently matches.
  - Synthetic probe `probes/inl1.cpp`: inline param order, inline local order, and
    `int a = -align` vs `align = -align` all give byte-identical code.
  - So inlined-param numbering isn't driven by declaration order either.
- **MakeCrystal_ReleaseAnimObj**. Hoisting `e`/`i` declarations made no change. Typed
  `Ent*`/`&ents[i]` made no change. Index-only and array-typed forms were worse.
  - Retail colors the CSE'd constant 0 before the loop address temp, so the 0 temp is born
    later. The source construct that causes that wasn't found.
- **ScnRes_CopyEntryHead / Mid**. A struct copy (`*dst = e[i].head`) and a hoisted entry
  pointer both produce `lwzux` (worse).
  - Retail's separate `add` + `lwzx` means the address is formed twice.
  - The original form wasn't found.
- **MPFDrawDisplayList::getInstance** and the nw4hbm **Layout ctor** are *construct-form*
  residuals, not coloring:
  - the hand-written vtable store stands in for a real `static` local object;
  - the hand-ordered list init stands in for the real `LinkListImpl::Initialize_` inline.
  - Fix them by reconstructing the class/header (data-recovery queue), not by reordering.

Net finding: in this group, **declaration order (register_mapping.md Rule A) is rarely the
lever.** Most single-pair swaps come from *which construct* creates the web: an inline
boundary, `new`, a CSE'd constant, or a hand-lowered struct/ctor. Fixing them means recovering
the original construct, function by function. That suits a targeted agent, not a sweep.

## 4. Live allocator capture: verdict

**Feasible, medium effort. Not through a debugger.**

The addresses needed are already pinned (§2): node array `0x77647C`, `nextvirt` `0x77B834`,
current class `0x797480`, simplify `0x5B92F0`, select `0x5B9120`, commit `0x5B8FC0`.

Plan:
1. Work on a scratch copy of `mwcceppc.exe` (never `build/compilers`).
2. Patch a 5-byte `jmp` at select entry to a code cave, assembled with `clang -m32`. The cave
   writes `{class, vreg, degree, flags, cost, first edge}` for `[32, nextvirt)`, plus the
   push-list order. It appends them to a file through the exe's own kernel32 imports
   (CreateFileA/WriteFile, which wibo implements). Then it returns.
3. Add a second hook after commit that records `vreg → color`. That gives the
   `mwcc-coloring-snapshot-v1` input for `coloring_model.py` / `inverse_coloring.py` in
   ~/projects/mwcc-wii-1.1.
4. The missing piece is vreg → PCode instruction mapping. The Wii PCode block layout is still
   unlocated (WII_1_1_PCODE_TOOLING.md §4); that work is about 1–2 days.
   - Lead: an IR dump exists. `IroDump.obj` is linked in, "before IR optimization" is pushed
     to the dump routine `0x466160` at `0x46C0A4`, and that path is gated by `[0x772815] > 0`.
     The pragma handler at about `0x468120–0x4681E3` sets the gate from `0x77314C`. The
     strings `c:\debug.log` / `c:\debug_%d.log` are at file offsets 0x298BD0/0x298BE4.
   - `#pragma dumpir` and `dumpir_postiro` produced nothing, even with the log path patched
     to a relative one.
   - Next step: find the writer of `0x77314C`.

Payoff: it tells you *why* the decomp colors as it does (exact birth order and degrees).
`inverse_coloring.py` can then say which web must move and which way. It doesn't produce the
source edit, which remains a construct search (§3). My estimate:
- at most a third of R2/R4 becomes quick to resolve;
- R6/X gain nothing;
- worth roughly 50–100 of the 371 functions.

Worth building only after the matching waves run out of cheaper work.

### 4.1 HAZARD: never run lldb on wibo under Rosetta (this wedged the machine on 2026-11-29)

What I ran, at about 23:12 on macOS arm64. The compiler binary was the real `build/compilers`
copy (read-only use).

```sh
cd .scratch/regalloc/out
timeout 60 lldb --batch -o "process launch --stop-at-entry" -o "breakpoint set -a 0x5B92F0" \
  -o continue -o "register read" -o "bt 3" -o kill -- \
  ../../../build/tools/wibo ../../../build/compilers/Wii/1.1/mwcceppc.exe \
  -nodefaults -proc gekko -O4,p -c ../probes/dump1.cpp -o dl.o
```

`build/tools/wibo` is an x86_64 Mach-O binary that runs the 32-bit PE under Rosetta.

- **What happened:**
  - `process launch` never returned.
  - After the timeout, **every new wibo process on the machine** hung in uninterruptible state
    `U`/`UN`, and `kill -9` had no effect. That included the running wave's ninja builds (the
    first stuck process, pid 95168, was `CChainTimer.cpp`), a byte-identical copy of wibo
    started from `/tmp`, and `wibo mwcceppc.exe -help`.
  - Plain Rosetta (`arch -x86_64 /usr/bin/true`) still worked, so the damage is specific to
    the 32-bit-code-under-Rosetta path that wibo uses.
  - No fix was found without root. Recovery: reboot.
- **Rules:**
  - Never attach lldb, debugserver, dtrace or any other ptrace-based tool to wibo or
    mwcceppc on the macOS host.
  - Never launch wibo under lldb, even with `--stop-at-entry` or a timeout.
  - The same goes for any probe of Rosetta internals.

### 4.2 Safe capture approach (after the reboot)

Use the isolated path that the sister repo already proved for GC/1.2.5: **Docker
(Linux) + `qemu-i386` + a Linux i386 wibo + gdb on qemu's gdbstub.** It never touches Rosetta.
If Docker's x86 emulation is unavailable, a small x86 Linux VM (UTM/QEMU-system) works the
same way.

1. **Image:** `~/projects/mwcc-wii-1.1/tools/docker/Dockerfile.debugger` (debian-slim +
   `gdb-multiarch` + `qemu-user`).
   - The runner shape is `tools/run_host_candidate.py` in that repo:
     `docker run --rm --network none --read-only --cap-drop ALL --pids-limit 64 --memory 512m`,
     with bind mounts for the exe (ro), a Linux wibo (ro), input (ro) and output (rw), then
     `qemu-i386 /sandbox/wibo /candidate/mwcc.exe …`.
   - Needs a **Linux i386 wibo** build, not the macOS one.
   - Run it with `--platform linux/amd64` (or arm64 plus qemu-i386 user emulation; both stay
     inside the VM).
2. **Debugging:** run `qemu-i386 -g 1234 …` inside the container, and attach
   `gdb-multiarch -ex 'target remote :1234'` inside the same container.
   - Breakpoints: simplify entry `0x5B92F0`, select entry `0x5B9120`, commit entry `0x5B8FC0`.
   - At each one, dump the node array `[0x77647C]` (stride 0x20) over
     `[32, [0x77B834 + 4*class])`, with `class = (s8)[0x797480]`.
   - Port `tools/gdb/allocator_snapshot.py` from the sister repo by swapping its GC-pinned
     addresses for these Wii ones.
   - Per-node fields: `+0x0C` cost, `+0x10` and `+0x1C` edge tree, `+0x14` flags, `+0x16`
     degree, `+0x1A` sort key. Also record the push list (edx at `0x5B9405`).
3. **Fallback with no debugger at all:** use a code-cave hook in a *scratch copy* of the exe
   that writes the same table through the exe's kernel32 imports. That also runs safely under
   the normal macOS wibo, because it's just a different exe with no ptrace.
4. **Rate limits:** the capture container gets `--cpus 1` and is never run while a wave's
   ninja is active. Each capture is one compile of one TU.

### 4.3 What capture buys

Exact birth order and degrees for the decomp build, fed to `coloring_model.py` /
`inverse_coloring.py`. My estimate is that it resolves 50–100 of the 371 (part of R2/R4) and
none of R6/X.

## 5. Next steps

1. Reboot to clear the wedged wibo processes, then re-run §3's harness (`.scratch/regalloc/`).
2. Cheapest real wins to try first:
   - R1 (10 candidates; `resolveWpnTok`: swap the `+` operands while keeping the call order);
   - TagProcCompareIds through an inline `operator!=`;
   - the R2 `new`+name cluster through the real ctor/`create` inline shape.
3. Route construct-form cases (getInstance, Layout ctor, ScnRes copies) to the
   class-recovery / data-split queues instead of regalloc waves.
