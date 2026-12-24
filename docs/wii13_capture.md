# Register allocation capture for Wii/1.3

`tools/coop/wii13_capture.py` compiles a unit with a private, patched copy of the game code's compiler and logs what the
backend does with each function: the code on virtual registers, the interference graph, the colouring order and the
result. It uses the hook of `mwcc-tools/wii_detour` (made for Wii/1.1) with the addresses of 1.3. Diagnostic only:
check every result with `hexdiff`.

```
.venv/bin/python3 tools/coop/wii13_capture.py kyoshin/cf/object/CAIAction -o /tmp/xb/traces/ai -f ringCompact
.venv/bin/python3 tools/coop/wii13_capture.py --validate monolib/core/CView
```

`-f` prints the code before colouring. `=r45[r7 @24590]` defines virtual register 45, which ends up in r7 and holds the
compiler temporary `@24590`; named variables show their name. The four files written by `-o` are a saved trace, which
`mwcc-tools`' Python package opens (`trace.why`, `trace.nodes`, `trace.search`, `trace.check`). `--force` colours in
another order (the object then differs, by design), `--schedule` adds the scheduler. Both were tried once, on `CAIAction`.

Needs Docker with the image `mwcc-wii-capture:latest` (built in mwcc-tools). The patched compiler crashes under the
Mac's wibo, and sjiswrap hangs in the container, so Japanese strings stay UTF-8 there; the code is not affected. The
patched compiler is kept in `build/detour13/`, which git ignores. Never build with it and never commit it.

## How far it is checked

`--validate` compiles with the stock and the patched compiler, compares the objects, replays every colouring decision,
and compares the registers with the object. On eleven units (603 matched functions): objects identical, 26,948
decisions and 42,979 operands without an error. 41,400 of 42,225 operand lists agree with the final object; the
others that were looked at are later peephole changes, or the frame pointer printed as r1. Functions with spills are left out
of the last comparison.

The addresses come from aligning the code of both compilers with the addresses masked (98% of the instructions align).
Three fields of the object record moved by four bytes; the other structures the hook reads are the same.

## Which register a value gets

Values are coloured one after the other. Each takes the lowest register that no neighbour holds, from r0, r3 to r12
(f0 to f13), and after those from r31 down. The highest virtual register number is coloured
first, as long as every value has few neighbours (under 29 for GPR, under 32 for FPR): this held in all 939 such rounds of the 1,882
in the saved traces. A value with more neighbours is taken out of the graph later and so is coloured earlier. Two swapped registers
therefore mean one of two things: the values were numbered the other way round, or one of them is on the other side
of the neighbour limit (count them in the trace). Numbers are handed out like this, low to high:

1. parameters of the function, then its named locals and the locals and parameters of inlined calls;
2. temporaries, in the order the statements are generated.

The locals of an inlined call can be numbered in declaration order or in reverse, depending on the inline depth. Seen in
the captures of `mtl::fixed_ring::erase`, not checked more widely: called directly, the loop counter is numbered below `pos`, as
declared; with one more inline call around it, `pos` is below the counter. That makes the inline structure visible in
the registers.

Example: `mtl::fixed_ring::erase` is inlined in `CVision::driveVisionRingFx` and in `CAIAction::ringCompact`, and retail
numbers the loop counter and the position the other way round in the two. The template is the same, so one caller has
an inline call more around it. With `CAIActionRing::erase` calling `queue.erase` both functions match. The retail registers are the
evidence for the extra call; its name is a guess.

## Which operand comes first

The front end orders the operands of `*`, `+`, `&`, `|`, `^` on integers and floats while parsing, before inlining. Retail's order
therefore shows how the expression was written. (Read in mwcc-tools' `gc2`, `optimizecomm` in `frontend/CExpr.c`, and
confirmed on 1.3 with small test files.)

- A constant goes to the right for integers and to the left for floats.
- Otherwise the operand with the higher cost goes right. Equal cost keeps the source order. Pointer sums are not
  reordered.
- Cost: a constant 0, a variable or a load 1, any function call 4 (also one that is inlined afterwards). A binary operation costs the
  higher of its operands, plus one when they are equal.

| retail | how to get it | where |
|---|---|---|
| `(a - b) * c` with the difference first, `c` a load | `c` is read through an inline accessor | `findNodeContaining` |
| `table[i] * (0.01f * x)` with the table first | the right side contains a call, not a local that holds its result | `CPartsChange_ComputeSpawnPoseBlend` |
| `pi * 0.5f` with `pi` first | `pi / 2.0f`: the division becomes a multiplication later | `initBattleActorState` |
| `base + n * 20` with the product computed first but second in the sum | `n = n * 20u;` before it, `n` an `int` | `scnLgtWalkFogGateEntry` |
| `w = w * f` with `f` loaded first | both are read through accessors that return a value | `scnLgtSolveRowDirection` |

Accessors that return a value and accessors that return a reference give different results; try both. A quick way to
find a spelling is a file with one small function per candidate, compiled with the unit's flags and grouped by output.
