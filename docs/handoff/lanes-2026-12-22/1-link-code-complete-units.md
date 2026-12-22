# Lane 1: link the units whose code is already 100%

**Goal:** promote all 86 listed units to `Matching`. Their functions all match; what's left is data, extab, function order or
link ownership. Snapshot: `51d11985f`, 2026-12-22.

## Setup

You work in your own git worktree and deliver patches. You do not land, commit, push or edit the main tree
(`/Users/ahmed/projects/xenoblade`). This lane runs beside two others, whose unit lists do not overlap with yours.

```bash
set -e
MAIN=/Users/ahmed/projects/xenoblade; LANE=lane1-link
WT=$MAIN/.claude/worktrees/$LANE; OUT=/tmp/xb/lanes/$LANE; mkdir -p "$OUT"
git -C "$MAIN" worktree add --detach "$WT" HEAD
cd "$WT"
ln -s "$MAIN/.venv" .venv
[ -e ninja ] || ln -s .venv/bin/ninja ninja
mkdir -p build
for d in binutils compilers tools; do ln -s "$MAIN/build/$d" "build/$d"; done
for r in us eu jp; do mkdir -p "orig/$r"; for p in "$MAIN/orig/$r"/*; do
  [ -e "orig/$r/$(basename "$p")" ] || ln -s "$p" "orig/$r/"; done; done
.venv/bin/python3 tools/coop/run.py configure
.venv/bin/ninja build/us/config.json                # split; writes objdiff.json
.venv/bin/ninja -k 0 all_source progress            # about 2 minutes
```

If your harness already gave you a worktree, skip `worktree add` and run the rest there. **Do the full build before trusting
any mark:** in an unbuilt worktree `hexdiff` shows every function as `≈` instead of `✓`.

Read first: `AGENTS.md`, `.agents/skills/xenoblade-decomp/SKILL.md`, `PLAN.md` §§2, 3, 17, `docs/coding_style_guidelines.md`.
Search `docs/MWCC_CASES.md` and `docs/MWCC_PATTERNS.md` for your residual before experimenting; don't read them whole.

## Rules

- Recover the original source shape. No byte blobs, `UNIT_RULES`, forced sections, padding constants, `register`/asm tricks,
  offset casts, per-TU copies of shared types, or new `extern "C" lbl_*` externs to make a number go green.
- Dead-stripped functions may be reconstructed only when their name is attested (string, JP/EU symbol, SDK header), tagged
  `// dead-stripped: <evidence>`. With no evidence, leave the residual and log it.
- Clean up smells in a unit while you finish it. No cosmetic sweeps or renames elsewhere.
- **[HELD]** units had uncommitted edits from another session in the main tree when this was written. Skip them unless
  `git -C "$MAIN" status --short` no longer lists their files; then rebase your work on the new version.
- **Shared headers:** edit a header only if every unit including it is on your list. Otherwise put the proposed change in
  your notes under `HEADER-REQUEST` and let the lander make it.
- After any header edit, rebuild fully and re-check every unit that includes it.
- Never use `git add -A` (it would pick up the `.venv` symlink), and never checkout, stash, reset or clean.
- Use `.venv/bin/python3`. Never pass `--ratchet` or `--init` to a gate.
- Before starting a unit, check that it is still open: other sessions land continuously.

## Checks

```bash
.venv/bin/python3 tools/coop/hexdiff.py <unit> --all        # every function ✓, extab MATCH
.venv/bin/python3 tools/coop/run.py data diff <unit>        # both verdicts MATCH
.venv/bin/python3 tools/coop/run.py size <unit>             # PASS
```

To promote a unit, change its `configure.py` entry from `NonMatching` to `Matching`, then run `run.py configure`, a full build and:

```bash
.venv/bin/python3 tools/coop/run.py text-order-gate         # only audits promoted units, so flip first
.venv/bin/python3 tools/coop/run.py extab-gate
.venv/bin/python3 tools/coop/run.py link-gate
```

**HEAD does not pass clean.** Record text-order and link results before your first change and compare against them. At `51d11985f` a
fresh build has 15 out-of-order units and 34 missing link symbols (mostly CriWare `sTrace*`). You must add none.

`report.json` percentages for data sections are not proof either way; `run.py data diff` decides.

## Delivering

One patch per finished unit (or per group that must land together), numbered in landing order:

```bash
git add -N <new files>                                       # only if you created files
git diff HEAD -- <files> > "$OUT/NNN-<unit>.patch"
git diff HEAD -- configure.py config > "$OUT/config-latest.patch"   # cumulative; the lander merges this one by hand
```

Keep `configure.py`, `symbols.txt` and `splits.txt` out of the numbered patches, since all lanes touch them. Two numbered
patches must not contain the same file: if units share one, put them in one patch.

Append to `$OUT/NOTES.md` for each unit: result (before → after), gate output, config edits, renames as `old=new`, evidence for
any new name or type, `HEADER-REQUEST`s, and for blocked units what you ruled out. Move on after two approaches with no new
information. Finish with a summary: units ready to promote, functions gained, and blockers grouped by cause.

## Work order

1. **Ship the 31 ready units first.** They passed data, extab, size, text-order and link checks in a clean worktree at `51d11985f`, with only the
   `configure.py` flip. The flips are in `docs/handoff/lanes-2026-12-22/ready-flips.patch` in the main tree. Re-verify them on
   current HEAD and deliver that as `config-latest.patch` straight away; keep going without waiting for it to land. They have not been through `land check`.
2. **Text order and link ownership.** Mostly nw4r. Reorder definitions to retail order, and move inline/weak symbols to the TU
   where retail emits them. A new missing link symbol usually means our object references or omits something retail has elsewhere.
3. **Data and extab.** Rebuild real typed tables, vtables, RTTI and string pools in definition order. Extab differences usually mean a
   missing or extra destructor, or a wrong `throw()`/inline choice.

`docs/handoff/RESIDUAL_UNIT_PROMPTS.md` has older notes on some of these units. Its commands still help, but its unit lists are stale.

## Ready: flip only (31)

### kyoshin (16 units)

- `kyoshin/realtimeevt/CREvtModelMap` — 4,272 bytes of code
- `kyoshin/cf/CPcEffect07` — 3,220 bytes of code
- `kyoshin/cf/CfResTboxImpl` — 1,188 bytes of code
- `kyoshin/cf/CfGimmickWarp` **[HELD]** — 7,016 bytes of code
- `kyoshin/makecrystal/CMCCrystalList` — 5,632 bytes of code
- `kyoshin/CSysWin` — 4,444 bytes of code
- `kyoshin/CPresentWin` — 4,892 bytes of code
- `kyoshin/CArtsInfo` — 26,652 bytes of code
- `kyoshin/menu/CMenuMapSelectSC` — 4,308 bytes of code
- `kyoshin/CSysWinScenarioLog` — 2,520 bytes of code
- `kyoshin/code_8028130C` — 9,344 bytes of code
- `kyoshin/cf/chain/CChainCombo` — 552 bytes of code
- `kyoshin/cf/voice/cvsys/CVS_THREAD_BUF` — 2,536 bytes of code
- `kyoshin/CTutorialList` — 6,240 bytes of code
- `kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN` — 3,444 bytes of code
- `kyoshin/help/CHelp_LearnArts` — 340 bytes of code

### monolib (5 units)

- `monolib/src/lod/code_8046859C` — 1,464 bytes of code
- `monolib/src/lod/code_80468B54` — 1,464 bytes of code
- `monolib/src/scn/CScnItemCameraNw4r` — 488 bytes of code
- `monolib/src/scn/CScnItemAnim` — 744 bytes of code
- `monolib/src/coli/code_804A6C60` — 3,096 bytes of code

### libraries (CriWare, RVL_SDK, nw4r) (10 units)

- `nw4r/src/g3d/res/g3d_restev` — 2,188 bytes of code
- `nw4r/src/g3d/g3d_anmscn` — 5,484 bytes of code
- `nw4r/src/g3d/g3d_scnmdlexpand` — 2,480 bytes of code
- `nw4r/src/snd/snd_AxVoice` — 11,456 bytes of code
- `nw4r/src/snd/snd_BasicPlayer` — 1,012 bytes of code
- `nw4r/src/snd/snd_MmlSeqTrack` — 168 bytes of code
- `nw4r/src/snd/snd_SeqSound` — 1,864 bytes of code
- `nw4r/src/snd/snd_StrmSound` — 1,936 bytes of code
- `nw4r/src/snd/snd_Voice` — 11,020 bytes of code
- `nw4r/src/snd/snd_WaveSound` — 864 bytes of code

## Blocked (55)

An `extab` blocker is listed under data.

### kyoshin (29 units)

- `kyoshin/CTaskGameEff` — data: extab
- `kyoshin/CTimeLightGrp` — data: .rodata
- `kyoshin/plugin/pluginCam` — data: .sdata
- `kyoshin/cf/object/CfObjectEff` — data: .rodata extab
- `kyoshin/CSystemWindow` — data: extab
- `kyoshin/menu/CMenuLandTelop` — data: extab
- `kyoshin/cf/CCharEffect` — data: .rodata .sbss
- `kyoshin/realtimeevt/CREvtModelPc` — data: .data
- `kyoshin/plugin/pluginBtl` — data: .rodata
- `kyoshin/menu/CMenuPTGauge` — data: .rodata
- `kyoshin/menu/CMenuBattleMode` — data: .rodata .sbss
- `kyoshin/menu/CMenuItemExchange` — data: .rodata
- `kyoshin/cf/CfPadTask` — data: .data .rodata .sdata
- `kyoshin/CTitleAHelp` — data: .data
- `kyoshin/CModelDisp` — data: extab
- `kyoshin/makecrystal/CMCCrystalSupport` — data: .rodata
- `kyoshin/menu/CMenuArtsSet` — data: .data
- `kyoshin/menu/CMenuKizunagram` — data: .data
- `kyoshin/menu/CMenuPlayAward` — data: .rodata .sdata2
- `kyoshin/CSysWinBuff` — text order: 2 out of place
- `kyoshin/cf/CfAward` — data: .data .rodata .sdata extab
- `kyoshin/COption` — data: .data
- `kyoshin/cf/voice/cvsys/CVS_THREAD` — data: .data
- `kyoshin/menu/CMenuTutorialList` — data: .sdata2
- `kyoshin/CErrMes` — text order: 1 out of place
- `kyoshin/menu/CMenuGameClear` — data: .sbss
- `kyoshin/CTitle` — data: extab
- `kyoshin/help/CHelp_LandMark` — link: `__vt__Q22cf10IFlagEvent`
- `kyoshin/code_802B8A3C` — data: .data

### monolib (7 units)

- `monolib/src/device/CDeviceFileJobReadDvd` — link: `@stringBase0_80522D68`
- `monolib/src/scn/CScnItemLight` — data: .rodata .sdata
- `monolib/src/scn/CScn` — data: extab
- `monolib/src/scn/CScnEffectActNw4r` — data: .sdata
- `monolib/src/effect/code_804DB938` — data: .sdata2
- `monolib/src/core/CArcItem` — data: .rodata
- `monolib/src/scn/CMdlAnmUV` — data: .sdata

### libraries (CriWare, RVL_SDK, nw4r) (19 units)

- `nw4r/src/db/db_assert` — data: .data .bss
- `nw4r/src/g3d/g3d_anmclr` — text order: 3 out of place
- `nw4r/src/g3d/g3d_anmtexpat` — link: `__vt__Q34nw4r3g3d6AnmObj`
- `nw4r/src/g3d/g3d_anmtexsrt` — text order: 1 out of place
- `nw4r/src/g3d/g3d_anmchr` — text order: 6 out of place
- `nw4r/src/g3d/g3d_state` — data: .bss
- `nw4r/src/g3d/g3d_scnroot` — text order: 7 out of place
- `nw4r/src/g3d/g3d_scnmdl` — text order: 11 out of place
- `nw4r/src/g3d/g3d_scnproc` — text order: 1 out of place
- `nw4r/src/lyt/lyt_textBox` — text order: 5 out of place
- `nw4r/src/lyt/lyt_material` — text order: 34 out of place; link: `lbl_eu_80669DA0`
- `nw4r/src/math/math_types` — text order: 2 out of place
- `nw4r/src/snd/snd_AxManager` — link: `sBiquadCoefProviderTable`
- `nw4r/src/snd/snd_BasicSound` — text order: 1 out of place
- `nw4r/src/snd/snd_Lfo` — data: .sdata2
- `nw4r/src/snd/snd_MemorySoundArchive` — link: `Seek__Q34nw4r2ut10FileStreamFlUl`
- `nw4r/src/snd/snd_MidiSeqPlayer` — text order: 1 out of place
- `nw4r/src/snd/snd_SoundArchivePlayer` — link: `LoadGroup__Q44nw4r3snd6detail18SoundArchiveLoaderFUlPQ34nw4r3snd22SoundMemoryAllocatablePPvUl`, `__ct__Q44nw4r3snd6detail18SoundArchiveLoaderFRCQ34nw4r3snd12SoundArchive`, `__dt__Q44nw4r3snd6detail18SoundArchiveLoaderFv`
- `nw4r/src/ut/ut_ArchiveFontBase` — text order: 7 out of place
