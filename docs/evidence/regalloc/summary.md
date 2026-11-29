# Xenoblade Wii/1.1 Register-Allocator Explanation Summary

Generated from `/Users/ahmed/projects/xenoblade/docs/evidence/residuals/regalloc_rules.tsv` (371 functions across 194 units).
Total runtime: **63.3s** (capture: 0.0s, analysis: 62.3s).

## 1. Coverage & Top-Level Classification

| Metric | Count |
|---|---:|
| Total TSV functions | 371 |
| Wii/1.1 functions targeted | 317 (168 units) |
| Skipped (non-Wii/1.1 units) | 54 (26 units) |
| Captured successfully | 310 |
| Exact `coloring_model` select replay | 300 / 300 |
| Exact `coloring_model` simplify+select replay | 300 / 300 |

### Class Counts (among Wii/1.1 functions)

| Class | Sub-class | Count |
|---|---|---:|
| **(a) Order-reachable** | `order_reachable` | **177** |
| **(b) Unreachable by order** | `unreachable_by_order` | **95** |
| **(c) Other / failure / non-coloring** | total `(c)` | **45** |
| | `ambiguous_web_mapping` | 15 |
| | `search_limit_exceeded` | 13 |
| | `r1_commutative_only` | 10 |
| | `capture_failed` | 7 |

### Breakdown by TSV Rule (Wii/1.1 functions)

| TSV Rule | (a) Order-reachable | (b) Unreachable | (c) Other/Fail | Total |
|---|---:|---:|---:|---:|
| `R1_operand_order` | 0 | 0 | 10 | 10 |
| `R2_saved_pair_birth_order` | 39 | 2 | 5 | 46 |
| `R3_saved_band_rotation` | 20 | 6 | 4 | 30 |
| `R4a_r0_base_exclusion` | 20 | 22 | 6 | 48 |
| `R4b_volatile_eval_order` | 63 | 22 | 3 | 88 |
| `R5_fpr_eval_order` | 16 | 22 | 11 | 49 |
| `R6_mixed_pool_liveness` | 16 | 12 | 5 | 33 |
| `X_not_pure_regalloc` | 3 | 9 | 1 | 13 |

## 2. Source-Level Patterns for (a) Order-Reachable Functions

| Pattern | Count | Automation Fit | Notes |
|---|---:|---|---|
| `saved_band_rotation_with_temp_obj` | 31 | per-function agent | Multi-web saved rotation with @-temp objects; needs inline/ctor recovery |
| `volatile_compiler_temp_obj_order` | 28 | per-function agent | Volatile @-temp objects from inlines/struct temps; needs inline/expression boundary adjustment |
| `volatile_r0_base_vs_nonbase` | 26 | per-function agent | Depends on base-register exclusion and CSE constant first-use; needs semantic check |
| `high_degree_simplify_survivor` | 20 | per-function agent | Driven by degree >= K pressure rather than birth order; needs liveness/pressure edit |
| `volatile_named_locals_order` | 13 | semi-mechanical | Two volatile named locals inverted; reorder first definition/init and verify with hexdiff |
| `fpr_volatile_eval_order` | 13 | semi-mechanical | Commutative FP operand/subexpression order swap; mechanical when algebraically safe |
| `volatile_eval_order_temp_vs_temp` | 10 | semi-mechanical | Commutative/independent LHS<->RHS or arg eval swap; often mechanical when side-effect-free |
| `saved_inline_or_new_temp_obj_vs_local` | 10 | per-function agent | Requires recovering the original inline/ctor/`new` temporary boundary |
| `volatile_local_vs_temp_order` | 8 | per-function agent | Local vs expression temp birth order; needs side-effect check |
| `saved_loop_var_vs_hoisted_const_or_temp` | 7 | per-function agent | Depends on loop induction form (pointer vs index) and constant hoisting |
| `saved_band_rotation` | 5 | per-function agent | Multi-web saved rotation (3+ locals/inlines); needs holistic function restructuring |
| `saved_call_result_vs_local_or_temp` | 3 | per-function agent | Requires reordering around call/inline boundary without changing side effects |
| `saved_named_locals_birth_order` | 1 | semi-mechanical | Declaration/first-init swap of two named locals; converter can propose swap and verify with hexdiff |
| `saved_param_copy_vs_local_or_temp` | 1 | per-function agent | Usually stems from inline callee boundary or parameter-staging structure |
| `fpr_saved_birth_order` | 1 | semi-mechanical | Saved FPR local or hoisted float constant init-order swap |

## 3. Interference-Graph Obstructions for (b) Unreachable Functions

| Obstruction Kind | Count | Meaning |
|---|---:|---|
| `missing_volatile_blocker_edge` | 36 | Target web lacks interference with lower volatile reg(s); load/eval order must change so lower volatile is live across it |
| `direct_virtual_edge_conflict` | 27 | Two target webs interfere with each other yet retail assigns them the same color (live-range split/shrink) |
| `direct_physical_edge_conflict` | 17 | Target web directly interferes with its retail physical reg (e.g. r0 base conflict or live param/return overlap) |
| `fixed_graph_order_exhausted` | 11 | Static checks pass, but exhaustive/pruned search proves 0 permutations reach retail on fixed graph (temp lifetime/edge change) |
| `precolored_or_coalesced_reg_diff` | 4 | Diff lies on a precolored ABI or coalesced register absent from simplify_order |

## 4. Top 10 Actionable Examples (Order-Reachable)

### 1. `ScnRes_CopyEntryMid` (`main/monolib/src/scn/code_804BD8E8`, 44 B, `R4b_volatile_eval_order`)
- **Pattern:** `volatile_local_vs_temp_order` (min inversions: `1`, method: `exact_volatile_component_decoupled`)
- **Required inversion(s):** `v34 (mid0, r5->r4)` before `v38 (ir_temp, [add r4, r4, r0], r4->r5)`
- **Suggested source change:** Reorder subexpression / local-use evaluation so v34 (mid0, r5->r4) is minted after v38 (ir_temp, [add r4, r4, r0], r4->r5).

### 2. `func_802B371C__FPC18CfHikariItemRecord` (`main/kyoshin/cf/CfHikariItemManager`, 52 B, `R4b_volatile_eval_order`)
- **Pattern:** `volatile_local_vs_temp_order` (min inversions: `1`, method: `exact_volatile_component_decoupled`)
- **Required inversion(s):** `v33 (dst, r7->r6)` before `v35 (const_temp, [li r6, 0], r6->r7)`
- **Suggested source change:** Reorder subexpression / local-use evaluation so v33 (dst, r7->r6) is minted after v35 (const_temp, [li r6, 0], r6->r7).

### 3. `CPartsChange_FindActorById` (`main/kyoshin/cf/CPartsChange`, 84 B, `R4b_volatile_eval_order`)
- **Pattern:** `volatile_named_locals_order` (min inversions: `1`, method: `exact_volatile_component_decoupled`)
- **Required inversion(s):** `v35 (p, r7->r6)` before `v36 (result, r6->r7)`
- **Suggested source change:** Reorder first definition/initialization so v35 (p, r7->r6) is minted after v36 (result, r6->r7).

### 4. `__dt__801C189C` (`main/kyoshin/cf/CfSoundMan`, 88 B, `R6_mixed_pool_liveness`)
- **Pattern:** `saved_param_copy_vs_local_or_temp` (min inversions: `1`, method: `exact_inverse_coloring`)
- **Required inversion(s):** `v32 (_this, r30->r31)` before `v33 (flags, r31)`
- **Suggested source change:** Param copy v32 (_this, r30->r31) is inverted against v33 (flags, r31); ensure v32 (_this, r30->r31) is first defined/materialized after v33 (flags, r31) (check inline wrapper or parameter-to-local staging).

### 5. `updateBattleHelpState` (`main/kyoshin/cf/CHelpManager`, 104 B, `R4b_volatile_eval_order`)
- **Pattern:** `volatile_compiler_temp_obj_order` (min inversions: `1`, method: `exact_volatile_component_decoupled`)
- **Required inversion(s):** `v35 (@8230, r4->r3)` before `v37 (@8228, r3->r4)`
- **Suggested source change:** Adjust inline/temporary evaluation order so v35 (@8230, r4->r3) is minted after v37 (@8228, r3->r4).

### 6. `VecMath_CircleOverlapXZ` (`main/kyoshin/code_800A3B24`, 116 B, `R4b_volatile_eval_order`)
- **Pattern:** `volatile_compiler_temp_obj_order` (min inversions: `1`, method: `exact_inverse_coloring`)
- **Required inversion(s):** `v34 (@11690, r6->r5)` before `v35 (@11681, r5->r6)`
- **Suggested source change:** Adjust inline/temporary evaluation order so v34 (@11690, r6->r5) is minted after v35 (@11681, r5->r6).

### 7. `create__12CWorkControlFP11CWorkThread` (`main/monolib/src/work/CWorkControl`, 116 B, `R2_saved_pair_birth_order`)
- **Pattern:** `saved_inline_or_new_temp_obj_vs_local` (min inversions: `1`, method: `exact_inverse_coloring`)
- **Required inversion(s):** `v33 (name, r30->r31)` before `v34 (@1990, r31->r30)`
- **Suggested source change:** v34 (@1990, r31->r30) is a compiler-synthesized @-object (`new`/inline/return temp) inverted against v33 (name, r30->r31); recover the original inline/ctor/temporary shape so v33 (name, r30->r31) is minted after v34 (@1990, r31->r30).

### 8. `initialize__9CWorkRootFv` (`main/monolib/src/work/CWorkRoot`, 184 B, `R2_saved_pair_birth_order`)
- **Pattern:** `saved_inline_or_new_temp_obj_vs_local` (min inversions: `1`, method: `exact_saved_cohort_decoupled`)
- **Required inversion(s):** `v32 (pName, r30->r31)` before `v33 (@10268, r31->r30)`
- **Suggested source change:** v33 (@10268, r31->r30) is a compiler-synthesized @-object (`new`/inline/return temp) inverted against v32 (pName, r30->r31); recover the original inline/ctor/temporary shape so v32 (pName, r30->r31) is minted after v33 (@10268, r31->r30).

### 9. `clpOpenComplete` (`main/kyoshin/CCollepedia`, 200 B, `R2_saved_pair_birth_order`)
- **Pattern:** `saved_call_result_vs_local_or_temp` (min inversions: `1`, method: `exact_saved_cohort_decoupled`)
- **Required inversion(s):** `v33 (handle, r30->r31)` before `v40 (ir_temp, [addi r31, r31, 0 [@stringBase0]], r31->r30)`
- **Suggested source change:** Reorder initialization or inline boundary around the call so v33 (handle, r30->r31) is defined after v40 (ir_temp, [addi r31, r31, 0 [@stringBase0]], r31->r30).

### 10. `clpEnterDetail` (`main/kyoshin/CCollepedia`, 216 B, `R2_saved_pair_birth_order`)
- **Pattern:** `saved_call_result_vs_local_or_temp` (min inversions: `1`, method: `exact_saved_cohort_decoupled`)
- **Required inversion(s):** `v33 (handle, r30->r31)` before `v43 (ir_temp, [addi r31, r31, 0 [@stringBase0]], r31->r30)`
- **Suggested source change:** Reorder initialization or inline boundary around the call so v33 (handle, r30->r31) is defined after v43 (ir_temp, [addi r31, r31, 0 [@stringBase0]], r31->r30).

## 5. Skipped Units (Non-Wii/1.1)

| Skip Reason | Units | Functions | Example Units |
|---|---:|---:|---|
| `compiler=GC/3.0a5.2` | 21 | 42 | `main/CriWare/src/sofdec/mwply/mwsfdsst`, `main/RVL_SDK/src/revolution/bte/bta/dm/bta_dm_act`, `main/RVL_SDK/src/revolution/bte/bta/dm/bta_dm_pm`, `main/RVL_SDK/src/revolution/bte/stack/btm/btm_acl` (+17 more) |
| `compiler=GC/3.0a3.4` | 2 | 6 | `main/RVL_SDK/src/revolution/bte/stack/btm/btm_inq`, `main/RVL_SDK/src/revolution/bte/stack/sdp/sdp_db` |
| `compiler=Wii/1.0a` | 3 | 6 | `main/RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_arcResourceAccessor`, `main/RVL_SDK/src/revolution/kpad/KPAD`, `main/RVL_SDK/src/revolution/wpad/WPAD` |
