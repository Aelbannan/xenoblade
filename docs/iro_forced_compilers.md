# Forced-optimizer compilers

MWCC decides per function whether its IR optimizer (IRO) runs. Some source constructs switch it off, and then
common expressions are read again, loops are laid out differently and locals keep their own registers. Such a
function cannot match while our source leaves the optimizer in the other state, and register-level work on it is
wasted. `tools/coop/iro_forced.py` finds out which state retail was in.

## How it works

One function of `mwcceppc.exe` answers "may the IRO run on this function?". Its first 15 bytes are

    53 56 81 EC 34 01 00 00 8B B4 24 40 01 00 00    push ebx; push esi; sub esp,134h; mov esi,[esp+140h]

and occur exactly once in every Wii and GC/3.0 compiler we have (Wii/1.3: file offset 0x1E1EA0, address 0x5E2AA0;
Wii/1.1: 0x1E1320, 0x5E1F20). The script copies the compiler and replaces the first three bytes:

| copy | bytes | meaning |
|---|---|---|
| forced on | `B0 01 C3` | `mov al,1; ret` |
| forced off | `30 C0 C3` | `xor al,al; ret` |

It stops if the signature is missing or not unique. The copies are written to `build/iro_forced/`, which is
gitignored. Never commit them, and never point the build at them: a function that only matches with a forced
compiler is not matched.

## Use

    # open functions of one unit; -s PREFIX shows one function, -s '' shows all, matched ones included
    .venv/bin/python3 tools/coop/iro_forced.py unit monolib/src/effect/code_804CC2B8

    # open functions of all incomplete units below the paths; prints only the disagreements (--all: everything)
    nice -n 15 .venv/bin/python3 tools/coop/iro_forced.py scan kyoshin monolib -j 3

Each unit is compiled three times into a temporary directory. The project's objects are not touched.

    !! ours=on    retail=off shape on/off   32/23   exact own/on/off 43/43/21 of 574  writeDispList__...

- `ours`: the state of our source. `on` or `off`: the normal object equals that forced object. `same`: the state
  does not change the code. `mixed`: the normal object equals neither.
- `shape on/off`: differing instructions against retail, without register numbers, stack offsets and branch
  targets.
- `exact own/on/off`: the distance `variants.py` uses, of the normal and both forced objects.
- `retail`: the forced build nearer to retail. An exact match decides. Otherwise the build must be nearer by at
  least 3 instructions and a fifth, by shape or, if the shapes do not decide, by exact distance; else `?`.
- `!!`: retail and ours disagree.

## What the result proves

- `ours` is a fact: the compiler itself was asked.
- `retail` is an estimate, unless one forced build matches exactly (distance 0). It is strong when one forced build matches a long stretch that the other does not, and
  weak when both are far away because the source is still wrong. Read the diff before you believe it.
- `!!` says that the source lacks (or wrongly has) something that switches the IRO off. It does not say what.
- Agreement rules the optimizer state out as the cause. Look at types, declaration order and inlining instead.

## After a disagreement

Known switches (Wii/1.3 and Wii/1.1): an object, member or typedef with `aligned(N)` used in an expression, an
object with `section(...)`, and a barrier `asm`. Ordinary inlined paired-single `asm` does not count. An aligned
array member that only decays to a pointer did not switch it off either; an aligned scalar or pointer member did.

- Ours is off, retail is on: remove such attributes from the objects the function uses.
- Ours is on, retail is off: look for a declaration that only this function uses, because its matched neighbours
  must keep the IRO. Alignment needs its own evidence (addresses, cache or DMA calls). An attribute added only
  because it flips the state is a matching hack.

The forced-off copy also helps before the switch is known: with it, retail's repeated reads show which values the
original kept in locals.
