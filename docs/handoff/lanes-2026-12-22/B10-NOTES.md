# b10-monolib2 notes

## HEADER-REQUEST: ml::FixStr::rfind / CPathUtil::removeExt (HEADER-REQUEST-rfind-removeExt.patch, NOT numbered)
Touches FixStr.hpp, CPathUtil.hpp (shared) and kyoshin/cf/CfScript.cpp (other worker's area), so it is left to the lander.
- rfind: same single return, but the walk's end is a named local (`const char* end = mString + pos`), locals in source order.
- removeExt becomes `template <size_t N>`; CfScript::LoadScript calls it (it had open-coded it for FixStr<128>).
- CfScript 39/40 -> 40/40 (LoadScript 99.84 -> 100). `sExtensionSeparator` was really removeExt's "." literal: with the hand
  array deleted, .sdata goes MISMATCH -> MATCH. Only extab of getInstance (hand singleton) is left in that unit.
- Whole-tree all_source rebuild: only 4 objects change section bytes: CfScript, CTaskCulling (reloadOccFrustums 98.43 -> 98.69),
  CTaskREvtSequence (EvtSeqXorSeqBuffer 99.76 -> 99.58), CREvtModelObj (stepLoad 94.35 -> 94.28). No matched function lost.
  CPackItem::update (CWorkSystemPack, Matching) uses the same inline and stays exact, which is the independent check.
- Leads with this header (measured): CfRes_stripExtension as `return CPathUtil::removeExt(dest)` with a bool removeExt: 18 -> 9 reg swaps;
  Tok_ParseFile (code_800AA008) through removeExt: 19 -> 10. Declaring `end` before `p` makes stripExtension exact but breaks LoadScript.

## CPathUtil - NOT FINISHED (first attempt, superseded: see "CPathUtil, second round" near the end)
Two residuals. (a) Retail keeps `bne body; b end` after the empty check in the inlined copy (0x1A8); ours folds to `beq end` (0x1A4).
Ruled out: early return, nested if, size()/mLength, bool/int/ref/pointer returns, pos/length OR guards, five outer inline helpers, ctor-assign.
docs/MWCC_PATTERNS.md:5391 has an earlier negative (~35 probes). (b) Register order; best is 8 swaps (`end` declared before `p` + nested helper).
CPathUtil.new.cpp here = more faithful rewrite (rfind(".") + copy), not applied: it scores lower.

## math_arithmetic - NOT FINISHED (FExp, 8 pure register swaps; tree left at HEAD)
~70 variants: temp names, add order, expx/result forms, table pointer/ref, decl order. Only `ExpSample* t = sExpTbl` moves the table to r5,
and it breaks scheduling (6 structural). Agrees with docs/MWCC_PATTERNS.md:5657.

## lyt_window - NOT FINISHED (DrawFrame, 119 pure register swaps; tree left at HEAD)
Retail colours the flipInfos base late (r21); ours first (r31). ~27 variants, no gain: TexCoord type, bool forms, const, inline/static,
decl order, texSize forms, rInfo by pointer, int/u8 indices. Data, extab and size already match.

## Gates not run on the rfind/removeExt header request
Only a whole-tree build and object section compare were done. text-order, link, extab and jump-table gates were NOT run on it.

## 004 CScnItemPool - READY TO PROMOTE (43/44 -> 44/44, extab MISMATCH -> MATCH, data MATCH, size PASS)
The ~16 hand helpers are now the real reslist / iterator / std::find members, called from code written with iterators, in retail text order.
Retail emits each member right after its first caller, which is exactly what our object now does. initNodeArray = `reslist::reserve`.
The `-inline noauto` flag is not needed any more: `#pragma dont_inline on` over the TU gives 44/44 without it
(noauto without the pragma 11/44; `-inline off` without it 33/44), so configure.py drops the flag.
Gates after a full build: text-order 880 audited / 8 out of order (baseline 8) OK; extab 880 audited, 0 mismatches; link OK (same as baseline);
jump-table 163 audited, 0 wrong.
Renames (`rename_syms.py`, all three regions + targets): renames-CScnItemPool.txt (16 pairs). In config-latest.patch; targets.json is NOT in any
patch, so run rename_syms.py (or apply the pairs to targets.json) when landing.
HEADER-REQUEST (optional, not needed for the promotion): `CScnItemPool_getItemKind` and `CScnItemPool_resolveScene` are really inline accessors
of CScnItem (mType) and CScn (mRoot). They need CScnItem.hpp / CScn.hpp and CScnVirtualLight.cpp.

## 005 CDeviceFont - NOT PROMOTABLE (23/25 -> 24/25 + wkRender code-exact; extab MISMATCH -> MATCH; size FAIL -> PASS; .sdata2 MISMATCH)
005 REQUIRES HEADER-REQUEST-getFontInfo.patch.
- wkUpdate: exact with reslist iterators, `erase`, and `DECL_WORKTHREAD_CREATE(CDeviceFontLoader)` (only the loader and CDeviceFont include it).
- wkRender: code-exact (0 structural, 0 swaps). Fixes: plain int->float conversions instead of (f64) casts; the text pointer
  `spDeviceFontSharedText` is tested, not `spDeviceFont`; the clamp is 1.0 - fade and [0.3, 1.0] (ours had 0.4); r/g/b converted separately.
- Remaining blocker: .sdata2 order. Retail starts with the signed then the unsigned int->float double, then 1.0f, then wkRender's own literals.
  MWCC puts a conversion double after the literals of the first function that converts, so an earlier, dead-stripped function of this TU used
  both conversions. JP has an extra 0x11C function there (func_80452A5C, between queueLineMode and getFontSlotData), but its name is not attested
  and the JP DOL is not available, so I did not invent it. `f32 fade = 1.0f;` up front would place 1.0f, but not the doubles; not applied.
  Tried for the doubles: fade in a static helper and a static inline helper (no change).

### HEADER-REQUEST-getFontInfo.patch (CDeviceFont.hpp + 60 files): `getFontInfo(u32 fontId)` has ONE parameter
Evidence: wkRender, CException and CDeviceFontLayer never set r4. In the layout callers r4 = mLayout is only left over from the
`mLayout->GetRootPane()` load (`lwz r4,mLayout; li r3,1; lwz rN,0x10(r4); bl getFontInfo`).
Rename getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout=getFontInfo__11CDeviceFontFUl (us) and
func_80452C10__11CDeviceFontFv=getFontInfo__11CDeviceFontFUl (eu, jp). These lines are in config-latest.patch; drop them if the request is refused.
Whole-tree build + object compare against HEAD: 6 units change besides 004/005. Functions gained: CKizunaTalkList 32->33/35 (OnFileEvent),
CPcKizunagram 33->34/35 (OnFileEvent), CCollepedia 72->73/80 (setupDetPg). CItemBoxGrid, CTalkWindow and CMenuKizunaTalk change only functions that
did not match before (byte score up in all three; CTalkWindow::Init now has retail's size). CCollepedia OnFileEvent moves 93.72 -> 93.69.
No matched function lost. The CException, CDeviceFontLayer, CMenuBattleCommu, CMenuVision and CMenuUpdate externs were only renamed.

## config-latest.patch (OLD description, superseded by "Landing order" at the end)
Incremental: it holds only changes made AFTER 004-CScnItemPool (base = HEAD + the 16 pool renames + the CScnItemPool configure line).
Its new hunks are the getFontInfo rename (belongs to HEADER-REQUEST-getFontInfo), the CVec3/CCol4 names, the scene accessors, and the
CScnVirtualLight `Matching` line (belong to 006). Between 005 and this note the file briefly held the pool hunks plus getFontInfo.

## 006 CScnVirtualLight - NOT READY: matches, but fails the faithful gate (everything is in held-006/)
Update: the promotion needs the CVec3/CCol4 rename, and that rename puts mangled extern "C" names into units that call these members as free functions.
`run.py faithful` then FAILS in 8 units, each by its count of distinct mangled names: CActParamAnim 9->12, CTaskEnvironment 15->16, CfCam 0->3,
CModelDispMakeCrystal 45->46, CModelDispEquip 26->27, code_804CC2B8 41->42, CCol4 0->1, CMdlDynamics 0->3.
The real fix is to make those callers use ml::CVec3 / ml::CCol4 members; much of it is in kyoshin/cf (another lane). Until then hold 006, its two header
requests, config-006.patch and renames-006-held.txt together. They apply on top of the delivery (replayed, reproduces the tested state).
Paths below that say 004/005/config-latest order are superseded by this. Original notes, match result unchanged:
### 006 original: conditional on two header requests (87/89 -> 89/89, extab MISMATCH -> MATCH, data MATCH, size PASS)
Order: 004, HEADER-REQUEST-scn-accessors.patch, 006, then HEADER-REQUEST-vec3-names.sh, then the config-latest hunks.
(I replayed 004 + getFontInfo + 005 + accessors + 006 + script on a clean HEAD export; src/ and libs/ came out identical to this worktree.)
- initLights / initLights2: the "writeVec3f" / "scaleVec3f" pointers are real `ml::CVec3(x,y,z)` and `CVec3 * f` temporaries. All stack slots then fall in place.
- blendStep: "scnVlCol4Add" is `CCol4::operator+=` (0x44, emitted right after its only caller).
- ctor extab: retail's cleanup range starts after `getBaseHandle()`, not after the scene-root call, so the compiler saw that callee's body.
  Therefore "CScnItemPool_resolveScene" is an inline CScn accessor (weak copy kept in CScnItemPool.o). Making it `CScn::getRoot()` fixes the record.
- scnVlGetOff10C / func_80493C10 were defined in the wrong order for text-order; swapped.
Renames: writeVec3f=__ct__Q22ml5CVec3Ffff scaleVec3f=__ml__Q22ml5CVec3CFf noopAnimVec3=__ct__Q22ml5CVec3Fv
copyCol4__FPQ22ml5CCol4PCQ22ml5CCol4=__as__Q22ml5CCol4FRCQ22ml5CCol4 (eu/jp: func_800586E8) scnVlCol4Add__FPQ22ml5CCol4PCQ22ml5CCol4=__apl__Q22ml5CCol4FRCQ22ml5CCol4
CScnItemPool_getItemKind__FP8CScnItem=getType__8CScnItemCFv CScnItemPool_resolveScene__FP4CScn=getRoot__4CScnFv
Names getRoot/getType are descriptive guesses; that they are inline members is the evidence above.
HEADER-REQUEST-vec3-names.sh is a pure token rename over src/ and libs/, INCLUDING kyoshin/cf files other workers own (CfCam, CPartsChange,
CTaskEnvironment, CfGameManager), so run it when those lanes are quiet. It leaves the callers on extern "C" declarations with the compiler names
(the smell counter for mangled extern "C" names may rise; faithful gate NOT run). Whole-tree build: no other object's section bytes changed.
006 gates after the text-order fix: text-order 881 / 8 out of order OK. extab, jump-table (163, 0 wrong) and link OK were run on the build just
before that swap (two adjacent 8-byte functions); the unit's hexdiff, data diff and size were re-run after it. See the last section for a final run.

## 007 code_804BF59C - NOT FINISHED (no function gained; updateShape objdiff 91.8 -> 98.5, constructor 99.2 unchanged)
HEADER-REQUEST-007-envlgt-isflag.patch (header + .cpp together; code_804BF59C.hpp is shared).
- updateShape: retail reloads mFlags for each update but not between tests. That is MWCC keeping const and non-const loads apart, so tests go
  through a const accessor. Also `== 0` for flag 0x80 and a named ray start point. Left: `outdoor = flag 1` as neg/or/srwi (ours clrlwi) and the
  register order of the squared length. Ruled out: 5 accessor return types x 10 expression forms x int/bool/u32 outdoor, a flags struct,
  pointer/reference/static testers, if/else forms, CVec3 sub/lenSq/operator- forms.
- constructor: exact (0 swaps) when the LightObj loop sits inside an inline member called by the constructor, because one inline level reverses
  the numbering of the loop temps. No name for such a helper is attested, so I did not add it (rule: no invented single-use helpers).
  11 loop forms without a helper change nothing.

## 008 CETrailLight - READY (4/5 -> 5/5; extab MATCH, data MATCH, size PASS)
Needs HEADER-REQUEST-008-CETrailLight-const. The parameter pointer is const; constness changes MWCC's load order. EU name TrailLight_Drive renamed too.

## 009 code_8049431C - READY (5/5; extab MATCH, data MATCH, size PASS)
Needs HEADER-REQUEST-009-copyRect-const (copyRect takes `const ml::CRect*`). Definitions reordered to blitViewRect, blitRect, copyRect (extab/text order).

## 010 CScnBloomBase 4/4, CScnBloomView 6/6, CScnBloom 5/5 - READY (each: extab MATCH, data MATCH, size PASS)
Needs HEADER-REQUEST-010-extractBright-const. These change behaviour to what retail does:
snapCursor before allocBuffer and restoreCursor at the end; setAlphaBlend(1,0); rect2.set(x,y,tileW,tileH); extractBright had colour and UV arguments
swapped, lacked a blitRect, and set up GX outside the branches.

## 011 CScnItemId - READY (7/7; extab MATCH, data MATCH, size PASS)
Needs HEADER-REQUEST-011-getNoPathExtName-by-value (8 files, touches kyoshin/cf CMcaFile and CfScript, plus CWorkSystemPack).
getNoPathExtName returns FixStr<64> by value: callers in retail never construct the buffer first. CfScriptNameBuffer is gone.
FixStr::copy was used only by the (str,pos,length) constructor and is folded into it. getResData is declared before getName (weak inline virtuals come
out in reverse declaration order). Checked: CfScript 40/40 (extab mismatch is the baselined one), CMcaFile 3/3.
CWorkSystemPack: 36/37 when last run by hexdiff; `update` was byte-exact and the only drift was the removeExt<32> string symbol name,
which main has since renamed. Not re-run by hexdiff since.

## 012 CToken - READY (7/7, matchKeyWords 0x9A0 written from scratch; extab MATCH, data MATCH, size PASS)
Needs HEADER-REQUEST-012-token-types and `-inline noauto` (findTokenName is auto-inlinable but retail calls it).
- "strtod" at 0x802C66AC is atof: one argument, end pointer never read, CToken is its only caller.
- Case labels come from the retail jump table: 1,2,3,4,6..10; 0 and 5 fall to default.
- matchKeyWords takes a non-const format pointer; that made CScriptCodeEntry::key, registerCmd and sCamSetCmdKey `char*`.
- GUESSES: the ETokenType names and the inline name getFormatWord (retail shows an inlined bool helper, its name is not attested).
- CScriptCode 9/9, strtold 2/2. CScnCameraMan stays 11/17 with identical .rodata/.sdata.

## CPathUtil, second round - NOT FINISHED (3/4; getNoPathExtName 0 structural differences, size 0x1A8 correct, extab MATCH, 18 register swaps)
By-value return plus an early return in the inlined constructor gives retail's `bne; b end`. About 260 rfind/declaration variants tried; best 8 swaps
(order p, end, result, strLength), not applied because it alters shared rfind.

## Landing order
1. All HEADER-REQUEST-*.patch in this folder except rfind-removeExt (already landed), then 005, 008-012, then config-latest.patch. Base is main d5339bc0a.
2. targets.json: use renames-latest.txt with rename_syms.py, then re-compact the file. It is not in config-latest.
config-latest.patch holds the renames and the Matching flags of 008-012 only (nothing for 006). 005 and 007 are improvements, not promotions.
Replayed on a clean d5339bc0a export: all 93 files identical to the tested worktree.

## Final gates (exactly this delivery, 006 left out): all OK (gates-delivery.log)
build exit 0; text-order 903 audited, 8 out of order (= baseline); extab OK; jump-table 164, 0 wrong; link missing=3, multiply_defined=0 OK;
complete-unit 903 audited OK; faithful OK (1 improved). No --ratchet used. land check and checkpoint NOT run (lander only).

## Disclosures
- I once ran `run.py data diff` for CScnCameraMan from the MAIN tree by mistake; it can trigger a build. I found no newly built files afterwards.
- A stray empty file ~/.x was created by a mistake early on and deleted by me.
- Dry run of all patches against the main tree's current uncommitted state: all apply except one hunk of HEADER-REQUEST-getFontInfo in CMenuKizunaTalk.cpp (that file changed in main): make its getFontInfo call one-argument by hand. Rerun before landing, that tree is moving.
