# Byte-Identical Residual Functions Diagnosis & Fix Plan (197 Functions)

- **Input:** `/tmp/xb/residuals/residuals.json` (`197` instruction-identical `<100%` functions across `83` units)
- **Validation status:** All proposed fixes are marked **`unvalidated`** (`validated: false`) per the Rosetta wedge stop-compile directive (no `wibo`/`mwcceppc`/`hexdiff`/`ninja` compiles were run).
- **Mechanical fixer:** `tools/coop/fix_identical_residuals.py` (`--dry-run` default, `--apply`), tested via `tools/coop/tests/test_fix_identical_residuals.py` (5/5 unit tests pass).

## How `objdiff` (`functionRelocDiffs=data_value`) Scores These Cases

1. **Relocation type, addend, and definedness/section** (`UNDEF` vs defined `.text`/`.data`/`.sbss`/`.bss`) must match even when symbol names are identical.
2. **Pooled `.rodata` string tables:** retail `lbl_eu_*` without `@stringBase0` + `scope:local data:string_table` fails against decomp `@stringBase0` *even when bytes and size are 100% identical* (53 pure + 5 with `.rodata` split = 58 functions).
3. **File-backed data (`.data`/`.sdata`/`.sdata2`/`.rodata`):** compares exact `st_size` and raw bytes — padded `char[N]` arrays (`st_size > strlen+1`), truncated `size:0x2` floats, bogus `data:string_table` blobs, and wrong float values all fail.
4. **NOBITS (`.bss`/`.sbss`):** checks definedness, name, and addend (ignores `st_size`).
5. **Weak `@STRING@*` dedup (5 funcs in `CMat34`/`CCamUtil`):** `mwld` weak-deduplicated inline strings to another TU (retail UNDEF vs decomp local weak `.data`), which raw `.o` objdiff still penalizes after header-name fixes (scoring artefact; `hexdiff` passes via `linked_view`).

## Summary by Root Cause

| Root Cause | Functions | Expected ✓ Gain | Mechanical? |
|---|---:|---:|---|
| `symbol_rename_stringbase` — `.rodata` string pool missing `@stringBase0` + `scope:local data:string_table` (`config/{us,eu}/symbols.txt`) | 53 | +53 | Yes (tool) |
| `split_ownership` — `config/us/splits.txt` section-ownership mismatch (`.sbss`/`.bss`/`.data`/`.rodata`, incl. 2 paired `@stringBase0`) | 17 | +17 | Yes (tool) |
| `symbol_metadata_or_reloc` — `config/{us,eu}/symbols.txt` wrong `size:`/`data:string_table` or `config/us/config.yml` reloc type (`hi`->`ha`) | 10 | +10 | Yes (7 pure + 3 OSNet config in tool) |
| `tu_split_boundary` — Over-split TU / `.text` split boundary mismatch (shared `43300000` `.sdata2` conversion constant) | 7 | +10 | No (source edit) |
| `padded_string_array_size` — Padded `char foo[N] = "..."` string array in C/C++ source (`st_size` > retail `strlen+1`) | 26 | +26 | No (source edit) |
| `source_data_section_or_def` — Source data section / missing local definition / missing initializer / `const` vs non-`const` | 33 | +35 | No (source edit) |
| `duplicate_local_def` — Duplicate local definition in wrong TU (should be `extern`) | 5 | +5 | No (source edit) |
| `extern_linkage_or_name_mismatch` — Caller `extern` linkage/double-mangling/wrong-callee-name mismatch (incl. 1 coordinated rename) | 34 | +35 | No (source edit) |
| `wrong_float_literal_value` — Wrong float literal value in source (semantic bug caught by `data_value`) | 6 | +6 | No (source edit) |
| `weak_string_dedup_and_header_name` — Weak `@STRING@` dedup + `nw4r::math` header `__FILE__` mismatch (raw objdiff scoring artefact) | 5 | +0 | No (source edit) |
| `ps_asm_sda21_limitation` — §17.6 PS-backend inline-asm `@sda21` limitation (scoring artefact) | 1 | +0 | No (source edit) |
| **Total** | **197** | **+197** | **77 pure config (+77 ✓) + 3 OSNet config in tool** |

## `symbol_rename_stringbase` (53 functions, est. +53 ✓)

**Cause:** `.rodata` string pool missing `@stringBase0` + `scope:local data:string_table` (`config/{us,eu}/symbols.txt`)  
**Mechanical:** Yes (tool) | **Validated:** unvalidated

### `main/kyoshin/CBattery` (3 funcs, `src/kyoshin/CBattery.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_8051399C` (0x8051399C, size 0x3C) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_8051399C = .rodata:0x8051399C;` -> `@stringBase0 = .rodata:0x8051399C;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_8051399C = .rodata:0x8051399C;` -> `@stringBase0 = .rodata:0x8051399C;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `loadBatteryArchive__8CBatteryFv` (99.55%, 88B, hex=True): see identical_plan.json
  - `updateBatteryImage__8CBatteryFv` (99.80%, 196B, hex=True): see identical_plan.json
  - `OnFileEvent__8CBatteryFP10CEventFile` (99.83%, 232B, hex=True): see identical_plan.json

### `main/kyoshin/CSimpleEveTalkWin` (3 funcs, `src/kyoshin/CSimpleEveTalkWin.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_80503E14` (0x80503E14, size 0x114) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_80503E14 = .rodata:0x80503E14;` -> `@stringBase0 = .rodata:0x80503E14;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_80503E14 = .rodata:0x80503E14;` -> `@stringBase0 = .rodata:0x80503E14;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `Init__17CSimpleEveTalkWinFv` (99.77%, 1056B, hex=True): see identical_plan.json
  - `eveTalkWinSetReuseText__FP17CSimpleEveTalkWinUlPUc` (99.80%, 1172B, hex=True): see identical_plan.json
  - `eveTalkWinAdvancePage__FP17CSimpleEveTalkWin` (99.96%, 912B, hex=True): see identical_plan.json

### `main/kyoshin/CSortMenu` (5 funcs, `src/kyoshin/CSortMenu.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_8050624C` (0x8050624C, size 0x9C) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_8050624C = .rodata:0x8050624C;` -> `@stringBase0 = .rodata:0x8050624C;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_8050624C = .rodata:0x8050624C;` -> `@stringBase0 = .rodata:0x8050624C;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `Init__9CSortMenuFv` (99.84%, 252B, hex=True): see identical_plan.json
  - `Open__9CSortMenuFv` (99.81%, 216B, hex=True): see identical_plan.json
  - `GetCursorPos__9CSortMenuFv` (99.78%, 184B, hex=True): see identical_plan.json
  - `SetSelect__9CSortMenuFUc` (99.82%, 228B, hex=True): see identical_plan.json
  - `OnFileEvent__9CSortMenuFP10CEventFile` (99.90%, 388B, hex=True): see identical_plan.json

### `main/kyoshin/CSysWin` (7 funcs, `src/kyoshin/CSysWin.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_8050A478` (0x8050A478, size 0x1A8) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_8050A478 = .rodata:0x8050A478;` -> `@stringBase0 = .rodata:0x8050A478;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_8050A478 = .rodata:0x8050A478;` -> `@stringBase0 = .rodata:0x8050A478;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `loadSystemArc__7CSysWinFv` (99.52%, 84B, hex=True): see identical_plan.json
  - `setKindContent__7CSysWinFPcPc` (99.98%, 1656B, hex=True): see identical_plan.json
  - `setTwoTextValues__7CSysWinFPcPc` (99.57%, 92B, hex=True): see identical_plan.json
  - `applyKind__7CSysWinFUc` (99.76%, 492B, hex=True): see identical_plan.json
  - `getPaneScreenPos__7CSysWinFPQ34nw4r4math4VEC3P7CSysWinUc` (99.76%, 164B, hex=True): see identical_plan.json
  - `setupAfterLoad__7CSysWinFv` (99.92%, 508B, hex=True): see identical_plan.json
  - `OnFileEvent__7CSysWinFP10CEventFile` (99.78%, 368B, hex=True): see identical_plan.json

### `main/kyoshin/CSysWinSave` (2 funcs, `src/kyoshin/CSysWinSave.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_8050FD6C` (0x8050FD6C, size 0x1C) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_8050FD6C = .rodata:0x8050FD6C;` -> `@stringBase0 = .rodata:0x8050FD6C;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_8050FD6C = .rodata:0x8050FD6C;` -> `@stringBase0 = .rodata:0x8050FD6C;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `Init__11CSysWinSaveFv` (99.91%, 428B, hex=True): see identical_plan.json
  - `Move__11CSysWinSaveFv` (99.91%, 460B, hex=True): see identical_plan.json

### `main/kyoshin/CTalkWindow` (1 func, `src/kyoshin/CTalkWindow.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_804FFCA4` (0x804FFCA4, size 0x1EC) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_804FFCA4 = .rodata:0x804FFCA4;` -> `@stringBase0 = .rodata:0x804FFCA4;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_804FFCA4 = .rodata:0x804FFCA4;` -> `@stringBase0 = .rodata:0x804FFCA4;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `Move__11CTalkWindowFv` (99.95%, 808B, hex=True): see identical_plan.json

### `main/kyoshin/CTutorial` (4 funcs, `src/kyoshin/CTutorial.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_80510290` (0x80510290, size 0x128) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_80510290 = .rodata:0x80510290;` -> `@stringBase0 = .rodata:0x80510290;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_80510290 = .rodata:0x80510290;` -> `@stringBase0 = .rodata:0x80510290;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `Tutorial_LoadTutorialFiles__9CTutorialFv` (99.43%, 244B, hex=True): see identical_plan.json
  - `Tutorial_ReloadTutorialData__9CTutorialFv` (99.60%, 200B, hex=True): see identical_plan.json
  - `Tutorial_RefreshPage__9CTutorialFv` (99.67%, 244B, hex=True): see identical_plan.json
  - `OnFileEvent__9CTutorialFP10CEventFile` (99.81%, 640B, hex=True): see identical_plan.json

### `main/kyoshin/CTutorialList` (7 funcs, `src/kyoshin/CTutorialList.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_80510B78` (0x80510B78, size 0x150) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_80510B78 = .rodata:0x80510B78;` -> `@stringBase0 = .rodata:0x80510B78;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_80510B78 = .rodata:0x80510B78;` -> `@stringBase0 = .rodata:0x80510B78;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `TutorialList_LoadLayoutFiles__13CTutorialListFv` (99.69%, 128B, hex=True): see identical_plan.json
  - `TutorialList_ConfirmOpenMenu__13CTutorialListFv` (99.87%, 300B, hex=True): see identical_plan.json
  - `TutorialList_UpdateRowTexts__13CTutorialListFv` (99.87%, 304B, hex=True): see identical_plan.json
  - `TutorialList_MoveCursorToRow__13CTutorialListFv` (99.80%, 204B, hex=True): see identical_plan.json
  - `TutorialList_RebuildSortEntries__13CTutorialListFv` (99.80%, 196B, hex=True): see identical_plan.json
  - `TutorialList_UpdateTitleText__13CTutorialListFv` (99.57%, 92B, hex=True): see identical_plan.json
  - `OnFileEvent__13CTutorialListFP10CEventFile` (99.85%, 784B, hex=True): see identical_plan.json

### `main/kyoshin/cf/object/CfObjectEne` (1 func, `src/kyoshin/cf/object/CfObjectEne.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_804FC168` (0x804FC168, size 0x2E0) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_804FC168 = .rodata:0x804FC168;` -> `@stringBase0 = .rodata:0x804FC168;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_804FC168 = .rodata:0x804FC168;` -> `@stringBase0 = .rodata:0x804FC168;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `initEnemyBdatParams__Q22cf11CfObjectEneFv` (99.82%, 224B, hex=True): see identical_plan.json

### `main/kyoshin/cf/object/CfObjectNpc` (4 funcs, `src/kyoshin/cf/object/CfObjectNpc.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_804FC580` (0x804FC580, size 0x38) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_804FC580 = .rodata:0x804FC580;` -> `@stringBase0 = .rodata:0x804FC580;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_804FC580 = .rodata:0x804FC580;` -> `@stringBase0 = .rodata:0x804FC580;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `CfObject_UnkVirtualFunc4__Q22cf11CfObjectNpcFv` (99.94%, 648B, hex=True): see identical_plan.json
  - `CObjectParam_UnkVirtualFunc4__Q22cf11CfObjectNpcFv` (99.81%, 424B, hex=True): see identical_plan.json
  - `loadIconType__Q22cf11CfObjectNpcFv` (99.52%, 84B, hex=True): see identical_plan.json
  - `getRltMeet__Q22cf11CfObjectNpcFv` (99.60%, 100B, hex=True): see identical_plan.json

### `main/kyoshin/menu/CMenuBattleChain` (2 funcs, `src/kyoshin/menu/CMenuBattleChain.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_8051088C` (0x8051088C, size 0x144) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_8051088C = .rodata:0x8051088C;` -> `@stringBase0 = .rodata:0x8051088C;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_8051088C = .rodata:0x8051088C;` -> `@stringBase0 = .rodata:0x8051088C;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `applyChainColorScheme__FP16CMenuBattleChain` (99.82%, 1776B, hex=True): see identical_plan.json
  - `tickChainCounter__FP16CMenuBattleChain` (99.88%, 684B, hex=True): see identical_plan.json

### `main/kyoshin/menu/CMenuBattleEnd` (1 func, `src/kyoshin/menu/CMenuBattleEnd.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_8050E6F8` (0x8050E6F8, size 0x98) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_8050E6F8 = .rodata:0x8050E6F8;` -> `@stringBase0 = .rodata:0x8050E6F8;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_8050E6F8 = .rodata:0x8050E6F8;` -> `@stringBase0 = .rodata:0x8050E6F8;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `advanceBattleEndQueue__FP14CMenuBattleEnd` (99.91%, 432B, hex=True): see identical_plan.json

### `main/kyoshin/menu/CMenuQstCnt` (2 funcs, `src/kyoshin/menu/CMenuQstCnt.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_80509A10` (0x80509A10, size 0x98) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_80509A10 = .rodata:0x80509A10;` -> `@stringBase0 = .rodata:0x80509A10;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_80509A10 = .rodata:0x80509A10;` -> `@stringBase0 = .rodata:0x80509A10;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `Init__11CMenuQstCntFv` (99.88%, 496B, hex=True): see identical_plan.json
  - `RefreshDisplay__11CMenuQstCntFv` (99.62%, 320B, hex=True): see identical_plan.json

### `main/kyoshin/menu/CMenuUpdate` (3 funcs, `src/kyoshin/menu/CMenuUpdate.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_805013C8` (0x805013C8, size 0x348) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_805013C8 = .rodata:0x805013C8;` -> `@stringBase0 = .rodata:0x805013C8;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_805013C8 = .rodata:0x805013C8;` -> `@stringBase0 = .rodata:0x805013C8;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `Init__11CMenuUpdateFv` (99.83%, 352B, hex=True): see identical_plan.json
  - `MenuUpdate_SpawnProcessForMode` (99.86%, 280B, hex=True): see identical_plan.json
  - `MenuUpdate_FormatNotifyText__FPvPvPv` (99.79%, 188B, hex=True): see identical_plan.json

### `main/kyoshin/realtimeevt/CREvtMovie` (3 funcs, `src/kyoshin/realtimeevt/CREvtMovie.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_8050FD98` (0x8050FD98, size 0x18) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_8050FD98 = .rodata:0x8050FD98;` -> `@stringBase0 = .rodata:0x8050FD98;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_8050FD98 = .rodata:0x8050FD98;` -> `@stringBase0 = .rodata:0x8050FD98;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `EvtMovie_StartPlayback_4980` (99.83%, 240B, hex=True): see identical_plan.json
  - `vfunc_1C__Q22cf10CREvtMovieFv` (99.87%, 308B, hex=True): see identical_plan.json
  - `EvtMovie_TogglePlayback_4BA4` (99.85%, 268B, hex=True): see identical_plan.json

### `main/monolib/src/device/CDevice` (3 funcs, `libs/monolib/src/device/CDevice.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_80522AD0` (0x80522AD0, size 0x78) lacks `@stringBase0` name and `scope:local data:string_table` flags; objdiff rejects `lbl_eu_*` vs `@stringBase0` even when bytes match.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_80522AD0 = .rodata:0x80522AD0;` -> `@stringBase0 = .rodata:0x80522AD0;` and add `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_80522AD0 = .rodata:0x80522AD0;` -> `@stringBase0 = .rodata:0x80522AD0;` and add `scope:local data:string_table`.
- **Functions & Evidence:**
  - `initDevices__7CDeviceFv` (99.58%, 760B, hex=True): see identical_plan.json
  - `wkStandbyLogin__7CDeviceFv` (99.76%, 168B, hex=True): see identical_plan.json
  - `create__7CDeviceFv` (99.75%, 160B, hex=True): see identical_plan.json

### `main/monolib/src/scn/CScn` (1 func, `libs/monolib/src/scn/CScn.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_80524090` (0x80524090, size 0x10) missing `@stringBase0` + `scope:local data:string_table`.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_80524090 = .rodata:0x80524090;` -> `@stringBase0` with `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_80524090 = .rodata:0x80524090;` -> `@stringBase0` with `scope:local data:string_table`.
- **Functions & Evidence:**
  - `create__8CScnNw4rFv` (99.80%, 196B, hex=True): see identical_plan.json

### `main/monolib/src/scn/CScnRootNw4r` (1 func, `libs/monolib/src/scn/CScnRootNw4r.cpp`)

- **Summary:** Retail `.rodata` string pool `lbl_eu_80523FE0` (0x80523FE0, size 0x30) missing `@stringBase0` + `scope:local data:string_table`.
- **Proposed edits:**
  - `config/us/symbols.txt`: Rename `lbl_eu_80523FE0 = .rodata:0x80523FE0;` -> `@stringBase0` with `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_80523FE0 = .rodata:0x80523FE0;` -> `@stringBase0` with `scope:local data:string_table`.
- **Functions & Evidence:**
  - `__ct__12CScnRootNw4rFP4CScnPv` (99.88%, 1288B, hex=True): see identical_plan.json

## `split_ownership` (17 functions, est. +17 ✓)

**Cause:** `config/us/splits.txt` section-ownership mismatch (`.sbss`/`.bss`/`.data`/`.rodata`, incl. 2 paired `@stringBase0`)  
**Mechanical:** Yes (tool) | **Validated:** unvalidated

### `main/kyoshin/COccCulling` (1 func, `src/kyoshin/COccCulling.cpp`)

- **Summary:** Retail `lbl_eu_805757F0` (0x805757F0, `.bss`, size 0x30) is misassigned to `CtrlMoveNpc.cpp` (UNDEF/0 in retail `COccCulling.o` vs `.bss/48` in decomp). Splitting `.bss` alone resolves `__sinit_\COccCulling_cpp` to 100%.
- **Proposed edits:**
  - `config/us/splits.txt`: Split `CtrlMoveNpc.cpp` `.bss 0x805757e0..0x80575918` giving `0x805757f0..0x80575820` (`lbl_eu_805757F0`, size 0x30) to `kyoshin/COccCulling.cpp` (matches JP splits).
  - `src/kyoshin/COccCulling.cpp`: (Optional cleanup for literal faithfulness) Replace `extern const f32 lbl_eu_80667C88/8C/94/98` with float literals `1.0f`/`0.0f`/`-0.5f`/`0.5f`.
- **Functions & Evidence:**
  - `__sinit_\COccCulling_cpp` (99.21%, 76B, hex=True): see identical_plan.json

### `main/kyoshin/cf/CTaskCulling` (1 func, `src/kyoshin/cf/CTaskCulling.cpp`)

- **Summary:** Retail `lbl_eu_80575820` (0x80575820, `.bss`, size 0x38) is misassigned to `CtrlMoveNpc.cpp`, appearing as UNDEF/0 in retail `CTaskCulling.o` vs `.bss/56` in decomp.
- **Proposed edits:**
  - `config/us/splits.txt`: Split `kyoshin/cf/CtrlMoveNpc.cpp` `.bss 0x805757e0..0x80575918` across `CtrlMoveNpc.cpp` (`0x805757e0..0x805757f0`), `COccCulling.cpp` (`0x805757f0..0x80575820`), `CTaskCulling.cpp` (`0x80575820..0x80575858`), `CMenuVision.cpp` (`0x80575858..0x80575870`), `CSuddenCommu.cpp` (`0x80575870..0x80575918`) (exact match to JP splits).
- **Functions & Evidence:**
  - `__sinit_\CTaskCulling_cpp` (99.62%, 104B, hex=False): see identical_plan.json

### `main/kyoshin/cf/CTaskGameCf` (3 funcs, `src/kyoshin/cf/CTaskGameCf.cpp`)

- **Summary:** Retail `spInstance__Q22cf11CTaskGameCf` (0x80663d38) is assigned to `CTaskGame.cpp` in US `splits.txt`, making it UNDEF/0 in retail `CTaskGameCf.o` vs `.sbss/4` in decomp.
- **Proposed edits:**
  - `config/us/splits.txt`: Move `.sbss 0x80663d38..0x80663d40` (`spInstance__Q22cf11CTaskGameCf`, size 4) from `kyoshin/app/CTaskGame.cpp` to `kyoshin/cf/CTaskGameCf.cpp` (matches JP splits).
- **Functions & Evidence:**
  - `getInstance__Q22cf11CTaskGameCfFv` (97.50%, 8B, hex=True): see identical_plan.json
  - `Init__Q22cf11CTaskGameCfFv` (97.50%, 8B, hex=True): see identical_plan.json
  - `Term__Q22cf11CTaskGameCfFv` (99.67%, 60B, hex=True): see identical_plan.json

### `main/kyoshin/cf/object/CfObjectColl` (2 funcs, `src/kyoshin/cf/object/CfObjectColl.cpp`)

- **Summary:** Retail `CfObjectColl.cpp` `.rodata` absorbed 0x3C bytes of preceding RTTI strings (0x804FC0F8..0x804FC134), shifting `@stringBase0` (`lbl_eu_804FC134`, 0x804FC134, size 0x14) by +0x3C and failing both objdiff and hexdiff.
- **Proposed edits:**
  - `config/us/splits.txt`: Move `.rodata 0x804FC0F8..0x804FC134` (RTTI strings for `CfCollCircleImpl`/`CfCollImpl`/`CfObjectPoint`) from `kyoshin/cf/object/CfObjectColl.cpp` to `kyoshin/cf/CfCollCapsuleImpl.cpp`, leaving `CfObjectColl.cpp` with `.rodata 0x804FC134..0x804FC148`.
  - `config/us/symbols.txt`: Rename `lbl_eu_804FC134 = .rodata:0x804FC134;` -> `@stringBase0` with `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_804FC134 = .rodata:0x804FC134;` -> `@stringBase0` with `scope:local data:string_table`.
- **Functions & Evidence:**
  - `CollObjSetResIdPairName` (99.63%, 108B, hex=False): see identical_plan.json
  - `CollObjSetResIdPathName` (99.57%, 92B, hex=False): see identical_plan.json

### `main/kyoshin/cf/object/CfObjectTbox` (2 funcs, `src/kyoshin/cf/object/CfObjectTbox.cpp`)

- **Summary:** Retail `__vt__Q22cf12CfObjectTbox` (0x80534F70) is misassigned to `CfResTboxImpl.cpp`, appearing as UNDEF/0 in retail `CfObjectTbox.o` vs `.data/624` in decomp.
- **Proposed edits:**
  - `config/us/splits.txt`: Move `.data 0x80534F70..0x805351E0` (`__vt__Q22cf12CfObjectTbox`, size 0x270) from `kyoshin/cf/CfResTboxImpl.cpp` to `kyoshin/cf/object/CfObjectTbox.cpp` (matches JP splits).
- **Functions & Evidence:**
  - `__ct__Q22cf12CfObjectTboxFv` (99.76%, 168B, hex=True): see identical_plan.json
  - `__dt__Q22cf12CfObjectTboxFv` (99.66%, 116B, hex=True): see identical_plan.json

### `main/monolib/src/lib/CLib` (3 funcs, `libs/monolib/src/lib/CLib.cpp`)

- **Summary:** Retail `CLib.cpp` string pool `lbl_eu_80522F88` (0x80522F88, size 0x50) was misassigned to `CException.cpp` (UNDEF/0 in retail `CLib.o` vs `@stringBase0` `.rodata/80` in decomp).
- **Proposed edits:**
  - `config/us/splits.txt`: Move `.rodata 0x80522F88..0x80522FD8` (`lbl_eu_80522F88`, size 0x50) from `monolib/src/lib/CException.cpp` to `monolib/src/lib/CLib.cpp`.
  - `config/us/symbols.txt`: Rename `lbl_eu_80522F88 = .rodata:0x80522F88;` -> `@stringBase0` with `scope:local data:string_table`.
  - `config/eu/symbols.txt`: Rename `lbl_eu_80522F88 = .rodata:0x80522F88;` -> `@stringBase0` with `scope:local data:string_table`.
- **Functions & Evidence:**
  - `wkStandbyLogin__4CLibFv` (99.46%, 372B, hex=False): see identical_plan.json
  - `wkStandbyLogout__4CLibFv` (99.74%, 156B, hex=False): see identical_plan.json
  - `create__4CLibFv` (99.75%, 160B, hex=False): see identical_plan.json

### `main/monolib/src/scn/CScn` (3 funcs, `libs/monolib/src/scn/CScn.cpp`)

- **Summary:** Retail `lbl_eu_80665908` (0x80665908, `.sbss`) is misassigned to `CScnTexWorkMan.cpp`, appearing as UNDEF/0 in retail `CScn.o` vs `.sbss/4` in decomp.
- **Proposed edits:**
  - `config/us/splits.txt`: Move `.sbss 0x80665908..0x80665910` (`lbl_eu_80665908`, size 4) from `monolib/src/scn/CScnTexWorkMan.cpp` to `monolib/src/scn/CScn.cpp`.
- **Functions & Evidence:**
  - `Draw__4CScnFv` (99.86%, 288B, hex=True): see identical_plan.json
  - `Scn_SetCurrentScene__FUl` (97.50%, 8B, hex=True): see identical_plan.json
  - `Scn_GetCurrentScene` (97.50%, 8B, hex=True): see identical_plan.json

### `main/nw4r/src/snd/snd_MmlSeqTrack` (1 func, `libs/nw4r/src/snd/snd_MmlSeqTrack.cpp`)

- **Summary:** Retail `__vt__...MmlSeqTrack` (0x8056AAC0) is misassigned to `snd_MmlParser.cpp`, appearing as UNDEF/0 in retail vs `.data/40` in decomp. Also raises `snd_MmlParser` `.data` match from 2.7% to 100%.
- **Proposed edits:**
  - `config/us/splits.txt`: Move `.data 0x8056AAC0..0x8056AAE8` (`__vt__Q44nw4r3snd6detail11MmlSeqTrack`, size 0x28) from `nw4r/src/snd/snd_MmlParser.cpp` to `nw4r/src/snd/snd_MmlSeqTrack.cpp`.
- **Functions & Evidence:**
  - `__ct__Q44nw4r3snd6detail11MmlSeqTrackFv` (99.33%, 60B, hex=True): see identical_plan.json

### `main/nw4r/src/ut/ut_Font` (1 func, `libs/nw4r/src/ut/ut_Font.cpp`)

- **Summary:** Retail `lbl_eu_8056AE30` (0x8056AE30, PTMF reader table, size 48) is misassigned to `ut_CharStrmReader.cpp`, appearing as UNDEF/0 in retail `ut_Font.o` vs `.data/48` in decomp.
- **Proposed edits:**
  - `config/us/splits.txt`: Move `.data 0x8056ae30..0x8056ae60` (`lbl_eu_8056AE30`, size 0x30) from `nw4r/src/ut/ut_CharStrmReader.cpp` to `nw4r/src/ut/ut_Font.cpp` and `0x8056ae60..0x8056ae6c` to `nw4r/src/ut/ut_RomFont.cpp` (matches JP splits; avoids dtk link-order cycle).
- **Functions & Evidence:**
  - `InitReaderFunc__Q34nw4r2ut4FontFQ34nw4r2ut12FontEncoding` (99.76%, 168B, hex=False): see identical_plan.json

## `symbol_metadata_or_reloc` (10 functions, est. +10 ✓)

**Cause:** `config/{us,eu}/symbols.txt` wrong `size:`/`data:string_table` or `config/us/config.yml` reloc type (`hi`->`ha`)  
**Mechanical:** Yes (7 pure + 3 OSNet config in tool) | **Validated:** unvalidated

### `main/RVL_SDK/src/revolution/os/OSNet` (3 funcs, `libs/RVL_SDK/src/revolution/os/OSNet.c`)

- **Summary:** Retail `symbols.txt` merged `OSNet.c` strings into bogus `data:string_table` blobs (`0x5C`/`0x34` vs `0x14`/`0x1A`) blocking objdiff; additionally `OSNet.c` `.data`/`.sbss` declaration order differs from retail, blocking hexdiff.
- **Proposed edits:**
  - `config/us/symbols.txt`: Change `lbl_8055EDF0` (`0x5C string_table` -> `0x14 string`) and `lbl_8055EE4C` (`0x34 string_table` -> `0x1A string`).
  - `config/eu/symbols.txt`: Change `lbl_8055EDF0` (`0x5C string_table` -> `0x14 string`) and `lbl_8055EE4C` (`0x34 string_table` -> `0x1A string`).
  - `libs/RVL_SDK/src/revolution/os/OSNet.c`: Reorder static `.sbss` variables and string literals in `OSNet.c` (`NWC24iPrepareShutdown` / `/dev/net/kd/request`) to match retail `.data`/`.sbss` offsets for hexdiff.
- **Functions & Evidence:**
  - `NWC24iPrepareShutdown` (99.78%, 184B, hex=False): see identical_plan.json
  - `NWC24SuspendScheduler` (99.84%, 256B, hex=False): see identical_plan.json
  - `NWC24Shutdown_` (99.78%, 184B, hex=False): see identical_plan.json

### `main/RVL_SDK/src/revolution/os/OSReset` (4 funcs, `libs/RVL_SDK/src/revolution/os/OSReset.c`)

- **Summary:** Retail `symbols.txt` merged adjacent C string literals in `OSReset.c` into bogus `data:string_table` blobs (`0x60`/`0x180`/`0x7C`), inflating `st_size` vs decomp's individual `strlen+1` strings (`0x29`/`0x2F`/`0x3B`).
- **Proposed edits:**
  - `config/us/symbols.txt`: Change `lbl_80552AFC` (`0x60 string_table` -> `0x29 string`), `lbl_80552B5C` (`0x180 string_table` -> `0x2F string`), `lbl_80552CDC` (`0x7C string_table` -> `0x3B string`).
  - `config/eu/symbols.txt`: Change `lbl_80552AFC` (`0x60 string_table` -> `0x29 string`), `lbl_80552B5C` (`0x180 string_table` -> `0x2F string`), `lbl_80552CDC` (`0x7C string_table` -> `0x3B string`).
- **Functions & Evidence:**
  - `OSRestart` (99.81%, 212B, hex=True): see identical_plan.json
  - `OSReturnToMenu` (99.38%, 64B, hex=True): see identical_plan.json
  - `__OSHotResetForError` (99.55%, 88B, hex=True): see identical_plan.json
  - `OSResetSystem` (98.57%, 28B, hex=True): see identical_plan.json

### `main/kyoshin/plugin/pluginEve` (2 funcs, `src/kyoshin/plugin/pluginEve.cpp`)

- **Summary:** Retail float literals `@1254` (0x80665DF8, `0x42000000` = 32.0f) and `@1255` (0x80665DFC, `0x3b800000` = 1/256.0f) have truncated `size:0x2`/`size:0x3` in `symbols.txt` vs 4-byte floats in decomp (same float bytes).
- **Proposed edits:**
  - `config/us/symbols.txt`: Fix `@1254 = .sdata2:0x80665DF8;` `size:0x2` -> `size:0x4` and `@1255 = .sdata2:0x80665DFC;` `size:0x3` -> `size:0x4`.
  - `config/eu/symbols.txt`: Fix `@1254 = .sdata2:0x80665DF8;` `size:0x2` -> `size:0x4` and `@1255 = .sdata2:0x80665DFC;` `size:0x3` -> `size:0x4`.
- **Functions & Evidence:**
  - `fadeIn__FP10_sVMThread` (99.69%, 260B, hex=True): see identical_plan.json
  - `fadeOut__FP10_sVMThread` (99.77%, 256B, hex=True): see identical_plan.json

### `main/monolib/src/lib/UnkClass_80460C34` (1 func, `libs/monolib/src/lib/UnkClass_80460C34.cpp`)

- **Summary:** `config/us/config.yml` overrides the `lis` at `0x80464F94` to `R_PPC_ADDR16_HI` instead of `R_PPC_ADDR16_HA` (paired with `addi` low half), causing a single reloc-type mismatch in `inflate`.
- **Proposed edits:**
  - `config/us/config.yml`: At `#CLibVM` reloc override `source: .text:0x80464F94` (`target: lbl_80526B70`), change `type: hi` -> `type: ha`.
- **Functions & Evidence:**
  - `inflate__17UnkClass_80460C34Fv` (100.00%, 4232B, hex=False): see identical_plan.json

## `tu_split_boundary` (7 functions, est. +10 ✓)

**Cause:** Over-split TU / `.text` split boundary mismatch (shared `43300000` `.sdata2` conversion constant)  
**Mechanical:** No (source edit) | **Validated:** unvalidated

### `main/kyoshin/cf/CfCollSphereImpl` (2 funcs, `src/kyoshin/cf/CfCollSphereImpl.cpp`)

- **Summary:** Over-split TU: `CfCollSphereImpl` references `4330000000000000` (`lbl_eu_80666920`, `.sdata2` 0x80666920) owned by `CfCollCircleImpl.cpp` (UNDEF/0 in retail vs local `.sdata2/8` in decomp). Moving `.sdata2` alone regresses 2 functions in `CfCollCircleImpl`.
- **Proposed edits:**
  - `config/us/splits.txt`: Merge `kyoshin/cf/CfCollSphereImpl.cpp` into `kyoshin/cf/CfCollCircleImpl.cpp` (same original TU: both share `.sdata2` `4330000000000000` at `lbl_eu_80666920`, 0x80666920).
  - `src/kyoshin/cf/CfCollSphereImpl.cpp`: Combine `CfCollSphereImpl.cpp` into `CfCollCircleImpl.cpp` and update `configure.py`.
- **Functions & Evidence:**
  - `CfCollSphere_DebugDrawSimple__FPvPQ22cf12CfObjectColl` (99.81%, 108B, hex=False): see identical_plan.json
  - `CfCollSphere_DebugDrawXform__FPvPQ22cf12CfObjectCollPQ22cf8CfObjectPQ22ml5CVec3` (99.86%, 144B, hex=False): see identical_plan.json

### `main/kyoshin/cf/CfMapItemManager` (1 func, `src/kyoshin/cf/CfMapItemManager.cpp`)

- **Summary:** `.text` split boundary error: `CfMapItemManager.cpp` already has its own `4330000080000000`, yet `initItemNotch` references `CActorParam.cpp`'s `lbl_eu_806677F0` (0x806677F0, `.sdata2`).
- **Collateral:** Also unblocks `initItemWorkState` (99.48%) in the same tail range.
- **Proposed edits:**
  - `config/us/splits.txt`: Adjust the `.text` split boundary between `kyoshin/cf/CfMapItemManager.cpp` and `kyoshin/cf/CActorParam.cpp` (tail functions `0x80175ab0..0x80176660`, including `initItemNotch`, belong to `CActorParam.cpp` which owns `lbl_eu_806677F0`).
  - `src/kyoshin/cf/CfMapItemManager.cpp`: Move the tail item-notch helpers from `CfMapItemManager.cpp` into `CActorParam.cpp`.
- **Functions & Evidence:**
  - `initItemNotch__FP9CfMapItem` (99.76%, 84B, hex=False): see identical_plan.json

### `main/kyoshin/menu/CMenuBattleDamage` (1 func, `src/kyoshin/menu/CMenuBattleDamage.cpp`)

- **Summary:** `.text` split boundary error: `CMenuBattleDamage.cpp` already has its own `43300000`, yet `BtlDmg_CursorSetFlag` (takes `CPcSelectCursor01*`) references `CMenuBattlePlayerState`'s `lbl_eu_80666FA8` (0x80666FA8) and uses `extern` for `0.0f` (`lbl_eu_80666F94`).
- **Proposed edits:**
  - `config/us/splits.txt`: Move `BtlDmg_CursorSetFlag__FP17CPcSelectCursor01Uc` (0x8010b324) across the `.text` split boundary into `kyoshin/menu/CMenuBattlePlayerState.cpp` (which owns `lbl_eu_80666FA8` `4330000000000000` and `CPcSelectCursor01`).
  - `src/kyoshin/menu/CMenuBattleDamage.cpp`: Move `BtlDmg_CursorSetFlag` to `CMenuBattlePlayerState.cpp` and replace `extern f32 lbl_eu_80666F94` with literal `0.0f`.
- **Functions & Evidence:**
  - `BtlDmg_CursorSetFlag__FP17CPcSelectCursor01Uc` (99.87%, 156B, hex=False): see identical_plan.json

### `main/monolib/src/lod/UnkClass_80466348` (3 funcs, `libs/monolib/src/lod/UnkClass_80466348.cpp`)

- **Summary:** Over-split TU: `UnkClass_80466348` references `4330000080000000` (`lbl_eu_8066A628`, `.sdata2` 0x8066A628) owned by `code_804645CC.cpp`. Moving `.sdata2` alone regresses 2 functions in `code_804645CC`.
- **Collateral:** Also unblocks 2 additional 99.3% functions (`setAmbColorAlphaSimple`, `setAmbColorComposite2`) and 4 lower-% functions in `UnkClass_80466348` that reference `lbl_eu_8066A628`.
- **Proposed edits:**
  - `config/us/splits.txt`: Merge `monolib/src/lod/UnkClass_80466348.cpp` into `monolib/src/lod/code_804645CC.cpp` (JP splits give `UnkClass_80466348` no `.sdata2`; both share `4330000080000000` at `lbl_eu_8066A628`, 0x8066A628).
  - `libs/monolib/src/lod/UnkClass_80466348.cpp`: Combine `UnkClass_80466348.cpp` into `code_804645CC.cpp` and update `configure.py`.
- **Functions & Evidence:**
  - `setAmbColorWithAlpha1__Q23LOD17UnkClass_80466348FPQ23LOD17UnkClass_80466348` (99.93%, 292B, hex=False): see identical_plan.json
  - `setAmbColorWithAlpha0__Q23LOD17UnkClass_80466348FPQ23LOD17UnkClass_80466348` (99.84%, 128B, hex=False): see identical_plan.json
  - `setAmbColorWithAlpha2__Q23LOD17UnkClass_80466348FPQ23LOD17UnkClass_80466348` (99.93%, 292B, hex=False): see identical_plan.json

## `padded_string_array_size` (26 functions, est. +26 ✓)

**Cause:** Padded `char foo[N] = "..."` string array in C/C++ source (`st_size` > retail `strlen+1`)  
**Mechanical:** No (source edit) | **Validated:** unvalidated

### `main/CriWare/src/sofdec/mwply/code_803A3AE4` (1 func, `libs/CriWare/src/sofdec/mwply/code_803A3AE4.c`)

- **Summary:** Decomp `code_803A3AE4.c` pads `.data` string to 0x18 instead of retail 0x16.
- **Proposed edits:**
  - `libs/CriWare/src/sofdec/mwply/code_803A3AE4.c`: Drop explicit padded `char[N]` size on `.data` string (`lbl_80565CC8` 0x16 vs 0x18) in `code_803A3AE4.c`.
- **Functions & Evidence:**
  - `criware_803A3AE4` (99.56%, 180B, hex=True): see identical_plan.json

### `main/RVL_SDK/src/revolution/bte/stack/l2cap/l2c_utils` (1 func, `libs/RVL_SDK/src/revolution/bte/stack/l2cap/l2c_utils.c`)

- **Summary:** Decomp `l2c_utils.c` pads `.data` string to 0x28 instead of retail 0x27 (`strlen+1`).
- **Proposed edits:**
  - `libs/RVL_SDK/src/revolution/bte/stack/l2cap/l2c_utils.c`: Drop explicit padded `char[N]` size on `.data` string (`lbl_8055937C` 0x27 vs 0x28) in `l2c_utils.c`.
- **Functions & Evidence:**
  - `l2cu_create_conn` (99.93%, 280B, hex=True): see identical_plan.json

### `main/RVL_SDK/src/revolution/bte/stack/sdp/sdp_db` (2 funcs, `libs/RVL_SDK/src/revolution/bte/stack/sdp/sdp_db.c`)

- **Summary:** Decomp `sdp_db.c` pads `.data` format strings to 4-byte multiples instead of retail `strlen+1`.
- **Proposed edits:**
  - `libs/RVL_SDK/src/revolution/bte/stack/sdp/sdp_db.c`: Drop explicit padded `char[N]` array sizes on `SDP_AddAttribute`/`SDP_AddUuidSequence` log strings in `sdp_db.c` so `st_size` matches retail `strlen+1` (`lbl_8055CD84` 0x29 vs 0x2C, `lbl_8055CDB0` 0x39 vs 0x3C).
- **Functions & Evidence:**
  - `SDP_AddAttribute` (99.96%, 920B, hex=True): see identical_plan.json
  - `SDP_AddUuidSequence` (99.81%, 216B, hex=True): see identical_plan.json

### `main/RVL_SDK/src/revolution/nand/NANDCore` (5 funcs, `libs/RVL_SDK/src/revolution/nand/NANDCore.c`)

- **Summary:** Decomp `NANDCore.c` declares explicit padded `char[N]` arrays whose `st_size` exceeds retail's exact `strlen+1` strings (`@962`..`@967` in `.data`).
- **Proposed edits:**
  - `libs/RVL_SDK/src/revolution/nand/NANDCore.c`: Remove explicit padded array sizes on `.data` string arrays in `NANDCore.c` (e.g. `char s_homeDir[8]`/`[12]`/`[24]` -> `[]` or string literals) so `st_size` matches retail `strlen+1` (`@962` 4B vs 8B, `@963` 8B vs 12B, `@964` 17B vs 24B, `@965` 2B vs 4B, `@967` 5B vs 8B).
- **Functions & Evidence:**
  - `nandConvertPath` (99.94%, 316B, hex=True): see identical_plan.json
  - `nandIsPrivatePath` (99.23%, 52B, hex=True): see identical_plan.json
  - `nandConvertErrorCode` (99.89%, 360B, hex=True): see identical_plan.json
  - `NANDInit` (99.87%, 300B, hex=True): see identical_plan.json
  - `nandChangeDir` (99.88%, 660B, hex=True): see identical_plan.json

### `main/RVL_SDK/src/revolution/wud/WUDHidHost` (2 funcs, `libs/RVL_SDK/src/revolution/wud/WUDHidHost.c`)

- **Summary:** Decomp `WUDHidHost.c` pads `.data` debug strings past retail `strlen+1`.
- **Proposed edits:**
  - `libs/RVL_SDK/src/revolution/wud/WUDHidHost.c`: Drop explicit padded `char[N]` sizes on `WUDHidHost.c` `.data` strings (`lbl_8055F400` 0x22 vs 0x24, `lbl_8055F424` 0x27 vs 0x28).
- **Functions & Evidence:**
  - `bta_hh_co_data` (99.33%, 60B, hex=True): see identical_plan.json
  - `bta_hh_co_open` (97.50%, 16B, hex=True): see identical_plan.json

### `main/kyoshin/cf/object/CfObjectModel` (2 funcs, `src/kyoshin/cf/object/CfObjectModel.cpp`)

- **Summary:** Decomp `CfObjectModel.cpp` pads `.rodata` node-name strings past retail `strlen+1`.
- **Proposed edits:**
  - `src/kyoshin/cf/object/CfObjectModel.cpp`: Drop explicit padded array sizes on `.rodata` strings (`lbl_eu_804FC444` 6B vs 8B, `lbl_eu_804FC44C` 9B vs 12B) in `CfObjectModel.cpp`.
- **Functions & Evidence:**
  - `CfObject_findNodeMatrix__Q22cf13CfObjectModelCFPCc` (99.76%, 168B, hex=True): see identical_plan.json
  - `CfObject_getIndexedNodeMatrix__Q22cf13CfObjectModelCFUl` (99.76%, 168B, hex=True): see identical_plan.json

### `main/kyoshin/code_80135FDC` (3 funcs, `src/kyoshin/code_80135FDC.cpp`)

- **Summary:** Decomp `code_80135FDC.cpp` pads `.rodata` strings to 16B/8B instead of retail 14B/7B.
- **Proposed edits:**
  - `src/kyoshin/code_80135FDC.cpp`: Drop explicit padded `char[N]` / `const char[N]` sizes in `code_80135FDC.cpp` (`lbl_eu_80500C68` `.rodata` 14B vs 16B, `lbl_eu_80500C78` 7B vs 8B) or use inline string literals.
- **Functions & Evidence:**
  - `PaneSetTexPaletteByName` (99.70%, 268B, hex=True): see identical_plan.json
  - `PaneMatSetS16QuadByName` (99.80%, 200B, hex=True): see identical_plan.json
  - `PaneMatSetS16Quad` (99.77%, 172B, hex=True): see identical_plan.json

### `main/monolib/src/effect/code_804C8718` (1 func, `libs/monolib/src/effect/code_804C8718.cpp`)

- **Summary:** Decomp `code_804C8718.cpp` declares `sEffectHeapName` as 32 bytes instead of retail's 12 bytes (`.rodata` 0x80525464).
- **Proposed edits:**
  - `libs/monolib/src/effect/code_804C8718.cpp`: Change `const char sEffectHeapName[0x20] = "EffSys";` (or padded size) to `[]` / exact retail 12-byte definition in `code_804C8718.cpp` (`sEffectHeapName` `.rodata` retail 12B vs decomp 32B).
- **Functions & Evidence:**
  - `EffSys_Startup` (99.76%, 168B, hex=True): see identical_plan.json

### `main/monolib/src/scn/CMdlDynamics` (3 funcs, `libs/monolib/src/scn/CMdlDynamics.cpp`)

- **Summary:** Decomp `CMdlDynamics.cpp` pads `.rodata` strings to 4-byte multiples instead of retail `strlen+1`.
- **Proposed edits:**
  - `libs/monolib/src/scn/CMdlDynamics.cpp`: Drop explicit padded sizes on `.rodata` strings (`lbl_eu_805249F4` 10B vs 12B, `lbl_eu_80524A00` 13B vs 16B, `lbl_eu_80524A10` 14B vs 16B) in `CMdlDynamics.cpp`.
- **Functions & Evidence:**
  - `MdlDyn_GetEntryData__FP13CMdlDynHolder` (99.91%, 216B, hex=True): see identical_plan.json
  - `MdlDyn_GetEntryDataUnchecked__FP13CMdlDynHolder` (99.91%, 216B, hex=True): see identical_plan.json
  - `MdlDyn_GetEntryCount__FPC13CMdlDynHolder` (99.80%, 100B, hex=True): see identical_plan.json

### `main/monolib/src/scn/CScnMem` (1 func, `libs/monolib/src/scn/CScnMem.cpp`)

- **Summary:** Decomp `CScnMem.cpp` pads `.rodata` string `lbl_eu_80524830` (12B vs 9B) and leaves `lbl_eu_8056E720` as `extern` (UNDEF vs retail `.data`).
- **Proposed edits:**
  - `libs/monolib/src/scn/CScnMem.cpp`: Drop padded `.rodata` string size (`lbl_eu_80524830` 9B vs 12B) AND define `lbl_eu_8056E720` locally in `.data` instead of `extern` in `CScnMem.cpp`.
- **Functions & Evidence:**
  - `getScnGroupChild` (99.79%, 188B, hex=True): see identical_plan.json

### `main/monolib/src/scn/CScnTexWorkMan` (5 funcs, `libs/monolib/src/scn/CScnTexWorkMan.cpp`)

- **Summary:** Decomp `CScnTexWorkMan.cpp` pads `.rodata` strings past `strlen+1` and declares local `.sdata` globals (`lbl_eu_806639B8`/`BC`) as `extern`.
- **Proposed edits:**
  - `libs/monolib/src/scn/CScnTexWorkMan.cpp`: Drop padded `.rodata` string sizes (`lbl_eu_80523D90` 0x16 vs 0x18, `lbl_eu_80523DA8` 0xF vs 0x10) AND define `lbl_eu_806639B8`/`lbl_eu_806639BC` locally in `.sdata` instead of `extern` in `CScnTexWorkMan.cpp`.
- **Functions & Evidence:**
  - `TexMan_ClampBoxes__FP14CScnTexWorkManPQ34nw4r3g3d7ResNodePQ22ml5CVec3PQ22ml5CVec3` (99.53%, 1364B, hex=True): see identical_plan.json
  - `TexMan_NodeFromNode_090C__FPQ34nw4r3g3d7ResNode` (98.97%, 156B, hex=True): see identical_plan.json
  - `TexMan_NodeFromMdl_09A8__FPQ34nw4r3g3d7ResNode` (98.97%, 156B, hex=True): see identical_plan.json
  - `TexMan_CountSubtreeNodes__FQ34nw4r3g3d7ResNodePi` (99.80%, 1592B, hex=False): see identical_plan.json
  - `TexMan_CollectNodeIds` (99.82%, 1808B, hex=False): see identical_plan.json

## `source_data_section_or_def` (33 functions, est. +35 ✓)

**Cause:** Source data section / missing local definition / missing initializer / `const` vs non-`const`  
**Mechanical:** No (source edit) | **Validated:** unvalidated

### `main/kyoshin/CCol6System` (5 funcs, `src/kyoshin/CCol6System.cpp`)

- **Summary:** 5 functions in `CCol6System.cpp` fail because `sCol6QueuedWindowId`/`sCol6ArcPath` lack initializers (`.sbss` vs retail `.sdata`) and `lbl_eu_80502050`/`lbl_eu_80667548..54` are declared `extern` instead of locally defined.
- **Proposed edits:**
  - `src/kyoshin/CCol6System.cpp`: Fix local data definitions in `CCol6System.cpp`: (1) initialize `sCol6QueuedWindowId = -1` and `sCol6ArcPath` with its retail `.sdata` value so they emit in `.sdata` instead of `.sbss`; (2) define `lbl_eu_80502050` (`.rodata`) and `lbl_eu_80667548..54` (`.sdata2` float literals) locally instead of `extern`.
- **Functions & Evidence:**
  - `Col6_ClearGlobals_D0B8__Fv` (99.29%, 28B, hex=True): see identical_plan.json
  - `Move__13CCol6CheckBatFv` (99.69%, 196B, hex=True): see identical_plan.json
  - `Col6_ReserveBoxSlot_D3A0__Fv` (99.90%, 208B, hex=True): see identical_plan.json
  - `Init__9CCol6HintFv` (99.93%, 268B, hex=True): see identical_plan.json
  - `Init__11CCol6SystemFv` (99.96%, 468B, hex=True): see identical_plan.json

### `main/kyoshin/CQstLogList` (1 func, `src/kyoshin/CQstLogList.cpp`)

- **Summary:** `sinit_80229378` fails because `sQuestLogEntries` is declared `extern` (UNDEF vs retail `.bss`) and `__construct_array` is missing `extern "C"` linkage.
- **Proposed edits:**
  - `src/kyoshin/CQstLogList.cpp`: Define `sQuestLogEntries` locally in `.bss` instead of `extern`, and wrap `__construct_array` declaration in `extern "C"` so it does not double-mangle to `__construct_array__FPvPviii`.
- **Functions & Evidence:**
  - `sinit_80229378` (99.38%, 32B, hex=False): see identical_plan.json

### `main/kyoshin/cf/CfGameManager` (16 funcs, `src/kyoshin/cf/CfGameManager.cpp`)

- **Summary:** 16 functions in `CfGameManager.cpp` fail solely because TU-owned globals are declared `extern` (UNDEF vs `.sdata`/`.sbss`/`.rodata`/`.bss`), missing `= -1` initializers (`.sbss` vs `.sdata`), or declared as non-const `float` (`.sbss`) instead of `0.0f`/`1.0f` literals (`.sdata2`).
- **Collateral:** Also likely unblocks `func_80081A40` (99.75%) and `loadFieldPartyState` (99.99%) in `CfGameManager.cpp`.
- **Proposed edits:**
  - `src/kyoshin/cf/CfGameManager.cpp`: Fix local data definitions in `CfGameManager.cpp`: (1) replace uninitialized non-const `float lbl_eu_80666498`/`lbl_eu_8066649C` (`.sbss`) with float literals `0.0f`/`1.0f` (`.sdata2`); (2) initialize `gmActivePadChannel = -1` and `gmTransitionIndex = -1` so they emit in `.sdata` instead of `.sbss`; (3) define `gmTransitionCounter`, `gmInitArg`, `gmEventQueue`, `lbl_eu_804FB824`, `lbl_eu_80666508`, `lbl_eu_80666538`, `lbl_eu_806664A0`, `lbl_eu_80666564` locally instead of `extern`.
- **Functions & Evidence:**
  - `resetGameFlags__Q22cf13CfGameManagerFv` (99.17%, 72B, hex=True): see identical_plan.json
  - `prepareTextBuffer__Q22cf13CfGameManagerFv` (99.46%, 112B, hex=True): see identical_plan.json
  - `fadeOutGameEffects__Q22cf13CfGameManagerFv` (99.29%, 56B, hex=False): see identical_plan.json
  - `isFieldDataReady__Q22cf13CfGameManagerFv` (99.81%, 104B, hex=True): see identical_plan.json
  - `setPresentationFlag__Q22cf13CfGameManagerFv` (99.63%, 108B, hex=True): see identical_plan.json
  - `resetPlayerEffectsA__Q22cf13CfGameManagerFv` (99.85%, 132B, hex=True): see identical_plan.json
  - `resetPlayerEffectsB__Q22cf13CfGameManagerFv` (99.85%, 260B, hex=True): see identical_plan.json
  - `triggerPlayerEffects__Q22cf13CfGameManagerFv` (99.78%, 272B, hex=True): see identical_plan.json
  - `handleFieldTransition__Q22cf13CfGameManagerFv` (99.91%, 212B, hex=True): see identical_plan.json
  - `resetBattlePresentation__Q22cf13CfGameManagerFv` (99.97%, 720B, hex=True): see identical_plan.json
  - `setInputMaskByAmount__Q22cf13CfGameManagerFv` (99.91%, 216B, hex=True): see identical_plan.json
  - `setPad__Q22cf13CfGameManagerFv` (99.92%, 500B, hex=True): see identical_plan.json
  - `getCurrentPad__Q22cf13CfGameManagerFv` (99.74%, 76B, hex=True): see identical_plan.json
  - `getCurrentPadChannel__Q22cf13CfGameManagerFv` (97.50%, 8B, hex=True): see identical_plan.json
  - `setCurrentPadPtr__Q22cf13CfGameManagerFPC4CPadUl` (99.50%, 40B, hex=True): see identical_plan.json
  - `CfObject_getHeightDiff__Q22cf8CfObjectCFv` (97.50%, 8B, hex=True): see identical_plan.json

### `main/kyoshin/cf/CfHikariItemManager` (1 func, `src/kyoshin/cf/CfHikariItemManager.cpp`)

- **Summary:** Retail `lbl_eu_8053AE90` lives in `.data` (0x8053AE90, size 0x10) whereas decomp emits it in `.bss`.
- **Proposed edits:**
  - `src/kyoshin/cf/CfHikariItemManager.cpp`: Initialize `lbl_eu_8053AE90` (vtable/data object) in `.data` instead of uninitialized `.bss` (or let class vtable emit naturally).
- **Functions & Evidence:**
  - `__ct__Q22cf19CfHikariItemManagerFv` (99.90%, 408B, hex=True): see identical_plan.json

### `main/kyoshin/cf/CfResReloadImpl` (1 func, `src/kyoshin/cf/CfResReloadImpl.cpp`)

- **Summary:** Decomp defines `lbl_eu_806676C8` as non-const `float` in `.sbss` instead of retail `0.0f` literal in `.sdata2`.
- **Proposed edits:**
  - `src/kyoshin/cf/CfResReloadImpl.cpp`: Replace non-const `float lbl_eu_806676C8;` (`.sbss`) with literal `0.0f` (`.sdata2`).
- **Functions & Evidence:**
  - `clearReloadGlobals__Fv` (99.50%, 40B, hex=True): see identical_plan.json

### `main/kyoshin/cf/object/CfObjectEff` (3 funcs, `src/kyoshin/cf/object/CfObjectEff.cpp`)

- **Summary:** Retail `CfObjectEff.o` defines `__vt__Q22cf11CfObjectEff` locally (`.data`) and references `__vt__Q22cf8CfObject` as UNDEF (owned by `CfObjectModel.cpp`), whereas decomp has the ownership inverted.
- **Proposed edits:**
  - `src/kyoshin/cf/object/CfObjectEff.cpp`: Remove `extern` hack for `lbl_eu_80528870` (`__vt__Q22cf11CfObjectEff`) and generate the class vtable naturally; move `CfObject::~CfObject()` definition out of `CfObjectEff.cpp` (or declare non-inline extern) so `__vt__Q22cf8CfObject` is owned by `CfObjectModel.cpp` (UNDEF in `CfObjectEff.o`, matching retail).
- **Functions & Evidence:**
  - `__ct__Q22cf11CfObjectEffFv` (99.87%, 304B, hex=True): see identical_plan.json
  - `__dt__Q22cf8CfObjectFv` (99.62%, 104B, hex=True): see identical_plan.json
  - `__dt__Q22cf11CfObjectEffFv` (99.74%, 152B, hex=True): see identical_plan.json

### `main/kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN` (3 funcs, `src/kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.cpp`)

- **Summary:** 3 functions in `CVS_THREAD_BATTLE_MAIN.cpp` fail because state structs are marked `const` (emitting in `.rodata` instead of retail `.data`) and `lbl_eu_8053AA7C` is declared `extern`.
- **Proposed edits:**
  - `src/kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.cpp`: Remove `const` from `bmRefreshBaseState`, `bmRefreshRemapState`, `bmDispatchUpdateState` so they emit in `.data` instead of `.rodata`, and define `lbl_eu_8053AA7C` locally in `.data` instead of `extern`.
- **Functions & Evidence:**
  - `create__22CVS_THREAD_BATTLE_MAINFi` (99.88%, 344B, hex=True): see identical_plan.json
  - `refreshBase__22CVS_THREAD_BATTLE_MAINFv` (99.86%, 288B, hex=True): see identical_plan.json
  - `refreshRemap__22CVS_THREAD_BATTLE_MAINFv` (99.87%, 316B, hex=True): see identical_plan.json

### `main/kyoshin/code_8025FB10` (2 funcs, `src/kyoshin/code_8025FB10.cpp`)

- **Summary:** 2 functions in `code_8025FB10.cpp` fail because `textStateMessageIndex` is missing `= -1` (`.sbss` vs `.sdata`) and 3 TU-owned globals are declared `extern`.
- **Proposed edits:**
  - `src/kyoshin/code_8025FB10.cpp`: Initialize `textStateMessageIndex = -1` (so it emits in `.sdata` instead of `.sbss`) and define `textStateFontLayer`, `textStateTagProcessor`, `textStateTextBuffer` locally in `.sbss`/`.bss` instead of `extern`.
- **Functions & Evidence:**
  - `TextState_Init__FPUc` (99.81%, 108B, hex=True): see identical_plan.json
  - `TextState_Reset__Fi` (99.29%, 28B, hex=True): see identical_plan.json

### `main/nw4r/src/g3d/g3d_state` (1 func, `libs/nw4r/src/g3d/g3d_state.cpp`)

- **Summary:** `GetViewNrmMtxPtr` fails because TU-owned `.bss` arrays are declared `extern` (UNDEF vs retail `.bss`) and `CalcViewNrmMtx` definedness differs.
- **Proposed edits:**
  - `libs/nw4r/src/g3d/g3d_state.cpp`: Define `sViewMtxPtrs`/`sViewNrmMtx` locally in `.bss` (matching `nw4r::g3d::G3DState`) instead of `extern`, and remove duplicate local `CalcViewNrmMtx` definition if retail calls external symbol (or check `g3d_state` split).
- **Functions & Evidence:**
  - `GetViewNrmMtxPtr__Q34nw4r3g3d8G3DStateFUl` (99.85%, 136B, hex=True): see identical_plan.json

## `duplicate_local_def` (5 functions, est. +5 ✓)

**Cause:** Duplicate local definition in wrong TU (should be `extern`)  
**Mechanical:** No (source edit) | **Validated:** unvalidated

### `main/kyoshin/CUIBattleManager` (1 func, `src/kyoshin/CUIBattleManager.cpp`)

- **Summary:** Decomp defines `__ptmf_null` locally in `.bss/12` instead of referencing `Runtime/ptmf.c`'s UNDEF symbol.
- **Proposed edits:**
  - `src/kyoshin/CUIBattleManager.cpp`: Change local `u32 __ptmf_null[3];` to `extern` (owned by `Runtime/ptmf.c`).
- **Functions & Evidence:**
  - `Init__16CUIBattleManagerFv` (99.78%, 180B, hex=True): see identical_plan.json

### `main/kyoshin/CUICfManager` (3 funcs, `src/kyoshin/CUICfManager.cpp`)

- **Summary:** Decomp defines `gmGameFlags` and `gmPauseFlags` locally in `CUICfManager.cpp` (`.sbss/4`), whereas retail references them as UNDEF from `CfGameManager.cpp`.
- **Proposed edits:**
  - `src/kyoshin/CUICfManager.cpp`: Change local definitions `u32 gmGameFlags;` and `u32 gmPauseFlags;` to `extern u32 gmGameFlags; extern u32 gmPauseFlags;` (owned by `CfGameManager.cpp`).
- **Functions & Evidence:**
  - `CUICfManager_queueMoveBaseMenu` (99.94%, 344B, hex=True): see identical_plan.json
  - `CUICfManager_queueEventMenu` (99.93%, 288B, hex=True): see identical_plan.json
  - `CUICfManager_queuePauseMenu__Fv` (99.92%, 236B, hex=True): see identical_plan.json

### `main/kyoshin/action/CActParamData` (1 func, `src/kyoshin/action/CActParamData.cpp`)

- **Summary:** Decomp defines `getAnimTick` locally in `.text`, whereas retail `CActParamData.o` references `getAnimTick` as UNDEF from `CActParamAnim.cpp`.
- **Proposed edits:**
  - `src/kyoshin/action/CActParamData.cpp`: Remove duplicate local `getAnimTick` definition in `CActParamData.cpp` and declare it `extern` (owned by `CActParamAnim.cpp`).
- **Functions & Evidence:**
  - `flushParamPair__FPvUl` (99.93%, 272B, hex=True): see identical_plan.json

## `extern_linkage_or_name_mismatch` (34 functions, est. +35 ✓)

**Cause:** Caller `extern` linkage/double-mangling/wrong-callee-name mismatch (incl. 1 coordinated rename)  
**Mechanical:** No (source edit) | **Validated:** unvalidated

### `main/kyoshin/CKizunaTalkList` (1 func, `src/kyoshin/CKizunaTalkList.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/CKizunaTalkList.cpp`: Match `deleteRegion` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `teardownTalkList__15CKizunaTalkListFv` (99.88%, 172B, hex=True): see identical_plan.json

### `main/kyoshin/CTagProcessor` (1 func, `src/kyoshin/CTagProcessor.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/CTagProcessor.cpp`: Match `MenuStateSet6405A` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `v14__Q227@unnamed@CTagProcessor_cpp@16CTagCodeQstStartFPUsPCwP8TagParam` (99.58%, 48B, hex=True): see identical_plan.json

### `main/kyoshin/CTaskGameEff` (1 func, `src/kyoshin/CTaskGameEff.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/CTaskGameEff.cpp`: Match `EffSys_StepSchedules` linkage to retail/defining TU (`extern "C"` vs C++ mangled).
- **Functions & Evidence:**
  - `cbRenderBefore__12CTaskGameEffFv` (98.33%, 12B, hex=True): see identical_plan.json

### `main/kyoshin/CUIBattleManager` (1 func, `src/kyoshin/CUIBattleManager.cpp`)

- **Summary:** Double-mangled `extern` declaration: an already-mangled C++ symbol name was declared outside `extern "C"`, causing MWCC to append a second `__F...` suffix.
- **Proposed edits:**
  - `src/kyoshin/CUIBattleManager.cpp`: Wrap `__dt__16CUIBattleManagerFv` in `extern "C"` (or call `delete`/C++ dtor) instead of double-mangling to `__dt__16CUIBattleManagerFv__FPv`.
- **Functions & Evidence:**
  - `UIBattleDelete__FPv` (97.50%, 8B, hex=False): see identical_plan.json

### `main/kyoshin/CUIWindowManager` (2 funcs, `src/kyoshin/CUIWindowManager.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/CUIWindowManager.cpp`: Match `eveTalkWinCreateRegister` C/C++ linkage to defining TU & `symbols.txt`.
  - `src/kyoshin/CUIWindowManager.cpp`: Match `SysWinLog_Create` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `UIWin_CreateEveTalkWin` (99.93%, 276B, hex=True): see identical_plan.json
  - `UIWin_CreateExtraWin__Fv` (99.91%, 216B, hex=True): see identical_plan.json

### `main/kyoshin/cf/CBattleManager` (3 funcs, `src/kyoshin/cf/CBattleManager.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cf/CBattleManager.cpp`: Match `refreshBattleActors` C/C++ linkage to defining TU & `symbols.txt`.
  - `src/kyoshin/cf/CBattleManager.cpp`: Match `CBattleMan_HandleMoveType45` callee (`spawnPcEffect`/helper) C/C++ linkage to defining TU & `symbols.txt`.
  - `src/kyoshin/cf/CBattleManager.cpp`: Match `spawnPcEffect` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `dispatchBattleAI__FPvPvPvPv` (99.98%, 1024B, hex=False): see identical_plan.json
  - `CBattleMan_HandleMoveType45__FPvP17BattleObjAccessorPvP21BattleMoveObjAccessor` (99.88%, 160B, hex=True): see identical_plan.json
  - `CBattleMan_SetTimers__Q22cf14CBattleManagerFffUl` (98.75%, 16B, hex=True): see identical_plan.json

### `main/kyoshin/cf/CTaskGameCf` (1 func, `src/kyoshin/cf/CTaskGameCf.cpp`)

- **Summary:** Wrong global variable in source: `CTaskGameCf::reqExit` references `gmGameFlags` instead of retail `gmPauseFlags` (both `.sbss`, 4 bytes apart).
- **Proposed edits:**
  - `src/kyoshin/cf/CTaskGameCf.cpp`: Change `gmGameFlags` -> `gmPauseFlags` in `CTaskGameCf::reqExit` (retail references `gmPauseFlags` at 0x80663d7c, whereas decomp references `gmGameFlags` at 0x80663d78).
- **Functions & Evidence:**
  - `reqExit__Q22cf11CTaskGameCfFv` (99.38%, 64B, hex=False): see identical_plan.json

### `main/kyoshin/cf/CfCamEvent` (1 func, `src/kyoshin/cf/CfCamEvent.cpp`)

- **Summary:** Double-mangled `extern` declaration: an already-mangled C++ symbol name was declared outside `extern "C"`, causing MWCC to append a second `__F...` suffix.
- **Proposed edits:**
  - `src/kyoshin/cf/CfCamEvent.cpp`: Declare `getActiveCameraObject` and `cleanupMapEffects` with proper C++ class signatures (or `extern "C"`) instead of double-mangling (`...__Fv`).
- **Functions & Evidence:**
  - `__ct__8006B310` (99.82%, 220B, hex=False): see identical_plan.json

### `main/kyoshin/cf/CfGimmickLock` (1 func, `src/kyoshin/cf/CfGimmickLock.cpp`)

- **Summary:** Caller invokes ad-hoc C name `__ct__cf_CfGimmick` instead of retail C++ constructor `__ct__Q22cf9CfGimmickFv`.
- **Proposed edits:**
  - `src/kyoshin/cf/CfGimmickLock.cpp`: Call `cf::CfGimmick::CfGimmick()` (producing `__ct__Q22cf9CfGimmickFv`) instead of ad-hoc `extern "C" __ct__cf_CfGimmick`.
- **Functions & Evidence:**
  - `__ct__cf_CfGimmickLock` (99.96%, 548B, hex=False): see identical_plan.json

### `main/kyoshin/cf/CfRes` (3 funcs, `src/kyoshin/cf/CfRes.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cf/CfRes.cpp`: Match `CfRes_updateHighGrid` C/C++ linkage to defining TU & `symbols.txt`.
  - `src/kyoshin/cf/CfRes.cpp`: Match `CfRes_updateHighGridFiltered` C/C++ linkage to defining TU & `symbols.txt`.
  - `src/kyoshin/cf/CfRes.cpp`: Call `CDeviceFile::getFileSize(const char*)` via header declaration (or `extern "C"`) instead of double-mangling to `getFileSize__11CDeviceFileFPCc__FPvi`.
- **Functions & Evidence:**
  - `CfRes_callFunc_67E78` (99.50%, 40B, hex=True): see identical_plan.json
  - `CfRes_callFunc_67F10` (99.50%, 40B, hex=True): see identical_plan.json
  - `CfRes_getDeviceFileSize` (99.58%, 48B, hex=False): see identical_plan.json

### `main/kyoshin/cf/CtrlEnemy` (2 funcs, `src/kyoshin/cf/CtrlEnemy.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cf/CtrlEnemy.cpp`: Wrap `__ct__800FB044` in `extern "C"` (avoid `__ct__800FB044__FPvfPvi`) and match `getObjectIdAt` C/C++ linkage to defining TU.
  - `src/kyoshin/cf/CtrlEnemy.cpp`: Match `moveBaseRoute` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `CtrlEnemy_UnkFunc_80088620__FPQ22cf9CtrlEnemy` (99.91%, 452B, hex=False): see identical_plan.json
  - `CtrlEnemy_delegateTo80089E88__FPUc` (97.50%, 8B, hex=True): see identical_plan.json

### `main/kyoshin/cf/CtrlPc` (1 func, `src/kyoshin/cf/CtrlPc.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cf/CtrlPc.cpp`: Match `moveBaseRoute` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `CtrlPad_Delegate89E88__FPQ22cf6CtrlPcPv` (97.50%, 8B, hex=True): see identical_plan.json

### `main/kyoshin/cf/chain/CChain` (1 func, `src/kyoshin/cf/chain/CChain.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cf/chain/CChain.cpp`: Match `Chain_FindOrCreateActor` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `CChain_chkActorList` (97.50%, 8B, hex=True): see identical_plan.json

### `main/kyoshin/cf/object/CfObjectColl` (1 func, `src/kyoshin/cf/object/CfObjectColl.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cf/object/CfObjectColl.cpp`: Match `CtrlRemote_SetSharedBit` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `CollObjSetResIdReady__FPv` (98.75%, 16B, hex=True): see identical_plan.json

### `main/kyoshin/cf/object/CfObjectMove` (1 func, `src/kyoshin/cf/object/CfObjectMove.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cf/object/CfObjectMove.cpp`: Match `CtrlNpcStoreTargetActivate` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `CfObjectMove_advanceNpcTarget__Q22cf12CfObjectMoveFPCQ22ml5CVec3` (99.00%, 20B, hex=True): see identical_plan.json

### `main/kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN` (1 func, `src/kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.cpp`: Match `BmVoice_FindGated` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `BmVoice_Play12C__FP12CVoiceHandle` (99.79%, 96B, hex=True): see identical_plan.json

### `main/kyoshin/cfsys/CfObjectImplWalker` (1 func, `src/kyoshin/cfsys/CfObjectImplWalker.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/cfsys/CfObjectImplWalker.cpp`: Match `ObjPc_InitLink_5998` C/C++ linkage to defining TU & `symbols.txt`, and replace `extern` `lbl_eu_80666B84` with literal `0.0f`.
- **Functions & Evidence:**
  - `Walker_ResetBattleHook__FPQ22cf18CfObjectImplWalker` (99.83%, 116B, hex=True): see identical_plan.json

### `main/kyoshin/makecrystal/CMakeCrystalWin` (1 func, `src/kyoshin/makecrystal/CMakeCrystalWin.cpp`)

- **Summary:** Double-mangled `extern` declaration: an already-mangled C++ symbol name was declared outside `extern "C"`, causing MWCC to append a second `__F...` suffix.
- **Proposed edits:**
  - `src/kyoshin/makecrystal/CMakeCrystalWin.cpp`: Call `CMakeCrystalWin::cbRenderBefore(CScn*)` via C++ method declaration (or `extern "C"`) instead of double-mangling to `cbRenderBefore__15CMakeCrystalWinFP4CScn__FPv`.
- **Functions & Evidence:**
  - `mkCrystalRenderBeforeThunk__FPv` (97.50%, 8B, hex=False): see identical_plan.json

### `main/kyoshin/menu/CMenuArtsSelect` (4 funcs, `src/kyoshin/menu/CMenuArtsSelect.cpp`)

- **Summary:** Wrong callee name (`setEffectEnabled__FUl` vs retail `playUISound__FUl`), C/C++ linkage mismatch on slot helpers, and `extern` on TU-owned `lbl_eu_80663F20`.
- **Proposed edits:**
  - `src/kyoshin/menu/CMenuArtsSelect.cpp`: Fix 3 issues in `CMenuArtsSelect_ResetSlotAnims`: (1) replace `setEffectEnabled__FUl` with `playUISound__FUl`; (2) fix C/C++ linkage on `isSlotAvailable`/`checkSlotUsable`; (3) define `lbl_eu_80663F20` locally in `.sbss` instead of `extern`.
  - `src/kyoshin/menu/CMenuArtsSelect.cpp`: Wrap `__dt__15CMenuArtsSelectFv` in `extern "C"` (or call `CMenuArtsSelect::~CMenuArtsSelect()` via C++ declaration) instead of double-mangling to `__dt__15CMenuArtsSelectFv__FPv`.
  - `src/kyoshin/menu/CMenuArtsSelect.cpp`: Wrap `__dt__15CMenuArtsSelectFv` in `extern "C"` (or call C++ dtor) instead of double-mangling to `__dt__15CMenuArtsSelectFv__FPv`.
- **Functions & Evidence:**
  - `CMenuArtsSelect_ResetSlotAnims` (99.87%, 152B, hex=False): see identical_plan.json
  - `CMenuArtsSelect_DtorThunk58` (97.50%, 8B, hex=False): see identical_plan.json
  - `CMenuArtsSelect_workEventDtor` (97.50%, 8B, hex=False): see identical_plan.json
  - `CMenuArtsSelect_scnRenderDtor` (97.50%, 8B, hex=False): see identical_plan.json

### `main/kyoshin/menu/CMenuItem` (1 func, `src/kyoshin/menu/CMenuItem.cpp`)

- **Summary:** C vs C++ linkage mismatch on caller `extern` declaration: the defining TU already matches `symbols.txt`, so updating the caller's declaration fixes the relocation name.
- **Proposed edits:**
  - `src/kyoshin/menu/CMenuItem.cpp`: Match `ArtsInfo_SetReadyFlag` C/C++ linkage to defining TU & `symbols.txt`.
- **Functions & Evidence:**
  - `Move__9CMenuItemFv` (99.95%, 432B, hex=True): see identical_plan.json

### `main/kyoshin/menu/CMenuKizunagram` (1 func, `src/kyoshin/menu/CMenuKizunagram.cpp`)

- **Summary:** Caller invokes ad-hoc C name `__ct__CPcKizunagram` instead of retail C++ constructor `__ct__13CPcKizunagramFv`.
- **Proposed edits:**
  - `src/kyoshin/menu/CMenuKizunagram.cpp`: Construct `CPcKizunagram` via its real C++ constructor (`__ct__13CPcKizunagramFv`) instead of ad-hoc `extern "C" __ct__CPcKizunagram`.
- **Functions & Evidence:**
  - `__ct__15CMenuKizunagramFP8CProcessi` (99.92%, 236B, hex=False): see identical_plan.json

### `main/kyoshin/menu/CMenuMapSelect` (1 func, `src/kyoshin/menu/CMenuMapSelect.cpp`)

- **Summary:** Caller invokes ad-hoc helper names `ItemEx_CopyBgTex`/`ItemEx_CopyTitle` instead of retail `operator=` / `BgTex_Acquire_3C14`.
- **Proposed edits:**
  - `src/kyoshin/menu/CMenuMapSelect.cpp`: Call `ml::FixStr<...>::operator=` (`__as__...`) and `CBgTex::BgTex_Acquire_3C14` instead of ad-hoc `ItemEx_CopyBgTex`/`ItemEx_CopyTitle`.
- **Functions & Evidence:**
  - `Init__14CMenuMapSelectFv` (99.80%, 304B, hex=False): see identical_plan.json

### `main/kyoshin/menu/CMenuTutorialList` (1 func, `src/kyoshin/menu/CMenuTutorialList.cpp`)

- **Summary:** Callee `CBgTex::BgTex_Acquire_3C14()` is mangled in `CBgTex.cpp` and `CMenuTutorialList.cpp`, while `symbols.txt` and 8 other menu callers still use unmangled `BgTex_Acquire_3C14`. Renaming in `symbols.txt` alone regresses those 8 matched units; must be an atomic coordinated update.
- **Collateral:** Also helps `CMenuMapSelect::Init` (which has a separate wrong-name issue too) and aligns `CBgTex.cpp`.
- **Proposed edits:**
  - `config/us/symbols.txt`: Atomically rename `BgTex_Acquire_3C14` -> `BgTex_Acquire_3C14__6CBgTexFv` across `config/{us,eu,jp}/symbols.txt` (via `rename_syms.py`) ONLY together with updating the 8 `extern "C"` menu callers (`CMenuQuestLog`, `CMenuItemExchange`, `CMenuMakeCrystal`, `CMenuCollepedia`, `CMenuPlayAward`, `CMenuKizunaTalkList`, `CMenuOption`, `CMenuSkipTimer`) so none regress.
- **Functions & Evidence:**
  - `Init__17CMenuTutorialListFv` (99.97%, 764B, hex=True): see identical_plan.json

### `main/monolib/src/device/CDeviceFile` (1 func, `libs/monolib/src/device/CDeviceFile.cpp`)

- **Summary:** Caller invokes ad-hoc C names `__ct__CDeviceFileDvd`/`__ct__CDeviceFileCri` instead of retail C++ constructors.
- **Proposed edits:**
  - `libs/monolib/src/device/CDeviceFile.cpp`: Call real C++ constructors `CDeviceFileDvd::CDeviceFileDvd()` / `CDeviceFileCri::CDeviceFileCri()` instead of ad-hoc `extern "C" __ct__CDeviceFileDvd` / `__ct__CDeviceFileCri`.
- **Functions & Evidence:**
  - `wkStandbyLogin__11CDeviceFileFv` (99.80%, 204B, hex=False): see identical_plan.json

### `main/monolib/src/scn/CScnRootNw4r` (1 func, `libs/monolib/src/scn/CScnRootNw4r.cpp`)

- **Summary:** Double-mangled `extern` declaration: an already-mangled C++ symbol name was declared outside `extern "C"`, causing MWCC to append a second `__F...` suffix.
- **Proposed edits:**
  - `libs/monolib/src/scn/CScnRootNw4r.cpp`: Call `CGXCache::getViewRectGX()` via C++ method declaration (or `extern "C"`) instead of double-mangling to `getViewRectGX__8CGXCacheFv__FP8CGXCache`.
- **Functions & Evidence:**
  - `ApplyCamera__12CScnRootNw4rFP13CScnCamLayout` (99.92%, 248B, hex=False): see identical_plan.json

## `wrong_float_literal_value` (6 functions, est. +6 ✓)

**Cause:** Wrong float literal value in source (semantic bug caught by `data_value`)  
**Mechanical:** No (source edit) | **Validated:** unvalidated

### `main/kyoshin/cf/CBattleManager` (1 func, `src/kyoshin/cf/CBattleManager.cpp`)

- **Summary:** Semantic float bug: `CBattleMan_ApplyStatusRate` multiplies by `0.001f` instead of retail `0.01f` (`0x3c23d70a`), plus uses `extern` for `0.0f`.
- **Proposed edits:**
  - `src/kyoshin/cf/CBattleManager.cpp`: In `CBattleMan_ApplyStatusRate`, change `0.001f` (`0x3a83126f`) -> `0.01f` (`0x3c23d70a`), and replace `extern` `lbl_eu_80666DDC` with literal `0.0f`.
- **Functions & Evidence:**
  - `CBattleMan_ApplyStatusRate__FPUcPv` (99.79%, 776B, hex=False): see identical_plan.json

### `main/kyoshin/cf/CfGimmickEne` (1 func, `src/kyoshin/cf/CfGimmickEne.cpp`)

- **Summary:** Semantic float bug: `gimmickEneSetupGXState` passes `-1.0f`/`1.0f` instead of retail `-100.0f`/`100.0f`.
- **Proposed edits:**
  - `src/kyoshin/cf/CfGimmickEne.cpp`: In `gimmickEneSetupGXState`, change `-1.0f` / `1.0f` (`0xbf800000`/`0x3f800000`) -> `-100.0f` / `100.0f` (`0xc2c80000`/`0x42c80000`).
- **Functions & Evidence:**
  - `gimmickEneSetupGXState` (99.57%, 552B, hex=False): see identical_plan.json

### `main/nw4r/src/snd/snd_BiquadFilterPreset` (3 funcs, `libs/nw4r/src/snd/snd_BiquadFilterPreset.cpp`)

- **Summary:** Semantic float bug: `GetCoef` uses `1.0f` instead of retail `2.0f` (`0x40000000`), plus `Bpf1024`/`Bpf2048` `coefTable` sizes are 0x3A4 vs 0x3A2 in `symbols.txt`.
- **Proposed edits:**
  - `libs/nw4r/src/snd/snd_BiquadFilterPreset.cpp`: In `BiquadFilterBpf512/1024/2048::GetCoef`, change `1.0f - freq` -> `2.0f - freq` (decomp emits `0x3f800000` = 1.0f vs retail `0x40000000` = 2.0f).
  - `config/us/symbols.txt`: Fix `coefTable__Q44nw4r3snd6detail19BiquadFilterBpf1024` and `...Bpf2048` `size:0x3A4` -> `size:0x3A2` (handled by `fix_identical_residuals.py --category sym_size`).
  - `config/eu/symbols.txt`: Fix `coefTable__...Bpf1024` and `...Bpf2048` `size:0x3A4` -> `size:0x3A2`.
- **Functions & Evidence:**
  - `GetCoef__Q44nw4r3snd6detail18BiquadFilterBpf512CFifPQ44nw4r3snd20BiquadFilterCallback10BiquadCoef` (99.86%, 148B, hex=True): see identical_plan.json
  - `GetCoef__Q44nw4r3snd6detail19BiquadFilterBpf1024CFifPQ44nw4r3snd20BiquadFilterCallback10BiquadCoef` (99.86%, 148B, hex=True): see identical_plan.json
  - `GetCoef__Q44nw4r3snd6detail19BiquadFilterBpf2048CFifPQ44nw4r3snd20BiquadFilterCallback10BiquadCoef` (99.86%, 148B, hex=True): see identical_plan.json

### `main/nw4r/src/snd/snd_MmlParser` (1 func, `libs/nw4r/src/snd/snd_MmlParser.cpp`)

- **Summary:** Semantic float bug: `CommandProc` divides by `32.0f` (`0x3d000000`) instead of retail `64.0f` (`0x3c800000`), plus `lbl_eu_806634E0` has `size:0x8` vs `size:0x1` in `symbols.txt`.
- **Proposed edits:**
  - `libs/nw4r/src/snd/snd_MmlParser.cpp`: In `MmlParser::CommandProc`, change `arg1 / 32.0f` (`0x3d000000` = 1/32) -> `arg1 / 64.0f` (`0x3c800000` = 1/64).
  - `config/us/symbols.txt`: Fix `lbl_eu_806634E0 = .sdata:0x806634E0;` `size:0x8` -> `size:0x1 data:string` (handled by `fix_identical_residuals.py --category sym_size`).
  - `config/eu/symbols.txt`: Fix `lbl_eu_806634E0` `size:0x8` -> `size:0x1 data:string`.
- **Functions & Evidence:**
  - `CommandProc__Q44nw4r3snd6detail9MmlParserCFPQ44nw4r3snd6detail11MmlSeqTrackUlll` (99.99%, 2324B, hex=False): see identical_plan.json

## `weak_string_dedup_and_header_name` (5 functions, est. +0 ✓)

**Cause:** Weak `@STRING@` dedup + `nw4r::math` header `__FILE__` mismatch (raw objdiff scoring artefact)  
**Mechanical:** No (source edit) | **Validated:** unvalidated

### `main/monolib/src/math/CCamUtil` (1 func, `libs/monolib/src/math/CCamUtil.cpp`)

- **Summary:** Two-part issue: (1) `nw4r::math` inline assert macros emit `"math_arithmetic.h"`/`"math_triangular.h"` (18B) instead of retail `"arithmetic.h"`/`"triangular.h"` (13B); (2) retail `mwld` weak-deduplicated `@STRING@*` to another TU, leaving an UNDEF vs local weak `.data` scoring artefact in raw `.o` objdiff.
- **Collateral:** Fixing `__FILE__` + `@STRING@*` makes all 5 pass `hexdiff` (linked-view), but raw `objdiff-cli` still flags UNDEF vs local weak `.data` (scoring artefact).
- **Proposed edits:**
  - `libs/nw4r/include/nw4r/math/`: Match retail `__FILE__` string (`"arithmetic.h"`/`"triangular.h"` instead of `"math_arithmetic.h"`/`"math_triangular.h"`, 13B vs 18B) in `nw4r::math` inline assert macros.
  - `config/us/symbols.txt`: Note: even after fixing header filenames and renaming `lbl_eu_*` -> `@STRING@*`, raw `.o` objdiff still scores UNDEF (retail weak-deduped into `CActParamAnim`/`CtrlAct`) vs local weak `.data` as <100% (scoring artefact; hexdiff passes via `linked_view`).
- **Functions & Evidence:**
  - `getXYZ2ZXY__Q22ml8CCamUtilFRQ22ml5CVec3RCQ22ml5CVec3` (99.88%, 640B, hex=False): see identical_plan.json

### `main/monolib/src/math/CMat34` (4 funcs, `libs/monolib/src/math/CMat34.cpp`)

- **Summary:** Two-part issue: (1) `nw4r::math` inline assert macros emit `"math_arithmetic.h"`/`"math_triangular.h"` (18B) instead of retail `"arithmetic.h"`/`"triangular.h"` (13B); (2) retail `mwld` weak-deduplicated `@STRING@*` to another TU, leaving an UNDEF vs local weak `.data` scoring artefact in raw `.o` objdiff.
- **Collateral:** Fixing `__FILE__` + `@STRING@*` makes all 5 pass `hexdiff` (linked-view), but raw `objdiff-cli` still flags UNDEF vs local weak `.data` (scoring artefact).
- **Proposed edits:**
  - `libs/nw4r/include/nw4r/math/`: Match retail `__FILE__` string (`"arithmetic.h"`/`"triangular.h"` instead of `"math_arithmetic.h"`/`"math_triangular.h"`, 13B vs 18B) in `nw4r::math` inline assert macros. Also fix `lbl_eu_8066A250` `size:0x8` -> `size:0x4` in `config/{us,eu}/symbols.txt`.
  - `config/us/symbols.txt`: Note: even after fixing header filenames and renaming `lbl_eu_*` -> `@STRING@*`, raw `.o` objdiff still scores UNDEF (retail weak-deduped into `CActParamAnim`/`CtrlAct`) vs local weak `.data` as <100% (scoring artefact; hexdiff passes via `linked_view`).
- **Functions & Evidence:**
  - `getRotAxis__Q22ml6CMat34CFRQ22ml5CVec3Pf` (99.64%, 1120B, hex=False): see identical_plan.json
  - `getRotXYZ__Q22ml6CMat34CFRQ22ml5CVec3` (99.61%, 620B, hex=False): see identical_plan.json
  - `getRotZXY__Q22ml6CMat34CFRQ22ml5CVec3` (99.61%, 620B, hex=False): see identical_plan.json
  - `getRotZYX__Q22ml6CMat34CFRQ22ml5CVec3` (99.62%, 624B, hex=False): see identical_plan.json

## `ps_asm_sda21_limitation` (1 functions, est. +0 ✓)

**Cause:** §17.6 PS-backend inline-asm `@sda21` limitation (scoring artefact)  
**Mechanical:** No (source edit) | **Validated:** unvalidated

### `main/nw4r/src/math/math_types` (1 func, `libs/nw4r/src/math/math_types.cpp`)

- **Summary:** §17.6 PS-backend inline-asm limitation: `R_PPC_ADDR16_LO` on `extern` `lbl_eu_80669E50` vs retail `R_PPC_EMB_SDA21` on `.sdata2/8` `{65536.0f, 65536.0f}`.
- **Proposed edits:**
  - `libs/nw4r/include/nw4r/math/detail/math_types_ps.inl`: Scoring artefact / §17.6 PS inline-asm limitation: MWCC 3.0a5.2 inline asm lacks `@sda21` syntax for externs, so `MTX34RotXYZFIdx` uses `li r0, lbl_eu_80669E50@l` (`R_PPC_ADDR16_LO` UNDEF) vs retail `R_PPC_EMB_SDA21` (`.sdata2/8`, `{65536.0f, 65536.0f}`). Test a TU-local `static const f32[2]` in `.sdata2` or accept as §17.6 limitation.
- **Functions & Evidence:**
  - `MTX34RotXYZFIdx__Q24nw4r4mathFPQ34nw4r4math5MTX34fff` (99.94%, 352B, hex=False): see identical_plan.json

