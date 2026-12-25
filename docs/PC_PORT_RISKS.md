# PC port risks in matched code

First audit: 2026-12-23. Counts below: 2026-12-26. Scope: `src/kyoshin`, `libs/monolib`, `libs/nw4r` and `include`.
`RVL_SDK` and `CriWare` are not audited.

A byte match proves that our source is right for one compiler and one ABI: MWCC on 32-bit big-endian PowerPC.
It does not prove that the source is right anywhere else. This file lists what a PC build would expose, how it was
found, and how to repeat the check.

The audit parses 715 of 719 TUs. The counts are minimums: the four others are not covered (see [Limits](#limits)).

## Summary

| # | Group | Size today | Effect on PC |
|---|---|---|---|
| 1 | Prototypes that disagree with the definition | 0; `run.py prototype-gate` checks it | Links, then misbehaves silently |
| 2 | Assembly without a fallback | 28 blocks in 10 nw4r files, 1 in monolib, more in `OSFastCast.h` | Returns uninitialised values |
| 3 | 32-bit pointer assumptions | 135 pointer-to-integer and 32 integer-to-pointer casts, 11 raw-offset lines | Crashes on 64-bit |
| 4 | Port-wide decisions | Endianness, null `this`, argument order | Depends on compiler and flags |

## 1. Prototypes that disagree with the definition

The first audits found 74 mismatches (50, then 24 with wider coverage); all are fixed. The forms they took, as a guide
for new ones:

- The definition returns nothing, but the caller uses the result. On PPC the callee's own tail call leaves the right
  value in `r3`.
- The caller leaves out an argument that happens to be in the right register already, or passes one too many.
- The caller passes `double`, the callee takes `f32`. Both travel in the same PPC register.
- The callee returns `bool` or `u8`, the caller reads `int`. The upper bits are undefined on x86.
- A pointer passed as `u32` (breaks on 64-bit only), or a float in a different position (breaks on Win64).

`run.py prototype-gate` compares every caller with the definition and fails on any difference; there is no baseline
(`docs/land_gate.md`). The way to stay clean is to declare each function once, in the header of the unit that defines it.
To decide which side is wrong, look at the call in retail: MWCC masks a narrow return value when it widens it, so an
unmasked widening means that the function returned `int`. A plain test against zero says nothing: Wii/1.3 compiles
`bool` and `int` to the same code there.

## 2. Assembly without a fallback

`PLAN.md` §17.6 requires every paired-single backend to have a portable fallback. These blocks have no `__MWERKS__` or
`NONMATCHING` guard, so with assembly disabled the functions return an uninitialised local (for example `FAbs`, `FInv`).

| File | Blocks |
|---|---|
| `libs/nw4r/src/math/math_types.cpp` | 7 |
| `libs/nw4r/include/nw4r/math/math_types.h` | 6 |
| `libs/nw4r/include/nw4r/math/math_arithmetic.h` | 3 |
| `libs/nw4r/include/nw4r/g3d/platform/g3d_cpu.h` | 3 |
| `libs/nw4r/src/g3d/platform/g3d_cpu.cpp` | 3 |
| `libs/nw4r/src/math/math_triangular.cpp` | 2 |
| `ut_algorithm.h`, `g3d_fog.cpp`, `math_arithmetic.cpp`, `db_assert.cpp` | 1 each |
| `libs/monolib/include/monolib/coli/ColiQueryState.hpp` | 1 (a write to a graphics quantisation register) |

The blocks that do have a guard were not tested for correct fallback results.

## 3. 32-bit pointer assumptions

- **Casts.** 109 are in monolib or nw4r headers and sources. The most are in `CWalkGraph.cpp` (15), `yvm2.c`,
  `CColiNode.cpp` and `CBattleManager.cpp` (8 each).
- **Raw offsets.** 11 lines match the pattern. Eight are arithmetic on ids; the others are `KyoshinHeap.cpp`,
  `CfTFile.cpp` (a 32-byte alignment) and `yvm_util.h` (the second half of a VM value).
- **Classes with a different layout in different TUs.** None. Instances of one template share a name in the IR and are
  left out of the count.
- **No size checks.** The audited source has no compile-time assertion on any structure size, so a layout change on a new
  platform would go unnoticed.

A 32-bit PC build would avoid most of this group at first.

## 4. Port-wide decisions

- **Endianness.** Clang cannot detect this. Start with file loading (BDAT, BRRES, layouts, saves), then the 148 bitfield
  lines, 16 pointer-pun lines and 66 four-character-tag lines.
- **Null `this`.** 7 checks compare `this` with null. Modern compilers delete them; build with
  `-fno-delete-null-pointer-checks`. These are probably retail's own code.
- **Argument evaluation order.** 16 calls in `pluginCfs.cpp`, `pluginSnd.cpp`, `pluginUnit.cpp` and `ocUnit.cpp` use
  `idx` (or `argPos`) and its post-increment in one argument list. The result depends on the compiler.
- **Returned address of a local.** `CGimmickGlobal::findPosByRow` (`CGimmickGlobal.cpp:496`).
- **Uninitialised on some paths.** Five variables in nw4r `snd` (`snd_MmlParser`, `snd_StrmPlayer`, `snd_Voice`,
  `snd_WsdPlayer`). Check each against retail before "fixing" it: the bug may be Nintendo's.
- **Written string literals.** Some name tables are patched in place (a digit in a column name, a language letter in a
  file name). MWCC puts these literals in writable data; other compilers do not. The tables are declared `char*` for that
  reason; `-Wwritable-strings` lists them, 60 warnings in all.
- **Fixed address.** `MemManager::initialize` assumes MEM1 starts at `0x80000000`.

## How these were found

`tools/coop/port_audit.py` repeats the whole scan. It only reads the tree, and takes about a minute:

```bash
.venv/bin/python3 tools/coop/port_audit.py --out /tmp/xb/port-audit --list protos
```

`--list` also accepts `layouts`, `ub`, `ptr64` and `text`. Full results, including the TUs that could not be parsed, go
to `summary.json` in the output directory. It needs a full LLVM clang (`brew install llvm`).

1. **Parse every TU with clang**, using `compile_commands.json`, `-I.` and a small shim that provides `std::strlen`.
   A TU clang still rejects is preprocessed and parsed again without the declarations that only MWCC accepts (mixed
   language linkage, late explicit specialisations), then as C++11.
2. **Compare prototypes through LLVM IR.** Each TU is compiled for 32-bit PPC, and the type of every function definition
   is compared with the type each caller used. All pointers have the same IR type, so only differences the ABI can see
   are reported. Neither the linker nor `hexdiff` sees these: `extern "C"` names and C++ return types are not in the symbol.
3. **Compare class layouts** by name across the same IR.
4. **Collect undefined-behaviour warnings** (missing return, uninitialised read, unsequenced arguments).
5. **Parse again as 64-bit x86** and collect casts that change pointer width.
6. **Search the source text** for raw offsets, fixed addresses, unguarded assembly, bitfields and tags. Generated `.ctx.c`
   files are excluded; including them gives meaningless counts.
7. **Check suspicious sites against retail assembly** in `build/us/asm`, to separate our mistakes from retail's own code.

### Limits

- Four TUs are skipped by the prototype and layout checks: `db_assert.cpp` (assembly), `lyt_common.cpp` (a template on an
  array type), `ut_CharStrmReader.cpp` (an assignment to a cast, which the matching code needs) and `CException.cpp` (its
  accessor returns a type from an anonymous namespace). Clang also reports fewer warnings in them.
- Two callers that agree with each other but not with retail are not detected.
- A wrong type with the same size and register class, or a wrong name, is not detected.
- Endianness, timing, and GX or hardware behaviour are not covered.
