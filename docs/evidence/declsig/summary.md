# Declaration Signature Census & Fix Plan

- **Region:** `us`
- **Function families with disagreements:** 3,027
  - Safe (all edits mechanical): **458**
  - Partial (mix of safe + review edits): **318**
  - Needs review (no safe edits): **2,251**
- **Proposed edits:** 4,906 total (**1,427** safe across 240 files / 138 units; **3,479** needs review)
- **Retail ASM symbols analyzed for return-type evidence:** 43

## Disagreement Kinds

| Disagreement Kind | Function Families |
|---|---:|
| `param_types` | 1,245 |
| `return_type` | 1,232 |
| `param_count` | 1,129 |
| `missing_header_decl` | 926 |
| `const_ref_ptr` | 49 |
| `static_vs_member` | 46 |
| `redundant_dead_decl` | 23 |

## Proposed Edits by Action

| Action | Total | Safe / Mechanical | Needs Review |
|---|---:|---:|---:|
| `add_header_decl` | 129 | 31 | 98 |
| `adjust_local_decl` | 2,558 | 931 | 1,627 |
| `delete_redundant_decl` | 381 | 288 | 93 |
| `fix_header_decl` | 1,838 | 177 | 1,661 |

## Projected Unblock Tags (Function Families)

| Downstream Guard | Total Families | Safe/Partial Families |
|---|---:|---:|
| `census_fixes:sigs` | 349 | 70 |
| `unextern_c:decl_sig_mismatch` | 1,436 | 258 |
| `unpremangle:decl_only_file` | 65 | 64 |
| `unpremangle:no_header_decl` | 129 | 31 |
| `unpremangle:return_type_mismatch` | 437 | 201 |
| `unpremangle:signature_mismatch` | 843 | 320 |

## Top Review Reasons (Why Edits Were Flagged Instead of Auto-Applied)

| Review Reason | Count |
|---|---:|
| `caller_arg_type_mismatch` | 1,240 |
| `caller_arg_count_mismatch` | 605 |
| `type_not_visible` | 498 |
| `placeholder_mangling_vs_def` | 456 |
| `incompatible_return_type` | 249 |
| `caller_scalar_width_mismatch` | 209 |
| `mixed_extern_c_and_cpp_linkage` | 208 |
| `caller_uses_return_of_void` | 204 |
| `no_canonical_header_for_free_func` | 200 |
| `scalar_return_width_or_bool_change` | 144 |
| `typed_func_ptr_addr_of` | 144 |
| `incompatible_pointer_return` | 139 |
| `preprocessor_in_block` | 96 |
| `virtual_override_risk` | 90 |
| `third_party_or_middleware` | 87 |
| `co_included_extern_c_header_unfixed` | 84 |
| `type_header_not_includable` | 75 |
| `type_header_hub_conflict` | 56 |
| `static_vs_member_abi_change` | 46 |
| `unknown_static_vs_member` | 24 |

## Sample Safe Mechanical Edits

| Function | Action | File:Line | Kinds |
|---|---|---|---|
| `AddToGlobalArray__10CExceptionFP10IException` | `delete_redundant_decl` | `libs/monolib/include/monolib/device/CDeviceFileCri.hpp:91` | `redundant_decl` |
| `CObjectParam_UnkVirtualFunc4__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectModel.cpp:1044` | `param_count` |
| `CObjectParam_UnkVirtualFunc4__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectMove.cpp:2267` | `param_count` |
| `CObjectParam_getParamPtr__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectModel.cpp:1108` | `param_count, return_type` |
| `CObjectParam_getParamPtr__Q22cf12CfObjectMoveFv` | `adjust_local_decl` | `src/kyoshin/cf/CfResTboxImpl.cpp:21` | `param_count, return_type` |
| `CObjectParam_getParamPtr__Q22cf12CfObjectMoveFv` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectMove.cpp:2265` | `param_count, return_type` |
| `CObjectParam_getSelfObjectId__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/CfResTboxImpl.cpp:22` | `param_count, return_type` |
| `CObjectParam_getSelfObjectId__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectModel.cpp:1045` | `param_count, return_type` |
| `CObjectParam_getSelfObjectId__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectMove.cpp:2268` | `param_count, return_type` |
| `CObjectParam_hasObjectName__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/CfResTboxImpl.cpp:23` | `param_count, return_type` |
| `CObjectParam_hasObjectName__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectModel.cpp:1043` | `param_count, return_type` |
| `CObjectParam_hasObjectName__Q22cf12CObjectParamFv` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectMove.cpp:2266` | `param_count, return_type` |
| `CObjectParam_setObjectName__Q22cf12CObjectParamFPCc` | `adjust_local_decl` | `src/kyoshin/cf/CfResTboxImpl.cpp:20` | `param_count` |
| `CObjectParam_setObjectName__Q22cf12CObjectParamFPCc` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectModel.cpp:1041` | `param_count` |
| `CObjectParam_setObjectName__Q22cf12CObjectParamFPCc` | `adjust_local_decl` | `src/kyoshin/cf/object/CfObjectMove.cpp:2264` | `param_count` |

## Measured Downstream Unblock (All 1,427 Safe Edits Applied to Scratch Copy)

### `tools/coop/unpremangle.py` (exact dry-run diff on scratch copy)

| Metric / Guard | Baseline | After Safe Plan | Delta |
|---|---:|---:|---:|
| Total premangled hits | 7,303 | 7,210 | -93 (dead decls retired) |
| Convertible `(file, sym)` entries | 27 | 45 | +18 |
| Convertible hits | 69 | 109 | +40 |
| `return_type_mismatch` (all entries / primary hits) | 1,179 / 1,556 | 499 / 710 | -680 / -846 |
| `signature_mismatch` (all entries / primary hits) | 787 / 856 | 559 / 707 | -228 / -149 |
| `decl_only_file` (all entries / primary hits) | 921 / 712 | 839 / 627 | -82 / -85 |
| `no_header_decl` (all entries / primary hits) | 955 / 400 | 901 / 362 | -54 / -38 |

> Note: Clearing `return_type_mismatch` and `signature_mismatch` on non-static vtable slot declarations also exposes their secondary `address_of_nonstatic_member` guard (primary hits 387 -> 1,341), leaving genuine PTMF entries clearly separated from signature debt.

### `tools/coop/unextern_c.py` (exact dry-run diff on scratch copy)

| Metric / Guard | Baseline | After Safe Plan | Delta |
|---|---:|---:|---:|
| Convertible functions | 577 | 680 | +103 |
| Convertible `monolib` functions | 0 | 18 | +18 |
| `extern "C"` decls retired | 662 | 801 | +139 |
| Units with convertible defs | 21 | 62 | +41 |
| `decl_sig_mismatch` (all / primary) | 1,405 / 1,166 | 1,286 / 1,061 | -119 / -105 |

### `tools/coop/census_fixes.py sigs`

- Resolved 7 pre-existing arity-drift entries (`CfObject_isMoveActiveNow__Q22cf12CfObjectMoveFv`, `MoveImplPushEventId`, `MoveImplRepositionEffect`, `__ptmf_scall`, `cacheScissor`, `cfCam_copyCamState`, `wkStandbyExceptionRetry__11CWorkThreadFUl`).

## Scratch Compile Validation (`mwcceppc.exe` via exact `build.ninja` flags)

Compiled patched copies against `build/us/src/.../*.o` baselines using `tools/coop/lib/objread.py` (`.text` SHA-256 comparison):

| Unit | Safe Edits Applied | `.text` Size | `.text` SHA-256 (before == after) | Result |
|---|---:|---:|---|---|
| `main/monolib/src/core/CException` | 7 (`delete_redundant_decl`) | 3,688 B | `e95be780f32e2f2a` | **PASS (identical)** |
| `main/monolib/src/device/CDeviceVI` | 75 (67 `adjust_local_decl`, 8 `delete_redundant_decl`) | 4,728 B | `d5fd8114cf460697` | **PASS (identical)** |
| `main/kyoshin/makecrystal/CMCEffStart` | 31 (30 `adjust_local_decl`, 1 `delete_redundant_decl`) | 9,592 B | `376d6d3a61d693e1` | **PASS (identical)** |
| `main/kyoshin/cf/CActParamAnimGame` | 16 (`adjust_local_decl`) | 24,072 B | `60f72e3f8cbe45ba` | **PASS (identical)** |
| `main/kyoshin/cf/CSuddenCommu` | 4 (2 `adjust_local_decl`, 2 `delete_redundant_decl`, +1 `#include`) | 10,480 B | `643c8feaab795cec` | **PASS (identical)** |
| `main/kyoshin/cf/CfGimmickObject` *(with co-updated headers)* | 7 (`fix_header_decl`) | 6,780 B | `828dce61db5c7527` | **PASS (identical)** |
| `main/kyoshin/cf/object/CfObjectMap` *(includer on full scratch)* | header includer check | 3,420 B | `83bb015402350ac9` | **PASS (identical)** |

- **Zero `.text` drift** across every unit that compiled cleanly (7/7 byte-identical).
- Units where `delete_redundant_decl` inserted a new `#include` of a header carrying *unrelated* conflicting `extern "C"` declarations (e.g. `CBattleManager`, `CMdlDynamics`, `CfObjectImplPc`, `CModelDispMakeCrystal`) failed fast with MWCC `10197` (`illegal function overloading`) and are automatically rolled back per unit by `--apply`.
