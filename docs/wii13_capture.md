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

1. parameters of the function, in order;
2. its named locals, in reverse: the first one declared gets the highest number (`PlacePlayerMarker`, `stepSetup`);
3. variables the front end makes itself (names like `@24590`): the results, parameters and locals of inlined calls, and
   lower than those the values that common subexpression elimination or loop optimisation keeps;
4. temporaries, in the order the statements are generated.

The locals of an inlined call can be numbered in declaration order or in reverse, depending on the inline depth. Seen in
the captures of `mtl::fixed_ring::erase`, not checked more widely: called directly, the loop counter is numbered below `pos`, as
declared; with one more inline call around it, `pos` is below the counter. That makes the inline structure visible in
the registers.

Example: `mtl::fixed_ring::erase` is inlined in `CVision::driveVisionRingFx` and in `CAIAction::ringCompact`, and retail
numbers the loop counter and the position the other way round in the two. The template is the same, so one caller has
an inline call more around it. With `CAIActionRing::erase` calling `queue.erase` both functions match. The retail registers are the
evidence for the extra call; its name is a guess.

### A value that came through an inline getter

A named local that is initialised with the result of an inlined call *of exactly the same type* disappears: its place is
taken by the call's result, which belongs to group 3. It is then coloured before all named locals of the function.
`T* x = p->field;` keeps the local's low number. So when retail colours a value too early for a local, the value was read
through an inline getter (or any other inline function), and when it colours it like a local, it was read directly.

- The types must be equal. With a getter that returns `BdatHeader*` and a local declared `void*` the local stays. The same
  goes for integers: `int slot = getArtsId(i)` with a `u16` getter keeps the local, `u16 slot = getArtsId(i)` does not
  (`initArtsSlotSet`, `CfObjectEne` slot 167, `reapplyArtsSet`), and so does a redundant cast on the initialiser. So when a call's result
  is coloured too early, look at the declared type of the local.
- References count too: `const T& hit = getColiHit(i)` against `const T& hit = sColiHitList[i]` (`ScnRes_RecordCrossing`),
  and `CfCamEventShake* rot = getTrack(TRACK_ROT)` against `CfCamEventShake& rot = tracks[TRACK_ROT]` (`updateFrame`, 49 rows to 8).
- `const` counts as well: a value read through a `const` getter is not merged with a plain read of the same field
  (`syncSlots` needs the non-const form).
- A table pointer passed as an argument before a nested call, `f(getTable(), "x", g(id))`, behaves the same way.
- A loop counter that is coloured too early belongs to a loop in an inlined function.
- A local that is coloured too late can be declared at the top of the function, before the others, and assigned where it is
  needed. Moving declarations to the top in the order of the retail registers finished `lookAt` in `ocUnit.cpp`.
- A dead store does not make a second value: `T x = 0; x = f();` is reduced before the numbering.
- A variable that is assigned twice counts as two values. The first keeps the local's number, the later one is numbered in
  group 3 (`CTaskREvent::setClock`: `hour = value; hour = hour / 1000 % 24;`; `CfObjectImplPc::dispatchRequest`, where `res`
  and `sub` are used for two unrelated values). So an early colour has two possible causes; look for a variable that is
  used again first.

Functions that match since the value goes through an inline function, with nothing else changed that matters:

| value | functions |
|---|---|
| `CfBdat` table pointers | `syncSlots`, `buildTabEntries`, `buildKizLineLayout`, `DropItem`, `writeEquipSlot` |
| id and category of a `CItemData` | `GetItemBasePrice`, `calcEIBCountKey` |
| string and signed byte columns (`BdatValue::asStr`, `asS8`) | `CItem_buildSortName`, `initArtsSlotSet`, two of `CfObjectEne` |
| `CfGameManager`'s scene | `CfObjectPc::refreshGauge`; two registers of `CTaskREvent::Move` |
| fields of `CtrlObjectParam` | `CItem_rebuildBoxTables`, `equipItem`, `FindCharByItemInst`, `learnArtsSlots`, `getAvailFlag` |
| fields of other objects | `initBattleActorState`, `UpdateFleeWander`, `refreshPage` |
| a whole loop or test | `ResolveSlotReplayIds`, `initMove` |

It is not a reason to use getters everywhere: in several matched functions of the same units the direct read is the one that
matches (`claimSlot`, `FillRankSlots`, `BuildNameRec`, `CMiniMap::UpdateMapIcons`).

To find the value, put one read after the other through an inline function and measure; `tools/coop/sweep.py` does that
for a whole list of functions, together with the other small edits. Two probes are needed, because they do not give the
same code: `T value(T v) { return v; }`, where the caller loads the value, and `T read(const T* p) { return *p; }`,
where the load is inside the inline function, as in a getter. `u32 id = value(obj->field_0x74)` leaves 6 rows in
`CVision::setupVisionEngagement`, `u32 id = read(&obj->field_0x74)` and the real getter none.

## Searching the source of one function

`tools/coop/mutate.py` is for a function with a few rows left that has survived careful reading and the solver below. `sweep.py` tries all
single edits, then pairs and triples of those that change the code. `mutate.py` walks at random: it applies several edits at once, keeps sources with
the same or slightly worse code, and starts again when it is stuck. It works for the C units and the other compilers too.

```
.venv/bin/python3 tools/coop/mutate.py run monolib/src/core/CViewRoot invalidCurrent__9CViewRootFP5CView --time 1200 -j 4
```

- It compiles many renamed copies of the function behind one read of the headers and first proves that a copy has the original's code. Small functions of
  the same file that it calls are copied with it and edited as well. Every improvement is then compiled once more in its own place in the whole unit.
- The log lies outside the tree (`--out`, `XB_MUTATE_OUT`). The same command continues an earlier search, `report` lists all of them, `show` prints the
  best source, and at the end the edits are reduced to the smallest set that keeps the result.
- `natural` is the best result without edits that only ask a question: a value through an identity inline, a statement block or an expression in a new
  function, a `__typeof__` local.
- `--focus` takes a regular expression, for example the value that `regorder.py` names; edits that mention it are drawn more often.

**A hit is a hint, never a solution.** Reduce it, explain what the compiler does differently, and then write the source a person would have typed that has
this property. If only an odd form reaches 0, write that down and leave the function open. Nothing checks that a variant still does the same thing.
A search without a hit is worth noting as well, with its number of tries: it says that the cause lies outside the function's own text (a type in a header,
a signature, a flag), because all orders, types and shapes of the present statements have been tried many times.

## From retail's registers to the declaration order

`tools/coop/regorder.py` does the comparison for a function that differs from retail in registers only: it takes the graph from
the capture, reads from the two objects which register each value has in retail, and looks for a numbering that gives them.

```
.venv/bin/python3 tools/coop/regorder.py kyoshin/cf/CfCam -s slerp__Q2...
```

| verdict | meaning | what to do |
|---|---|---|
| `order` | an order of the named locals gives every register | declare them in that order; an initialised one can be declared early and assigned where it was |
| `value` | no order does, but other values moved in the numbering do; the output says where they belong | among the front end's values: read through an inline function, or assigned twice. Among the temporaries: no variable at all. A local's place for a front-end value: a variable instead of an inlined call |
| `impossible` | two values that live together here share a register in retail, a value has two registers there, or a lower register was free | other statements; the output names the value |
| `none` | nothing found, or every value has retail's register already: then the difference arose after colouring or lies in the instructions | no proof |
| `schedule` | the instructions differ in more than registers | `--wide`, or not a question of registers yet |

`--wide` also takes functions whose instructions differ in places. It lines up the equal stretches of both sides, adds instructions
that were only moved, and reads the registers there; above 15% without a partner it gives up. The graph is ours, not retail's, so
these answers are hints.

The order in which values are taken out of the graph: pass after pass in ascending number, everything with fewer than 29 (FPR 32)
neighbours left; when a pass finds none, the value with the lowest cost per remaining neighbour goes, the highest number among
equals. Colouring runs backwards through that. It was checked in three ways:

- The different rounds of 59 units: about 4,090, the same order as the compiler in all but 7. Those 7 belong to five functions;
  in some of them the compiler acts as if there was one register less. Not explained.
- `regorder.py --check` replays matched functions. A few values get another register after colouring (236 of 253,000 operands in
  47 units). They say nothing about the graph and are left out; the first version counted them and called 11 of 2,180 matched
  functions `impossible`. Without them a matched function agrees by construction, so the check tests only that the graph gives the
  compiler's own registers.
- One declaration moved in each of about 160 matched functions, captured again: in the 81 cases where numbers moved, the old graph
  with the new numbers gave the new registers, also with inlined calls (52) and merged values (55). In these cases a moved
  declaration changed nothing but the numbers. Where the code before colouring changes, the prediction does not apply.

The other way round, with such a changed object in the place of retail's, the tool found the declaration order in 23 of 24 functions.
With instructions swapped, dropped and added at random in that object, `--wide` found it in 21 of 23 at 1% and at 5% of the
instructions, and in 20 at 10%, where 3 of about 2,060 values got a wrong register.

Its first two `order` verdicts on open functions, `installArts` and `adjustPartyArtsLevel`, matched when written as source. If the
order names a local that exists once per loop (`s` in `installArts`), only the right one of them helps: look up its line.

A verdict says what to try. The order must come out of retail's registers, and hexdiff decides.

## Why two instructions are in this order

Wii/1.3 schedules every stretch between branches twice, before and after colouring, with the scheduler of GC 2.x (mwcc-tools' `gc2`,
`Scheduler.c` and `MachineSimulation750.c`). A port of it gave the compiler's order in 49,100 of 49,135 logged stretches without
stores. With stores one of four simple guesses about aliasing gave it in 15,932 of 17,428; the log does not say which accesses count as
independent. Among the instructions that are ready it takes, in this order of importance:

1. one that would delay the end of the stretch if it waited;
2. the one that lets more waiting instructions go;
3. the one with the longer chain of results after it;
4. before colouring only, the one with the lower rank of its opcode;
5. the one that came first, that is, the source order.

What to do with a pair in the wrong order:

- Nothing but rule 5 decides: retail's source has the two the other way round. Example: `switchSubAnim`, 912(r) before 36(r).
- A load has moved over a store, or has not: the two accesses count as independent in one build and not in the other. Two offsets
  from one base are independent, two pointers are not. A load directly through a function's own `const` pointer parameter can be
  independent of stores to globals: seen in `cfCam_storeFollowD`, `mineLoadFromSave` and `VecMath_BuildFacingMatrix`, all matched.
  In `evalParamRecord` a `const` parameter did not do it; there the load goes through a pointer computed from the parameter.
- Both are ready in ours but not in retail: the values come from other instructions, so the statement was another one.

This says why the order differs, not which source gives it. No open function was matched with it: for `evalParamRecord` and
`allocateImpl` it names the one pair of accesses that decides, and none of the spellings tried gives that pair.

## A second branch right after a branch

`b X; b X` in retail, where nothing jumps to the second one, is the body of an `else` that only leaves:

```
if (mStepTimer-- <= 0) { ...a long block that ends in a return... } else { return; }
```

Written as `if (mStepTimer-- > 0) return;` the branch is not there (`CtrlMoveEne::StepMoveList`). With `break` or `goto` in
the `else` the compiler still removes it.

When the branch does not go to the end of the function, the block held a statement that the front end keeps and that needs no
instruction in the end, because source and destination get the same register: `step = step;` with a float
(`CActParamAnim::func_800504DC`). Assignments of integers and pointers to themselves are removed earlier and leave nothing;
floats and small classes (`ml::CFlags<u32>`) stay. `CTaskREvent::Move` matches with any such statement in the `else` of
`if (++field_0x1D4 >= ...)`; which one it was cannot be seen, so the function is still open. In `CFlagBuffer::updateItemAvail`
a float local gives the branch too but changes the register save, so there it was something else.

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
| `offset + base` with the offset first, `base` a pointer | an integer sum; pointer sums always put the pointer first | `CREvtModelObj::stepSetup` (open) |
| `w = w * f` with `f` loaded first | both are read through accessors that return a value | `scnLgtSolveRowDirection` |

Accessors that return a value and accessors that return a reference give different results; try both. A quick way to
find a spelling is a file with one small function per candidate, compiled with the unit's flags and grouped by output.
