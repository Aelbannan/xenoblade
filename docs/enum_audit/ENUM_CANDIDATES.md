# Enum candidate audit

Generated from `tools/coop/enum_scan` (analysis directory: `/tmp/xb/enum_scan_km/analysis`; full `candidates.json` / `domains.json` live there). Paths are repo-relative.

## Summary

- TUs scanned: 516; entities: 43082
- Report filter: `src/kyoshin/, include/kyoshin/`
- Candidate rows in scope: 32411
- Buckets: `{"bitflags": 1276, "bool_candidate": 1938, "no_values": 12495, "nominal": 1778, "not_candidate": 10577, "packed_bitfield": 200, "skip": 4147}`
- Actionable candidates: 3054; actions: `{"EXISTING_ENUM_REUSE": 43, "MODE_A_CONSTANTS_ONLY": 2731, "MODE_B1_ENUM_TYPE_32BIT": 280}`
- Equivalence components in scope: 2799; constant clusters in scope: 6; full-analysis components: 3782; hubs excluded: 64
- Ledger: `tools/coop/enum_decisions.json` (rejected 0; annotated 0)

## Actionability rules

- `MODE_A_CONSTANTS_ONLY`: keep storage/parameter type; introduce named enum/constants and replace literals. Mandatory for function parameters (MWCC mangled signature lock), narrow `u8`/`s8`/`u16`/`s16` fields under `-enum int`, and bitmask fields (C++98 does not allow `enum |= enum` without casts).
- `MODE_B1_ENUM_TYPE_32BIT`: 4-byte field/local/return type can become `enum` (return types are not mangled). Verify signedness/codegen with hexdiff.
- `MODE_B2_NARROW_ENUM_TYPE`: opt-in only for narrow fields using `#pragma enumsalwaysint off` ... `reset` with consistent header pragmas and hexdiff proof.
- `EXISTING_ENUM_REUSE`: candidate already compares/assigns against an existing enum or shares a value-flow component with one.

## Tier totals

| Tier | Count |
|---|---:|
| T1 | 561 |
| T2 | 818 |
| T3 | 1675 |

## T1 nominal (434)

| Tier | Score | Action | Kind | Name | Type | Values | Ops / reuse | File:line | TUs |
|---|---:|---|---|---|---|---|---|---|---:|
| T1 | 202.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CBattleStateEntry::unk0C` | u16 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+177) | assign:151, bitand:1, bitor:1, call_arg:85, eq:14, init:1, ne:14, shift:1, switch:20, switch_case:260 | src/kyoshin/cf/object/CBattleState.hpp:45 | 14 |
| T1 | 176.0 | MODE_A_CONSTANTS_ONLY | field | `CSaveLoad::mState` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+3) | assign:25, le:1, ne:10, switch:1, switch_case:13 | src/kyoshin/CSaveLoad.hpp:168 | 1 |
| T1 | 175.0 | MODE_B1_ENUM_TYPE_32BIT | return | `HpVoice_MapSubState::return` | int | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+2) | eq:9, ne:3, return:6, switch:4, switch_case:31 | src/kyoshin/cf/voice/cvsys/CVS_THREAD_HP.cpp:218 | 9 |
| T1 | 174.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMCCrystalBox::state` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+5) | assign:23, eq:2, ne:7, switch:1, switch_case:15 | src/kyoshin/makecrystal/CMCCrystalBox.hpp:187 | 1 |
| T1 | 174.0 | MODE_A_CONSTANTS_ONLY | field | `CtrlActFlags::mKind` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | call_arg:12, eq:2, ne:3, switch:2, switch_case:15 | src/kyoshin/cf/CtrlAct.hpp:52 | 1 |
| T1 | 170.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattleDamage::mDamageType` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | assign:1, call_arg:5, eq:7, switch:2, switch_case:14 | src/kyoshin/menu/CMenuBattleDamage.hpp:73 | 1 |
| T1 | 168.0 | MODE_A_CONSTANTS_ONLY | field | `CCollepedia::field_49` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+7) | assign:23, eq:7, ne:8, switch:2, switch_case:18 | src/kyoshin/CCollepedia.hpp:145 | 1 |
| T1 | 168.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CItemBoxGrid::field_58` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+17) | assign:50, ne:10, switch:1, switch_case:19 | src/kyoshin/CItemBoxGrid.hpp:360 | 1 |
| T1 | 168.0 | MODE_A_CONSTANTS_ONLY | field | `COption::mState` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | assign:13, eq:16, switch:1, switch_case:8 | src/kyoshin/COption.hpp:81 | 1 |
| T1 | 168.0 | MODE_A_CONSTANTS_ONLY | field | `UI::CPassiveSkillLine::field_E8` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+7) | assign:24, eq:21, ge:1, le:2, ne:2, switch:1, switch_case:14 | src/kyoshin/CPassiveSkill.hpp:187 | 1 |
| T1 | 166.0 | MODE_A_CONSTANTS_ONLY | field | `CEquipItemBox::unk_36c[@?]` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | call_arg:7, eq:4, ne:1, switch:1, switch_case:14 | src/kyoshin/CEquipItemBox.hpp:261 | 1 |
| T1 | 162.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxLine::tabEntries[@?]` | u8 | 0, 2, 3, 4, 5, 6, 7, 8, 10, 11, ...(+1) | assign:2, call_arg:16, eq:2, ne:1, switch:1, switch_case:10 | src/kyoshin/CItemBoxLine.hpp:157 | 1 |
| T1 | 162.0 | MODE_A_CONSTANTS_ONLY | field | `CItemWord::mKind` | u32 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 13 | call_arg:2, eq:4, ne:2, switch:2, switch_case:12 | include/kyoshin/cf/CItem.hpp:149 | 64 |
| T1 | 162.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionEntry::b9` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+74) | arith:7, assign:16, call_arg:3, eq:31, ge:1, gt:1, le:15, ne:1, switch:2, switch_case:105 | src/kyoshin/cf/object/CAIActionSlot.hpp:32 | 129 |
| T1 | 158.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CArtsInfo::field_0x44` | int | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+3) | assign:16, ne:5, switch:1, switch_case:13 | src/kyoshin/CArtsInfo.hpp:149 | 1 |
| T1 | 157.0 | MODE_A_CONSTANTS_ONLY | field | `CMCCrystalList::mStateIdx` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | assign:13, eq:5, ge:3, switch:1, switch_case:9 | src/kyoshin/makecrystal/CMCCrystalList.hpp:55 | 1 |
| T1 | 154.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CItemBoxLine::field50` | int | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+2) | assign:18, ge:4, lt:2, ne:3, switch:1, switch_case:12 | src/kyoshin/CItemBoxLine.hpp:153 | 1 |
| T1 | 153.0 | MODE_A_CONSTANTS_ONLY | field | `TagParam::field_00` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | assign:1, call_arg:7, eq:2, ne:1, switch:1, switch_case:9 | src/kyoshin/CTagProcessorBase.hpp:14 | 3 |
| T1 | 153.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObject::unk8C_3` | u16 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+54) | arith:2, assign:2, bitand:2, eq:59, ge:3, gt:1, init:1, le:1, ne:12, switch:1, switch_case:50 | src/kyoshin/cf/object/CfObject.hpp:321 | 210 |
| T1 | 152.0 | MODE_A_CONSTANTS_ONLY | field | `CPartyStateWin::field_6BE4` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+11) | assign:45, eq:1, lt:1, ne:1, switch:1, switch_case:21 | src/kyoshin/CPartyStateWin.hpp:157 | 1 |
| T1 | 152.0 | MODE_A_CONSTANTS_ONLY | param | `spawnMaskedObject::param1` | u32 | 2, 4, 5, 8, 0x20, 0x80, 0x100, 0x200, 0x4000, 0x8000, ...(+3) | assign:2, bitor:1, call_arg:6, eq:1, switch:1, switch_case:10 | src/kyoshin/code_800B06A4.cpp:3591 | 3 |
| T1 | 151.5 | MODE_A_CONSTANTS_ONLY | field | `CUICfSwapSlot::field_0` | u8 | 0, 1, 2, 3, 4, 5, 6, 7 | assign:8, eq:7, ne:2, switch:1, switch_case:7 | src/kyoshin/CUICfManager.hpp:160 | 37 |
| T1 | 151.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMCCrystalInfo::mState` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | assign:13, eq:5, switch:1, switch_case:7 | src/kyoshin/makecrystal/CMCCrystalInfo.hpp:85 | 1 |
| T1 | 150.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuVisionEntry::mState` | int | 0, 1, 2, 3, 4, 5 | assign:11, eq:11, ne:1, switch:1, switch_case:5 | src/kyoshin/menu/CMenuVision.hpp:43 | 1 |
| T1 | 149.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionEntry::b2` | u8 | 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, ...(+5) | assign:19, eq:7, ne:1, switch:1, switch_case:8 | src/kyoshin/cf/object/CAIActionSlot.hpp:25 | 129 |
| T1 | 148.0 | MODE_A_CONSTANTS_ONLY | param | `NandResolveOp::param1` | u32 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, ...(+7) | eq:6, switch:1, switch_case:11 | src/kyoshin/cf/CfNandManager.cpp:1122 | 1 |
| T1 | 148.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImplMove::driveTransition::param1` | u32 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+38) | eq:5, ne:1, switch:1, switch_case:47 | src/kyoshin/cfsys/CfObjectImplMove.cpp:1111 | 1 |
| T1 | 147.0 | MODE_A_CONSTANTS_ONLY | field | `CSkipTimer::mField29` | u8 | 0, 1, 2, 3, 4, 5, 6, 7 | assign:11, ne:6, switch:1, switch_case:7 | src/kyoshin/CSkipTimer.hpp:66 | 1 |
| T1 | 146.0 | MODE_A_CONSTANTS_ONLY | field | `CMiniMap::mState` | u8 | 0, 1, 2, 3, 4, 5, 6, 7 | assign:12, eq:3, switch:1, switch_case:6 | src/kyoshin/CMiniMap.hpp:214 | 1 |
| T1 | 145.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuArtsSelect::unk298` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | assign:16, ge:5, gt:2, ne:3, switch:1, switch_case:9 | src/kyoshin/menu/CMenuArtsSelect.hpp:130 | 1 |
| T1 | 144.0 | MODE_A_CONSTANTS_ONLY | field | `CEquipChange::field_48` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | assign:13, eq:2, switch:1, switch_case:8 | src/kyoshin/CEquipChange.hpp:95 | 1 |
| T1 | 143.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMainMenu::field_0xE0` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | assign:19, eq:2, switch:1, switch_case:9 | src/kyoshin/CMainMenu.hpp:86 | 1 |
| T1 | 142.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAttackParam::unk5E` | u16 | 0, 1, 2, 3, 4, 5, 6, 7 | assign:2, eq:7, ne:1, switch:1, switch_case:7 | src/kyoshin/cf/CArtsSet.hpp:42 | 6 |
| T1 | 140.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuArtsSelect::unk328` | s32 | 0, 1, 2, 3, 4, 7 | assign:22, eq:27, ne:1, switch:2, switch_case:10 | src/kyoshin/menu/CMenuArtsSelect.hpp:145 | 1 |
| T1 | 139.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CArtsList::field_0x2C` | s32 | 0, 1, 2, 3, 4, 5, 6 | assign:8, eq:1, ne:6, switch:1, switch_case:5 | src/kyoshin/menu/CMenuArtsSet.hpp:512 | 1 |
| T1 | 139.5 | MODE_A_CONSTANTS_ONLY | field | `CMCEffCrystal::unk4` | u8 | 0, 1, 2, 3, 4, 5, 6 | assign:10, eq:7, switch:1, switch_case:5 | src/kyoshin/makecrystal/CMCEffStart.hpp:161 | 1 |
| T1 | 139.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CVision::routeVisionSlotFx::param1` | int | 0, 1, 2, 3, 4, 5 | arith:2, call_arg:5, lt:3, ne:4, switch:2, switch_case:8 | src/kyoshin/cf/CVision.cpp:1441 | 2 |
| T1 | 138.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxGrid::field_62[@?]` | u8 | 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+3) | eq:6, ne:1, switch:1, switch_case:12 | src/kyoshin/CItemBoxGrid.hpp:364 | 1 |
| T1 | 138.0 | MODE_A_CONSTANTS_ONLY | field | `CMapSel::mState` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, eq:2, ne:2, switch:1, switch_case:5 | src/kyoshin/CMapSel.hpp:58 | 1 |
| T1 | 138.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjEnumList::field_3034` | u32 | 0, 0x10, 0x20, 0x100, 0x130, 0x200, 0x220, 0x300, 0x328, 0x408, ...(+14) | assign:6, call_arg:96, eq:1, switch:1, switch_case:5 | src/kyoshin/cf/CfObjectEnumList.hpp:41 | 1 |
| T1 | 137.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuBattleCommu::mField90` | s32 | 0, 1, 2, 3, 4, 5, 6 | assign:10, eq:2, ne:1, switch:1, switch_case:7 | src/kyoshin/menu/CMenuBattleCommu.hpp:120 | 1 |
| T1 | 137.0 | MODE_A_CONSTANTS_ONLY | field | `BdatValue::b` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+7) | arith:6, assign:2, bitand:2, bitor:3, eq:11, init:1, ne:1, switch:1, switch_case:11 | src/kyoshin/plugin/ocBdat.hpp:15 | 268 |
| T1 | 137.0 | MODE_A_CONSTANTS_ONLY | param | `CItem_kindPtr::param0` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | call_arg:84, switch:1, switch_case:14 | src/kyoshin/cf/CItem.cpp:1267 | 10 |
| T1 | 136.5 | MODE_A_CONSTANTS_ONLY | field | `CEquipChange::field_98` | s8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | arith:6, assign:36, eq:7, gt:1, lt:1, switch:3, switch_case:36 | src/kyoshin/CEquipChange.hpp:101 | 1 |
| T1 | 136.0 | MODE_A_CONSTANTS_ONLY | field | `CfMoveReqParam::field_A` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+14) | eq:4, ne:2, switch:1, switch_case:21 | src/kyoshin/cf/IActParamEvent.hpp:13 | 4 |
| T1 | 135.0 | MODE_A_CONSTANTS_ONLY | field | `CEquipItemBox::unk_41` | u8 | 0, 1, 2, 3, 4, 5 | assign:11, eq:1, ne:7, switch:1, switch_case:4 | src/kyoshin/CEquipItemBox.hpp:242 | 1 |
| T1 | 134.0 | MODE_A_CONSTANTS_ONLY | field | `CNumSelect::mState` | u8 | 0, 1, 2, 3, 4, 5 | assign:9, eq:2, switch:1, switch_case:5 | src/kyoshin/CNumSelect.hpp:58 | 1 |
| T1 | 134.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionEntry::b3` | u8 | 0, 1, 2, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, ...(+143) | eq:3, ne:1, switch:2, switch_case:157 | src/kyoshin/cf/object/CAIActionSlot.hpp:26 | 129 |
| T1 | 133.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CPcSelectCursor01::mState` | s32 | 0, 1, 2, 3, 4 | assign:8, ne:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuBattlePlayerState.hpp:196 | 2 |
| T1 | 132.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxGridFull::field_2802` | u8 | 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+3) | arith:1, assign:1, eq:4, ne:2, switch:2, switch_case:24 | src/kyoshin/CItemBoxGrid.hpp:261 | 1 |
| T1 | 132.0 | MODE_A_CONSTANTS_ONLY | field | `CKizunagram::field39` | u8 | 0, 1, 2, 3, 4, 5, 6 | assign:8, eq:3, ne:1, switch:1, switch_case:5 | src/kyoshin/CKizunagram.hpp:172 | 1 |
| T1 | 132.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionEntry::b1` | u8 | 1, 2, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, ...(+123) | eq:3, switch:2, switch_case:138 | src/kyoshin/cf/object/CAIActionSlot.hpp:24 | 129 |
| T1 | 131.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `Bdat_WriteVmArg_B800::param2` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | ne:2, switch:1, switch_case:9 -> PadInputFlags | src/kyoshin/plugin/ocBdat.cpp:545 | 1 |
| T1 | 131.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CItemBoxInfo2::mState` | s32 | 0, 1, 2, 3, 4, 5 | assign:7, eq:1, ne:1, switch:1, switch_case:4 | src/kyoshin/CItemBoxInfo.hpp:300 | 1 |
| T1 | 131.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CItemBoxInfo::mState` | s32 | 0, 1, 2, 3, 4, 5 | assign:7, eq:1, ne:1, switch:1, switch_case:4 | src/kyoshin/CItemBoxInfo.hpp:206 | 1 |
| T1 | 131.0 | MODE_A_CONSTANTS_ONLY | field | `CKizunaTalkList::mState85` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, eq:2, switch:1, switch_case:4 | src/kyoshin/CKizunaTalkList.hpp:113 | 1 |
| T1 | 131.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuGetItemMulti::mMoveState` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+2) | assign:29, switch:1, switch_case:12 | src/kyoshin/menu/CMenuGetItemMulti.hpp:108 | 1 |
| T1 | 131.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuMapSelect::mState` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+2) | assign:18, ge:1, switch:1, switch_case:12 | src/kyoshin/menu/CMenuMapSelect.hpp:39 | 1 |
| T1 | 131.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CPartyState::mPanelState` | s32 | 0, 1, 2, 3, 4, 5 | assign:7, eq:1, ne:1, switch:1, switch_case:4 | src/kyoshin/CPartyState.hpp:44 | 1 |
| T1 | 131.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CQstLogInfo::mState` | s32 | 0, 1, 2, 3, 4, 5 | assign:7, eq:2, switch:1, switch_case:4 | src/kyoshin/CQstLogInfo.hpp:88 | 1 |
| T1 | 131.0 | MODE_A_CONSTANTS_ONLY | field | `CSortMenu::mState` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, ne:2, switch:1, switch_case:4 | src/kyoshin/CSortMenu.hpp:36 | 1 |
| T1 | 131.0 | MODE_A_CONSTANTS_ONLY | field | `CTutorialList::mState175` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, eq:1, ne:1, switch:1, switch_case:4 | src/kyoshin/CTutorialList.hpp:90 | 1 |
| T1 | 131.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectPoint::mFlag91` | u8 | 0, 6, 9, 10, 11, 12, 14, 15 | assign:1, call_arg:1, eq:4, ne:2, switch:3, switch_case:14 | include/kyoshin/cf/object/CfObjectPoint.hpp:48 | 28 |
| T1 | 130.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAttackParam::unk67` | u8 | 0, 1, 2, 3, 5, 6, 7, 8, 9, 10, ...(+3) | assign:1, eq:1, ne:2, switch:2, switch_case:17 | src/kyoshin/cf/CArtsSet.hpp:46 | 3 |
| T1 | 130.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CChain::CChainHeadFields::field_2` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+17) | arith:2, assign:28, ge:1, incdec:11, le:9, lt:3, ne:7, switch:1, switch_case:27 | src/kyoshin/cf/chain/CChain.hpp:46 | 127 |
| T1 | 129.0 | MODE_A_CONSTANTS_ONLY | field | `CMCGetItemBox::field_4D` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, eq:3, ne:2, switch:1, switch_case:4 | src/kyoshin/makecrystal/CMCGetItemBox.hpp:103 | 1 |
| T1 | 129.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuKizunagram::mState` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | assign:13, ge:1, ne:1, switch:1, switch_case:11 | src/kyoshin/menu/CMenuKizunagram.hpp:59 | 1 |
| T1 | 129.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuQuestLog::mState` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | assign:12, switch:1, switch_case:10 | src/kyoshin/menu/CMenuQuestLog.hpp:41 | 1 |
| T1 | 129.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAttackParam::unk48` | u16 | 0, 9, 0xd5, 0xea, 0xeb, 0xef, 0xf8, 0xfa, 0xff, 0x107, ...(+4) | assign:1, eq:12, ne:6, switch:2, switch_case:9 | src/kyoshin/cf/CArtsSet.hpp:34 | 169 |
| T1 | 128.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuUpdateEntry::mType` | s32 | 0, 1, 2, 3, 4, 5, 6 | assign:1, eq:3, ne:4, switch:2, switch_case:10 | src/kyoshin/menu/CMenuUpdate.hpp:41 | 1 |
| T1 | 128.0 | MODE_A_CONSTANTS_ONLY | field | `ResInfoEntry::field_0x33` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | eq:3, switch:1, switch_case:11 | src/kyoshin/cf/IResInfo.hpp:192 | 1 |
| T1 | 128.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CVisionObjV::field_3F28` | u16 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+41) | eq:2, switch:5, switch_case:99 | src/kyoshin/cf/CVision.hpp:157 | 1 |
| T1 | 127.0 | MODE_A_CONSTANTS_ONLY | param | `CModelDispMakeCrystal::SpawnCrystalItem::param0` | int | 0, 1, 2, 3, 4, 5, 6, 7 | call_arg:11, switch:1, switch_case:8 | src/kyoshin/makecrystal/CModelDispMakeCrystal.cpp:2429 | 1 |
| T1 | 127.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CTitleAHelp::unk2c` | s32 | 0, 1, 2, 3, 4, 5 | assign:9, eq:4, switch:1, switch_case:4 | src/kyoshin/CTitleAHelp.hpp:47 | 2 |
| T1 | 127.0 | MODE_A_CONSTANTS_ONLY | field | `SArtsSub8022FA58::field_0x26` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | ne:6, switch:1, switch_case:9 | src/kyoshin/menu/CMenuArtsSet.hpp:80 | 1 |
| T1 | 126.0 | MODE_A_CONSTANTS_ONLY | field | `CSysWin::field_37` | u8 | 0, 1, 2, 3 | call_arg:54, eq:4, switch:1, switch_case:4 | src/kyoshin/CSysWin.hpp:90 | 2 |
| T1 | 126.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAttackParam::unk66` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+16) | arith:1, assign:1, eq:1, ne:2, switch:1, switch_case:26 | src/kyoshin/cf/CArtsSet.hpp:45 | 3 |
| T1 | 125.0 | MODE_A_CONSTANTS_ONLY | field | `BattleActor::mField3F28` | u16 | 1, 2, 3, 4, 5, 6, 7, 8, 12 | eq:4, ne:1, switch:1, switch_case:9 | src/kyoshin/menu/CMenuArtsSelect.cpp:124 | 1 |
| T1 | 125.0 | MODE_A_CONSTANTS_ONLY | field | `CIBLTab::field92` | u8 | 0, 2, 3, 4, 5, 6, 7, 8, 13 | assign:1, eq:4, le:1, ne:4, switch:2, switch_case:12 | src/kyoshin/CItemBoxLine.hpp:54 | 1 |
| T1 | 125.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAttackParam::unk28` | u16 | 0, 1, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, ...(+1) | assign:1, eq:1, ne:2, switch:1, switch_case:9 | src/kyoshin/cf/CArtsSet.hpp:18 | 3 |
| T1 | 125.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleState::CBattleState_isStatusActive::param0` | u32 | 1, 6, 7, 9, 10, 11, 12, 15, 0x10, 0x11, ...(+167) | arith:3, bitand:1, call_arg:598, lt:1, shift:1, switch:1, switch_case:20 | src/kyoshin/cf/object/CBattleState.cpp:1315 | 30 |
| T1 | 125.0 | MODE_A_CONSTANTS_ONLY | param | `testActorStatus::param2` | u32 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+37) | arith:2, bitand:1, call_arg:324, le:2, switch:1, switch_case:8 | src/kyoshin/cf/object/CActorParam.cpp:263 | 48 |
| T1 | 124.0 | MODE_A_CONSTANTS_ONLY | field | `CLPPageTable::mPages[@?].mCategory` | u8 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+16) | assign:1, bitand:1, eq:1, init:1, switch:1, switch_case:24 | src/kyoshin/CCollepedia.hpp:52 | 1 |
| T1 | 124.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattleMode::mState` | u8 | 0, 1, 2, 3 | assign:5, eq:1, ne:1, switch:1, switch_case:4 | src/kyoshin/menu/CMenuBattleMode.hpp:33 | 1 |
| T1 | 124.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattlePlayerStateSlot::mState` | u32 | 0, 1, 2, 3 | assign:5, eq:2, switch:1, switch_case:4 | src/kyoshin/menu/CMenuBattlePlayerState.hpp:164 | 2 |
| T1 | 124.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuPTGauge::mPhase` | s32 | 0, 1, 2, 3 | assign:5, eq:2, switch:1, switch_case:4 | src/kyoshin/menu/CMenuPTGauge.hpp:46 | 1 |
| T1 | 124.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::startEnumObjects::param0` | u32 | 0, 0x10, 0x20, 0x100, 0x130, 0x200, 0x220, 0x300, 0x328, 0x408, ...(+13) | call_arg:96, eq:1, switch:1, switch_case:5 | src/kyoshin/cf/CfObjectEnumList.cpp:99 | 21 |
| T1 | 123.0 | MODE_A_CONSTANTS_ONLY | field | `CCol6System::mFieldA4` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+29) | assign:52, ge:11, switch:1, switch_case:39 | src/kyoshin/CCol6System.hpp:89 | 1 |
| T1 | 123.0 | MODE_A_CONSTANTS_ONLY | field | `CMakeCrystalWin::field_4360` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+2) | assign:14, ne:1, switch:1, switch_case:12 | src/kyoshin/makecrystal/CMakeCrystalWinClass.hpp:33 | 1 |
| T1 | 123.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuGameClear::mField70` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+31) | assign:44, switch:1, switch_case:41 | src/kyoshin/menu/CMenuGameClear.hpp:48 | 1 |
| T1 | 123.0 | MODE_A_CONSTANTS_ONLY | field | `CPlayAwardList::field_0x89` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, eq:1, ne:1, switch:1, switch_case:4 | src/kyoshin/menu/CMenuPlayAward.hpp:158 | 1 |
| T1 | 123.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CQstLogList::field_0x174` | s32 | 0, 1, 2, 3, 4, 5 | assign:7, eq:2, switch:1, switch_case:4 | src/kyoshin/CQstLogList.hpp:108 | 1 |
| T1 | 123.0 | MODE_A_CONSTANTS_ONLY | field | `CSkipTimer2::mField21` | u8 | 0, 1, 2, 3, 4, 5 | assign:8, ne:2, switch:1, switch_case:4 | src/kyoshin/CSkipTimer.hpp:41 | 1 |
| T1 | 123.0 | MODE_A_CONSTANTS_ONLY | field | `CTutorial::field_45` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, eq:2, switch:1, switch_case:4 | src/kyoshin/CTutorial.hpp:84 | 1 |
| T1 | 122.0 | MODE_A_CONSTANTS_ONLY | field | `BdatValue::h` | u16 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+12) | arith:3, assign:1, bitand:15, eq:2, ne:3, switch:1, switch_case:14 | src/kyoshin/plugin/ocBdat.hpp:13 | 268 |
| T1 | 122.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuItemExchange::mPhase` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | assign:14, switch:1, switch_case:9 | src/kyoshin/menu/CMenuItemExchange.hpp:60 | 1 |
| T1 | 121.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuMapSelectSC::mState` | u8 | 0, 1, 2, 3, 4, 5, 6, 7 | assign:13, switch:1, switch_case:8 | src/kyoshin/menu/CMenuMapSelectSC.hpp:55 | 1 |
| T1 | 121.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuTutorialList::mFlag` | u8 | 0, 1, 2, 3, 4, 5, 6, 7 | assign:10, switch:1, switch_case:8 | src/kyoshin/menu/CMenuTutorialList.hpp:51 | 1 |
| T1 | 120.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxGridFull::PopulateGridEntries::param0` | u8 | 2, 3, 4, 5, 6, 7, 8, 9, 11, 13 | arith:1, eq:4, le:2, ne:2, switch:2, switch_case:7 | src/kyoshin/CItemBoxGrid.cpp:336 | 1 |
| T1 | 119.0 | MODE_A_CONSTANTS_ONLY | field | `CTagProcessorBase::mBuf[@?]` | u16 | 0, 1, 2, 3, 4, 5, 8, 9, 10 | assign:1, eq:3, ne:2, switch:1, switch_case:7 | src/kyoshin/CTagProcessorBase.hpp:41 | 1 |
| T1 | 118.0 | MODE_A_CONSTANTS_ONLY | return | `BdatGetU8Direct::return` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | arith:10, bitand:7, eq:29, ne:37, return:1, switch:8, switch_case:59 | src/kyoshin/code_80135FDC.cpp:193 | 20 |
| T1 | 118.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBlock_getKindSlot::param0` | s32 | 2, 3, 4, 5, 6, 7, 8 | call_arg:8, switch:1, switch_case:7 | src/kyoshin/cf/CItem.cpp:1109 | 3 |
| T1 | 118.0 | MODE_A_CONSTANTS_ONLY | field | `CMiniMapGimmickData::mRowTypes[@?]` | u8 | 0, 1, 2, 3, 4, 5, 6 | eq:1, ne:1, switch:1, switch_case:6 | src/kyoshin/CMiniMap.hpp:169 | 1 |
| T1 | 118.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | global | `cf::CfPadTask::sMainPadType` | u32 | 0, 2, 3, 4 | assign:4, eq:2, ge:2, le:2, switch:1, switch_case:2 -> PadType | src/kyoshin/cf/CfPadTask.cpp:69 | 1 |
| T1 | 117.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuKizunaTalk::mWindowState` | u8 | 0, 1, 2 | assign:4, eq:2, switch:5, switch_case:15 | src/kyoshin/menu/CMenuKizunaTalk.hpp:91 | 1 |
| T1 | 116.0 | MODE_A_CONSTANTS_ONLY | param | `CItem_catSize::param0` | u32 | 0, 2, 3, 4, 5, 6, 7, 8, 9 | call_arg:3, switch:1, switch_case:9 | src/kyoshin/cf/CItem.cpp:856 | 1 |
| T1 | 115.0 | MODE_A_CONSTANTS_ONLY | field | `CEquipItemGrid::cat` | u8 | 0, 2, 3, 4, 5, 6, 7, 8 | arith:1, assign:1, eq:3, ne:1, switch:2, switch_case:12 | src/kyoshin/CEquipItemBox.hpp:149 | 1 |
| T1 | 115.0 | MODE_A_CONSTANTS_ONLY | field | `UI::CPassiveSkillInfo::mState` | u8 | 0, 1, 2, 3, 4, 5, 6, 7 | assign:11, switch:1, switch_case:6 | src/kyoshin/CPassiveSkill.hpp:110 | 1 |
| T1 | 114.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattlePlayerStateSlot::mPartyGaugeState` | u32 | 11, 12, 13, 14, 15, 0x10, 0x11 | assign:10, eq:1, switch:1, switch_case:7 | src/kyoshin/menu/CMenuBattlePlayerState.hpp:168 | 2 |
| T1 | 114.0 | MODE_A_CONSTANTS_ONLY | param | `CEquipItemGrid::rebuildEIBGridPage::param0` | u8 | 2, 3, 4, 5, 6, 7, 8 | arith:1, eq:3, gt:1, lt:1, ne:1, switch:2, switch_case:12 | src/kyoshin/CEquipItemBox.cpp:120 | 1 |
| T1 | 114.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattleChain::mField9C` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | assign:12, switch:1, switch_case:9 | src/kyoshin/menu/CMenuBattleChain.hpp:76 | 1 |
| T1 | 114.0 | MODE_A_CONSTANTS_ONLY | field | `UnkE8Table::field_0xA` | u8 | 1, 2, 3, 4, 5, 6, 7 | eq:4, switch:1, switch_case:6 | src/kyoshin/cf/CTaskREvtSequence.hpp:585 | 1 |
| T1 | 114.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAttackParam::unk3C` | u16 | 0, 1, 2, 3, 4, 5, 6 | arith:3, assign:1, eq:22, ne:6, switch:3, switch_case:14 | src/kyoshin/cf/CArtsSet.hpp:26 | 8 |
| T1 | 113.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CSuddenCommu::playCue::param1` | int | 0, 1, 2, 3, 4, 5 | call_arg:7, switch:1, switch_case:6 | src/kyoshin/cf/CSuddenCommu.cpp:942 | 1 |
| T1 | 111.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxLine::BindSlotTexture::param0` | u8 | 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+3) | ne:1, switch:1, switch_case:12 | src/kyoshin/CItemBoxLine.cpp:1516 | 1 |
| T1 | 111.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlObjectParamArtsListEntry::field_00` | u16 | 0x1111, 0xaaaa | assign:6, eq:4, ne:2, switch:2, switch_case:4 | src/kyoshin/cf/CtrlObjectParam.hpp:152 | 1 |
| T1 | 110.0 | MODE_A_CONSTANTS_ONLY | local | `CMenuGetItemMulti::Init::category` | u16 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+2) | eq:1, ne:2, switch:2, switch_case:20 | src/kyoshin/menu/CMenuGetItemMulti.cpp:533 | 1 |
| T1 | 110.0 | MODE_A_CONSTANTS_ONLY | local | `CMenuGetItemMulti::RefreshList::category` | u8 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+2) | eq:1, ne:2, switch:2, switch_case:20 | src/kyoshin/menu/CMenuGetItemMulti.cpp:1213 | 1 |
| T1 | 110.0 | MODE_A_CONSTANTS_ONLY | field | `Class_80296898::mFrameCount` | u8 | 0, 8, 10, 12, 14, 0x10 | arith:3, assign:3, eq:3, init:1, switch:1, switch_case:5 | src/kyoshin/code_80296898.hpp:13 | 3 |
| T1 | 110.0 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CActorParam::unk15E4` | s32 | 1, 2, 3, 4, 5, 6 | assign:1, eq:6, ge:2, switch:1, switch_case:4 | src/kyoshin/cf/object/CActorParam.hpp:709 | 5 |
| T1 | 108.0 | MODE_A_CONSTANTS_ONLY | field | `CCol6Hint::mState` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, switch:1, switch_case:6 | src/kyoshin/CCol6System.hpp:52 | 1 |
| T1 | 108.0 | MODE_A_CONSTANTS_ONLY | param | `ctrlActSetupActionKind::param2` | int | 0, 5, 10, 0x28, 0x29, 0x2a, 0x2b, 0x2c | call_arg:11, switch:1, switch_case:5 | src/kyoshin/cf/CtrlAct.cpp:1852 | 1 |
| T1 | 108.0 | MODE_A_CONSTANTS_ONLY | global | `sCurrentMapId` | u8 | 13, 0x13, 0x14, 0x15, 0x17, 0x18, 0x1b | arith:1, eq:3, switch:1, switch_case:6 | src/kyoshin/CFloorMap.cpp:40 | 1 |
| T1 | 105.0 | MODE_A_CONSTANTS_ONLY | field | `CTalkWindow::mWindowState` | u32 | 0, 1, 2, 3, 4, 5 | assign:8, switch:1, switch_case:5 | src/kyoshin/CTalkWindow.hpp:76 | 1 |
| T1 | 104.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxNameRecord::e0` | u8 | 0, 1, 2, 3, 4 | ge:4, le:4, ne:4, switch:2, switch_case:8 | src/kyoshin/CItemBoxInfo.hpp:406 | 1 |
| T1 | 104.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CAIAction::queryHandle::cond[@?]` | int | 0, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, ...(+10) | eq:4, switch:1, switch_case:19 | src/kyoshin/cf/object/CAIAction.cpp:2748 | 1 |
| T1 | 104.0 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CVisionU32F32U32::a` | int | 0, 1, 2, 3, 4, 5 | assign:1, call_arg:8, switch:1, switch_case:5 | src/kyoshin/cf/CVision.hpp:38 | 129 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `CEquipItemBox::bindEIBPageTexture::param0` | u8 | 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+3) | ne:1, switch:1, switch_case:12 | src/kyoshin/CEquipItemBox.cpp:3200 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `CFloorMap::SetMapTable::param0` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+19) | switch:1, switch_case:29 | src/kyoshin/CFloorMap.cpp:3085 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBlock_getKindList::param0` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | switch:1, switch_case:14 | src/kyoshin/cf/CItem.cpp:1157 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxGrid::SetTabHeader::param0` | int | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | ne:1, switch:1, switch_case:13 | src/kyoshin/CItemBoxGrid.cpp:4393 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `COption::readConfigCell::param0` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+11) | switch:1, switch_case:21 | src/kyoshin/COption.cpp:544 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `CSysWin::switchKindPane::param0` | int | 0, 1, 2, 3 | call_arg:40, switch:1, switch_case:4 | src/kyoshin/CSysWin.cpp:155 | 10 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `GetItemMulti_CanStoreItem::param1` | u32 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+2) | switch:1, switch_case:12 | src/kyoshin/menu/CMenuGetItemMulti.cpp:186 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `MapRank6::param0` | int | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+17) | switch:1, switch_case:27 | src/kyoshin/code_80135FDC.cpp:624 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleState::CBattleState_getEventMask::param0` | u32 | 4, 6, 7, 9, 11, 12, 0x11, 0x12, 0x13, 0x3c, ...(+7) | ge:1, switch:1, switch_case:16 | src/kyoshin/cf/object/CBattleState.cpp:247 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleState::CBattleState_getStatusMask::param0` | u32 | 4, 6, 7, 9, 11, 12, 0x11, 0x12, 0x13, 0x3c, ...(+7) | ge:1, switch:1, switch_case:16 | src/kyoshin/cf/object/CBattleState.cpp:128 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImplMove::gateEventCmd::param0` | u32 | 6, 9, 11, 12, 15, 0xce, 0xcf, 0xd0, 0xd1, 0x111, ...(+5) | switch:1, switch_case:15 | src/kyoshin/cfsys/CfObjectImplMove.cpp:418 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImplPc::driveTransition::param3` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+40) | eq:1, gt:1, switch:1, switch_case:50 | src/kyoshin/cfsys/CfObjectImplPc.cpp:1068 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `getEnterStatusKind::param0` | int | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+84) | switch:1, switch_case:94 | src/kyoshin/cf/object/CBattleState.cpp:595 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `isBattleEventKind3::param0` | int | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+84) | switch:1, switch_case:94 | src/kyoshin/cf/object/CBattleState.cpp:948 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `isBattleStatusKind0::param0` | int | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+84) | switch:1, switch_case:94 | src/kyoshin/cf/object/CBattleState.cpp:1015 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `isBattleStatusKind1::param0` | int | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+84) | switch:1, switch_case:94 | src/kyoshin/cf/object/CBattleState.cpp:977 | 1 |
| T1 | 103.0 | MODE_A_CONSTANTS_ONLY | return | `menuVisionActorKind::return` | u32 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+2) | switch:2, switch_case:24 | src/kyoshin/menu/CMenuVision.cpp:105 | 1 |
| T1 | 102.0 | MODE_A_CONSTANTS_ONLY | param | `Bdat_DecodeValue_B6A0::param2` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | switch:1, switch_case:9 | src/kyoshin/plugin/ocBdat.cpp:211 | 1 |
| T1 | 102.0 | MODE_A_CONSTANTS_ONLY | param | `Tok_AppendTxt::param1` | int | 0, 1, 2, 3, 4, 5, 6, 7, 8 | switch:1, switch_case:9 | src/kyoshin/code_800AA008.cpp:29 | 1 |
| T1 | 102.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CPcEffect07::maxEffects` | u8 | -1, 0, 4, 5, 6, 7, 8, 9 | assign:1, eq:1, return:2, switch:1, switch_case:6 | src/kyoshin/cf/CPcEffect07.hpp:69 | 1 |
| T1 | 101.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattlePlayerStateSlot::mTensionAnimState` | u32 | 6, 7, 8, 9, 10 | assign:13, ne:1, switch:1, switch_case:5 | src/kyoshin/menu/CMenuBattlePlayerState.hpp:167 | 2 |
| T1 | 101.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuKizunaTalk::mMoveState` | s32 | 0, 1, 2, 3, 4 | assign:12, eq:1, switch:1, switch_case:5 | src/kyoshin/menu/CMenuKizunaTalk.hpp:90 | 1 |
| T1 | 101.0 | MODE_B1_ENUM_TYPE_32BIT | return | `BdatGetSexFlag::return` | int | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | return:1, switch:1, switch_case:11 | src/kyoshin/code_80135FDC.cpp:1351 | 2 |
| T1 | 101.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImplMove::dispatch204::param0` | u32 | 6, 9, 11, 12, 15, 0xce, 0xcf, 0xd0, 0xd1, 0x111, ...(+1) | switch:1, switch_case:11 | src/kyoshin/cfsys/CfObjectImplMove.cpp:243 | 1 |
| T1 | 100.0 | MODE_A_CONSTANTS_ONLY | local | `TagProcMeasureText::ch` | u16 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+3) | eq:2, switch:1, switch_case:11 | src/kyoshin/CTagProcessor.cpp:516 | 1 |
| T1 | 100.0 | MODE_B1_ENUM_TYPE_32BIT | local | `cf::CAIAction::queryHandle::b6` | int | 1, 2, 4, 5, 6, 7, 8, 9, 10, 11, ...(+5) | arith:1, eq:7, le:2, switch:1, switch_case:8 | src/kyoshin/cf/object/CAIAction.cpp:2284 | 1 |
| T1 | 99.0 | MODE_A_CONSTANTS_ONLY | field | `(anonymous namespace)::TagTableEntry::tag` | u16 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | eq:1, switch:1, switch_case:14 | src/kyoshin/CTagProcessor.cpp:263 | 1 |
| T1 | 99.0 | EXISTING_ENUM_REUSE (MODE_B1_ENUM_TYPE_32BIT) | local | `Bdat_WriteVmArg_B800::typeArg` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | ne:2, switch:1, switch_case:9 -> PadInputFlags | src/kyoshin/plugin/ocBdat.cpp:548 | 1 |
| T1 | 99.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxInfo::HidePanes::param0` | u16 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 13 | switch:2, switch_case:20 | src/kyoshin/CItemBoxInfo.cpp:336 | 1 |
| T1 | 99.0 | MODE_A_CONSTANTS_ONLY | field | `CMapSel::mGrid[@?]` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+19) | bitxor:3, init:1, switch:1, switch_case:29 | src/kyoshin/CMapSel.hpp:65 | 1 |
| T1 | 99.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionEntry::b4` | u8 | 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, ...(+14) | ne:1, switch:1, switch_case:23 | src/kyoshin/cf/object/CAIActionSlot.hpp:27 | 129 |
| T1 | 99.0 | MODE_A_CONSTANTS_ONLY | param | `isBattleEventKind1::param0` | int | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+84) | arith:1, switch:1, switch_case:94 | src/kyoshin/cf/object/CBattleState.cpp:982 | 1 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuArtsSet::mState` | u8 | 0, 1, 2, 3, 4 | assign:7, switch:1, switch_case:4 | src/kyoshin/menu/CMenuArtsSet.hpp:549 | 3 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuCollepedia::mState` | u8 | 0, 1, 2, 3, 4 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuCollepedia.hpp:51 | 1 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuItem::mState` | u8 | 0, 1, 2, 3, 4 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuItem.hpp:45 | 2 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuKizunaTalkList::mState` | u8 | 0, 1, 2, 3, 4 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuKizunaTalkList.hpp:44 | 1 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuOption::mState` | u8 | 0, 1, 2, 3, 4 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuOption.hpp:53 | 1 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuPassiveSkill::mState` | u8 | 0, 1, 2, 3, 4 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuPassiveSkill.hpp:38 | 1 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuPlayAward::mPhaseState` | u8 | 0, 1, 2, 3, 4 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuPlayAward.hpp:191 | 1 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuSave::mState` | u8 | 0, 1, 2, 3, 4 | assign:6, switch:1, switch_case:4 | src/kyoshin/menu/CMenuSave.hpp:46 | 1 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuSelectShop::mState` | u8 | 0, 1, 2, 3, 4 | assign:6, switch:1, switch_case:4 | src/kyoshin/menu/CMenuSelectShop.hpp:59 | 1 |
| T1 | 98.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuSkipTimer::mFlag3` | u8 | 0, 1, 2, 3, 4 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuSkipTimer.hpp:37 | 1 |
| T1 | 98.0 | MODE_A_CONSTANTS_ONLY | local | `CEquipItemBox::handleEIBConfirm::slot` | u8 | 1, 2, 3, 4, 5, 6, 7, 8 | eq:2, switch:1, switch_case:8 | src/kyoshin/CEquipItemBox.cpp:2081 | 1 |
| T1 | 98.0 | MODE_A_CONSTANTS_ONLY | local | `CItemBoxInfo::SetupDetail::type` | u8 | 2, 3, 4, 5, 6, 7, 8 | eq:4, ne:2, switch:2, switch_case:12 | src/kyoshin/CItemBoxInfo.cpp:1859 | 1 |
| T1 | 98.0 | MODE_A_CONSTANTS_ONLY | field | `sTokFormatTable[@?].formatType` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | switch:1, switch_case:9 | src/kyoshin/code_800AA008.cpp:11 | 1 |
| T1 | 97.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxInfo::SumGemBonus::param3` | s32 | 1, 2, 3, 4, 5, 6, 7, 8 | arith:1, switch:1, switch_case:8 | src/kyoshin/CItemBoxInfo.cpp:3168 | 1 |
| T1 | 96.0 | MODE_A_CONSTANTS_ONLY | local | `CItemBoxInfo2::SetupDetail::type` | u8 | 2, 4, 5, 6, 7, 8 | eq:4, ge:2, le:2, ne:2, switch:2, switch_case:11 | src/kyoshin/CItemBoxInfo.cpp:4757 | 1 |
| T1 | 96.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuLandTelop::mTelopMode` | u8 | 0, 1 | eq:2, switch:2, switch_case:4 | src/kyoshin/menu/CMenuLandTelop.hpp:62 | 1 |
| T1 | 96.0 | MODE_A_CONSTANTS_ONLY | param | `GimObjDispatchStateRefresh::param1` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 | eq:1, switch:1, switch_case:9 | src/kyoshin/cf/CfGimmickObject.cpp:933 | 1 |
| T1 | 96.0 | MODE_A_CONSTANTS_ONLY | field | `UI::CPassiveSkillLine::field_FD` | u8 | 0, 1, 2, 3, 4, 5 | arith:1, assign:23, switch:2, switch_case:12 | src/kyoshin/CPassiveSkill.hpp:201 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | local | `CItemBoxLine::ShowSlotCounters::sel` | u8 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+2) | arith:1, eq:3, switch:1, switch_case:9 | src/kyoshin/CItemBoxLine.cpp:2242 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuGCItem::mState` | u8 | 0, 1, 2, 3 | assign:4, switch:1, switch_case:4 | src/kyoshin/menu/CMenuGCItem.hpp:31 | 1 |
| T1 | 95.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuLandTelop::mState` | s32 | 0, 1, 2, 3 | assign:6, switch:2, switch_case:6 | src/kyoshin/menu/CMenuLandTelop.hpp:63 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuMiniMap2::mDisplayState` | u8 | 0, 1, 2, 3 | assign:6, eq:1, switch:1, switch_case:4 | src/kyoshin/CMiniMap.hpp:250 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuPTChangeNotice::mState` | u8 | 0, 1, 2, 3 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuPTChangeNotice.hpp:73 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuShopBuy::mState` | u8 | 0, 1, 2, 3 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuShopBuy.hpp:89 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuShopSell::mState` | u8 | 0, 1, 2, 3 | assign:4, switch:1, switch_case:4 | src/kyoshin/menu/CMenuShopSell.hpp:47 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CModelDispEquip::state` | u8 | 0, 1, 2, 3 | assign:5, ne:1, switch:1, switch_case:4 | src/kyoshin/menu/parts/CModelDispEquipClass.hpp:108 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CSysWinBuff::mFlagB8` | u8 | 0, 1, 2, 3 | assign:4, switch:1, switch_case:4 | src/kyoshin/CSysWinBuff.hpp:86 | 8 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CSysWinSave::mFlagDC` | u8 | 0, 1, 2, 3 | assign:5, switch:1, switch_case:4 | src/kyoshin/CSysWinSave.hpp:57 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CSysWinScenarioLog::mState` | u8 | 0, 1, 2, 3 | assign:4, switch:1, switch_case:4 | src/kyoshin/CSysWinScenarioLog.hpp:48 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CSysWinSelect::mState` | u8 | 0, 1, 2, 3 | assign:4, switch:1, switch_case:4 | src/kyoshin/CSysWinSelect.hpp:54 | 1 |
| T1 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CSystemWindow::mState` | u8 | 0, 1, 2, 3 | assign:4, switch:1, switch_case:4 | src/kyoshin/CSystemWindow.hpp:42 | 1 |
| T1 | 94.0 | MODE_A_CONSTANTS_ONLY | local | `CEquipItemBox::useEIBSelectedItem::type` | u16 | 2, 3, 4, 5, 6, 7, 8 | eq:1, ne:3, switch:2, switch_case:12 | src/kyoshin/CEquipItemBox.cpp:3821 | 1 |
| T1 | 94.0 | MODE_A_CONSTANTS_ONLY | field | `CKizunaInfo::mField14` | u8 | 0, 1, 2, 3, 4, 5 | assign:7, switch:1, switch_case:4 | src/kyoshin/CKizunagram.hpp:123 | 1 |
| T1 | 94.0 | MODE_A_CONSTANTS_ONLY | param | `artsSyncSlots::param1` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | le:1, switch:1, switch_case:9 | src/kyoshin/menu/code_80231950.cpp:485 | 1 |
| T1 | 94.0 | MODE_A_CONSTANTS_ONLY | param | `resistBit::param2` | int | 1, 2, 3, 4, 5, 6, 7, 8, 9 | switch:1, switch_case:9 | src/kyoshin/cf/CBattleManager.cpp:470 | 1 |
| T1 | 94.0 | MODE_A_CONSTANTS_ONLY | param | `resistBitPlain::param2` | int | 1, 2, 3, 4, 5, 6, 7, 8, 9 | switch:1, switch_case:9 | src/kyoshin/cf/CBattleManager.cpp:523 | 1 |
| T1 | 94.0 | MODE_A_CONSTANTS_ONLY | param | `statusSound::param0` | int | 1, 2, 3, 4, 5, 6, 7, 8, 9 | switch:1, switch_case:9 | src/kyoshin/cf/CBattleManager.cpp:559 | 1 |
| T1 | 93.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuZeal::mField_C4` | int | 1, 2, 3, 4, 6 | assign:7, eq:1, switch:1, switch_case:5 | src/kyoshin/menu/CMenuZeal.hpp:59 | 1 |
| T1 | 93.5 | MODE_A_CONSTANTS_ONLY | field | `CSimpleEveTalkWin::mPageAnimState` | u8 | 4, 5, 6, 7 | assign:5, switch:1, switch_case:4 | src/kyoshin/CSimpleEveTalkWin.hpp:55 | 1 |
| T1 | 93.5 | MODE_A_CONSTANTS_ONLY | field | `QuestWinObj::mWindowState` | u8 | 0, 1, 2, 3 | assign:5, switch:1, switch_case:4 | src/kyoshin/CQuestWindow.hpp:128 | 1 |
| T1 | 93.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxGrid::UnequipPartyItem::param0` | int | 2, 3, 4, 5, 6, 7, 8 | eq:1, switch:1, switch_case:6 | src/kyoshin/CItemBoxGrid.cpp:4872 | 1 |
| T1 | 92.0 | MODE_A_CONSTANTS_ONLY | field | `MCStateBytes::state` | u8 | 0, 1, 2, 3 | assign:3, switch:1, switch_case:4 | src/kyoshin/makecrystal/CMenuMakeCrystal.cpp:177 | 1 |
| T1 | 91.0 | MODE_A_CONSTANTS_ONLY | param | `CChain_PickVoiceId::param0` | int | 0, 1, 2, 3, 4, 5 | switch:1, switch_case:6 | src/kyoshin/cf/chain/CChain.cpp:173 | 1 |
| T1 | 91.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuPTState::mPhase` | u8 | 0, 1, 2, 3 | arith:1, assign:5, ne:1, switch:1, switch_case:4 | src/kyoshin/menu/CMenuPTState.hpp:33 | 1 |
| T1 | 91.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImplEne::driveTransition::param1` | u32 | 2, 5, 7, 11, 0x11, 0x31 | switch:1, switch_case:6 | src/kyoshin/cfsys/CfObjectImplEne.cpp:240 | 1 |
| T1 | 91.0 | MODE_A_CONSTANTS_ONLY | param | `spawnPcEffect::param0` | u32 | 4, 5, 6, 7, 8, 9 | switch:1, switch_case:6 | src/kyoshin/cf/CPcEffect07.cpp:52 | 1 |
| T1 | 90.5 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxGridSubMenu::mSubState` | u8 | 0, 1, 2, 3 | assign:5, eq:1, switch:4, switch_case:12 | src/kyoshin/CItemBoxGridSubMenu.hpp:30 | 1 |
| T1 | 90.5 | MODE_A_CONSTANTS_ONLY | field | `CMCCylinderGauge::unk20` | u32 | 0, 1, 2, 3, 4 | assign:6, eq:1, switch:1, switch_case:4 | src/kyoshin/makecrystal/CMCCylinderGauge.hpp:42 | 1 |
| T1 | 90.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CTaskREvent::field_0x1D0` | u32 | 0, 1, 2, 3, 4 | assign:13, switch:1, switch_case:4 | src/kyoshin/cf/CTaskREvent.hpp:304 | 1 |
| T1 | 90.0 | MODE_A_CONSTANTS_ONLY | local | `CEquipItemBox::handleEIBConfirm::type` | u16 | 2, 3, 4, 5, 6, 7, 8 | ne:2, switch:2, switch_case:12 | src/kyoshin/CEquipItemBox.cpp:2078 | 1 |
| T1 | 90.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattleChain::mField9D` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | eq:1, switch:1, switch_case:9 | src/kyoshin/menu/CMenuBattleChain.hpp:77 | 1 |
| T1 | 90.0 | MODE_A_CONSTANTS_ONLY | param | `CfRes_acquireSlot::param0` | int | 0, 3, 8, 9, 10, 11, 12, 13 | eq:1, switch:2, switch_case:7 | src/kyoshin/cf/CfRes.cpp:1058 | 1 |
| T1 | 90.0 | MODE_B1_ENUM_TYPE_32BIT | local | `cf::CfGameManager::transferMemberEquipment::slot` | int | 0, 1, 2, 3, 4, 5 | arith:1, eq:7, incdec:1, init:1, le:1, switch:1, switch_case:6 | src/kyoshin/cf/CfGameManager.cpp:2425 | 1 |
| T1 | 89.0 | MODE_A_CONSTANTS_ONLY | field | `CActParamAnimOwner::field18` | u32 | 7, 8, 9, 10, 11, 12, 13, 14 | eq:1, switch:1, switch_case:8 | src/kyoshin/action/CActParamAnimForeign.hpp:23 | 5 |
| T1 | 89.0 | MODE_B1_ENUM_TYPE_32BIT | local | `CChain_PickVoiceId::t2` | int | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+2) | assign:6, eq:1, switch:1, switch_case:9 | src/kyoshin/cf/chain/CChain.cpp:180 | 1 |
| T1 | 88.0 | MODE_A_CONSTANTS_ONLY | param | `CSkipTimer2SelectSlotPane::param1` | u8 | 1, 2, 3, 4, 5, 6, 7 | switch:1, switch_case:7 | src/kyoshin/CSkipTimer.cpp:166 | 1 |
| T1 | 87.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CBattleCommuBattleObj::mState36C` | s32 | 1, 2, 3, 4, 7, 8 | switch:1, switch_case:6 | src/kyoshin/menu/CMenuBattleCommu.hpp:77 | 1 |
| T1 | 87.0 | MODE_A_CONSTANTS_ONLY | field | `CKizunaLine::field34` | u8 | 0, 1, 2, 3 | assign:7, switch:1, switch_case:4 | src/kyoshin/CKizunagram.hpp:96 | 1 |
| T1 | 87.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuArtsSelect::unk2C0[@?]` | s32 | 12, 13, 14, 15 | assign:7, eq:1, switch:1, switch_case:4 | src/kyoshin/menu/CMenuArtsSelect.hpp:133 | 1 |
| T1 | 87.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuArtsSelect::unk2E4[@?]` | s32 | 0x10, 0x11, 0x12, 0x13 | assign:5, switch:1, switch_case:4 | src/kyoshin/menu/CMenuArtsSelect.hpp:134 | 1 |
| T1 | 87.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuGetItem::mField_88` | u8 | 0, 1, 2, 3 | assign:7, switch:1, switch_case:4 | src/kyoshin/menu/CMenuGetItem.hpp:62 | 1 |
| T1 | 87.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuKeyAssignBattleObj::mState36C` | s32 | 1, 2, 3, 4, 7, 8 | switch:2, switch_case:12 | src/kyoshin/menu/CMenuKeyAssign.cpp:62 | 1 |
| T1 | 87.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuTutorial::mIsInitialised` | u8 | 0, 1, 2, 3 | assign:4, switch:1, switch_case:4 | src/kyoshin/menu/CMenuTutorial.hpp:47 | 1 |
| T1 | 86.0 | MODE_A_CONSTANTS_ONLY | param | `BpsStateSelectSlotAnim::param2` | s32 | 0, 1, 2, 3, 4 | call_arg:1, switch:1, switch_case:5 | src/kyoshin/menu/CMenuBattlePlayerState.cpp:968 | 1 |
| T1 | 86.0 | MODE_B1_ENUM_TYPE_32BIT | field | `IUIWindow::mField60` | s32 | -1, 0, 1, 2, 0xff | assign:12, bitand:1, switch:2, switch_case:6 | src/kyoshin/IUIWindow.hpp:62 | 35 |
| T1 | 85.0 | MODE_A_CONSTANTS_ONLY | local | `CKizunaLine::revealKizEntries::state` | u32 | 0, 1, 2, 3, 4, 5 | eq:1, ne:1, switch:1, switch_case:5 | src/kyoshin/CKizunagram.cpp:1990 | 1 |
| T1 | 84.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxNameRecord::e1` | u8 | 0, 4, 5, 6, 7, 8, 9 | switch:4, switch_case:26 | src/kyoshin/CItemBoxInfo.hpp:407 | 1 |
| T1 | 83.0 | MODE_A_CONSTANTS_ONLY | return | `MapSexFlagGroup::return` | u32 | 0, 1, 2, 3, 4, 5 | switch:1, switch_case:6 | src/kyoshin/code_80135FDC.cpp:1362 | 1 |
| T1 | 83.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfCamFollow::runCamAction::param0` | int | 0, 1, 2, 3, 4, 5 | switch:2, switch_case:12 | src/kyoshin/cf/CfCam.cpp:4454 | 1 |
| T1 | 83.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGameManager::getBdatIndexMapping::param0` | u32 | 0, 1, 2, 3, 4, 5 | switch:1, switch_case:6 | src/kyoshin/cf/CfGameManager.cpp:2403 | 1 |
| T1 | 83.0 | MODE_A_CONSTANTS_ONLY | return | `classifyBattleCommand::return` | u8 | 4, 5, 6, 7, 8, 9 | switch:1, switch_case:6 | src/kyoshin/cf/object/CBattleState.cpp:1196 | 1 |
| T1 | 83.0 | MODE_A_CONSTANTS_ONLY | param | `effectClass::param0` | int | 4, 5, 6, 7, 8, 9 | switch:1, switch_case:6 | src/kyoshin/cf/CBattleManager.cpp:546 | 1 |
| T1 | 83.0 | MODE_A_CONSTANTS_ONLY | param | `value16::param1` | int | 4, 5, 6, 7, 8, 9 | switch:1, switch_case:6 | src/kyoshin/cf/CBattleManager.cpp:483 | 1 |
| T1 | 82.0 | MODE_B1_ENUM_TYPE_32BIT | local | `CEquipChange::RunMainFlow::kind` | int | 0, 2, 4, 5, 6, 7, 8 | assign:6, ne:1, switch:1, switch_case:6 | src/kyoshin/CEquipChange.cpp:558 | 1 |
| T1 | 81.5 | MODE_A_CONSTANTS_ONLY | field | `UI::CPassiveSkillLine::field_F5` | u8 | 0, 1, 2, 3, 4 | arith:3, assign:19, switch:2, switch_case:10 | src/kyoshin/CPassiveSkill.hpp:193 | 1 |
| T1 | 81.0 | MODE_A_CONSTANTS_ONLY | field | `CMCCrystalParamTable::mItemId` | u8 | 0, 1, 2, 3, 4, 5, 6 | assign:1, switch:7, switch_case:36 | src/kyoshin/makecrystal/CMCCrystalParamTable.hpp:59 | 8 |
| T1 | 81.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CPcEffect07::mEntries[@?].mId` | u8 | -1, 4, 5, 6, 7, 8, 9 | return:3, switch:1, switch_case:6 | src/kyoshin/cf/CPcEffect07.hpp:24 | 1 |
| T1 | 81.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectImplPc::mField36C` | u32 | 0, 1, 2, 3, 4, 7, 8 | assign:2, eq:1, switch:1, switch_case:6 | src/kyoshin/cfsys/CfObjectImpl.hpp:227 | 28 |
| T1 | 81.0 | MODE_A_CONSTANTS_ONLY | param | `clpSetSlotTex::param2` | int | 0, 1, 2, 3 | switch:1, switch_case:4 | src/kyoshin/CCollepedia.cpp:1401 | 1 |
| T1 | 80.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuGetItem::mField_2AF` | u8 | 0, 1, 2, 3 | arith:1, assign:3, eq:1, init:1, switch:2, switch_case:6 | src/kyoshin/menu/CMenuGetItem.hpp:71 | 1 |
| T1 | 79.0 | MODE_A_CONSTANTS_ONLY | local | `CArtsInfo::UpdateAnims::state` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+3) | switch:1, switch_case:13 | src/kyoshin/CArtsInfo.cpp:111 | 1 |
| T1 | 79.0 | MODE_A_CONSTANTS_ONLY | local | `CItemBoxGrid::UpdateItemBox::state` | u32 | 1, 2, 3, 4, 5, 6, 8, 9, 11, 12, ...(+9) | switch:1, switch_case:19 | src/kyoshin/CItemBoxGrid.cpp:2338 | 1 |
| T1 | 79.0 | MODE_A_CONSTANTS_ONLY | local | `CItemBoxLine::ResolveEntry::kind` | u16 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+2) | switch:1, switch_case:12 | src/kyoshin/CItemBoxLine.cpp:1282 | 1 |
| T1 | 79.0 | MODE_A_CONSTANTS_ONLY | local | `CItemBoxLine::ResolveEntry::kind` | u16 | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+2) | switch:1, switch_case:12 | src/kyoshin/CItemBoxLine.cpp:1331 | 1 |
| T1 | 79.0 | MODE_A_CONSTANTS_ONLY | field | `CItemWord::mCat` | u32 | 1, 2, 3, 4, 5, 6 | call_arg:2, switch:7, switch_case:36 | include/kyoshin/cf/CItem.hpp:151 | 1 |
| T1 | 79.0 | MODE_A_CONSTANTS_ONLY | local | `LookupItemTypeTable::type` | u16 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | assign:1, switch:1, switch_case:14 | src/kyoshin/code_80135FDC.cpp:1569 | 1 |
| T1 | 79.0 | MODE_A_CONSTANTS_ONLY | return | `MapValueToRank6::return` | u8 | 0, 1, 2, 3, 4, 5 | arith:1, switch:4, switch_case:23 | src/kyoshin/code_80135FDC.cpp:662 | 3 |
| T1 | 79.0 | MODE_A_CONSTANTS_ONLY | field | `classifyBattleCommand(int)::(unnamed union)::b` | u8 | 4, 5, 6, 7, 8, 9 | switch:1, switch_case:6 | src/kyoshin/cf/object/CBattleState.cpp:1202 | 1 |
| T1 | 78.0 | MODE_A_CONSTANTS_ONLY | param | `UI::CPassiveSkillLine::refreshSkillCell::param4` | int | 0, 1, 2, 3, 4 | call_arg:1, switch:1, switch_case:5 | src/kyoshin/CPassiveSkill.cpp:548 | 1 |
| T1 | 77.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuQstCnt::mState8C` | int | 0, 1, 2, 3 | assign:2, switch:2, switch_case:7 | src/kyoshin/menu/CMenuQstCnt.hpp:73 | 1 |
| T1 | 77.0 | MODE_A_CONSTANTS_ONLY | local | `cf::IResInfoPc::getResourceBase::type` | u8 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+1) | switch:1, switch_case:11 | src/kyoshin/cf/IResInfo.cpp:271 | 1 |

_184 more row(s) not shown; see candidates.csv._

## T1 bitflags (127)

| Tier | Score | Action | Kind | Name | Type | Values | Ops / reuse | File:line | TUs |
|---|---:|---|---|---|---|---|---|---|---:|
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `CGimmickGlobal::mFlags` | u32 | 0, 1, 2, 4, 8, 0x20, 0x80, 0x100, 0x200, 0x400, ...(+17) | assign:4, bitand:26, bitor:20, packed:2, shift:2 | src/kyoshin/code_801F3BE0.hpp:35 | 17 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattlePlayerStateSlot::mDrawFlags` | u32 | 0, 1, 2, 4, 7, 0x40, 0x80, 0xc0, 0xc6, 0xc7, ...(+16) | assign:4, bitand:24, bitor:11 | src/kyoshin/menu/CMenuBattlePlayerState.hpp:170 | 2 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `CUICfManager::mFlags` | u16 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0xf8, ...(+8) | assign:3, bitand:16, bitor:22 | src/kyoshin/CUICfManager.hpp:272 | 37 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionEntry::flags` | u16 | -2049, -33, -3, 0, 1, 2, 4, 8, 0x20, 0x200, ...(+4) | assign:15, bitand:36, bitor:23 | src/kyoshin/cf/object/CAIActionSlot.hpp:34 | 11 |
| T1 | 66.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `cf::CActorParam_UnkStruct1::mFlagsArray[@0].flags` | u32 | 0, 1, 2, 4, 0x10, 0x18, 0x40, 0x60, 0x62, 0x80, ...(+44) | assign:6, bitand:103, bitor:55, packed:1, shift:1 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/object/CActorParam.hpp:39 | 169 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam_UnkStruct1::mFlagsArray[@1].flags` | u32 | 0, 1, 2, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, ...(+37) | assign:3, bitand:125, bitor:36, packed:1, shift:1 | src/kyoshin/cf/object/CActorParam.hpp:39 | 169 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CREvtModel::mFlags` | u32 | 0, 1, 2, 4, 0x10, 0x11, 0x30, 0x40, 0x50, 0x80, ...(+5) | assign:1, bitand:19, bitor:32, packed:2, shift:2 | src/kyoshin/realtimeevt/CREvtModel.hpp:54 | 5 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::runEnumObjects::param0` | int | 0, 1, 4, 8, 0x10, 0x20, 0x100, 0x200, 0x400, 0x800, ...(+28) | bitand:37, call_arg:2, eq:2 | src/kyoshin/cf/CfObjectEnumList.cpp:229 | 1 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::runEnumObjects::param1` | u32 | 1, 2, 0x100, 0x200, 0x800, 0x1000, 0x2000, 0x8000 | bitand:55 | src/kyoshin/cf/CfObjectEnumList.cpp:229 | 1 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObject::mFlags68` | u32 | 0, 1, 4, 0x10, 0x20, 0x40, 0x60, 0x100, 0x400, 0x800, ...(+37) | assign:1, bitand:64, bitor:57, packed:7, shift:7 | src/kyoshin/cf/object/CfObject.hpp:310 | 210 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMoveEne::mMoveFlags` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x38, 0x40, 0x48, ...(+9) | assign:1, bitand:54, bitor:12, packed:1, shift:1 | src/kyoshin/cf/CtrlMoveEne.hpp:75 | 1 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMoveEne::mStateFlags` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, ...(+49) | assign:2, bitand:93, bitor:55, packed:1 | src/kyoshin/cf/CtrlMoveEne.hpp:74 | 1 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMovePC::mFlags4C` | u32 | 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x180, ...(+41) | assign:4, bitand:69, bitor:38 | src/kyoshin/cf/CtrlMovePC.hpp:57 | 1 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMovePC::mFlags50` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x24, 0x40, 0x48, ...(+28) | assign:4, bitand:35, bitor:20 | src/kyoshin/cf/CtrlMovePC.hpp:58 | 1 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | global | `gmGameFlags` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, ...(+70) | assign:2, bitand:307, bitor:48, packed:11, shift:12 | src/kyoshin/cf/CfGameManager.cpp:263 | 253 |
| T1 | 66.0 | MODE_A_CONSTANTS_ONLY | global | `gmPauseFlags` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x30, 0x40, 0x100, ...(+40) | assign:2, bitand:261, bitor:30, packed:7, shift:7 | src/kyoshin/CUIBattleManager.cpp:93 | 94 |
| T1 | 63.0 | MODE_A_CONSTANTS_ONLY | field | `CfPartsElem4C::mFlags24` | u8 | 0, 1, 2, 4, 0x10, 0x20, 0x40, 0x48, 0x80 | bitand:13, ne:2 | src/kyoshin/cf/CPartsChange.hpp:37 | 1 |
| T1 | 61.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfMoveSubEntry::mFlags` | u16 | 4, 8, 0x10, 0x20, 0x80, 0x200, 0x400, 0x8000 | bitand:8, bitor:1 | src/kyoshin/cf/CtrlMoveEne.hpp:26 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `CActInput::mField4` | u32 | 0, 1, 2, 4, 8, 0x200, 0x400, 0x800, 0x1000, 0x2000, ...(+5) | assign:5, bitand:12, bitor:26 | src/kyoshin/action/CActInput.hpp:43 | 16 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `CActParamAnim::field0C` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x30, 0x40, 0x80, ...(+36) | assign:2, bitand:115, bitor:27, packed:3, shift:3 | src/kyoshin/action/CActParamAnim.hpp:279 | 9 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `CActParamDataSub::mField00` | u32 | 0, 1, 4, 8, 0x10, 0x20, 0x80, 0x100, 0x400, 0x800, ...(+7) | assign:5, bitand:49, packed:6, shift:6 | src/kyoshin/action/CActParamData.hpp:35 | 46 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `CTaskGame::unk68` | u32 | 0, 1, 2, 8, 0x10, 0x40, 0x80, 0x100, 0x200, 0x400, ...(+35) | assign:1, bitand:41, bitor:26, packed:1, shift:1 | src/kyoshin/CTaskGame.hpp:143 | 2 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `CfPartsElem4C::field_1E` | u16 | -1025, -65, -2, 0, 1, 4, 8, 0x10, 0x20, 0x40, ...(+8) | assign:2, bitand:27, bitor:15, packed:3, shift:3 | src/kyoshin/cf/CPartsChange.hpp:34 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActParamAnimGame::field4EC` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x28, 0x40, 0x80, ...(+42) | assign:2, bitand:78, bitor:33 | src/kyoshin/cf/CActParamAnimGame.hpp:69 | 37 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActParamAnimGame::field530` | u16 | -257, 0, 1, 2, 4, 8, 12, 0x10, 0x20, 0x30, ...(+14) | assign:2, bitand:30, bitor:11 | src/kyoshin/cf/CActParamAnimGame.hpp:82 | 37 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam::unk3374` | u32 | 0, 1, 8, 0x80, 0x100, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, ...(+14) | assign:1, bitand:75, bitor:9, packed:1, shift:1 | src/kyoshin/cf/object/CActorParam.hpp:768 | 18 |
| T1 | 60.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `cf::CAttackParam::unk78` | u32 | 0, 2, 4, 8, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, ...(+11) | assign:1, bitand:89, bitor:2 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CArtsSet.hpp:55 | 169 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CBattleStateEntry::unk30` | u32 | 1, 2, 4, 8, 0x10, 0x80, 0x200, 0x400, 0x402, 0x500, ...(+8) | assign:1, bitand:25, bitor:57, eq:1, ne:1 | src/kyoshin/cf/object/CBattleState.hpp:57 | 7 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CFunc8008A2C8F60::field_4EC` | u32 | 1, 2, 4, 0x100, 0x200, 0x400, 0x800, 0x40000, 0x100000, 0xfffff7ff, ...(+1) | bitand:13, bitor:3 | src/kyoshin/cf/CtrlMoveEne.hpp:186 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CSuddenCommu::field_24` | volatile u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x24, 0x40, 0x80, ...(+5) | assign:1, bitand:12, bitor:8 | src/kyoshin/cf/CSuddenCommu.hpp:38 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CTaskREvent::field_0x6C` | volatile u32 | 0, 1, 2, 4, 7, 0x20, 0x40, 0x80, 0xc0, 0x100, ...(+12) | assign:1, bitand:32, bitor:10, packed:4, shift:4 | src/kyoshin/cf/CTaskREvent.hpp:292 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CTaskREvtSequence::field_0x5C` | u32 | 0, 1, 2, 4, 8, 0x10, 0x40, 0x200, 0x400, 0x800, ...(+16) | assign:1, bitand:25, bitor:14 | src/kyoshin/cf/CTaskREvtSequence.hpp:636 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CVisionSub::field_824` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, ...(+18) | assign:2, bitand:55, bitor:17, packed:1, shift:1 | src/kyoshin/cf/CVision.hpp:173 | 129 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmick::field_66` | u16 | 0, 1, 4, 8, 0x10, 0x20, 0x40, 0x80, 0xc0, 0x8000, ...(+1) | assign:1, bitand:33, bitor:3, ne:1 | src/kyoshin/cf/CfGimmick.hpp:59 | 7 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmick::field_74` | u32 | 0, 1, 2, 4, 8, 12, 0x10, 0x20, 0x3f, 0x40, ...(+55) | assign:2, bitand:148, bitor:83 | src/kyoshin/cf/CfGimmick.hpp:65 | 16 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObject::field_0x6C` | u32 | 0, 1, 2, 4, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, ...(+25) | assign:1, bitand:59, bitor:28, packed:2, shift:2 | src/kyoshin/cf/object/CfObject.hpp:311 | 210 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObject::unk64` | u32 | 1, 2, 4, 5, 8, 0x10, 0x20, 0x80, 0x100, 0x200, ...(+17) | assign:2, bitand:339, bitor:6, call_arg:6, eq:1, packed:24, shift:25, switch:1, switch_case:10 | src/kyoshin/cf/object/CfObject.hpp:309 | 55 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectMove::mTarget[@0].field4EC` | u32 | 2, 4, 8, 0x80, 0x100, 0x1000, 0x4000, 0x140000, 0x1000000, 0x40000000, ...(+2) | bitand:21, bitor:8 | src/kyoshin/cf/CActParamAnimGame.hpp:69 | 8 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectSelectorObj::mFlags` | u32 | 0, 1, 4, 8, 0x10, 0x20, 0x40, 0xffffffbf, 0xfffffff3 | assign:7, bitand:10, bitor:7 | src/kyoshin/cf/object/CfObjectSelectorObj.hpp:56 | 17 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfScript::mFlags` | u32 | 0, 1, 2, 4, 8, 0x10, 0x20, 0xffffffc4, 0xfffffff6 | assign:7, bitand:13, bitor:5 | src/kyoshin/cf/CfScript.hpp:65 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlAct::mField74` | u16 | -32769, -4097, -2081, -2049, -1025, -513, -33, -17, -2, 0, ...(+20) | assign:1, bitand:30, bitor:12 | src/kyoshin/cf/CtrlAct.hpp:111 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMoveEne::field_0x58` | u16 | -5, 0, 1, 2, 4, 8, 0x10, 0x18, 0x20, 0x40, ...(+17) | assign:2, bitand:25, bitor:13, eq:1, init:1 | src/kyoshin/cf/CtrlMoveEne.hpp:45 | 1 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | param | `checkArtsFull::param2` | int | -33, -2, 0, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, ...(+1) | bitand:8, call_arg:22 | src/kyoshin/cf/CArtsParam.cpp:379 | 4 |
| T1 | 60.0 | MODE_A_CONSTANTS_ONLY | global | `gGimmickPartyFlags` | u32 | 0, 1, 2, 4, 8, 0x20, 0x40 | assign:1, bitand:17, bitor:6 | src/kyoshin/cf/CfGimmickLock.hpp:78 | 5 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuArtsSelect::unk308` | u32 | 1, 2, 3, 4, 8, 0x10, 0x30, 0x40, 0x80, 0x90, ...(+6) | assign:1, bitand:23, bitor:12 | src/kyoshin/menu/CMenuArtsSelect.hpp:135 | 1 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | param | `CPartsChange_CheckReloadGate::param1` | u32 | 0, 1, 2, 4, 8, 15, 0x10, 0x20, 0x40 | bitand:8, eq:1 | src/kyoshin/cf/CPartsChange.cpp:847 | 1 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | field | `CfCamEventManager::field_0x48` | u32 | 0, 1, 2, 4, 9, 0x10, 0x20, 0x40, 0x10000 | assign:1, bitand:16, bitor:1, packed:4, shift:4 | src/kyoshin/cf/CfCamEventManager.hpp:128 | 1 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | field | `CfHikariItemRecord::field_42` | u16 | 0, 1, 2, 3, 12, 0x10, 0x20, 0x40, 0x80, 0x100, ...(+1) | assign:1, bitand:7, bitor:10 | src/kyoshin/cf/CfHikariItemManager.hpp:140 | 1 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | field | `UnkState_80664268::field_0x5C` | u32 | 1, 8, 0x100, 0x200, 0x800, 0x8000, 0x10000, 0x40000, 0xfffbffff, 0xffff7fff, ...(+2) | bitand:8, bitor:7, packed:5, shift:5 | src/kyoshin/cf/CTaskREvtSequence.hpp:287 | 1 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam_UnkStruct3::unk70[@0].unk0` | u8 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x80 | assign:1, bitand:28 | src/kyoshin/cf/object/CActorParam.hpp:34 | 2 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam_UnkStruct3::unk70[@2].unk0` | u8 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x80 | assign:1, bitand:28 | src/kyoshin/cf/object/CActorParam.hpp:34 | 2 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectSelectorData::mFlags` | u32 | 0, 1, 2, 4, 0x100, 0x400, 0xfffffeff, 0xffffff00 | assign:1, bitand:13, bitor:1, packed:1, shift:1 | src/kyoshin/cf/object/CfObjectSelectorObj.hpp:93 | 17 |
| T1 | 57.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfPadData::mTurboPressButtonFlags` | u32 | 8, 0x2001, 0x4002, 0x8000, 0x8004, 0x10000, 0x10008, 0x2000000, 0x4000000 | bitand:200, bitor:1 | src/kyoshin/cf/CfPadData.hpp:18 | 26 |
| T1 | 56.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMoveEne::field_0x70` | u16 | 0, 1, 2, 4, 8, 0x10, 0x20, 0x3c, 0x40, 0x80, ...(+8) | arith:2, assign:9, bitand:18, bitor:10 | src/kyoshin/cf/CtrlMoveEne.hpp:56 | 1 |
| T1 | 55.5 | MODE_A_CONSTANTS_ONLY | param | `CamEvtCheckCapability::param2` | int | 0, 1, 2, 4, 8, 0x10, 0x20, 0x40 | bitand:7, eq:1 | src/kyoshin/cf/CfCamEvent_1.cpp:1024 | 1 |
| T1 | 55.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleManager::refreshBattleActors::param1` | int | 1, 2, 3, 4, 8, 0x10, 0x13, 0x20, 0x24, 0x40 | bitand:7, call_arg:27 | src/kyoshin/cf/CBattleManager.cpp:5194 | 4 |
| T1 | 54.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CVision::manageVisionSlotFx::flags` | u32 | 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, ...(+1) | bitand:11 | src/kyoshin/cf/CVision.cpp:1696 | 1 |
| T1 | 54.0 | MODE_A_CONSTANTS_ONLY | field | `ResInfoEntry::field_0x00` | u32 | 0, 8, 0x10, 0x40, 0x80, 0x200, 0x800, 0xfffff7ff, 0xffffffac, 0xffffffae | assign:2, bitand:10, bitor:2 | src/kyoshin/cf/IResInfo.hpp:178 | 2 |
| T1 | 54.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfCam::field_0x04` | u32 | 0, 0x10, 0x100, 0x220, 0x8000, 0x1000000, 0x4000000, 0x20000000 | assign:2, bitand:22, bitor:2 | src/kyoshin/cf/CfCamBase.hpp:60 | 6 |
| T1 | 54.0 | MODE_A_CONSTANTS_ONLY | global | `gEventSequenceFlags` | u32 | 1, 2, 0x20, 0x40, 0x100, 0xfffffeff, 0xffffffbf, 0xffffffdf | bitand:8, bitor:5, packed:1, shift:1 | src/kyoshin/code_800B06A4.cpp:46 | 4 |
| T1 | 53.0 | MODE_A_CONSTANTS_ONLY | local | `checkArtsFull::result` | int | 0, 2, 8, 0x10, 0x20, 0x40, 0x80, 0x100 | bitor:35, init:1 | src/kyoshin/cf/CArtsParam.cpp:383 | 1 |
| T1 | 52.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CREvtModelObjData::mFlags` | u32 | 1, 4, 8, 0x80, 0x400 | bitand:9 | src/kyoshin/realtimeevt/CREvtModelObj.hpp:24 | 1 |
| T1 | 52.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickObject::field_161` | u8 | 2, 4, 8, 0x10, 0x20, 0x40, 0x80 | bitand:9 | src/kyoshin/cf/CfGimmickObject.hpp:134 | 1 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | field | `CUIBattleManager::unk82` | u8 | -2, 0, 1, 2, 8, 0x10, 0x20, 0xdf, 0xef, 0xf7, ...(+3) | assign:1, bitand:16, bitor:9 | src/kyoshin/CUIBattleManager.hpp:118 | 1 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | param | `CamEvtMatchTypeFlag::param1` | int | 0, 1, 2, 4, 8, 0x10, 0x20 | bitand:6, eq:1 | src/kyoshin/cf/CfCamEvent_1.cpp:1038 | 1 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | field | `CfGimmickObjectStep::field_0E` | u8 | 1, 2, 4, 8, 0x10, 0x1c, 0x20, 0x40 | bitand:8 | src/kyoshin/cf/CfGimmickObject.hpp:59 | 1 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | param | `canAIUseArts::param2` | int | 0, 2, 4, 8, 0x10, 0x20, 0x200 | bitand:6, call_arg:1 | src/kyoshin/cf/CArtsParam.cpp:341 | 2 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionRing::unk4` | u16 | -17, -7, -2, 0, 1, 2, 4, 8, 0x10, 0xffef, ...(+2) | assign:1, bitand:20, bitor:8 | src/kyoshin/cf/object/CAIAction.hpp:59 | 105 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam_UnkStruct3::unk70[@?].unk0` | u8 | 1, 2, 4, 8, 0x10, 0x20, 0x80 | bitand:8 | src/kyoshin/cf/object/CActorParam.hpp:34 | 1 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CTaskGameCf::mFlags` | u32 | 0, 1, 2, 4, 8 | assign:2, bitand:5, bitor:5, packed:1, shift:1 | src/kyoshin/cf/CTaskGameCf.hpp:55 | 3 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfMapMineManager::MinePoint::(anonymous union)::mFlags` | u32 | 1, 0xff, 0x10000, 0x20000, 0x40000, 0x3fffff, 0xff00ffff, 0xffc00fff, 0xfff9ffff, 0xffff00ff, ...(+3) | bitand:10, bitor:2, packed:4, shift:13 | src/kyoshin/cf/CfMapMineManager.hpp:137 | 1 |
| T1 | 51.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfWalkActorObj::flags` | u32 | 8, 0x100, 0x4000, 0x8000, 0x10000, 0x20000 | bitand:6 | src/kyoshin/cfsys/CfObjectImplWalker.hpp:94 | 1 |
| T1 | 50.0 | MODE_A_CONSTANTS_ONLY | local | `CUICfManager::Move::flags` | u16 | 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80 | bitand:8 | src/kyoshin/CUICfManager.cpp:759 | 1 |
| T1 | 49.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMoveBase::mFlagsU16_1` | u16 | -9, -3, 0, 1, 2, 4, 8 | assign:1, bitand:5, bitor:4 | src/kyoshin/cf/CtrlMoveBase.hpp:38 | 1 |
| T1 | 48.0 | MODE_A_CONSTANTS_ONLY | field | `CActParamAnimOwner::field04` | u32 | 1, 2, 4, 8 | bitand:12 | src/kyoshin/action/CActParamAnimForeign.hpp:18 | 2 |
| T1 | 48.0 | MODE_A_CONSTANTS_ONLY | param | `CMenuBattleDamage::BtlDmg_SpawnPopup::param2` | u32 | 0, 8, 0x10, 0x20, 0x22, 0x40 | bitand:8, call_arg:1, eq:1 | src/kyoshin/menu/CMenuBattleDamage.cpp:359 | 1 |
| T1 | 48.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjEnumList::sObjInfo::field_18` | u8 | 0, 1, 0x10, 0x20, 0x40, 0x70 | assign:21, bitand:10, bitor:72 | src/kyoshin/cf/CfObjectEnumList.hpp:22 | 4 |
| T1 | 48.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectEne::field_0x45ca` | u16 | 0, 1, 2, 4, 6, 8, 0xfff9, 0xfffe | assign:1, bitand:10, bitor:4 | include/kyoshin/cf/object/CfObjectEne.hpp:48 | 6 |
| T1 | 48.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfResReloadParent::field_6C` | u32 | 1, 2, 0x10, 0x20, 0x30, 0xffd88c0c, 0xfffffffc, 0xfffffffd | bitand:9, bitor:3 | src/kyoshin/cf/CfResReloadImpl.hpp:53 | 1 |
| T1 | 48.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfSoundSlot::field_0x2A` | u16 | 0, 1, 2, 4, 8, 12, 0x10 | assign:7, bitand:4, bitor:6 | src/kyoshin/cf/CfSoundMan.hpp:105 | 1 |
| T1 | 48.0 | MODE_A_CONSTANTS_ONLY | global | `visionSharedStateFlags` | u8 | -2, 0, 1, 2, 0xfe | assign:1, bitand:11, bitor:3 | src/kyoshin/cf/chain/CChainImports.hpp:27 | 5 |
| T1 | 46.5 | MODE_A_CONSTANTS_ONLY | param | `BtlDmg_FilterNotifyDamage::param2` | u32 | 0, 1, 2, 4, 5, 6, 8, 9, 0x10, 0x20 | bitand:5, call_arg:16, eq:1 | src/kyoshin/menu/CMenuBattleDamage.cpp:326 | 5 |
| T1 | 46.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CCharEffect::mField2A8` | u32 | 0, 8, 0x10, 0x20, 0x40, 0x80, 0x200 | assign:1, bitand:7 | src/kyoshin/cf/CCharEffect.hpp:60 | 1 |
| T1 | 46.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CCharEffect::mFlags` | u16 | 0, 1, 2, 4 | assign:1, bitand:4, bitor:5 | src/kyoshin/cf/CCharEffect.hpp:55 | 2 |
| T1 | 46.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectEff::mFlagsA4` | u16 | -5, -2, 1, 2, 4 | assign:1, bitand:6, bitor:3 | src/kyoshin/cf/object/CfObjectEff.hpp:59 | 1 |
| T1 | 46.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfWalkTalkSrc::flags` | u32 | 1, 2, 4, 8, 0x10000 | bitand:5 | src/kyoshin/cfsys/CfObjectImplWalker.hpp:281 | 1 |
| T1 | 46.5 | MODE_A_CONSTANTS_ONLY | param | `driveVisionUpdate::param0` | int | 1, 2, 4, 8, 0x10 | bitand:5, call_arg:10 | src/kyoshin/menu/CMenuVision.cpp:467 | 2 |
| T1 | 46.5 | MODE_A_CONSTANTS_ONLY | param | `isVisionSlotAnimating::param0` | u32 | 1, 2, 4, 8, 0x10 | bitand:5, call_arg:1 | src/kyoshin/menu/CMenuVision.cpp:212 | 2 |
| T1 | 46.5 | MODE_A_CONSTANTS_ONLY | param | `restartVisionSlots::param0` | int | 1, 2, 4, 8, 0x10 | bitand:5, call_arg:5 | src/kyoshin/menu/CMenuVision.cpp:360 | 2 |
| T1 | 45.5 | MODE_A_CONSTANTS_ONLY | local | `canAIUseArts::result` | int | 1, 2, 4, 8, 0x10, 0x20, 0x80 | bitand:7 | src/kyoshin/cf/CArtsParam.cpp:342 | 1 |
| T1 | 45.0 | MODE_A_CONSTANTS_ONLY | field | `CfGimmickLodFrame::field_05` | u8 | -65, 1, 2, 4, 8, 0x20, 0x30 | bitand:8 | src/kyoshin/cf/CfGimmickObject.hpp:40 | 1 |
| T1 | 45.0 | MODE_A_CONSTANTS_ONLY | field | `CfGimmickObjectStep::field_08` | u16 | 1, 2, 4, 0x10, 0x40, 0x80 | bitand:6 | src/kyoshin/cf/CfGimmickObject.hpp:56 | 1 |
| T1 | 45.0 | MODE_A_CONSTANTS_ONLY | field | `ObjBBFlag::flagBB` | u8 | 1, 0xfe | bitand:86, bitor:3 | src/kyoshin/menu/CMenuEnemyState.cpp:197 | 1 |
| T1 | 45.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CREvtMem::flags` | u32 | 0, 2, 4, 0xfffffffb, 0xfffffffd | assign:1, bitand:8, bitor:2 | src/kyoshin/realtimeevt/CREvtMem.hpp:31 | 1 |
| T1 | 45.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectMove::mTarget[@0].field0C` | u32 | 2, 0x40, 0x400, 0x400000, 0xffffffdf | bitand:4, bitor:6 | src/kyoshin/action/CActParamAnim.hpp:279 | 5 |
| T1 | 45.0 | MODE_A_CONSTANTS_ONLY | global | `gmEnabledPadFlags` | u32 | 0, 0x310, 0x200000, 0x600230, 0xe01fe100, 0xff9ff90f, 0xff9ffdcf, 0xffffffff | assign:2, bitand:9, bitor:9 | src/kyoshin/cf/CfGameManager.cpp:252 | 1 |
| T1 | 42.5 | MODE_A_CONSTANTS_ONLY | local | `scanAcquireTarget::flags` | u32 | 4, 0x40, 0x40000, 0x80000, 0x400000, 0x2000000 | bitand:7 | src/kyoshin/code_800B06A4.cpp:4232 | 1 |
| T1 | 42.0 | MODE_A_CONSTANTS_ONLY | field | `CModelDispActor::flags` | u32 | 0x1000, 0x2000, 0x20000 | bitand:6 | src/kyoshin/menu/parts/CModelDispEquip.hpp:165 | 2 |
| T1 | 42.0 | MODE_A_CONSTANTS_ONLY | field | `CPcKizunaSlotEntry::byte14` | u8 | 1, 2 | bitand:13, bitor:8 | src/kyoshin/cf/object/CActorParamStatusTable.hpp:22 | 2 |
| T1 | 42.0 | MODE_A_CONSTANTS_ONLY | param | `CfGimmick_QueryTrigger::param0` | u32 | 4, 0x10, 0x21, 0x80, 0xc0 | bitand:6 | src/kyoshin/cf/CfGimmick.cpp:460 | 1 |
| T1 | 42.0 | MODE_A_CONSTANTS_ONLY | field | `CfPartsElem4C::field_20` | u16 | 1, 4, 8, 0x10, 0x40, 0xfff7 | bitand:6 | src/kyoshin/cf/CPartsChange.hpp:35 | 1 |
| T1 | 42.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CChainActor::unk6C` | u16 | -3, -2, 0, 1, 2 | assign:3, bitand:13, bitor:2, packed:2, shift:2 | src/kyoshin/cf/chain/CChainActor.hpp:21 | 127 |
| T1 | 42.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CFunc8008E760Obj::field_3374` | u32 | 0x100, 0x200, 0x400, 0x800, 0x10000 | bitand:6 | src/kyoshin/cf/CtrlMoveEne.hpp:329 | 1 |
| T1 | 42.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickEne::mState` | u8 | 1, 2, 4 | bitand:6 | src/kyoshin/cf/CfGimmickEne.hpp:67 | 1 |
| T1 | 42.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `cf::CfPadData::mHeldButtonFlags` | u32 | 15, 0x2001, 0x4002, 0x8004, 0x10008, 0x1e000, 0xfffe1fff, 0xfffe7fff, 0xffff9fff, 0xfffffff0 | bitand:18, bitxor:1 -> PadInputFlags | src/kyoshin/cf/CfPadData.hpp:15 | 2 |
| T1 | 42.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfResReloadParent::field_64` | u32 | 1, 4, 8, 0x10000, 0x8000000 | bitand:8, packed:2, shift:2 | src/kyoshin/cf/CfResReloadImpl.hpp:51 | 1 |
| T1 | 41.0 | MODE_A_CONSTANTS_ONLY | local | `GimObjApplyLodFrame::flags` | u8 | -65, 1, 2, 4, 8, 0x20, 0x30 | bitand:8 | src/kyoshin/cf/CfGimmickObject.cpp:857 | 1 |
| T1 | 40.5 | MODE_A_CONSTANTS_ONLY | field | `CfGimmickObjectStep::field_05` | u8 | -65, 0, 1, 2, 4, 8, 0x30 | bitand:7, eq:1, init:1 | src/kyoshin/cf/CfGimmickObject.hpp:53 | 1 |
| T1 | 39.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `CTaskGameEvt::mFlags` | u32 | 0, 1, 2, 0xfffffffd, 0xfffffffe | assign:1, bitand:4, bitor:2 -> CTaskGameEvt::(unnamed enum at src/kyoshin/CTaskGameEvt.hpp:18:5) | src/kyoshin/CTaskGameEvt.hpp:39 | 2 |
| T1 | 28.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `CCullFrustum::mFlags` | u32 | 3 | bitand:3 -> CCullFrustum::Flags | src/kyoshin/COccCulling.hpp:49 | 5 |
| T1 | 28.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `cf::CfPadData::mPrevHeldButtonFlags` | u32 | 15, 0x1e000 | bitand:2, bitxor:1 -> PadInputFlags | src/kyoshin/cf/CfPadData.hpp:16 | 1 |
| T1 | 26.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::ICamControlClassic::isLongHold11::v` | u32 | 0x20000, 0x40000, 0x80000, 0x100000 | bitand:4 -> PadInputFlags | src/kyoshin/cf/ICamControl.cpp:170 | 1 |
| T1 | 26.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `func_80104454::held` | u32 | 0x2000000, 0x4000000, 0x8000000, 0x10000000 | bitand:4 -> PadInputFlags | src/kyoshin/menu/CMenuArtsSelect.cpp:1316 | 1 |
| T1 | 25.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `COccCulling::addFrustum::param3` | u32 | 3 | bitand:1 -> CCullFrustum::Flags | src/kyoshin/COccCulling.cpp:52 | 1 |
| T1 | 24.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::ICamControl::isPadBit5::flags` | u32 | 0x10, 0x20 | bitand:3 -> PadInputFlags | src/kyoshin/cf/ICamControl.cpp:40 | 1 |
| T1 | 23.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `CTaskGameEvt::Move::flags` | u32 | 1, 2 | bitand:2 -> CTaskGameEvt::(unnamed enum at src/kyoshin/CTaskGameEvt.hpp:18:5) | src/kyoshin/CTaskGameEvt.cpp:39 | 1 |
| T1 | 23.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CSuddenCommu::dispatchAttacker::flags` | u32 | 0x40, 0x100 | bitand:2 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CSuddenCommu.cpp:329 | 1 |
| T1 | 23.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::ICamControlClassic::isPadBit5::v` | u32 | 0x200000, 0x400000, 0x8000000 | bitand:4 -> PadInputFlags | src/kyoshin/cf/ICamControl.cpp:139 | 1 |
| T1 | 21.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CBattleManager::func_800DCB54::tag` | u32 | 0x1000000, 0x2000000, 0x4000000 | bitand:3 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CBattleManager.cpp:2000 | 1 |
| T1 | 21.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CBattleManager::func_800DCB54::tag` | u32 | 0x1000000, 0x2000000, 0x4000000 | bitand:3 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CBattleManager.cpp:2247 | 1 |
| T1 | 19.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `cf::CfGameManager::getPad::param0` | int | 0, 7 | bitand:1, call_arg:1 -> WPADChannel | src/kyoshin/cf/CfGameManager.cpp:5554 | 2 |
| T1 | 19.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `cf::CfGameManager::setPad::param0` | u32 | 3, 7 | bitand:1, le:1 -> WPADChannel | src/kyoshin/cf/CfGameManager.cpp:5558 | 1 |
| T1 | 18.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CfPadTask::updateCfPadData::prevHoldFlags` | u32 | 15, 0x1e000 | bitand:2, bitxor:1 -> PadInputFlags | src/kyoshin/cf/CfPadTask.cpp:132 | 1 |
| T1 | 17.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `func_80104454::held` | u32 | 0x800, 0x1000 | bitand:2 -> PadInputFlags | src/kyoshin/menu/CMenuArtsSelect.cpp:1330 | 1 |
| T1 | 14.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CAIAction::tagDispatch::f` | u32 | 0x40000000, 0x80004000 | bitand:2 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/object/CAIAction.cpp:1373 | 1 |
| T1 | 12.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CBattleManager::func_800DCB54::tag` | u32 | 1 | bitand:1 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CBattleManager.cpp:1965 | 1 |
| T1 | 12.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `dispatchPassiveSkillInput::first` | u32 | 0x1000 | bitand:1 -> PadInputFlags | src/kyoshin/menu/CMenuPassiveSkill.cpp:255 | 1 |

## T2 nominal (107)

| Tier | Score | Action | Kind | Name | Type | Values | Ops / reuse | File:line | TUs |
|---|---:|---|---|---|---|---|---|---|---:|
| T2 | 126.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAttackParam::unk5C` | u16 | 0, 1, 2, 3, 4, 11 | arith:1, assign:2, eq:9, ne:6, switch:1, switch_case:3 | src/kyoshin/cf/CArtsSet.hpp:41 | 4 |
| T2 | 125.0 | MODE_A_CONSTANTS_ONLY | field | `CLoad::mAnimStep` | u8 | 0, 1, 2, 3 | assign:5, eq:2, ne:2, switch:1, switch_case:3 | src/kyoshin/CLoad.hpp:29 | 1 |
| T2 | 125.0 | MODE_A_CONSTANTS_ONLY | field | `CPcKizunagram::mStateByte2` | u8 | 0, 1, 2, 3 | assign:5, eq:2, ne:2, switch:1, switch_case:3 | src/kyoshin/CPcKizunagram.hpp:52 | 1 |
| T2 | 124.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxGridSubMenu::mAnimState` | u8 | 0, 1, 2, 3 | assign:5, eq:1, ne:4, switch:1, switch_case:2 | src/kyoshin/CItemBoxGridSubMenu.hpp:29 | 1 |
| T2 | 122.5 | MODE_A_CONSTANTS_ONLY | field | `CPcSelectCursor::field44` | u32 | 0, 1, 2, 3, 4 | assign:8, eq:3, ne:2, switch:1, switch_case:3 | src/kyoshin/menu/CMenuEnemyState.hpp:80 | 1 |
| T2 | 121.0 | MODE_A_CONSTANTS_ONLY | field | `CModelDisp::mFadeState` | u8 | 0, 1, 2, 3 | assign:5, eq:1, ne:1, switch:1, switch_case:3 | src/kyoshin/CModelDisp.hpp:41 | 1 |
| T2 | 120.5 | MODE_A_CONSTANTS_ONLY | field | `CPresentWin::mField37` | u8 | 0, 1, 2, 3, 4 | assign:7, eq:1, ne:3, switch:1, switch_case:3 | src/kyoshin/CPresentWinClass.hpp:32 | 1 |
| T2 | 120.0 | MODE_A_CONSTANTS_ONLY | field | `CFade::mFadeState` | u8 | 0, 1, 2, 3 | assign:5, eq:3, switch:1, switch_case:2 | src/kyoshin/CFade.hpp:44 | 2 |
| T2 | 120.0 | MODE_A_CONSTANTS_ONLY | field | `CScrollBar::mState` | u8 | 0, 1, 2, 3 | assign:5, eq:2, ne:1, switch:1, switch_case:2 | src/kyoshin/CScrollBar.hpp:37 | 1 |
| T2 | 120.0 | MODE_A_CONSTANTS_ONLY | field | `CSelShopWin::mAnimState` | u8 | 0, 1, 2, 3 | assign:5, eq:1, ne:2, switch:1, switch_case:2 | src/kyoshin/CSelShopWin.hpp:68 | 2 |
| T2 | 119.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CChainState::field_0` | s16 | 0, 1, 2, 3 | assign:6, eq:6, incdec:2, ne:25, switch:1, switch_case:3 | src/kyoshin/cf/chain/CChainTimer.hpp:42 | 16 |
| T2 | 118.5 | MODE_A_CONSTANTS_ONLY | field | `CMCEffCylinder::unk4` | u8 | 0, 1, 2, 3, 4 | assign:7, eq:3, switch:1, switch_case:3 | src/kyoshin/makecrystal/CMCEffStart.hpp:237 | 1 |
| T2 | 118.0 | MODE_A_CONSTANTS_ONLY | field | `CLPPageInfo::mState` | u8 | 0, 1, 2, 3 | assign:5, ne:2, switch:1, switch_case:2 | src/kyoshin/CCollepedia.hpp:126 | 1 |
| T2 | 118.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CBattleStateEntry::unk2E` | u16 | 0, 6, 9, 10, 11, 12, 15, 0x10, 0x11, 0x2e, ...(+23) | assign:3, call_arg:85, eq:9, ne:2 | src/kyoshin/cf/object/CBattleState.hpp:56 | 4 |
| T2 | 114.0 | MODE_A_CONSTANTS_ONLY | field | `UI::CPassiveSkill::field_25` | u8 | 0, 1, 2, 3 | assign:5, eq:3, ne:1, switch:1, switch_case:2 | src/kyoshin/CPassiveSkill.hpp:252 | 1 |
| T2 | 113.5 | MODE_A_CONSTANTS_ONLY | field | `CfMapItem::(anonymous union)::(anonymous struct)::field_02` | s16 | 0, 1, 2, 3, 4 | assign:5, eq:2, switch:1, switch_case:3 | src/kyoshin/cf/CfMapItemManager.hpp:54 | 2 |
| T2 | 112.0 | MODE_A_CONSTANTS_ONLY | field | `CExchangeWin::_26` | u8 | 0, 1, 2, 3 | assign:5, eq:1, ne:2, switch:1, switch_case:2 | src/kyoshin/CExchangeWin.hpp:48 | 1 |
| T2 | 111.0 | MODE_A_CONSTANTS_ONLY | field | `CfNandEvent::mType` | u16 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+13) | assign:1, call_arg:28, eq:24, ne:1 | src/kyoshin/cf/CfNandManager.hpp:35 | 3 |
| T2 | 110.0 | MODE_A_CONSTANTS_ONLY | field | `CMCEffSuccess::unk4` | u8 | 0, 1, 2, 3 | assign:5, eq:1, ne:1, switch:1, switch_case:2 | src/kyoshin/makecrystal/CMCEffStart.hpp:119 | 1 |
| T2 | 105.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam::unk335A` | s16 | 0, 1, 2, 3, 4 | assign:10, call_arg:16, eq:23, le:1, ne:6 | src/kyoshin/cf/object/CActorParam.hpp:761 | 1 |
| T2 | 103.0 | MODE_A_CONSTANTS_ONLY | param | `CfCmd_PickChain::param2` | int | 0, 1, 2, 3, 4, 7, 8 | call_arg:7, eq:8, le:1 | src/kyoshin/cf/code_8018F8D8.cpp:951 | 3 |
| T2 | 103.0 | MODE_A_CONSTANTS_ONLY | field | `UI_PassiveSkillInit::field_1B` | u8 | 0, 1 | assign:3, eq:2, switch:1, switch_case:2 | src/kyoshin/CPassiveSkill.hpp:38 | 1 |
| T2 | 102.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlNpc::field_C0` | u16 | 0, 1, 2, 3, 4, 5, 6 | assign:5, call_arg:6, eq:5 | src/kyoshin/cf/CtrlNpc.hpp:72 | 2 |
| T2 | 102.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuKeyAssign::mField_78` | u32 | 0, 1, 3, 14, 15, 0x10, 0x11, 0x13, 0x14, 0x15, ...(+6) | assign:2, call_arg:40, eq:2 | src/kyoshin/menu/CMenuKeyAssign.hpp:32 | 1 |
| T2 | 102.0 | MODE_A_CONSTANTS_ONLY | param | `UI::CPassiveSkillLine::refreshSkillCell::param0` | int | 0, 1, 2, 3 | call_arg:4, eq:1, switch:1, switch_case:3 | src/kyoshin/CPassiveSkill.cpp:547 | 1 |
| T2 | 101.0 | MODE_A_CONSTANTS_ONLY | field | `SymbolMarkEntry::kindId` | u32 | 0, 5, 7, 9, 10, 12, 15, 0x10, 0x15, 0x16, ...(+2) | arith:1, assign:1, call_arg:18, eq:7 | src/kyoshin/menu/CMenuSymbolMark.hpp:18 | 1 |
| T2 | 97.0 | MODE_A_CONSTANTS_ONLY | field | `CfNandSaveTagBlock::length` | u32 | 0x30, 0x50, 0x3b0, 0x410, 0x1230, 0x6c50, 0xa010, 0x12130, 0x157f0 | call_arg:12, ne:10 | src/kyoshin/cf/CfNandManager.hpp:510 | 1 |
| T2 | 97.0 | MODE_A_CONSTANTS_ONLY | param | `bdatPcPartsRes::param2` | u32 | 0, 1, 2, 3, 4, 5, 6 | call_arg:15, eq:6, lt:1, ne:1 | src/kyoshin/cf/CfBdat.cpp:330 | 4 |
| T2 | 97.0 | MODE_A_CONSTANTS_ONLY | param | `startAnimSlot::param1` | u32 | 0, 1, 3, 6, 0x12, 0x1f, 0x21, 0x22, 0x23, 0x24, ...(+3) | arith:1, call_arg:27, eq:3 | src/kyoshin/action/CActParamAnim.cpp:374 | 6 |
| T2 | 96.0 | MODE_B1_ENUM_TYPE_32BIT | return | `CEquipChange::MapCursorToCat::return` | int | 2, 3, 4, 5, 6, 7, 8 | eq:10, return:7 | src/kyoshin/CEquipChange.cpp:1530 | 2 |
| T2 | 96.0 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CHelp_Target::mType` | s32 | 1, 2, 3 | call_arg:3, switch:1, switch_case:3 | src/kyoshin/help/CHelp_Target.hpp:16 | 2 |
| T2 | 95.0 | MODE_A_CONSTANTS_ONLY | param | `CMenuSymbolMark::SymMark_Store::param0` | u32 | 5, 7, 9, 10, 12, 15, 0x10, 0x15, 0x16, 0x17, ...(+1) | arith:1, call_arg:18, eq:7 | src/kyoshin/menu/CMenuSymbolMark.cpp:476 | 1 |
| T2 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `CTalkWindow::mPageIndex` | u32 | 0, 1, 3 | assign:1, eq:3, switch:1, switch_case:3 | src/kyoshin/CTalkWindow.hpp:73 | 1 |
| T2 | 95.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlObjectParamArtsBlock::field_1A` | u16 | 0, 1, 2, 3 | ne:2, switch:1, switch_case:3 | src/kyoshin/cf/CtrlObjectParam.hpp:220 | 3 |
| T2 | 95.0 | MODE_A_CONSTANTS_ONLY | param | `dispatchItemLoad::param1` | u32 | 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+41) | call_arg:98, lt:2, ne:3 | src/kyoshin/cf/object/CActorParam.cpp:244 | 16 |
| T2 | 92.0 | MODE_A_CONSTANTS_ONLY | field | `CMMClock::mState` | u8 | 0, 1, 2, 3 | assign:6, switch:1, switch_case:3 | src/kyoshin/CMiniMap.hpp:98 | 1 |
| T2 | 92.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuLvUpEntry::mState` | u8 | 0, 1, 2, 3 | assign:9, switch:1, switch_case:3 | src/kyoshin/menu/CMenuLvUp.hpp:21 | 1 |
| T2 | 92.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuPause::mState` | u8 | 0, 1, 2, 3 | assign:6, ne:1, switch:1, switch_case:3 | src/kyoshin/menu/CMenuPause.hpp:35 | 5 |
| T2 | 92.0 | MODE_A_CONSTANTS_ONLY | field | `CSimpleEveTalkWin::mWindowState` | u8 | 0, 1, 2, 3 | assign:4, switch:1, switch_case:3 | src/kyoshin/CSimpleEveTalkWin.hpp:54 | 1 |
| T2 | 92.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CSuddenCommu::field_C` | s16 | 0, 1, 2, 3, 4 | assign:2, call_arg:3, eq:5, ne:2 | src/kyoshin/cf/CSuddenCommu.hpp:25 | 1 |
| T2 | 89.0 | MODE_A_CONSTANTS_ONLY | field | `CSLSub::mState` | u8 | 0, 1, 2, 3 | assign:7, switch:1, switch_case:2 | src/kyoshin/CSaveLoad.hpp:56 | 1 |
| T2 | 89.0 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CAIActionSlot::unk1C` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+6) | assign:67, eq:5, ge:1, le:1, ne:3 | src/kyoshin/cf/object/CAIActionSlot.hpp:73 | 129 |
| T2 | 88.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuFade::mMoveState` | s32 | 0, 1, 2 | assign:4, switch:1, switch_case:3 | src/kyoshin/menu/CMenuFade.hpp:35 | 1 |
| T2 | 88.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuUpdate::mMode` | u32 | 0, 1, 2 | assign:5, switch:1, switch_case:3 | src/kyoshin/menu/CMenuUpdate.hpp:78 | 1 |
| T2 | 87.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CActParamAnim::field374` | s32 | 0, 1, 2, 4, 5, 10, 11, 15 | assign:2, call_arg:6, eq:8, ne:1 | src/kyoshin/action/CActParamAnim.hpp:282 | 5 |
| T2 | 85.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectColl::field_0x94` | u32 | 0, 1, 2, 3, 4, 5, 6 | assign:11, eq:12 | src/kyoshin/cf/object/CfObjectColl.hpp:81 | 12 |
| T2 | 85.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxGrid::field_527` | u8 | 0, 1, 2, 3, 4 | call_arg:7, eq:15, ne:7 | src/kyoshin/CItemBoxGrid.hpp:383 | 1 |
| T2 | 85.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxInfo::mKind` | u8 | 0, 1, 2, 3, 4 | arith:1, call_arg:5, eq:4, gt:3, ne:7 | src/kyoshin/CItemBoxInfo.hpp:209 | 1 |
| T2 | 84.5 | MODE_A_CONSTANTS_ONLY | field | `CKizunaLine::field14` | u8 | 0, 1, 2, 3, 4 | assign:5, eq:1, switch:1, switch_case:2 | src/kyoshin/CKizunagram.hpp:86 | 1 |
| T2 | 83.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CAIAction::installArts::param0` | u32 | 0, 0x63, 0x65, 0x70 | assign:3, call_arg:3, eq:1, ne:1 | src/kyoshin/cf/object/CAIAction.cpp:2864 | 3 |
| T2 | 82.0 | MODE_A_CONSTANTS_ONLY | return | `cf::CChainActorPc::getCharaId::return` | int | 3, 4, 5, 6, 8, 9, 10, 11, 12 | eq:1, ne:3, return:6 | src/kyoshin/cf/chain/CChainActorPc.cpp:211 | 1 |
| T2 | 81.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxGrid::CItemBoxGrid::param0` | u8 | 0, 1, 2, 4 | call_arg:7, eq:3 | src/kyoshin/CItemBoxGrid.cpp:2232 | 6 |
| T2 | 81.0 | MODE_A_CONSTANTS_ONLY | param | `CtrlWork::testModePhase::param2` | int | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+2) | eq:12 | src/kyoshin/code_801A929C.cpp:655 | 1 |
| T2 | 81.0 | MODE_A_CONSTANTS_ONLY | field | `TalkListEntry::mEntryType` | s8 | -1, 0, 1, 2, 3 | assign:1, call_arg:4, eq:3, ne:1 | src/kyoshin/CKizunaTalkList.hpp:82 | 3 |
| T2 | 81.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CSuddenCommu::tryStart::param1` | int | 0, 1, 2, 3 | call_arg:3, eq:4 | src/kyoshin/cf/CSuddenCommu.cpp:489 | 1 |
| T2 | 81.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMoveEne::mPartsMode` | s16 | 0, 1, 2, 3 | assign:4, eq:2, ne:7 | src/kyoshin/cf/CtrlMoveEne.hpp:81 | 1 |
| T2 | 80.5 | MODE_A_CONSTANTS_ONLY | field | `CKizunagram::field3A` | u8 | 0, 1, 2 | assign:8, switch:1, switch_case:3 | src/kyoshin/CKizunagram.hpp:173 | 1 |
| T2 | 80.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuArtsSelect::unk29C` | s32 | 9, 10, 11 | assign:5, switch:1, switch_case:3 | src/kyoshin/menu/CMenuArtsSelect.hpp:131 | 1 |
| T2 | 80.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuArtsSelect::unk2A0[@?]` | s32 | 9, 10, 11 | assign:4, switch:1, switch_case:3 | src/kyoshin/menu/CMenuArtsSelect.hpp:132 | 1 |
| T2 | 79.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CSuddenCommu::field_14` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ...(+4) | assign:18, eq:1, ne:2 | src/kyoshin/cf/CSuddenCommu.hpp:28 | 1 |
| T2 | 77.5 | MODE_A_CONSTANTS_ONLY | field | `CTitle::field_0x24` | u8 | 0, 1, 2, 3, 4, 5, 6 | assign:8, eq:3, ne:3 | src/kyoshin/CTitle.hpp:129 | 1 |
| T2 | 77.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CBattleStateEntry::unk04` | u32 | 0, 5, 6, 7, 8, 14, 15, 0x12, 0x13, 0x17, ...(+15) | assign:18, call_arg:28, ne:1 | src/kyoshin/cf/object/CBattleState.hpp:43 | 4 |
| T2 | 77.0 | MODE_A_CONSTANTS_ONLY | field | `CfNandPendingEvent::mType` | u16 | 0, 1, 2, 3, 4, 5, 8, 9, 10, 11, ...(+4) | assign:5, eq:17, ne:1 | src/kyoshin/cf/CfNandManager.hpp:80 | 1 |
| T2 | 77.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CCharEffect::updateSlot::param0` | u32 | 3, 4, 5, 6, 7, 9, 0x20 | arith:1, bit_index:1, call_arg:6, eq:2, ge:1, le:1 | src/kyoshin/cf/CCharEffect.cpp:323 | 1 |
| T2 | 77.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGameManager::func_800838F4::param0` | u32 | 0, 1, 2 | call_arg:3, eq:3 | src/kyoshin/cf/CfGameManager.cpp:4323 | 1 |
| T2 | 77.0 | MODE_A_CONSTANTS_ONLY | global | `gmTransitionIndex` | s16 | -1, 0, 1, 2, 5, 6, 7, 8, 9, 15, ...(+2) | assign:12, eq:1, init:2, ne:1 | src/kyoshin/cf/CfGameManager.cpp:295 | 1 |
| T2 | 76.0 | MODE_A_CONSTANTS_ONLY | param | `crystalListUpdateSlot::param3` | int | 0, 1, 2 | switch:1, switch_case:3 | src/kyoshin/makecrystal/CMCCrystalList.cpp:324 | 1 |
| T2 | 75.5 | MODE_A_CONSTANTS_ONLY | field | `CTitleMenu::field_0x26` | u8 | 0, 1, 2, 3, 4, 5, 6 | assign:9, eq:4, ne:1 | src/kyoshin/CTitle.hpp:78 | 1 |
| T2 | 75.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxLine::CItemBoxLine::param1` | u8 | 0, 1, 2 | call_arg:4, eq:2 | src/kyoshin/CItemBoxLine.cpp:643 | 3 |
| T2 | 75.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CtrlObjectParamSlots::insertEntry::param2` | int | -1, 0, 1, 2, 3 | call_arg:7, ne:2 | src/kyoshin/cf/CtrlObjectParam.cpp:574 | 2 |
| T2 | 74.0 | MODE_A_CONSTANTS_ONLY | field | `CBaseCur::mActive` | u8 | 0, 1 | assign:4, switch:1, switch_case:2 | src/kyoshin/CBaseCur.hpp:55 | 2 |
| T2 | 74.0 | MODE_A_CONSTANTS_ONLY | field | `CPcKizunagram::mByte44` | u8 | 0, 1 | assign:3, switch:1, switch_case:2 | src/kyoshin/CPcKizunagram.hpp:57 | 1 |
| T2 | 73.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBlock_setKindFlag::param2` | u32 | 2, 4, 5, 6, 7, 8 | call_arg:1, eq:12 | src/kyoshin/cf/CItem.cpp:967 | 2 |
| T2 | 73.0 | MODE_A_CONSTANTS_ONLY | param | `MenuSnd_StopSlot_882AC::param2` | u32 | 1, 2 | call_arg:15, eq:2, ne:1 | src/kyoshin/menu/code_80187F14.cpp:306 | 1 |
| T2 | 73.0 | MODE_A_CONSTANTS_ONLY | param | `MenuUpdate_SpawnProcessForMode::param2` | int | 1, 2, 6 | call_arg:3, eq:2 | src/kyoshin/menu/CMenuUpdate.cpp:155 | 2 |
| T2 | 73.0 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CREvtModelObj::mFileState` | s32 | 0, 1, 2, 3 | assign:4, eq:5 | src/kyoshin/realtimeevt/CREvtModelObj.hpp:60 | 1 |
| T2 | 73.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CREvtModelPc::mStatus[@?]` | s32 | 0, 1, 2, 3 | assign:5, eq:5 | src/kyoshin/realtimeevt/CREvtModelPc.hpp:48 | 1 |
| T2 | 73.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfMapEffectManager::matchKind::param2` | int | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+2) | eq:12 | src/kyoshin/cf/CfMapEffectManager.cpp:393 | 1 |
| T2 | 72.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuFade::mState` | s32 | 0, 1, 2 | eq:1, switch:1, switch_case:3 | src/kyoshin/menu/CMenuFade.hpp:36 | 1 |
| T2 | 72.0 | MODE_A_CONSTANTS_ONLY | field | `CfMoveSndParam::mode` | u8 | 0, 1, 2 | switch:1, switch_case:3 | src/kyoshin/cfsys/CfObjectImplMove.hpp:308 | 1 |
| T2 | 72.0 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CREvtEffect::mType` | s32 | 0, 1, 2 | assign:2, switch:1, switch_case:3 | src/kyoshin/realtimeevt/CREvtEffect.hpp:107 | 1 |
| T2 | 72.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGimmickObject::clrFlag::param0` | u32 | 1, 2, 4, 8, 0x20, 0x40, 0x400, 0x4000, 0x18000, 0x18600, ...(+12) | bitand:1, call_arg:32 | src/kyoshin/cf/CfGimmickObject.hpp:107 | 2 |
| T2 | 72.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjEnumList::field_3038` | u32 | 0, 1, 2, 0x800, 0x802, 0x900, 0xa00, 0x1000, 0x2802, 0x8802 | assign:6, call_arg:141 | src/kyoshin/cf/CfObjectEnumList.hpp:42 | 1 |
| T2 | 72.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlObjectParamEntry::field_00` | u16 | 1, 3, 4, 8, 9, 12 | arith:1, assign:1, eq:14, ge:2, init:1, lt:1 | src/kyoshin/cf/CtrlObjectParam.hpp:260 | 2 |
| T2 | 71.5 | MODE_A_CONSTANTS_ONLY | field | `CFlagBuffer::mFlagMemoryState` | u32 | 0, 1, 2, 0xfc, 0xfd, 0xfe, 0xff | arith:1, assign:5, eq:4, ge:1 | src/kyoshin/CUIWindowManagerApi.hpp:41 | 1 |
| T2 | 71.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattleDamageQueue::mFlag` | u8 | 0, 1, 2 | assign:6, eq:5, ne:1 | src/kyoshin/menu/CMenuBattleDamageQueue.hpp:38 | 2 |
| T2 | 71.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuSelectShop::mSelIndex` | u32 | 0, 1, 2 | arith:2, assign:3, ge:1, switch:1, switch_case:3 | src/kyoshin/menu/CMenuSelectShop.hpp:61 | 1 |
| T2 | 71.0 | MODE_A_CONSTANTS_ONLY | param | `CModelDispEquip::SwapPartyEquip::param1` | int | 0, 1 | switch:1, switch_case:2 | src/kyoshin/menu/parts/CModelDispEquip.cpp:884 | 1 |
| T2 | 71.0 | MODE_A_CONSTANTS_ONLY | param | `CModelDispEquip::SwapWeaponEquip::param1` | int | 0, 1 | switch:1, switch_case:2 | src/kyoshin/menu/parts/CModelDispEquip.cpp:943 | 1 |
| T2 | 71.0 | MODE_A_CONSTANTS_ONLY | field | `CfCamEventManager::field_0x3E` | s16 | 0, 8, 9, 10, 0x2b | assign:1, call_arg:3, eq:5 | src/kyoshin/cf/CfCamEventManager.hpp:121 | 1 |
| T2 | 71.0 | MODE_A_CONSTANTS_ONLY | param | `ParseDigitStr::param1` | int | 1, 2, 3, 4 | call_arg:21, eq:4 | src/kyoshin/code_800AA008.cpp:68 | 1 |
| T2 | 71.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGameManager::func_8008566C::param0` | u32 | 0, 15, 0x14, 0x1e | call_arg:14, eq:1, ne:1 | src/kyoshin/cf/CfGameManager.cpp:4962 | 4 |
| T2 | 71.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CtrlObjectParamEntry::writeEquipSlot::param0` | u32 | 0, 1, 2, 3, 4, 5 | arith:2, call_arg:6, eq:2, gt:2 | src/kyoshin/cf/CtrlObjectParam.cpp:306 | 1 |
| T2 | 71.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CtrlObjectParamSlots::insertEntry::param1` | int | 1, 2 | call_arg:8, eq:2 | src/kyoshin/cf/CtrlObjectParam.cpp:574 | 3 |
| T2 | 70.0 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CActorParam::unk15F0` | s32 | 0, 1, 2 | assign:3, eq:9, ne:3 | src/kyoshin/cf/object/CActorParam.hpp:712 | 10 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CObjectState::clearStateFlags8::param0` | int | -2147483648, 1, 11, 0x3f, 0x1000, 0x2000, 0x4000, 0x200000, 0x400000, 0x800000, ...(+2) | bitand:1, call_arg:40 | src/kyoshin/cf/CfGameManager.cpp:713 | 11 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfCamFollow::setClear1D4::param0` | u32 | 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, ...(+18) | call_arg:32 | src/kyoshin/cf/CfCam.cpp:710 | 1 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGameManager::isGlobalCamFlagSet::param0` | int | -1415315456, -1348206592, -1075576832, 4, 0x100, 0x200, 0x400, 0x980, 0x1000, 0x40000, ...(+6) | bitand:1, call_arg:105 | src/kyoshin/cf/CfCam.cpp:1942 | 36 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGimmickObject::isFlag::param0` | u32 | 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, ...(+16) | bitand:1, call_arg:41 | src/kyoshin/cf/CfGimmickObject.hpp:103 | 2 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGimmickObject::setFlag::param0` | u32 | 1, 8, 0x20, 0x40, 0x80, 0x400, 0x2000, 0x4000, 0x20000, 0x40000, ...(+8) | bitor:1, call_arg:22 | src/kyoshin/cf/CfGimmickObject.hpp:106 | 2 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfNandManager::queueEvent::param3` | u16 | 1, 3, 4, 6, 7, 8, 9, 10, 11, 12, ...(+8) | call_arg:28 | src/kyoshin/cf/CfNandManager.hpp:177 | 3 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImpl::hasAnyFlags::param0` | u32 | 2, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, ...(+2) | bitand:1, call_arg:50 | src/kyoshin/plugin/pluginUi.cpp:70 | 9 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectMove::setAnimModeArgs::param0` | int | 1, 3, 4, 5, 11, 12, 0x11, 0x1b, 0x1c, 0x1d, ...(+10) | call_arg:106 | src/kyoshin/cf/object/CfObjectMove.cpp:1417 | 22 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cfCam_andcUnk04::param1` | int | 0x10, 0x20, 0x40, 0x100, 0x400, 0x800, 0x1000, 0x1200, 0x2000, 0x8000, ...(+8) | bitand:1, call_arg:42 | src/kyoshin/cf/CfCam.cpp:436 | 5 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cfCam_maskUnk1D4::param1` | int | 1, 2, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, ...(+19) | bitand:1, call_arg:74 | src/kyoshin/cf/CfCam.cpp:728 | 1 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cfCam_setClear04::param1` | u32 | 3, 4, 8, 0x10, 0x20, 0x40, 0x100, 0x400, 0x800, 0x1000, ...(+10) | bitand:1, bitor:1, call_arg:42 | src/kyoshin/cf/CfCam.cpp:429 | 7 |
| T2 | 70.0 | MODE_A_CONSTANTS_ONLY | param | `cfCam_testUnk04M::param1` | int | 1, 2, 3, 4, 8, 0x10, 0x20, 0x40, 0x100, 0x400, ...(+18) | bitand:1, call_arg:60 | src/kyoshin/cf/CfCam.cpp:548 | 1 |

## T2 bitflags (711)

| Tier | Score | Action | Kind | Name | Type | Values | Ops / reuse | File:line | TUs |
|---|---:|---|---|---|---|---|---|---|---:|
| T2 | 39.0 | MODE_A_CONSTANTS_ONLY | field | `CREvtModelMapNameInfo::mLoadFlags` | u32 | 1, 2, 0x40 | bitand:4 | src/kyoshin/realtimeevt/CREvtModelMap.hpp:22 | 1 |
| T2 | 39.0 | MODE_A_CONSTANTS_ONLY | field | `CREvtModelPcEvtData::mLoadFlags` | u32 | 1, 2 | bitand:6 | src/kyoshin/realtimeevt/CREvtModelPc.cpp:73 | 1 |
| T2 | 39.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CInfoCf::mFlags` | u32 | 0, 1, 2, 0xfffffffe | assign:1, bitand:4, bitor:2 | src/kyoshin/cf/CInfoCf.hpp:38 | 2 |
| T2 | 39.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickWarp::mRectypeB` | u8 | 1, 8 | bitand:6 | src/kyoshin/cf/CfGimmickWarp.hpp:45 | 1 |
| T2 | 39.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfNandManager::mCheckResult` | u32 | 0, 1, 4, 0x80000000 | assign:6, bitand:4, eq:1, init:1 | src/kyoshin/cf/CfNandManager.hpp:170 | 1 |
| T2 | 39.0 | MODE_A_CONSTANTS_ONLY | return | `checkArtsFull::return` | int | 0, 1, 0x20, 0x80, 0xc0, 0xd0, 0x100, 0xfff | bitand:7, bitor:1, eq:2, ne:2, return:2 | src/kyoshin/cf/CArtsParam.cpp:379 | 4 |
| T2 | 38.5 | MODE_A_CONSTANTS_ONLY | field | `CTaskGame::unk7C` | u32 | 0, 2, 0x40, 0x80, 0x100, 0x200, 0x400 | assign:2, bitand:5, ge:1, incdec:1 | src/kyoshin/CTaskGame.hpp:148 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | field | `B8524Data::flags64` | u32 | 4, 0x100, 0x200 | bitand:3 | include/kyoshin/code_800B06A4.hpp:2042 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | field | `CActParamDataSub::mField04` | u32 | 0, 8, 0x10, 0x20, 0x100000 | assign:5, bitand:5 | src/kyoshin/action/CActParamData.hpp:36 | 2 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | field | `CQuestLogPadData::mTurboPressButtonFlags` | u32 | 8, 0x2001, 0x4002, 0x8004, 0x10000 | bitand:5 | src/kyoshin/menu/CMenuQuestLog.hpp:74 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CFunc8008A2C8F60::field_C` | u32 | 2, 0x2000, 0x4000, 0x800000, 0xff7fffff | bitand:2, bitor:3 | src/kyoshin/cf/CtrlMoveEne.hpp:181 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickEne::mLodOp[@?]` | u8 | 0, 1, 2, 4, 8 | bitand:5, ne:1 | src/kyoshin/cf/CfGimmickEne.hpp:60 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickItem::field_9C` | u8 | 1, 2, 3, 4, 8 | bitand:5, eq:3 | src/kyoshin/cf/CfGimmickItem.hpp:40 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickObject::field_A4[@?].field_0E` | u8 | 0, 1, 2, 0x1c, 0x20, 0x40 | bitand:5, init:1 | src/kyoshin/cf/CfGimmickObject.hpp:59 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterInRange::param1` | u32 | 0, 1, 2, 8 | bitand:3, call_arg:26 | src/kyoshin/cf/CfObjectEnumList.cpp:1116 | 10 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterInSweep::param4` | u32 | 1, 2, 8 | bitand:3 | src/kyoshin/cf/CfObjectEnumList.cpp:1358 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::rebuildByDistanceCone::param1` | u32 | 0, 1, 2, 8 | bitand:3, call_arg:2 | src/kyoshin/cf/CfObjectEnumList.cpp:1183 | 3 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::rebuildByDualCone::param1` | u32 | 1, 2, 8 | bitand:3 | src/kyoshin/cf/CfObjectEnumList.cpp:1257 | 1 |
| T2 | 37.5 | MODE_A_CONSTANTS_ONLY | global | `gEventWindowFlags` | u16 | -2, 0, 1, 0xfffe, 0xfffffffe | assign:1, bitand:6, bitor:1, init:1 | src/kyoshin/menu/code_80187F14.cpp:18 | 3 |
| T2 | 36.5 | MODE_A_CONSTANTS_ONLY | local | `GimObjActivateStepRange::flags` | int | 0, 1, 2, 4, 8, 0x30 | bitand:7, eq:1, init:1 | src/kyoshin/cf/CfGimmickObject.cpp:492 | 1 |
| T2 | 36.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CVisionSub::decodeFlagPriority::flags` | u32 | 1, 2, 4, 8, 0x10 | bitand:5 | src/kyoshin/cf/code_800F42AC.cpp:119 | 1 |
| T2 | 36.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CfObjectMove::initAnimTarget::flags` | u32 | 1, 2, 4, 8, 0x100 | bitand:5 | src/kyoshin/cf/object/CfObjectMove.cpp:774 | 1 |
| T2 | 36.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CfObjectMove::tickSpeed::flags` | u32 | 2, 4, 8, 0x100, 0x80000000 | bitand:5 | src/kyoshin/cf/object/CfObjectMove.cpp:583 | 1 |
| T2 | 36.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CtrlMovePC::updateTop::fl` | u16 | 1, 4, 8, 12, 0x10, 0x20, 0x30 | bitand:9 | src/kyoshin/cf/CtrlMovePC.cpp:1348 | 1 |
| T2 | 36.5 | MODE_A_CONSTANTS_ONLY | local | `func_800BBC0C::flags` | u32 | 2, 4, 8, 0x80, 0x100 | bitand:5 | src/kyoshin/cf/object/CfObjectModel.cpp:800 | 1 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `B7AF0Obj::flags68` | u32 | 0x10000, 0x80000, 0x700000 | bitand:3, bitor:1 | include/kyoshin/code_800B06A4.hpp:943 | 1 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `B8524Data::flags68` | u32 | 0x20, 0x40, 0x70 | bitand:4 | include/kyoshin/code_800B06A4.hpp:2043 | 1 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `TagParam::field_01` | u8 | 0, 1, 2, 4 | assign:3, bitand:3, bitor:3 | src/kyoshin/CTagProcessorBase.hpp:15 | 2 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParamStatusTable::idBits[@?]` | u32 |  | bitand:13, bitor:2 | src/kyoshin/cf/object/CActorParamStatusTable.hpp:59 | 55 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CBattleState::unk15AC[@?]` | u32 |  | bitand:10, bitor:2 | src/kyoshin/cf/object/CBattleState.hpp:133 | 1 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CCharEffect::mEffects[@?].mFlags68` | u32 | 0x40 | bitor:6 | src/kyoshin/cf/object/CfObject.hpp:310 | 1 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickElv::mRectypeC` | u8 | 1, 5, 0x10 | bitand:4 | src/kyoshin/cf/CfGimmickElv.hpp:55 | 1 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickElv::mRectypeD` | u8 | 1, 5, 0x10 | bitand:4 | src/kyoshin/cf/CfGimmickElv.hpp:56 | 1 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObj3F60View::field_4EC` | u32 | 4, 0x80, 0x40000, 0x100000 | bitand:3, bitor:1 | src/kyoshin/cf/CtrlMoveEne.hpp:154 | 1 |
| T2 | 36.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectColl::field_0x158` | u16 | 0, 1, 0x100, 0x200 | assign:1, bitand:1, bitor:5 | src/kyoshin/cf/object/CfObjectColl.hpp:98 | 12 |
| T2 | 34.5 | MODE_A_CONSTANTS_ONLY | param | `CamEvtCheckCapability::param0` | int | 0, 1, 2, 3, 4, 5, 6, 7 | bitand:3, eq:6 | src/kyoshin/cf/CfCamEvent_1.cpp:1024 | 1 |
| T2 | 34.5 | MODE_A_CONSTANTS_ONLY | field | `CfNandSaveBuf::mMessageCount` | u8 | 0, 1, 0xfe, 0xff, 0xffff | bitand:9, eq:79, ne:46 | src/kyoshin/cf/CfNandManager.hpp:321 | 1 |
| T2 | 34.5 | MODE_A_CONSTANTS_ONLY | field | `CfNandWthrBlock::f0E` | u16 | 0, 1, 0xfe, 0xff, 0xffff | bitand:9, eq:79, ne:46 | src/kyoshin/cf/CfNandManager.hpp:526 | 1 |
| T2 | 34.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionRing::entries[@?].flags` | u16 | 0, 1, 2 | bitor:3, call_arg:4 | src/kyoshin/cf/object/CAIActionSlot.hpp:34 | 1 |
| T2 | 34.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfWalkTalkSrc::flags2` | u32 | 0x6000, 0x100000 | bitand:5 | src/kyoshin/cfsys/CfObjectImplWalker.hpp:282 | 1 |
| T2 | 34.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlObjectParamEquipStats::stats[@5].field_1E` | u16 | 4, 7, 8 | bitand:7 | src/kyoshin/cf/CtrlObjectParam.hpp:223 | 1 |
| T2 | 34.5 | MODE_A_CONSTANTS_ONLY | global | `sPadMasksClassic[@7]` | u32 |  | bitand:7 | src/kyoshin/cf/CtrlPc.cpp:738 | 1 |
| T2 | 34.5 | MODE_A_CONSTANTS_ONLY | global | `sPadMasks[@7]` | u32 |  | bitand:7 | src/kyoshin/cf/CtrlPc.cpp:731 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `ArtsActionSource::mFlags` | u32 | 4, 8 | bitand:2 | src/kyoshin/menu/CMenuArtsSelect.cpp:140 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `B8D5CObj::field_3F04` | u32 | 0x20, 0x40, 0x100000 | bitand:4 | include/kyoshin/code_800B06A4.hpp:1789 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `B8D5CObj::field_3F08` | u32 | 1, 2, 0x40000000 | bitand:4 | include/kyoshin/code_800B06A4.hpp:1790 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `EvtSeqWalkBuf::field_0x4C` | u32 | 4, 8, 0x10, 0x1c | bitand:4 | src/kyoshin/cf/CTaskREvtSequence.hpp:548 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `Func800B708C_Ret::mFlags` | u32 | 2, 4 | bitand:2 | src/kyoshin/menu/CMenuBattlePlayerState.hpp:34 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `PanelObj48::flagBB` | u8 | 1, 0xfe | bitand:4 | src/kyoshin/menu/CMenuEnemyState.cpp:424 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CCtrlNpcChar::mFlags68` | u32 | 0x2000, 0x100000 | bitand:2 | src/kyoshin/cf/CtrlNpc.hpp:36 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CPartsChangeWorkSlot::mFieldA0` | u16 | 0, 1, 4 | assign:1, bitand:5, bitor:1 | src/kyoshin/cf/CPartsChange.hpp:124 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterActorStatus::param1` | u32 | 0, 1, 2 | bitand:2, call_arg:10 | src/kyoshin/cf/CfObjectEnumList.cpp:1567 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterActorStatus::param2` | u32 | 0, 1, 2 | bitand:2, call_arg:2 | src/kyoshin/cf/CfObjectEnumList.cpp:1604 | 3 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterArtsGroup::param1` | u32 | 0, 1, 2 | bitand:2, call_arg:20 | src/kyoshin/cf/CfObjectEnumList.cpp:1924 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterArtsKind::param0` | u32 | 0, 1, 2 | bitand:2, call_arg:1 | src/kyoshin/cf/CfObjectEnumList.cpp:1968 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterBattleStatus::param1` | u32 | 0, 1, 2 | bitand:2, call_arg:91 | src/kyoshin/cf/CfObjectEnumList.cpp:1486 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterBattleStatus::param2` | u32 | 0, 1, 2 | bitand:2, call_arg:4 | src/kyoshin/cf/CfObjectEnumList.cpp:1526 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterHasRival::param1` | u32 | 0, 1, 2 | bitand:2, call_arg:2 | src/kyoshin/cf/CfObjectEnumList.cpp:1869 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterLineOfSight::param1` | u32 | 0, 1, 2 | bitand:2, call_arg:4 | src/kyoshin/cf/CfObjectEnumList.cpp:1051 | 3 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterNotEngaged::param1` | u32 | 0, 1, 2 | bitand:2, call_arg:2 | src/kyoshin/cf/CfObjectEnumList.cpp:1821 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterNotTargeting::param1` | u32 | 0, 1, 2 | bitand:2, call_arg:4 | src/kyoshin/cf/CfObjectEnumList.cpp:1783 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterValue2AtLeast::param0` | u32 | 0, 1, 2 | bitand:2, call_arg:4 | src/kyoshin/cf/CfObjectEnumList.cpp:1750 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterValue2Below::param0` | u32 | 0, 1, 2 | bitand:2, call_arg:2 | src/kyoshin/cf/CfObjectEnumList.cpp:1718 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterValueAtLeast::param0` | u32 | 0, 1, 2 | bitand:2, call_arg:4 | src/kyoshin/cf/CfObjectEnumList.cpp:1681 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterValueBelow::param0` | u32 | 0, 1, 2 | bitand:2, call_arg:5 | src/kyoshin/cf/CfObjectEnumList.cpp:1645 | 3 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfPadData::mPressedButtonFlags` | u32 |  | bitand:6 | src/kyoshin/cf/CfPadData.hpp:17 | 2 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfResReloadParent::field_68` | u32 | 1, 0x100000, 0x4000000 | bitand:5, bitor:1, packed:1, shift:1 | src/kyoshin/cf/CfResReloadImpl.hpp:52 | 1 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfTFile::mField82C` | u32 | 0, 1, 2, 4, 0xfffffff9 | assign:2, bitand:3, bitor:3, packed:1, shift:2 | src/kyoshin/cf/CfTFile.hpp:50 | 3 |
| T2 | 33.0 | MODE_A_CONSTANTS_ONLY | param | `cf::setFileHeaps::param1` | u32 | 2, 0x20 | bitand:2 | src/kyoshin/realtimeevt/CREvtModelObj.cpp:280 | 1 |
| T2 | 32.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CBattleState::CBattleState_enterStatusEntry::flags` | u32 | 2, 0x400, 0x800, 0x20000 | bitand:4 | src/kyoshin/cf/object/CBattleState.cpp:720 | 1 |
| T2 | 32.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGimmickEne::runPhases::fade` | u8 | 1, 2, 4 | bitand:6 | src/kyoshin/cf/CfGimmickEne.cpp:314 | 1 |
| T2 | 32.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CfObjectSelectorObj::runRequest::flags` | u32 | 4, 8, 0x20, 0x40 | bitand:4 | src/kyoshin/cf/CfObjectSelectorObj.cpp:224 | 1 |
| T2 | 32.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CtrlMovePC::updateApproach::f4C` | u32 | 0x200, 0x400, 0x800, 0x1000, 0x10000 | bitand:6 | src/kyoshin/cf/CtrlMovePC.cpp:959 | 1 |
| T2 | 32.0 | MODE_A_CONSTANTS_ONLY | local | `onEvent::flags` | u32 | 2, 8, 0x4000, 0x8000 | bitand:4 | src/kyoshin/plugin/ocUnit.cpp:728 | 1 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `CItemInstance::flags` | u16 | 1 | bitand:3 | src/kyoshin/CEquipItemBox.hpp:92 | 1 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `MapItemBuffer::field_18` | u32 | 0x2000, 0xffff, 0x10000, 0xfffbffff, 0xffff8fff | bitand:3, bitor:2 | src/kyoshin/cf/CfMapItemManager.cpp:88 | 1 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `PcResFlagsObj::field_0x4EC` | u32 | 0x100, 0x1000, 0x100000 | bitand:2, bitor:1 | src/kyoshin/cf/object/CfObjectPc.hpp:57 | 1 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam10Target::field_0x78` | u32 | 0x20, 0x4000, 0x40000000 | bitand:3 | src/kyoshin/cf/object/CActorParam.hpp:432 | 1 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CBattleStateEntry::unk08` | u32 | 0x1000, 0x2000, 0x4000, 0x7000, 0x8000, 0x10000 | assign:24, bitand:9, eq:25, init:1, ne:4 | src/kyoshin/cf/object/CBattleState.hpp:44 | 4 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CFunc8008E760Data::field_74` | u16 | 1, 0x20, 0x2000 | bitand:2, bitor:1 | src/kyoshin/cf/CtrlMoveEne.hpp:355 | 1 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CFunc80091864Target::field_200` | u32 | 0x8000000, 0x10000000, 0x40000000 | bitand:2, bitor:1 | src/kyoshin/cf/CtrlMoveEne.hpp:459 | 1 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectActor::CActorParam_applyDamage::param3` | int | 0, 0x3fffffff, 0x80000100, 0x80000200, 0x80000400, 0x80008000, 0x80500000, 0x80a00000, 0x90000000, 0xa0000000 | bitand:9, call_arg:4 | src/kyoshin/cf/object/CfObjectActor.cpp:135 | 2 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectMove::mTarget[@0].field530` | u16 | 1, 0x400 | bitand:4, bitor:1 | src/kyoshin/cf/CActParamAnimGame.hpp:82 | 2 |
| T2 | 31.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfResReloadParentSub::field_0C` | u32 | 2, 0x40, 0x10000 | bitand:3 | src/kyoshin/cf/CfResReloadImpl.hpp:37 | 1 |
| T2 | 30.5 | MODE_A_CONSTANTS_ONLY | local | `CTaskGame::checkBusy7C::f` | u32 | 0x40, 0x80, 0x100, 0x200, 0x400 | bitand:5 | src/kyoshin/CTaskGame.cpp:1508 | 1 |
| T2 | 30.5 | MODE_A_CONSTANTS_ONLY | local | `CTaskGame::setFlag200::flags` | unsigned int | 0x200, 0x20000, 0x40000, 0xfffffdff, 0xfffffeff | bitand:2, bitor:3 | src/kyoshin/CTaskGame.cpp:1685 | 1 |
| T2 | 30.5 | MODE_A_CONSTANTS_ONLY | local | `CTaskGame::setFlag400::flags` | unsigned int | 0x400, 0x4000, 0x8000, 0xfffffbff, 0xfffffeff | bitand:2, bitor:3 | src/kyoshin/CTaskGame.cpp:1710 | 1 |
| T2 | 30.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CtrlMovePC::tickState::f` | u32 | 0x200, 0x400, 0x800, 0x1000, 0x10000 | bitand:5 | src/kyoshin/cf/CtrlMovePC.cpp:2252 | 1 |
| T2 | 30.5 | MODE_A_CONSTANTS_ONLY | local | `dispatchPassiveSkillInput::held` | u32 | 0x400, 0x200000, 0x400000, 0x800000, 0x10000000 | bitand:5 | src/kyoshin/menu/CMenuPassiveSkill.cpp:231 | 1 |
| T2 | 30.5 | MODE_A_CONSTANTS_ONLY | local | `dispatchPassiveSkillInput::held` | u32 | 0x10, 0x20, 0x40, 0x80, 0x400 | bitand:5 | src/kyoshin/menu/CMenuPassiveSkill.cpp:272 | 1 |
| T2 | 30.5 | MODE_A_CONSTANTS_ONLY | local | `dispatchPassiveSkillInput::turbo` | u32 | 8, 0x2001, 0x4002, 0x8004, 0x10000, 0x2000000, 0x4000000 | bitand:7 | src/kyoshin/menu/CMenuPassiveSkill.cpp:225 | 1 |
| T2 | 30.5 | MODE_A_CONSTANTS_ONLY | local | `handleFloorMapInput::pressed` | u32 | 0x200, 0x200000, 0x400000, 0x800000, 0x1000000 | bitand:5 | src/kyoshin/menu/CMenuMapSelect.cpp:400 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `CEffectInst::mFlags` | u16 | -16385, 0x4000 | bitand:1, bitor:1 | src/kyoshin/realtimeevt/CREvtEffect.hpp:18 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `CEvtTypeArg::flags` | u32 | 4 | bitand:2 | include/kyoshin/code_800B06A4.hpp:209 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | return | `CItemBoxGridFull::GetCellKind::return` | u32 | 0, 0xffff | bitand:8, return:1 | src/kyoshin/CItemBoxGrid.cpp:665 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxSlotState::state` | u16 | 1 | bitand:2 | src/kyoshin/CItemBoxGrid.hpp:78 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuOptionPadData::mTurboPressButtonFlags` | u32 | 0x2001, 0x4002, 0x8004, 0x10008 | bitand:4 | src/kyoshin/menu/CMenuOption.cpp:75 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `CPlayAwardPadData::mTurboPressButtonFlags` | u32 | 0x2001, 0x4002, 0x8004, 0x10008 | bitand:4 | src/kyoshin/menu/CMenuPlayAward.hpp:62 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `CREvtItemModelView::mFlags7A0` | u32 | 8, 0xfffffff7 | bitand:1, bitor:1 | src/kyoshin/realtimeevt/CREvtModel.cpp:53 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | param | `CfGimmick_CheckTriggerGated::param0` | u32 | 4, 0x21 | bitand:2 | src/kyoshin/cf/CfGimmick.cpp:395 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `CfPadDataLocal::mTurboPressButtonFlags` | u32 | 0x8004, 0x10008 | bitand:4 | src/kyoshin/menu/CMenuTitle.cpp:25 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `KizunaPadData::mTurboPressButtonFlags` | u32 | 0x2001, 0x4002, 0x8004, 0x10008 | bitand:4 | src/kyoshin/menu/CMenuKizunaTalkList.cpp:36 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `VoiceSource::flags_0x64` | u32 | 0x18e, 0x80000000 | bitand:2 | src/kyoshin/cf/CfGameManager.cpp:668 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CVision::effectArray[@?].mFlags68` | u32 | 0x40 | bitor:2 | src/kyoshin/cf/object/CfObject.hpp:310 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickElv::mRectypeB` | u8 | 1 | bitand:2 | src/kyoshin/cf/CfGimmickElv.hpp:54 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfHikariItemManager::field_1194` | u32 | 0, 1, 2, 0xfffffffd | assign:3, bitand:3, bitor:1 | src/kyoshin/cf/CfHikariItemManager.hpp:27 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfHikariItemManager::mActiveSlotBits[@?]` | u32 |  | bitand:4 | src/kyoshin/cf/CfHikariItemManager.hpp:25 | 1 |
| T2 | 30.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObj3F60View::field_C` | u32 | 0x2000, 0x4000 | bitor:4 | src/kyoshin/cf/CtrlMoveEne.hpp:152 | 1 |
| T2 | 29.0 | MODE_A_CONSTANTS_ONLY | local | `EvtSeqSetupObjLists::flags` | u32 | 4, 8, 0x10, 0x1c | bitand:4 | src/kyoshin/cf/CTaskREvtSequence.cpp:750 | 1 |
| T2 | 29.0 | MODE_A_CONSTANTS_ONLY | local | `GimObjUpdateStep::sndFlags` | u8 | 4, 8, 0x10, 0x1c | bitand:4 | src/kyoshin/cf/CfGimmickObject.cpp:792 | 1 |
| T2 | 29.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGimmickObject::GimObjDriveSpawnEffects::mode` | u16 | 0, 1, 0x10, 0x20, 0xc0 | bitand:4, ne:1 | src/kyoshin/cf/CfGimmickObject.cpp:1393 | 1 |
| T2 | 29.0 | MODE_A_CONSTANTS_ONLY | local | `hikariTickRecord::flags` | u32 | 0x40, 0x80, 0x100, 0xfff0 | bitand:4 | src/kyoshin/cf/CfHikariItemManager.cpp:598 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `ActParamT1Src::mField0C` | u32 | 0x400, 0x800 | bitand:3 | src/kyoshin/action/CActParamData.hpp:567 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `ArrowDLEntry::flags` | u32 | 1 | bitand:1 | src/kyoshin/menu/CMenuSymbolMark.hpp:293 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `B7AF0Obj::h158` | u16 | 0x200, 0x300, 0x400 | bitand:3 | include/kyoshin/code_800B06A4.hpp:955 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `BattleGauge::flags` | u32 | 2 | bitand:1 | src/kyoshin/code_802B9064.cpp:13 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CActorFlagsView::mFlags64` | u32 | 8 | bitand:1 | src/kyoshin/CUIWindowManager.hpp:161 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CItemBlockCounters::mFlag14` | u16 |  | bitand:2, bitor:1 | include/kyoshin/cf/CItem.hpp:419 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CItemBlockCounters::mFlag16` | u16 |  | bitand:2, bitor:1 | include/kyoshin/cf/CItem.hpp:420 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CItemBlockCounters::mFlag18` | u16 |  | bitand:2, bitor:1 | include/kyoshin/cf/CItem.hpp:421 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CItemBlockCounters::mFlag1A` | u16 |  | bitand:2, bitor:1 | include/kyoshin/cf/CItem.hpp:422 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CItemBlockCounters::mFlag1C` | u16 |  | bitand:2, bitor:1 | include/kyoshin/cf/CItem.hpp:423 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CLibLayoutModel::mFlags` | u32 | 4 | bitor:1 | src/kyoshin/realtimeevt/CREvtEffect.hpp:40 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CMenuUpdatePadData::mPressedButtonFlags` | u32 | 0x200 | bitand:1 | src/kyoshin/menu/CMenuUpdate.hpp:55 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CTaskGameFlags68::flags` | volatile u32 | 0x2000 | bitor:1 | src/kyoshin/CTaskGameImports.hpp:149 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CfCamEventManager::field_0x50` | u32 | 0, 0x10000, 0xfffeffff | assign:1, bitand:4, bitor:1 | src/kyoshin/cf/CfCamEventManager.hpp:130 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CfGameManagerTermFields::actionSourceFlags` | u32 | 0x100 | bitand:1 | src/kyoshin/menu/CMenuGetItemMulti.hpp:169 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CtrlAccSweepView::mField3388` | u16 | -17, 0x10 | bitand:4, bitor:1 | src/kyoshin/cf/CtrlRemote.hpp:227 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `CtrlState::mSeType` | u8 | 1 | bitand:1 | src/kyoshin/code_801A929C.hpp:31 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `FuncActorRef::statusBits` | volatile u16 | 0x10 | bitand:1 | src/kyoshin/cf/code_8018F8D8.hpp:33 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `ResGridEntry::field_0x04` | u32 | 0x200, 0x400, 0x3000 | bitand:3 | src/kyoshin/cf/IResInfo.hpp:349 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `ResInfoWork::flags` | u32 | 1 | bitor:1 | src/kyoshin/cf/IResInfo.hpp:253 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `appendParamByte::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2131 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `applyParamMask::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2062 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `bindParamNode::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2087 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CCharEffect::mExtraEffects[@?].mFlags68` | u32 | 0x40 | bitor:1 | src/kyoshin/cf/object/CfObject.hpp:310 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfGimmickObject::field_A4[@?].field_08` | u16 | 0, 0x10, 0x20, 0x44 | bitand:3, init:1 | src/kyoshin/cf/CfGimmickObject.hpp:56 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfMapMineManager::MinePoint::(anonymous union)::(anonymous struct)::mFlagKind` | u32 | 1 | bitand:1 | src/kyoshin/cf/CfMapMineManager.hpp:140 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterOnScreen::param1` | u32 | 1, 2 | bitand:1, call_arg:2 | src/kyoshin/cf/CfObjectEnumList.cpp:932 | 3 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectMove::(anonymous union)::mFlags6C9` | u8 | 1 | bitand:1 | src/kyoshin/cf/object/CfObjectMove.hpp:279 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfScriptManager::mScripts[@0].mFlags` | u32 | 4 | bitor:1 | src/kyoshin/cf/CfScript.hpp:65 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfScriptManager::mScripts[@1].mFlags` | u32 | 4 | bitor:1 | src/kyoshin/cf/CfScript.hpp:65 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfScriptManager::mScripts[@2].mFlags` | u32 | 4 | bitor:1 | src/kyoshin/cf/CfScript.hpp:65 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfSoundRecord::mFlag[@?]` | u16 | 1 | bitand:1 | src/kyoshin/cf/CfSoundMan.hpp:36 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfWalkBattleSubC4::flags` | u32 | 0x400000 | bitand:1 | src/kyoshin/cfsys/CfObjectImplWalker.hpp:318 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyByteTo4C::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:1976 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyFltByte28::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2156 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyParamFlt14::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:530 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyParamFlt24::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:1964 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyS16To7C::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:1997 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyS16ToFlt::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2354 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyWord08To20::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2150 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyWord1CSrc::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:1970 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `copyWord20Src::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:1958 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `dispatchParamTable::param0` | u32 | 2 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2369 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamBase::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2581 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamByte::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2635 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamCb0C::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2603 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamCb14::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2619 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamCb18::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2040 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamCb28::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2169 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamFloat::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2652 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamTableOp::param0` | u32 | 1 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2399 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `evalParamTimed::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:2193 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `fireParamPhaseA::param0` | u32 | 8 | bitand:1 | src/kyoshin/action/CActParamData.cpp:1585 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `setParamWord18::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:510 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `setParamWord25C::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:492 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `setParamWord48::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:1982 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `setParamWord74::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:516 | 1 |
| T2 | 28.5 | MODE_A_CONSTANTS_ONLY | param | `setParamWord78::param0` | u32 | 4 | bitand:1 | src/kyoshin/action/CActParamData.cpp:522 | 1 |
| T2 | 28.0 | MODE_A_CONSTANTS_ONLY | return | `BdatGetU16Direct::return` | u16 | 0, 0xffff | arith:1, bitand:8, eq:1, ne:5, return:1 | src/kyoshin/code_80135FDC.cpp:200 | 9 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `CMainMenu::advanceIdle::flags` | u32 | 0x100, 0x8000, 0x1000000 | bitand:3 | src/kyoshin/CMainMenu.cpp:900 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `CMainMenu::handleSubInput::flags` | u32 | 0x100, 0x8000, 0x1000000 | bitand:3 | src/kyoshin/CMainMenu.cpp:1135 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `CMainMenu::refreshFlags::flags` | u32 | 0x100, 0x8000, 0x1000000 | bitand:3 | src/kyoshin/CMainMenu.cpp:1311 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `CMenuKeyAssign::Move::flags` | u32 | 0x4000, 0x8000, 0x10000000 | bitand:3 | src/kyoshin/menu/CMenuKeyAssign.cpp:312 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `CMenuKeyAssign::Move::flags` | u32 | 0x4000, 0x8000, 0x10000000 | bitand:3 | src/kyoshin/menu/CMenuKeyAssign.cpp:507 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `CModelDispMakeCrystal::SpawnCrystalItem::r` | u32 | 1 | bitand:11, shift:22 | src/kyoshin/makecrystal/CModelDispMakeCrystal.cpp:2439 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `CTaskGame::moveSelectErrWin::flags` | u32 | 0x100, 0x400, 0x8000 | bitand:3 | src/kyoshin/CTaskGame.cpp:576 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `CfRes_updateGrids::flags` | u32 | 0x400, 0x40000, 0x2000000 | bitand:3 | src/kyoshin/cf/IResInfo.cpp:920 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `GimItem_LodFxUpdate::fc` | u8 | 1, 2, 4, 8 | bitand:5 | src/kyoshin/cf/CfGimmickItem.cpp:244 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `GimObjActivateStepRange::sndFlag` | int | 0, 1, 0x20, 0x40 | bitand:3, init:1 | src/kyoshin/cf/CfGimmickObject.cpp:408 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `attachOwner::flags` | u32 | 2, 4, 0x80000000 | bitand:3 | src/kyoshin/cf/voice/CCharVoice.cpp:64 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CBattleState::CBattleState_enterStatusEntry::flags` | u32 | 2, 0x400, 0x800 | bitand:3 | src/kyoshin/cf/object/CBattleState.cpp:705 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CCharVoiceMan::FactoryEvent2::flags` | u32 | 2, 4, 8 | bitand:3 | src/kyoshin/cf/voice/CCharVoiceMan.cpp:1408 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CPartsChangeMan::CheckPlayerReload::flags` | u16 | 4, 0x10, 0x40 | bitand:3 | src/kyoshin/cf/CPartsChange.cpp:978 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGameManager::func_8007CBEC::flags` | u32 | 0x40, 0x8000, 0x40000 | bitand:3 | src/kyoshin/cf/CfGameManager.cpp:1485 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGameManager::setInputMaskByAmount::enabledFlags` | u32 | 0xff9ff90f | bitand:9 | src/kyoshin/cf/CfGameManager.cpp:5527 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGimmickEne::runPhases::op` | u8 | 1, 2, 4, 8 | bitand:5 | src/kyoshin/cf/CfGimmickEne.cpp:415 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CfPadTask::update::enabledInputFlags` | u32 | 0, 0x6000, 0x18000, 0xff9ff90f | assign:1, bitand:9 | src/kyoshin/cf/CfPadTask.cpp:225 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CtrlMoveEne::InitMoveList::flags` | int | 8, 0x10, 0x200 | bitand:3 | src/kyoshin/cf/CtrlMoveEne.cpp:1780 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::CtrlMoveEne::StepMoveEntry::flags` | u32 | 1, 0x20, 0x100000 | bitand:3 | src/kyoshin/cf/CtrlMoveEne.cpp:2812 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `cf::IResInfoMap::isInUse::flags` | u32 | 8, 0x10, 0x40 | bitand:3 | src/kyoshin/cf/IResInfo.cpp:114 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `isTalk::flags` | u32 | 2, 4, 8 | bitand:3 | src/kyoshin/plugin/ocUnit.cpp:686 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `playGated::flags` | u32 | 2, 4, 0x80000000 | bitand:3 | src/kyoshin/cf/voice/CCharVoice.cpp:239 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `playGated::flags2` | u32 | 2, 4, 0x80000000 | bitand:3 | src/kyoshin/cf/voice/CCharVoice.cpp:258 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `stopVoiceA::flags` | u32 | 2, 4, 0x80000000 | bitand:3 | src/kyoshin/cf/voice/CCharVoice.cpp:204 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `stopVoiceB::flags` | u32 | 2, 4, 0x80000000 | bitand:3 | src/kyoshin/cf/voice/CCharVoice.cpp:317 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `updatePosition::flags` | u32 | 2, 4, 0x80000000 | bitand:3 | src/kyoshin/cf/voice/CCharVoice.cpp:140 | 1 |
| T2 | 27.5 | MODE_A_CONSTANTS_ONLY | local | `winTalk::flags` | u32 | 8, 0x4000, 0x8000 | bitand:3 | src/kyoshin/plugin/ocUnit.cpp:837 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `CDispHolderWordView::flags18` | u32 | 0x160, 0xfffffeff | bitand:1, bitor:1 | src/kyoshin/CModelDisp.hpp:69 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `CPcKizunaSlot::entries[@?].byte14` | u8 | 1 | bitand:1, bitor:3 | src/kyoshin/cf/object/CActorParamStatusTable.hpp:22 | 55 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `CUIBattleAction::field_64` | u32 | 2, 4 | bitand:2 | src/kyoshin/CUIBattleManager.hpp:61 | 2 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `TagC4Obj::field_270` | u32 | 0x800000, 0x1000000 | bitand:2 | src/kyoshin/CTagProcessor.hpp:250 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `UnkFlags84Data::flags_0x84` | u32 |  | bitand:1, bitor:1 | src/kyoshin/cf/CfGameManager.cpp:392 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam12Flags::field_0x78` | u32 | 0x4000, 0x40000000 | bitand:2 | src/kyoshin/cf/object/CActorParam.hpp:389 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CBattleStateEntry::unk10` | s32 | -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, ...(+10) | arith:116, assign:48, bitand:24, eq:3, ge:8, gt:3, incdec:1, init:3, ne:12, switch:1, switch_case:6 | src/kyoshin/cf/object/CBattleState.hpp:46 | 15 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CPartsChangeMan::mWork[@?].mFieldA0` | u16 | -2, 1 | bitand:3, bitor:1 | src/kyoshin/cf/CPartsChange.hpp:124 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfResLookupEntry::field_00` | u32 | 0x800 | bitand:4 | src/kyoshin/cf/CfResReloadImpl.hpp:125 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlObjectParamArtsBlock::field_1E` | u16 | 1, 2 | bitand:2 | src/kyoshin/cf/CtrlObjectParam.hpp:223 | 2 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlObjectParamAtkView::field_78` | u32 | 0x100, 0x200 | bitor:2 | src/kyoshin/cf/CtrlObjectParam.hpp:137 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | global | `gSlotItemCount` | u8 | 0, 0xff | assign:1, bitand:2 | src/kyoshin/code_80135FDC.cpp:2855 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | global | `sPadMasksClassic[@8]` | u32 |  | bitand:2 | src/kyoshin/cf/CtrlPc.cpp:738 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | global | `sPadMasksClassic[@9]` | u32 |  | bitand:2 | src/kyoshin/cf/CtrlPc.cpp:738 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | global | `sPadMasks[@8]` | u32 |  | bitand:2 | src/kyoshin/cf/CtrlPc.cpp:731 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | global | `sPadMasks[@9]` | u32 |  | bitand:2 | src/kyoshin/cf/CtrlPc.cpp:731 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | global | `sReloadLocationChanged` | volatile u16 | 0, 1, 0xfffe | assign:3, bitand:3, bitor:1 | src/kyoshin/cf/code_8016F2E0.cpp:32 | 1 |
| T2 | 27.0 | MODE_A_CONSTANTS_ONLY | param | `setPartyMaskFlag::param1` | u32 |  | bitand:1, bitor:1 | src/kyoshin/cf/CfGameManager.cpp:4887 | 1 |
| T2 | 26.0 | MODE_A_CONSTANTS_ONLY | local | `CItemBlock_setKindFlag::bit` | u32 |  | bitand:18, bitor:6 | src/kyoshin/cf/CItem.cpp:969 | 1 |
| T2 | 26.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CActorParam::CActorParam_resetArtsStatus::t` | u32 | 0x3f, 0x7c0 | bitand:15 | src/kyoshin/cf/object/CActorParam.cpp:1357 | 1 |
| T2 | 26.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGameManager::beginGameOver::enabledFlags` | u32 |  | bitand:8 | src/kyoshin/cf/CfGameManager.cpp:4678 | 1 |
| T2 | 26.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGameManager::clearBattleFlagsAndQueue::enabledFlags` | u32 |  | bitand:8 | src/kyoshin/cf/CfGameManager.cpp:5239 | 1 |
| T2 | 26.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGameManager::enablePadFlags::enabledFlags` | u32 |  | bitand:8 | src/kyoshin/cf/CfGameManager.cpp:5500 | 1 |
| T2 | 26.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CfGameManager::func_80085FB8::mask` | u32 |  | bitand:8 | src/kyoshin/cf/CfGameManager.cpp:5140 | 1 |
| T2 | 26.0 | MODE_A_CONSTANTS_ONLY | local | `cf::CfObjectImplWalker::dispatchObjectFunc52::f64` | u32 | 8, 0x100, 0x4000, 0x8000 | bitand:4 | src/kyoshin/cfsys/CfObjectImplWalker.cpp:572 | 1 |
| T2 | 26.0 | MODE_A_CONSTANTS_ONLY | local | `hikariUpdateRecord::flags` | u16 | 0x40, 0x100, 0xfff0 | bitand:4 | src/kyoshin/cf/CfHikariItemManager.cpp:731 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `ArtsGateClear::param2` | int | 0x20, 0x200, 0xfff | bitand:1, call_arg:4 | src/kyoshin/cf/CArtsParam.cpp:787 | 2 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `BdatColHdrFlag::mask` | u32 |  | bitand:1 | src/kyoshin/plugin/ocBdat.hpp:77 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `CBattleManager_CheckUnk84Flag::param1` | u32 |  | bitand:1 | src/kyoshin/cf/CtrlEnemy.cpp:458 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `CDrawGXFlagWord::mFlags` | u32 | 0xffffffef | bitand:1 | src/kyoshin/CTaskGamePic.hpp:43 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `COccCulling::isRayOccluded::param2` | UNKWORD |  | bitand:1 | src/kyoshin/COccCulling.cpp:250 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `CTaskGameEff::field_0x68` | u32 | 2, 0xfffffffd | bitand:2, bitor:1 | src/kyoshin/CTaskGameEff.hpp:172 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `CfCamEventManager::field_0x4C` | u32 | 0, 3, 5, 8 | assign:1, bitand:3 | src/kyoshin/cf/CfCamEventManager.hpp:129 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `CfGameManagerTermFields::teardownFlags` | u32 | 0x60 | bitor:1 | src/kyoshin/menu/CMenuGetItemMulti.hpp:170 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `CfMapItem::field_18` | u32 | 0xffff, 0x10000 | bitand:2, bitor:1, shift:1 | src/kyoshin/cf/CfMapItemManager.hpp:65 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `CfMoveEvt98::field_0x7A4` | u32 | 0x40000000 | bitand:3 | src/kyoshin/cfsys/CfObjectImplMove.hpp:162 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `CfSoundMan_StopSlotsByMask::param0` | u32 |  | bitand:1 | src/kyoshin/cf/CfSoundMan.cpp:606 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `MineDrop::mKind07` | u8 | 0x3f | bitand:1 | src/kyoshin/cf/CfMapMineManager.cpp:563 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `PanePosLayout::flagBB` | u8 | 0xfe | bitand:1 | src/kyoshin/menu/CMenuEnemyState.cpp:401 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `SndConv::w[@1]` | u32 | 0x80000000 | bitxor:3 | src/kyoshin/code_801A929C.cpp:147 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleState::CBattleState_addStatusBits4::param0` | u32 |  | bitor:1 | src/kyoshin/cf/object/CBattleState.cpp:1179 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleState::CBattleState_addStatusBits6::param0` | u32 |  | bitor:1 | src/kyoshin/cf/object/CBattleState.cpp:1182 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CFunc8008B580Obj::field_4550` | u32 | 0x200, 0xfffffdff | bitand:2, bitor:1 | src/kyoshin/cf/CtrlMoveEne.hpp:221 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CTaskCulling::unk120` | u32 | 0, 8, 0xfffffff7 | assign:1, bitand:2, bitor:1 | src/kyoshin/cf/CTaskCulling.hpp:48 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObject::clearFlags::param0` | u32 | 0x10000000, 0xbfffffff | bitand:1, call_arg:1 | src/kyoshin/cf/CfGameManager.cpp:3125 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CfScriptManager::TestFlags::param1` | int |  | bitand:1 | src/kyoshin/cf/CfScript.cpp:236 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlObjectParamArtsRow::arts[@?].mFlags` | u8 | 0xc0 | bitor:1 | src/kyoshin/cf/CtrlObjectParam.hpp:247 | 1 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CtrlPc::isLongHeld::param0` | u32 |  | bitand:1 | src/kyoshin/cf/CtrlPc.hpp:48 | 8 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CtrlPc::isPressed::param0` | u32 |  | bitand:1 | src/kyoshin/cf/CtrlPc.hpp:46 | 8 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `cf::CtrlPc::isShortPressed::param0` | u32 |  | bitand:1 | src/kyoshin/cf/CtrlPc.hpp:47 | 8 |
| T2 | 25.5 | MODE_A_CONSTANTS_ONLY | param | `gflagNandMask::param0` | int |  | bitand:1 | src/kyoshin/code_800B06A4.cpp:453 | 1 |

_461 more row(s) not shown; see candidates.csv._

## Existing enum reuse (43)

| Tier | Score | Action | Kind | Name | Type | Values | Ops / reuse | File:line | TUs |
|---|---:|---|---|---|---|---|---|---|---:|
| T1 | 131.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `Bdat_WriteVmArg_B800::param2` | u32 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | ne:2, switch:1, switch_case:9 -> PadInputFlags | src/kyoshin/plugin/ocBdat.cpp:545 | 1 |
| T1 | 118.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | global | `cf::CfPadTask::sMainPadType` | u32 | 0, 2, 3, 4 | assign:4, eq:2, ge:2, le:2, switch:1, switch_case:2 -> PadType | src/kyoshin/cf/CfPadTask.cpp:69 | 1 |
| T1 | 99.0 | EXISTING_ENUM_REUSE (MODE_B1_ENUM_TYPE_32BIT) | local | `Bdat_WriteVmArg_B800::typeArg` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 8 | ne:2, switch:1, switch_case:9 -> PadInputFlags | src/kyoshin/plugin/ocBdat.cpp:548 | 1 |
| T1 | 66.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `cf::CActorParam_UnkStruct1::mFlagsArray[@0].flags` | u32 | 0, 1, 2, 4, 0x10, 0x18, 0x40, 0x60, 0x62, 0x80, ...(+44) | assign:6, bitand:103, bitor:55, packed:1, shift:1 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/object/CActorParam.hpp:39 | 169 |
| T1 | 63.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | global | `cf::CfPadTask::sMainPadExtension` | u8 | 0, 1, 2, 3 | assign:3, eq:4, ne:1 -> cf::CfPadTask::PadExtension | src/kyoshin/cf/CfPadTask.cpp:62 | 1 |
| T1 | 60.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `cf::CAttackParam::unk78` | u32 | 0, 2, 4, 8, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, ...(+11) | assign:1, bitand:89, bitor:2 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CArtsSet.hpp:55 | 169 |
| T1 | 57.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `CtrlWork::testModePhase::param0` | int | 1, 2, 3, 4 | eq:4 -> PadInputFlags | src/kyoshin/code_801A929C.cpp:655 | 1 |
| T1 | 51.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `CItemSortBuf::buildSortName::lang` | u8 | 1, 2, 3, 4, 5, 6 | switch:1, switch_case:6 -> SCLanguage | src/kyoshin/cf/CItem.cpp:2449 | 1 |
| T1 | 49.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `cf::CfMapEffectManager::matchKind::param0` | int | 1, 2, 3, 4 | eq:4 -> PadInputFlags | src/kyoshin/cf/CfMapEffectManager.cpp:393 | 1 |
| T1 | 43.0 | EXISTING_ENUM_REUSE (MODE_B1_ENUM_TYPE_32BIT) | return | `cf::CfPadTask::checkForControllerError::return` | int | 0, 1, 2, 3, 4 | eq:1, return:6 -> cf::CfPadTask::ControllerError | src/kyoshin/cf/CfPadTask.cpp:468 | 1 |
| T1 | 42.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `cf::CfPadData::mHeldButtonFlags` | u32 | 15, 0x2001, 0x4002, 0x8004, 0x10008, 0x1e000, 0xfffe1fff, 0xfffe7fff, 0xffff9fff, 0xfffffff0 | bitand:18, bitxor:1 -> PadInputFlags | src/kyoshin/cf/CfPadData.hpp:15 | 2 |
| T1 | 42.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `cf::CfPadTask::copyInputFlag::param1` | u32 | 0x200000, 0x400000 | bitand:6, call_arg:2 -> PadInputFlags | src/kyoshin/cf/CfPadTask.cpp:91 | 1 |
| T1 | 42.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `cf::CfPadTask::copyInputFlag::param2` | u32 | 0x10, 0x20 | bitand:6, bitor:6, call_arg:2 -> PadInputFlags | src/kyoshin/cf/CfPadTask.cpp:91 | 1 |
| T1 | 39.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `CTaskGameEvt::mFlags` | u32 | 0, 1, 2, 0xfffffffd, 0xfffffffe | assign:1, bitand:4, bitor:2 -> CTaskGameEvt::(unnamed enum at src/kyoshin/CTaskGameEvt.hpp:18:5) | src/kyoshin/CTaskGameEvt.hpp:39 | 2 |
| T1 | 38.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `cf::CActorParam_UnkStruct1::testFlag::param0` | u32 | 1, 4, 8 | bitand:1, call_arg:11 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/object/CActorParam.hpp:106 | 169 |
| T1 | 37.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | global | `cf::CfPadTask::lbl_80666D3C` | u32 | 0, 4 | assign:2, eq:2 -> PadType | src/kyoshin/cf/CfPadTask.cpp:68 | 6 |
| T1 | 31.0 | EXISTING_ENUM_REUSE (MODE_B1_ENUM_TYPE_32BIT) | local | `cf::CfPadTask::Move::result` | int | 0, 1, 2, 3, 4 | eq:5, ne:1 -> cf::CfPadTask::ControllerError | src/kyoshin/cf/CfPadTask.cpp:196 | 1 |
| T1 | 28.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `CCullFrustum::mFlags` | u32 | 3 | bitand:3 -> CCullFrustum::Flags | src/kyoshin/COccCulling.hpp:49 | 5 |
| T1 | 28.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | field | `cf::CfPadData::mPrevHeldButtonFlags` | u32 | 15, 0x1e000 | bitand:2, bitxor:1 -> PadInputFlags | src/kyoshin/cf/CfPadData.hpp:16 | 1 |
| T1 | 26.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::ICamControlClassic::isLongHold11::v` | u32 | 0x20000, 0x40000, 0x80000, 0x100000 | bitand:4 -> PadInputFlags | src/kyoshin/cf/ICamControl.cpp:170 | 1 |
| T1 | 26.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `func_80104454::held` | u32 | 0x2000000, 0x4000000, 0x8000000, 0x10000000 | bitand:4 -> PadInputFlags | src/kyoshin/menu/CMenuArtsSelect.cpp:1316 | 1 |
| T1 | 25.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `COccCulling::addFrustum::param3` | u32 | 3 | bitand:1 -> CCullFrustum::Flags | src/kyoshin/COccCulling.cpp:52 | 1 |
| T1 | 24.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::ICamControl::isPadBit5::flags` | u32 | 0x10, 0x20 | bitand:3 -> PadInputFlags | src/kyoshin/cf/ICamControl.cpp:40 | 1 |
| T1 | 23.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `CTaskGameEvt::Move::flags` | u32 | 1, 2 | bitand:2 -> CTaskGameEvt::(unnamed enum at src/kyoshin/CTaskGameEvt.hpp:18:5) | src/kyoshin/CTaskGameEvt.cpp:39 | 1 |
| T1 | 23.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CSuddenCommu::dispatchAttacker::flags` | u32 | 0x40, 0x100 | bitand:2 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CSuddenCommu.cpp:329 | 1 |
| T1 | 23.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::ICamControlClassic::isPadBit5::v` | u32 | 0x200000, 0x400000, 0x8000000 | bitand:4 -> PadInputFlags | src/kyoshin/cf/ICamControl.cpp:139 | 1 |
| T1 | 21.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CBattleManager::func_800DCB54::tag` | u32 | 0x1000000, 0x2000000, 0x4000000 | bitand:3 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CBattleManager.cpp:2000 | 1 |
| T1 | 21.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CBattleManager::func_800DCB54::tag` | u32 | 0x1000000, 0x2000000, 0x4000000 | bitand:3 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CBattleManager.cpp:2247 | 1 |
| T1 | 21.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CfPadTask::update::padType` | u32 | 0, 2, 4 | eq:2, ne:1 -> PadType | src/kyoshin/cf/CfPadTask.cpp:329 | 1 |
| T1 | 19.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `cf::CfGameManager::getPad::param0` | int | 0, 7 | bitand:1, call_arg:1 -> WPADChannel | src/kyoshin/cf/CfGameManager.cpp:5554 | 2 |
| T1 | 19.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | param | `cf::CfGameManager::setPad::param0` | u32 | 3, 7 | bitand:1, le:1 -> WPADChannel | src/kyoshin/cf/CfGameManager.cpp:5558 | 1 |
| T1 | 18.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CfPadTask::updateCfPadData::prevHoldFlags` | u32 | 15, 0x1e000 | bitand:2, bitxor:1 -> PadInputFlags | src/kyoshin/cf/CfPadTask.cpp:132 | 1 |
| T1 | 17.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `func_80104454::held` | u32 | 0x800, 0x1000 | bitand:2 -> PadInputFlags | src/kyoshin/menu/CMenuArtsSelect.cpp:1330 | 1 |
| T1 | 17.0 | EXISTING_ENUM_REUSE (MODE_B1_ENUM_TYPE_32BIT) | local | `initCamControlInstances::padType` | int | 1, 4 | eq:2 -> PadType | src/kyoshin/cf/ICamControl.cpp:191 | 1 |
| T1 | 14.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CAIAction::tagDispatch::f` | u32 | 0x40000000, 0x80004000 | bitand:2 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/object/CAIAction.cpp:1373 | 1 |
| T1 | 12.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CBattleManager::func_800DCB54::tag` | u32 | 1 | bitand:1 -> cf::CActorParam_UnkStruct1::Flags_74 | src/kyoshin/cf/CBattleManager.cpp:1965 | 1 |
| T1 | 12.5 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `dispatchPassiveSkillInput::first` | u32 | 0x1000 | bitand:1 -> PadInputFlags | src/kyoshin/menu/CMenuPassiveSkill.cpp:255 | 1 |
| T1 | 11.0 | EXISTING_ENUM_REUSE (MODE_B1_ENUM_TYPE_32BIT) | local | `cf::CActorParam::CActorParam_resetArtsStatus::gm` | int | 0, 4 | eq:1, ne:2 -> PadInputFlags | src/kyoshin/cf/object/CActorParam.cpp:1355 | 1 |
| T1 | 9.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `CMenuBattleCommu::Move::lang` | u8 | 0, 2 | eq:2 -> SCLanguage | src/kyoshin/menu/CMenuBattleCommu.cpp:250 | 1 |
| T1 | 9.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `CMenuBattleCommu::Move::lang` | u8 | 0, 2 | eq:2 -> SCLanguage | src/kyoshin/menu/CMenuBattleCommu.cpp:284 | 1 |
| T1 | 9.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `cf::CREvtEffect::spawnEffect::langByte` | u32 | 0, 0xff | ne:2 -> SCLanguage | src/kyoshin/realtimeevt/CREvtEffect.cpp:207 | 1 |
| T1 | 9.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `showBattleCommu::lang` | u8 | 0, 2 | eq:2 -> SCLanguage | src/kyoshin/menu/CMenuBattleCommu.cpp:603 | 1 |
| T1 | 9.0 | EXISTING_ENUM_REUSE (MODE_A_CONSTANTS_ONLY) | local | `showBattleCommu::lang` | u8 | 0, 2 | eq:2 -> SCLanguage | src/kyoshin/menu/CMenuBattleCommu.cpp:637 | 1 |

## T3 nominal (top 100 of 1237)

| Tier | Score | Action | Kind | Name | Type | Values | Ops / reuse | File:line | TUs |
|---|---:|---|---|---|---|---|---|---|---:|
| T3 | 69.0 | MODE_A_CONSTANTS_ONLY | param | `CTaskGame_nandCallback::param0` | u32 | 6, 8, 9, 11, 12, 13, 0x10 | eq:7 | src/kyoshin/CTaskGame.cpp:1793 | 1 |
| T3 | 69.0 | MODE_B1_ENUM_TYPE_32BIT | field | `EvtSeqWalkEntry::field_0x0` | s32 | -1, 1, 2, 3, 4, 5, 6, 10, 11, 12, ...(+2) | eq:11, ne:11 | src/kyoshin/cf/CTaskREvtSequence.hpp:531 | 1 |
| T3 | 69.0 | MODE_A_CONSTANTS_ONLY | field | `GetItemEntry::type` | u8 | 0, 1, 2, 3 | arith:1, assign:4, eq:1, ne:4 | src/kyoshin/menu/CMenuGetItem.hpp:25 | 1 |
| T3 | 69.0 | MODE_A_CONSTANTS_ONLY | field | `UnkBattleEntry::flag` | u8 | 0, 1, 2 | assign:2, eq:1, switch:1, switch_case:2 | src/kyoshin/menu/CMenuBattleEnd.hpp:28 | 1 |
| T3 | 69.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CAIAction::storeEntry::param6` | int | 7, 10, 11, 14 | call_arg:2, eq:3 | src/kyoshin/cf/object/CAIAction.cpp:170 | 2 |
| T3 | 69.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CCharEffectPc::applyEffect::param1` | u32 | 10, 11, 12, 13, 14, 15, 0x19 | eq:7 | src/kyoshin/cf/CCharEffectPc.cpp:45 | 1 |
| T3 | 69.0 | MODE_A_CONSTANTS_ONLY | param | `isCollepediaId::param0` | int | 0, 15, 0x10, 0x12, 0x13, 0x6d, 0x6e, 0x70, 0x8b, 0x8d, ...(+4) | eq:8, ge:13, lt:1 | src/kyoshin/CSaveLoad.cpp:2027 | 1 |
| T3 | 68.0 | MODE_A_CONSTANTS_ONLY | param | `CMenuBattleDamage::BtlDmg_SpawnPopup::param1` | int | 1, 2, 3 | switch:1, switch_case:3 | src/kyoshin/menu/CMenuBattleDamage.cpp:359 | 1 |
| T3 | 68.0 | MODE_A_CONSTANTS_ONLY | param | `CQstLogList::DrawRow::param5` | u8 | 0, 1, 3 | switch:1, switch_case:3 | src/kyoshin/CQstLogList.cpp:301 | 1 |
| T3 | 68.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CSuddenCommu::field_E` | s16 | 0, 1, 2, 3 | arith:4, assign:3, call_arg:3, eq:4 | src/kyoshin/cf/CSuddenCommu.hpp:26 | 1 |
| T3 | 68.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImpl::toggleObjectMask8::param0` | u32 | 2, 4, 0x100, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, ...(+1) | bitand:1, bitor:1, call_arg:24 | src/kyoshin/cf/CfGameManager.cpp:5704 | 8 |
| T3 | 68.0 | MODE_A_CONSTANTS_ONLY | param | `testFlagMask::param1` | u32 | 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x100, 0x2000, 0x4000, ...(+1) | bitand:1, call_arg:15 | src/kyoshin/action/CActParamAnim.cpp:1089 | 4 |
| T3 | 67.5 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectImplTbox::mChildState` | s16 | 0, 1, 2 | assign:5, ne:4 | src/kyoshin/cfsys/CfObjectImpl.hpp:364 | 1 |
| T3 | 67.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattleEnd::mMode` | u8 | 1, 2 | switch:1, switch_case:2 | src/kyoshin/menu/CMenuBattleEnd.hpp:72 | 1 |
| T3 | 67.0 | MODE_A_CONSTANTS_ONLY | field | `CSLCur::mState` | u8 | 0, 1 | assign:2, switch:1, switch_case:2 | src/kyoshin/CSaveLoad.hpp:37 | 1 |
| T3 | 67.0 | MODE_A_CONSTANTS_ONLY | field | `SoundEntry::status` | u16 | 0, 2, 4, 5 | assign:6, eq:2 | src/kyoshin/menu/MenuSndApi.hpp:24 | 28 |
| T3 | 67.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CREvtModelObj::mModelType` | u32 | 0, 1, 2, 3 | assign:11, eq:2, le:1 | src/kyoshin/realtimeevt/CREvtModelObj.hpp:63 | 1 |
| T3 | 67.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CtrlMoveEne::mMoveMode` | u16 | 0, 1, 2, 3 | assign:5, ne:2 | src/kyoshin/cf/CtrlMoveEne.hpp:80 | 1 |
| T3 | 67.0 | MODE_A_CONSTANTS_ONLY | global | `gCfNandCaptureState` | unsigned short | 0, 1, 2, 3 | assign:6, eq:2 | src/kyoshin/cf/CfNandManager.cpp:38 | 1 |
| T3 | 66.0 | MODE_A_CONSTANTS_ONLY | field | `CMenuBattleDamageEntry::mDamageValue` | u32 | 0, 1, 2, 3 | assign:1, switch:1, switch_case:3 | src/kyoshin/menu/CMenuBattleDamage.hpp:49 | 1 |
| T3 | 66.0 | MODE_A_CONSTANTS_ONLY | param | `CMenuKeyAssign::openKeyAssignColumns::param0` | int | 0, 1, 3, 14, 15, 0x10, 0x11, 0x13, 0x14, 0x15, ...(+6) | arith:1, call_arg:40, eq:1 | src/kyoshin/menu/CMenuKeyAssign.cpp:623 | 1 |
| T3 | 66.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleManager::CheckUnk84Flag::param0` | u32 | 1, 2, 0x10, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000 | call_arg:17 | src/kyoshin/cf/CBattleManager.hpp:77 | 5 |
| T3 | 66.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGimmick::testFlag::param0` | u32 | 1, 2, 4, 8, 0x40, 0x100, 0x1000, 0x2000 | bitand:1, call_arg:17 | src/kyoshin/cf/CfGimmick.hpp:92 | 16 |
| T3 | 66.0 | MODE_B1_ENUM_TYPE_32BIT | return | `cf::CfObject::getAngleState::return` | int | 1, 2, 4 | ne:3, return:5 | src/kyoshin/realtimeevt/CREvtLight.cpp:132 | 2 |
| T3 | 66.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImpl::clearObjectMask8::param0` | u32 | 2, 4, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, 0x80000 | bitand:1, call_arg:21 | src/kyoshin/cf/CfGameManager.cpp:5694 | 5 |
| T3 | 66.0 | MODE_A_CONSTANTS_ONLY | param | `cfCam_testWordMask::param1` | u32 | 1, 2, 4, 8, 0x10, 0x20, 0x20000, 0x40000, 0x80000, 0x100000 | bitand:1, call_arg:12 | src/kyoshin/cf/CfCam.cpp:4489 | 1 |
| T3 | 66.0 | MODE_A_CONSTANTS_ONLY | param | `ctrlActSetupActionKind::param1` | u32 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 | call_arg:12 | src/kyoshin/cf/CtrlAct.cpp:1852 | 1 |
| T3 | 65.5 | MODE_B1_ENUM_TYPE_32BIT | field | `COption::mSyncState` | s32 | 0, 1, 2 | assign:5, eq:3 | src/kyoshin/COption.hpp:98 | 1 |
| T3 | 65.5 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CREvtModelObj::mState84` | s32 | 0, 1, 2 | assign:3, eq:3 | src/kyoshin/realtimeevt/CREvtModelObj.hpp:76 | 1 |
| T3 | 65.0 | MODE_B1_ENUM_TYPE_32BIT | field | `B7AF0Obj::type94` | s32 | 0, 1, 2, 3, 4, 5, 6 | eq:7 | include/kyoshin/code_800B06A4.hpp:947 | 1 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBlock_testKindFlag::param1` | u32 | 2, 4, 5, 6, 7, 8 | eq:6 | src/kyoshin/cf/CItem.cpp:1044 | 1 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | field | `CItemBoxLine::field390` | u8 | 0, 1, 2 | call_arg:4, eq:3 | src/kyoshin/CItemBoxLine.hpp:171 | 1 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | field | `CItemQueryRow::mEntryTypes[@?]` | u16 | 0, 2, 3, 4, 5, 6 | eq:6, ne:2 | src/kyoshin/CUIWindowManagerApi.hpp:17 | 1 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | field | `CSysWin::field_35` | u8 | 0, 1, 2, 3 | assign:5, eq:4, ne:1 | src/kyoshin/CSysWin.hpp:88 | 2 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | param | `CamEvtMatchTypeFlag::param0` | int | 1, 2, 3, 4, 5, 6 | eq:6 | src/kyoshin/cf/CfCamEvent_1.cpp:1038 | 1 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAIActionRing::entries[@?].b5` | u8 | 7, 10, 11, 14 | call_arg:2, eq:3 | src/kyoshin/cf/object/CAIActionSlot.hpp:28 | 1 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | return | `cf::CActorParam::CActorParam_getActorType::return` | u32 | 1, 2, 3, 5, 9, 10 | eq:30 | src/kyoshin/cf/object/CActorParam.hpp:779 | 3 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CREvtModel::mField14` | u32 | 1, 2, 3 | call_arg:3, eq:3 | src/kyoshin/realtimeevt/CREvtModel.hpp:53 | 1 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | return | `cf::CfGameManager::getQueuedFileEventCount::return` | u32 | 0, 1, 3, 0x11, 0x1d, 0x24, 0x2a, 0x31, 0x38, 0x53, ...(+6) | eq:6, ge:14, gt:1, le:18, lt:11 | src/kyoshin/cf/CfGameManager.cpp:3690 | 17 |
| T3 | 65.0 | MODE_A_CONSTANTS_ONLY | param | `minePlayCollectSfx::param1` | u32 | 4, 5, 6, 7, 8, 9 | eq:6 | src/kyoshin/cf/CfMapMineManager.cpp:272 | 1 |
| T3 | 64.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxInfo::GetEffect::param1` | u32 | 1, 0x11, 0x21, 0x31, 0x41, 0x51, 0x52, 0x53, 0x54 | call_arg:61 | src/kyoshin/CItemBoxInfo.cpp:3074 | 1 |
| T3 | 64.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxInfo::SumGemBonus::param1` | u32 | 1, 0x11, 0x21, 0x31, 0x41, 0x51, 0x52, 0x53, 0x54 | call_arg:10 | src/kyoshin/CItemBoxInfo.cpp:3168 | 1 |
| T3 | 64.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam180Arg::field_0xC` | u16 | 15, 0x10, 0x11 | switch:1, switch_case:3 | src/kyoshin/cf/object/CActorParam.hpp:368 | 1 |
| T3 | 64.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CAttackParam::unk77` | u8 | 0, 1, 2, 3, 4, 6, 11, 14, 15, 0x10 | arith:3, assign:2, eq:8, init:1, le:2 | src/kyoshin/cf/CArtsSet.hpp:54 | 11 |
| T3 | 64.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CObjectState::checkStateFlags::param0` | int | 1, 4, 8, 0x10, 0x100, 0x200, 0x400, 0x800, 0x200000 | bitand:1, call_arg:55 | src/kyoshin/plugin/ocUnit.cpp:423 | 18 |
| T3 | 64.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CObjectState::setStateBitFlag::param0` | u32 | 1, 4, 8, 0x10, 0x100, 0x200, 0x400, 0x200000, 0xfffffdff | bitand:1, call_arg:38 | src/kyoshin/plugin/ocUnit.cpp:2080 | 12 |
| T3 | 64.0 | MODE_A_CONSTANTS_ONLY | param | `testResInfoFlag::param0` | u32 | 0x10, 0x20, 0x30, 0x40, 0x100, 0x400, 0x80000, 0x200000, 0x4000000 | bitand:1, call_arg:17 | src/kyoshin/cf/IResInfo.cpp:1472 | 5 |
| T3 | 63.5 | MODE_B1_ENUM_TYPE_32BIT | field | `CMenuArtsSelect::unk324` | s32 | 0, 4, 8 | arith:2, assign:5, eq:14, ne:3 | src/kyoshin/menu/CMenuArtsSelect.hpp:144 | 1 |
| T3 | 63.0 | MODE_B1_ENUM_TYPE_32BIT | field | `CErrMesEntry::field_4` | s32 | 0, 1, 2, 3 | assign:5, eq:4 | src/kyoshin/CUIErrMesWin.hpp:71 | 1 |
| T3 | 63.0 | MODE_A_CONSTANTS_ONLY | param | `CFlagBuffer::updateItemAvail::param0` | u32 | 0, 1, 2, 3, 4, 5, 6 | eq:7, ne:1 | src/kyoshin/CUIWindowManager.cpp:2456 | 1 |
| T3 | 63.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxGridSubMenu::GridSubMenu_SetupOptions::param0` | int | 10, 13 | switch:1, switch_case:2 | src/kyoshin/CItemBoxGridSubMenu.cpp:187 | 1 |
| T3 | 63.0 | MODE_A_CONSTANTS_ONLY | param | `CModelDisp::actParamNop0::param1` | int | 0, 1 | switch:1, switch_case:2 | src/kyoshin/CModelDisp.cpp:453 | 1 |
| T3 | 63.0 | MODE_A_CONSTANTS_ONLY | param | `CamEvtMapActionToCampaign::param0` | int | 1, 2, 3, 4 | eq:7 | src/kyoshin/cf/CfCamEvent_1.cpp:1548 | 1 |
| T3 | 63.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CActorParam::unk15EC` | u32 | 0, 1, 2, 3, 5, 9, 10 | assign:1, eq:30 | src/kyoshin/cf/object/CActorParam.hpp:711 | 169 |
| T3 | 63.0 | MODE_B1_ENUM_TYPE_32BIT | field | `cf::CHelpManager::mField10` | s32 | -1, 0, 1, 3, 5, 0x11, 0x31, 0x53, 0x164 | assign:2, eq:8 | src/kyoshin/cf/CHelpManager.hpp:46 | 12 |
| T3 | 63.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfCam::mType` | u32 | 0, 1, 8, 9, 10, 0x10, 0x2b | assign:1, call_arg:1, eq:5, ge:2, le:2, ne:1 | src/kyoshin/cf/CfCamBase.hpp:61 | 2 |
| T3 | 63.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectImplPc::actParamNop0::param1` | int | 0, 1 | switch:1, switch_case:2 | src/kyoshin/cfsys/CfObjectImplPc.cpp:575 | 1 |
| T3 | 63.0 | MODE_A_CONSTANTS_ONLY | field | `cf::CfObjectMove::mTarget[@0].field4AC` | s32 | 1, 2, 4, 5, 6, 7, 8 | eq:9, ne:2 | src/kyoshin/action/CActParamAnim.hpp:361 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `BdatGetS16ByTableKey::param2` | u32 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+16) | call_arg:26 | src/kyoshin/code_80135FDC.cpp:172 | 2 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `BdatGetU16ByTableKey::param2` | u32 | 5, 0x1a, 0x2a, 0x2b, 0x2c, 0x2e, 0x2f, 0x3a, 0x49, 0x61, ...(+4) | call_arg:30 | src/kyoshin/code_80135FDC.cpp:165 | 25 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `CActParamAnim::fireTimerGate::param1` | s32 | 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ...(+37) | call_arg:47 | src/kyoshin/action/CActParamAnim.cpp:1593 | 2 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `CCharVoiceMan_DispatchById::param0` | int | 1, 10, 15, 0x14, 0x1e, 0x28, 0x32, 0x3c, 0x41, 0x46, ...(+17) | call_arg:35 | src/kyoshin/cf/voice/CCharVoiceMan.cpp:1307 | 23 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBlock_setFlag120EC::param0` | int | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+2) | call_arg:33 | src/kyoshin/cf/CItem.cpp:1105 | 5 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `CItemBoxGrid::PushToList::param0` | unsigned char | 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ...(+2) | call_arg:37 | src/kyoshin/CItemBoxGrid.cpp:2605 | 5 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `CTitleAHelp::CTitleAHelp::param1` | u8 | 0, 1, 7, 0x3c, 0x4a, 0x50, 0x5a, 0x66, 0x6c, 0x6f, ...(+3) | call_arg:38 | src/kyoshin/CTitleAHelp.cpp:21 | 24 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `CTitleAHelp::layoutHelpRow::param0` | u8 | 0, 0x15, 0x2c, 0x2d, 0x2f, 0x30, 0x34, 0x37, 0x3c, 0x3d, ...(+15) | call_arg:60 | src/kyoshin/CTitleAHelp.cpp:128 | 11 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `CfResBuffer::pushBackwards::param0` | u8 | 2, 4, 6, 9, 14, 15, 0x12, 0x13, 0x16, 0x18, ...(+9) | call_arg:22, shift:1 | src/kyoshin/cf/CfRes.cpp:84 | 2 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `CtrlRemote_SetSharedBit::param0` | u32 | 0x20, 0x3f, 0xbd, 0xbf, 0x108, 0x10a, 0x270, 0x7fc, 0x7fd, 0x802, ...(+6) | call_arg:26 | src/kyoshin/cf/CtrlRemote.cpp:1758 | 14 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `MakeTplNameSysFile::param0` | u32 | 0x13d, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x155, 0x18d, 0x18e, ...(+14) | call_arg:135 | src/kyoshin/code_80135FDC.cpp:1403 | 7 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `NandSetTag::param1` | u32 | 0x43414d44, 0x464c4147, 0x47414d45, 0x4954454d, 0x4d494e45, 0x4f505444, 0x5043504d, 0x534e4453, 0x54424f58, 0x5448554d, ...(+2) | call_arg:12 | src/kyoshin/cf/CfNandManager.cpp:826 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `RequestVoicePlayback::param2` | int | 10, 0x14, 0x1e, 0x28, 0x32, 0x3c, 0x41, 0x6e, 0x7d, 0xa0, ...(+7) | call_arg:25 | src/kyoshin/cf/voice/cvsys/CVS_THREAD.cpp:125 | 15 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `ScnData_FwdB7DD4::param1` | u8 | 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x57, 0x58, 0x59, 0x5b, ...(+7) | call_arg:34 | src/kyoshin/cf/CfGimmickEne.cpp:23 | 2 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `SysWinLog_QueueEvent::param0` | u32 | 8, 9, 10, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x2f, ...(+45) | call_arg:55 | src/kyoshin/code_8028130C.cpp:128 | 3 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `aiProbeStatus::param1` | u32 | 3, 6, 9, 10, 11, 0x12, 0x13, 0x14, 0x18, 0x1a, ...(+9) | call_arg:45 | src/kyoshin/cf/object/CAIAction.cpp:221 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleManager::fireActorEvent918::param2` | u32 | 0, 5, 6, 7, 8, 14, 15, 0x12, 0x17, 0x18, ...(+11) | call_arg:28, ne:1 | src/kyoshin/cf/CBattleManager.cpp:5319 | 4 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CBattleManager::func_800F3970::param2` | s32 | 0, 1, 2, 3, 4, 5, 6, 7, 11, 12, ...(+12) | call_arg:25 | src/kyoshin/cf/CBattleManager.cpp:8486 | 5 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CHelp_AlwaysTIPS::CHelp_AlwaysTIPS::param0` | u32 | 0x335a, 0x3361, 0x3362, 0x3363, 0x3365, 0x3366, 0x3368, 0x3369, 0x336a, 0x336d, ...(+8) | call_arg:18 | src/kyoshin/help/CHelp_Always.hpp:21 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CHelp_AlwaysTIPS::CHelp_AlwaysTIPS::param1` | u32 | 0x1b, 0x22, 0x23, 0x24, 0x26, 0x27, 0x29, 0x2a, 0x2b, 0x2e, ...(+8) | call_arg:18 | src/kyoshin/help/CHelp_Always.hpp:21 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CHelp_EndEvent::CHelp_EndEvent::param0` | u32 | 0x334b, 0x3350, 0x3353, 0x3359, 0x335b, 0x3367, 0x336c, 0x3371, 0x3373, 0x3375, ...(+3) | call_arg:13 | src/kyoshin/help/CHelp_EndEvent.hpp:9 | 2 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CHelp_EndEvent::CHelp_EndEvent::param1` | u32 | 12, 0x11, 0x14, 0x1a, 0x1c, 0x28, 0x2d, 0x32, 0x34, 0x36, ...(+3) | call_arg:13 | src/kyoshin/help/CHelp_EndEvent.hpp:9 | 2 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfCamFollow::andcUnk1D4::param0` | u32 | 0x800, 0x2000, 0x200000, 0x400000, 0x800000, 0x2000000, 0x4000000 | call_arg:8 | src/kyoshin/cf/CfCam.cpp:744 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGameManager::queueCameraRequest::param0` | u8 | 1, 2, 4, 6, 8, 9, 10, 11, 12, 15, ...(+13) | call_arg:34 | src/kyoshin/cf/CfGameManager.cpp:2938 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfGameManager::queueEventId::param0` | u32 | 11, 12, 0x23, 0x24, 0x25, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, ...(+32) | call_arg:43 | src/kyoshin/cf/CfGameManager.cpp:3798 | 8 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjEnumList::filterBattleStatus::param0` | u32 | 2, 4, 5, 6, 7, 8, 9, 11, 12, 0x10, ...(+30) | call_arg:87 | src/kyoshin/cf/CfObjectEnumList.cpp:1486 | 2 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectMove::CfObjectMove_attachEffectSlot::param0` | int | 0, 1, 2, 10, 11, 12, 13, 14, 15, 0x11, ...(+20) | call_arg:43 | src/kyoshin/cf/object/CfObjectMove.cpp:1655 | 4 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfObjectMove::CfObjectMove_transferSlotBits::param0` | u32 | 1, 10, 11, 12, 13, 14, 15, 0x15, 0x16, 0x17, ...(+19) | call_arg:43 | src/kyoshin/cf/object/CfObjectMove.cpp:1685 | 5 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `cf::CfSoundMan::playActorSound::param1` | u32 | 0x3c, 0x45, 0x5c, 0x64, 0x69, 0x8e, 0xcb, 0x134, 0x191, 0x192, ...(+18) | call_arg:38, eq:1 | src/kyoshin/cf/CfSoundMan.cpp:163 | 14 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `hasStatus::param1` | int | 4, 7, 8, 10, 11, 0x16, 0x17, 0x18, 0x19, 0x1a, ...(+10) | call_arg:69 | src/kyoshin/cf/CBattleManager.cpp:423 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `probePlayerCtrl::param2` | int | 1, 2, 3, 4, 6, 8, 9, 10, 14, 0x12, ...(+14) | call_arg:52 | src/kyoshin/cf/CtrlRemote.cpp:510 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `resistMask::param2` | u8 | 1, 2, 4, 8, 0x10, 0x20, 0x80 | bitand:1, call_arg:7 | src/kyoshin/cf/CBattleManager.cpp:467 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `scenarioBump::param0` | u32 | 4, 11, 13, 0x10, 0x13, 0x16, 0x18, 0x1a, 0x1c, 0x23, ...(+14) | call_arg:24 | src/kyoshin/code_8028130C.cpp:67 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `scenarioClose::param0` | u32 | 1, 2, 3, 4, 5, 6, 7, 13, 14, 15, ...(+33) | call_arg:43 | src/kyoshin/code_8028130C.cpp:80 | 1 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `setGXColorS10::param1` | s16 | 0, 5, 0x12, 0x17, 0x1a, 0x1c, 0x1f, 0x21, 0x25, 0x28, ...(+20) | call_arg:118 | src/kyoshin/CTitleAHelp.cpp:364 | 12 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `setGXColorS10::param2` | s16 | 0, 5, 9, 14, 0x19, 0x1c, 0x1e, 0x20, 0x21, 0x22, ...(+24) | call_arg:118 | src/kyoshin/CTitleAHelp.cpp:364 | 12 |
| T3 | 62.0 | MODE_A_CONSTANTS_ONLY | param | `setGXColorS10::param3` | s16 | 0, 5, 7, 8, 14, 0x14, 0x15, 0x18, 0x19, 0x1a, ...(+20) | call_arg:118 | src/kyoshin/CTitleAHelp.cpp:364 | 12 |
| T3 | 61.0 | MODE_A_CONSTANTS_ONLY | field | `CTitleLogo::field_0x1A` | u8 | 0, 1, 2, 3 | assign:6, eq:3 | src/kyoshin/CTitle.hpp:42 | 1 |
| T3 | 61.0 | MODE_A_CONSTANTS_ONLY | param | `CamEvtSolveAimPair::param6` | u16 | 1, 2, 3, 4 | eq:10 | src/kyoshin/cf/CfCamEvent_1.cpp:695 | 1 |
| T3 | 61.0 | MODE_A_CONSTANTS_ONLY | param | `CfRes_lookupNameByType::param1` | int | 0, 1, 2, 3, 4 | eq:5 | src/kyoshin/cf/CfRes.cpp:2280 | 1 |
| T3 | 61.0 | MODE_A_CONSTANTS_ONLY | field | `FxSoundSlot::mFxType` | u32 | 0, 1, 2 | eq:9 | src/kyoshin/cf/code_801C2C14.hpp:20 | 1 |
| T3 | 60.5 | MODE_B1_ENUM_TYPE_32BIT | local | `GetFloorMapTplId::mode` | int | 0, 1, 2 | assign:5, switch:1, switch_case:3 | src/kyoshin/CFloorMap.cpp:2259 | 1 |

_1137 more row(s) not shown; see candidates.csv._

## Shared constant clusters (6)

| Members | Values | IDF weight | Names |
|---:|---|---:|---|
| 7 | 0, 0x10, 0x100000, 0x200000 | 7.252 | artsSelectEnumIds, masks, names, names, sEquipSceneNameTags, sPartyStateWinEnumIds, searchTypes |
| 2 | 0, 0x31, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x65, 0x7b, 0xa6, 0xa7 | 56.063 | sNpcEffectIds, sPcEffectIds |
| 2 | 0, 1, 2, 4, 8, 15, 0x10, 0x20, 0x80, 0x400, 0x600, 0x800, 0x1000 | 32.625 | sPadMaskDefaults, sPadMasks |
| 2 | 0, 0x12e, 0x131, 0x132, 0x133 | 16.291 | visionTellActiveVoiceIds, visionTellInactiveVoiceIds |
| 2 | 15, 0x23, 0x37, 0x4b, 0x5f | 13.873 | need, need |
| 2 | 0, 5, 10, 15, 0x14 | 8.2 | sSuddenCommuType0Thresholds, sSuddenCommuType2Thresholds |

## Notes

- Full lists by bucket are in this directory's `candidates.csv` and the analysis directory's `candidates.json` / `domains.json`; this report trims T3/appendix rows (row limits are marked in place).
- Appendix buckets (`packed_bitfield`, `bool_candidate`) are intentionally not enum candidates.
- Before changing any declaration type, compute header blast radius with `tools/coop/enum_scan/verify_blast.py --header <path>` and run `hexdiff --all` on every affected unit.

