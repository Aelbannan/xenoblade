// CModelDispEquip - Equipment display model
// High-level C/C++ reconstruction

// Inline-empty ~IWorkEvent: the derived dtor elides the base call (retail shape).
#define IWORK_EVENT_INLINE_DTOR
#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#include "monolib/work/CEventFile.hpp"


#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/object/CfObjectMoveHelpers.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
// Forward decls: state-dispatch callees defined later in this TU.
void ModelDispEquip_BuildDisplay(CModelDispEquip*);
extern "C" void ModelDispEquip_StepFadeOut(CModelDispEquip*);
void ModelDispEquip_StepIdleBuildOrTick(CModelDispEquip*);
void ModelDispEquip_StepFadeIn(CModelDispEquip*);
extern "C" void ModelDispEquip_StartFadeOut(CModelDispEquip*);
void ModelDispEquip_ClearFileSlot(FileSlot* ptr);
// (memberized: ModelDispEquip_LoadModelArc -> CModelDispEquip::LoadModelArc; declaration moved into class CModelDispEquip)
extern "C" void ModelDispEquip_SetActParamParent(CActParamAnim* anim, u32 val);
void ModelDispEquip_TeardownHolder(CModelDispEquip*, CActParamHolder*);
void ModelDispEquip_StoreFloat4(float* dest, float a, float b, float c, float d);

// ============================================================
// us-80201254 | __ct__CModelDispEquip (constructor)
// ============================================================
CModelDispEquip::CModelDispEquip(u32 somePtr, s32 equipSlot)
    : somePtr(somePtr) {
    // No equip alias: retail keeps only equip(r31), holder and the equipSlot
    // param in the saved pool (r31/r29/r28) - an extra live value shifts
    // _savegpr_27 vs _savegpr_28.
    weaponId = 0;
    this->equipSlot = equipSlot;
    state = 0;
    alpha = 1.0f;
    alphaTimer = 0.0f;
    state20 = 1;
    state21 = 1;
    FileSlot* slot = &this->fileSlots[0];
    do {
        ModelDispEquip_ClearFileSlot(slot);
        slot++;
    } while (slot < &this->fileSlots[9]);
    modelFileHandle = 0;
    modelData = 0;
    // Scalar clears stay this-> based (retail stores via equip+offset); the
    // array clears below re-derive the holder base for their indexed walks.
    this->actParamHolder.field_0x00 = 0;
    this->actParamHolder.field_0x04 = 0;
    this->actParamHolder.field_0x08 = 0;
    this->actParamHolder.unk_55C = 0;
    this->actParamHolder.timer = 0;
    this->actParamHolder.currentModelPtr = 0;
    CActParamHolder* tail = &this->actParamHolder;
    // Single up-counting index doubles as the address scale (retail
    // clrlslwi r0,r6,24,2) with a rolled mtctr/bdnz loop body.
    for (u8 i = 0; i < 2; i++) {
        tail->animModelPtrs[i] = 0;
        tail->animPtrs[i] = 0;
    }
    for (u8 i = 0; i < 8; i++) {
        tail->equipPtrs[i] = 0;
    }
    // Retail re-inits a stack temp per slot and copies it field-by-field
    // (lwz/stw x2 + lbz/stb), not as one struct assignment.
    FileSlot tmp;
    for (u8 j = 0; j < 9; j++) {
        ModelDispEquip_ClearFileSlot(&tmp);
        this->fileSlots[j].handle = tmp.handle;
        this->fileSlots[j].data = tmp.data;
        this->fileSlots[j].flag = tmp.flag;
    }
}

// ============================================================
// us-802013cc | ModelDispEquip_ClearFileSlot
// ============================================================
void ModelDispEquip_ClearFileSlot(FileSlot* ptr) {
    ptr->handle = 0;
    ptr->data = 0;
    ptr->flag = 0;
}

// ============================================================
// us-802013e0 | CActParamHolder::~CActParamHolder
// ============================================================
// Empty body: the compiler destroys actParams[] (__destroy_arr) and then
// actParam, then frees the holder when the delete flag is set.
CActParamHolder::~CActParamHolder() {}

// ============================================================
// us-8020144c | __dt__15CModelDispEquipFv
// ============================================================
// NOTE: retail prologue is `stmw r30` (shape a, -O4,s unit).
CModelDispEquip::~CModelDispEquip() {}

// ============================================================
// us-802014a0 | ModelDispEquip_SyncScalePose
// ============================================================
// Snap scale1/scale2 to the sinit-built global vectors (bit-copied as words,
// retail lwzu/lwz -> stw), then sync pose+scales. Pointer-walk locals trigger
// MWCC's lwzu base fold (MWCC_CASES btm_sco_init note).
extern "C" void ModelDispEquip_SyncScalePose(CModelDispEquip* equip) {
    struct V3 {
        u32 w[3];
    };
    *(V3*)equip->scale1 = *(const V3*)equipScaleBaseA;
    *(V3*)equip->scale2 = *(const V3*)equipScaleBaseB;
    ScnCamPointAt(Scn_FindCamItem(reinterpret_cast<void*>(equip->somePtr), -1), 0.0f, equip->scale1, equip->scale2);
}

// ============================================================
// us-8020151c | ModelDispEquip_StepStateDispatch
// ============================================================
extern "C" void ModelDispEquip_StepStateDispatch(CModelDispEquip* equip) {
    switch (equip->state) {
    case 0:
        if (equip->state21 != 0)
            return;
        ((void (*)(CModelDispEquip*))ModelDispEquip_BuildDisplay)(equip);
        break;
    case 1:
        ModelDispEquip_StepFadeOut(equip);
        break;
    case 2:
        ((void (*)(CModelDispEquip*))ModelDispEquip_StepIdleBuildOrTick)(equip);
        break;
    case 3:
        ModelDispEquip_StepFadeIn(equip);
        break;
    }
}

// ============================================================
// us-80201564 | ModelDispEquip_ResetDisplay
// ============================================================
// Reset the equip display: drain the 9 slot + model file jobs, free loaded
// slot buffers and the model arc buffer, then mark the state-21 flag.
extern "C" void ModelDispEquip_ResetDisplay(CModelDispEquip* equip) {
    CDeviceVI::waitForDrawDone();
    for (u8 i = 0; i < 9; i++) {
        closeFileHandle(&equip->fileSlots[i].handle);
    }
    ModelDispEquip_TeardownHolder(equip, &equip->actParamHolder);
    for (u8 i = 0; i < 9; i++) {
        FileSlot* slot = &equip->fileSlots[i];
        if (slot->flag != 0) {
            slot->data = 0;
            slot->flag = 0;
        } else if (slot->data != 0) {
            mtl::MemManager::deallocate(slot->data);
            slot->data = 0;
        }
    }
    closeFileHandle(&equip->modelFileHandle);
    u8* md = equip->modelData;
    if (md != NULL) {
        EffSched_LookupB(gEffectSystem, md);
        u8* md2 = equip->modelData;
        if (md2 != NULL) {
            mtl::MemManager::deallocate(md2);
            equip->modelData = NULL;
        }
    }
    equip->state21 = 1;
}

// ============================================================
// us-8020164c | ModelDispEquip_GetState20 (getState20)
// ============================================================
extern "C" u8 ModelDispEquip_GetState20(CModelDispEquip* equip) {
    return equip->state20;
}

// ============================================================
// us-80201654 | ModelDispEquip_GetState21 (getState21)
// ============================================================
extern "C" u8 ModelDispEquip_GetState21(CModelDispEquip* equip) {
    return equip->state21;
}

// ============================================================
// us-8020165c | ModelDispEquip_StartFadeOut (setState14)
// ============================================================
extern "C" void ModelDispEquip_StartFadeOut(CModelDispEquip* equip) {
    if (equip->state != 0) return;
    equip->state = 1;
    equip->state20 = 0;
}

// ============================================================
// us-8020167c | ModelDispEquip_StartFadeIn (setState14_3)
// ============================================================
extern "C" void ModelDispEquip_StartFadeIn(CModelDispEquip* equip) {
    equip->state = 3;
    equip->state20 = 0;
}

// ============================================================
// us-80201690 | ModelDispEquip_GetEquipSlot
// ============================================================
extern "C" u32 ModelDispEquip_GetEquipSlot(CModelDispEquip* equip) {
    return (u32)(u8)equip->equipSlot;
}

// ============================================================
// us-8020169c | ModelDispEquip_StepFadeOut
// ============================================================
// Fade the display out (state 1 step): advance the alpha timer and, once it
// passes the threshold, step alpha down toward 1.0 (clamped, with the state
// flipped to 2), push the new alpha into the act-param object, and write the
// quad color (1, 1, 1, 1-alpha) into both animation-model slots.
void ModelDispEquip_StepFadeOut(CModelDispEquip* equip) {
    equip->alphaTimer += 1.0f;
    if (equip->alphaTimer >= 5.0f) {
        equip->alpha -= 0.2f;
        if (equip->alpha < 0.0f) {
            equip->alpha = 0.0f;
            equip->state = 2;
            equip->state20 = 1;
        }
        CActParamHolder* holder = &equip->actParamHolder;
        CScnItemModel* obj = reinterpret_cast<CScnItemModel*>(holder->field_0x00);
        if (obj != 0) {
            obj->vfunc48(equip->alpha);
        }
        struct V4 {
            u32 w[4];
        };
        u32 tmp[4];
        ModelDispEquip_StoreFloat4(reinterpret_cast<float*>(tmp), 1.0f, 1.0f,
                      1.0f, 1.0f - equip->alpha);
        // Word-copy gives retail's paired load/store schedule.
        // p declared before the loop index so MWCC's low-to-high scratch
        // coloring lands it in r4 with the index in r5 (retail allocation).
        CModelDispAnimColor* p;
        for (u8 i = 0; i < 2; i++) {
            p = (CModelDispAnimColor*)holder->animPtrs[i];
            if (p != 0)
                *(V4*)&p->field_0x40 = *(const V4*)tmp;
        }
    }
}

// ============================================================
// us-802017a4 | ModelDispEquip_StoreFloat4 (storeFloats)
// ============================================================
void ModelDispEquip_StoreFloat4(float* dest, float a, float b, float c, float d) {
    dest[0] = a;
    dest[1] = b;
    dest[2] = c;
    dest[3] = d;
}

// ============================================================
// us-802017cc | ModelDispEquip_StepFadeIn
// ============================================================
// Fade the equip display in (state 3 step): bump alpha toward the clamp,
// poke the act-param object with the new alpha, then write the quad color
// (clamp, clamp, clamp, clamp - alpha) into both animation-model slots.
void ModelDispEquip_StepFadeIn(CModelDispEquip* equip) {
    equip->alpha += 0.2f;
    if (equip->alpha > 1.0f) {
        equip->alpha = 1.0f;
        equip->state = 0;
        equip->state20 = 1;
    }
    CActParamHolder* holder = &equip->actParamHolder;
    CScnItemModel* obj = reinterpret_cast<CScnItemModel*>(holder->field_0x00);
    if (obj != 0) {
        obj->vfunc48(equip->alpha);
    }
    u32 tmp[4];
    ModelDispEquip_StoreFloat4((float*)tmp, 1.0f, 1.0f, 1.0f,
                  1.0f - equip->alpha);
    // Word-copy gives retail's paired load/store schedule.
    // p declared before the loop index for retail scratch coloring (r4/r5).
    struct V4 { u32 w[4]; };
    CModelDispAnimColor* p;
    for (u8 i = 0; i < 2; i++) {
        p = (CModelDispAnimColor*)holder->animPtrs[i];
        if (p != 0)
            *(V4*)&p->field_0x40 = *(const V4*)tmp;
    }
}

// ============================================================
// us-802018b4 | ModelDispEquip_TeardownHolder
// ============================================================
// Tear down the equip display: stop the effect slots and anim-model slots,
// release the loaded models/records, and drain the file slots.
// Register-shape notes (vs retail): the loop indices are u8 (clrlslwi/clrlwi
// address math), the effect-parent arg is `equip ? equip+8 : equip` (cmplwi/mr/
// beq/addi shape), and the anim-slot pointers are re-read from memory after
// the stop call instead of being cached.
void ModelDispEquip_TeardownHolder(CModelDispEquip* equip, CActParamHolder* holder) {
    CDeviceVI::waitForDrawDone();
    if (holder->field_0x00 == 0)
        return;
    for (u8 i = 0; i < 2; i++) {
        CSchedule* e = reinterpret_cast<CSchedule*>(holder->animPtrs[i]);
        if (e != 0) {
            // Retail shape: cmplwi/mr-default/beq/addi - an if-update, not a
            // ternary (ternary reorders the mr past the branch).
            CScheduleChild* parent = reinterpret_cast<CScheduleChild*>(equip);
            if (equip != 0)
                parent = reinterpret_cast<CScheduleChild*>(reinterpret_cast<u8*>(equip) + 8);
            schedDetachChildSlot(e, parent);
            schedClearFlag15Update(reinterpret_cast<CSchedule*>(holder->animPtrs[i]));
            holder->animPtrs[i] = 0;
        }
        CScnItemModel* m = reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[i]);
        if (m != 0) {
            if (equip->equipSlot >= 3) {
                reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC8(m);
                releaseAnimObj(&holder->actParams[i], holder->unk_55C);
            }
            reinterpret_cast<CActParamAnim*>(&holder->actParams[i])->initAnimState();
        }
    }
    Scn_IsAnimActiveOrNull((CScnItemModel*)holder->unk_55C);
    holder->unk_55C = 0;
    for (u8 i = 0; i < 2; i++) {
        CModelDispObj* m = reinterpret_cast<CModelDispObj*>(holder->animModelPtrs[i]);
        if (m != 0) {
            Scn_IsAnimActiveOrNull((CScnItemModel*)m);
            holder->animModelPtrs[i] = 0;
        }
    }
    releaseAnimObj(&holder->actParam, holder->field_0x04);
    releaseAnimObj(&holder->actParam, holder->field_0x08);
    reinterpret_cast<CActParamAnim*>(&holder->actParam)->initAnimState();
    Scn_IsAnimActiveOrNull((CScnItemModel*)holder->field_0x04);
    Scn_IsAnimActiveOrNull((CScnItemModel*)holder->field_0x08);
    Scn_IsAnimActiveOrNull((CScnItemModel*)holder->field_0x00);
    holder->field_0x00 = 0;
    // Direct member indexing: MWCC CSEs the &fileSlots[i] temp into the same
    // scratch color the earlier anim-slot walks used (retail r28).
    for (u8 i = 0; i < 9; i++) {
        if (equip->fileSlots[i].flag != 0) {
            equip->fileSlots[i].data = 0;
            equip->fileSlots[i].flag = 0;
        } else if (equip->fileSlots[i].data != 0) {
            mtl::MemManager::deallocate(equip->fileSlots[i].data);
            equip->fileSlots[i].data = 0;
        }
    }
    closeFileHandle(&equip->modelFileHandle);
    // Nested re-tests: each condition reloads modelData from memory.
    if (equip->modelData != 0) {
        EffSched_LookupB(gEffectSystem, equip->modelData);
        u8* md = equip->modelData;
        if (md != 0) {
            mtl::MemManager::deallocate(md);
            equip->modelData = 0;
        }
    }
}

// ============================================================
// us-80201ab4 | ModelDispEquip_BuildPartyModel
// ============================================================
// Build the equipment display: select the enum list for the current equip
// slot, verify the first actor (model id, move state, file load), then create
// the display model, wire the param slots + anim models, and start the idle
// animation.
// Retail allocation: 0x60 frame saving r26-r31 - exactly six values live
// across calls (equip/holder/actor/flag + two locals); keep helper temps
// scoped tightly and never hold more than six past a call boundary.
void ModelDispEquip_BuildPartyModel(CModelDispEquip* equip) {
    // Pointer-walk loads trigger the retail lwzu base fold (MWCC_CASES
    // btm_sco_init note); the scheduler hoists all three loads ahead of the
    // stores like retail.
    u32 src[3];
    CModelDispMca mca;
    f32 tmpB[3];
    f32 tmpA[3];
    u32* srcp = equipFilterTripleAlt;
    src[0] = *srcp++;
    src[1] = *srcp++;
    src[2] = *srcp++;
    CActParamHolder* holder = &equip->actParamHolder;
    CfEnumListHolder lh;
    startEnumObjects(((CModelDispEnumList*)lh.get()), src[equip->equipSlot], 0);
    if (((CModelDispEnumList*)lh.get())->field_620 >= 1) {
        CModelDispSlot* slot = getEntryAt(((CModelDispEnumList*)lh.get()), 0);
        cf::CfObjectMove* cfMove = slot->field_04;
        if (cfMove != 0) {
            CModelDispActor* actor = getCfObjectPc(cfMove);
            int ready = actor != 0;
            u32 m = 0;
            if (actor != 0) {
                m = actor->field_3F2C;
                if (m == 0) ready = 0;
                if (reinterpret_cast<cf::CfObject*>(&actor->move)->CfObject_isMoveActiveNow() == 0) ready = 0;
                if (equip->LoadModelArc(actor->field_3F28) == 0) ready = 0;
            }
            if (holder->field_0x00 == 0 && ready != 0) {
                // ---- build the display model (retail statement order) ----
                holder->currentModelPtr = (u32)actor;
                holder->field_0x00 = Scn_SetupAnim(equip->somePtr, m, -1, 1);
                reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfunc64(0);
                holder->equipPtrs[1] =
((u32)reinterpret_cast<cf::CfObject*>(&actor->move)->CfObject_getSlotBits(1) >> 10) & 0x3FF;
                s16 be = CfObjectMove_getSubB0FieldA(reinterpret_cast<cf::CfObjectMove*>(&actor->move));
                CModelDispParamSlot* param = CfRes_getPcGridEntry(be, 0);
                // u8 index: retail emits clrlwi/mulli address math + cmplwi/ble
                for (u8 idx = 2; idx <= 5; idx++) {
if (reinterpret_cast<cf::CfObject*>(&actor->move)->CfObject_getSlotBits(idx) != 0) {
                        cf::IResInfo* obj = param[idx].field_2C;
                        simAttachModel(reinterpret_cast<CScnItemModel*>(holder->field_0x00),
                                      reinterpret_cast<CModelDispNameParam*>(obj->getResourceBase((ResInfoEntry*)&param[idx], actor->field_3F28)));
                        holder->equipPtrs[idx] =
((u32)reinterpret_cast<cf::CfObject*>(&actor->move)->CfObject_getSlotBits(idx) >> 10) & 0x3FF;
                    }
                }
                holder->field_0x04 = initMcaFile(equip->somePtr, actor->field_3F30, &lbl_eu_80507FF8[0]);
                holder->field_0x08 = initMcaFile(equip->somePtr,
                    reinterpret_cast<u32>(reinterpret_cast<cf::CfObjectModel*>(&actor->move)->CfObjectModel_getAnimState()), &lbl_eu_80507FF8[4]);
                reinterpret_cast<CActParamAnim*>(&holder->actParam)->initAnimState();
                attachAnimObj(&holder->actParam, reinterpret_cast<CScnItemModel*>(holder->field_0x00),
                              holder->field_0x08, reinterpret_cast<u32>(reinterpret_cast<cf::CfObjectModel*>(&actor->move)->CfObjectModel_getAnimState()));
                pushAnimNode(&holder->actParam, holder->field_0x04, actor->field_3F30);
                holder->actParam.field0C &= ~0x100;
                setAnimSubPos((CActParamAnim*)&holder->actParam, (const CActParamAnimData3*)
                    (const f32*)writeVec3f(tmpB, 0.2f, 0.0f, 0.0f));
                holder->actParam.field0C |= 0x160;
                // Copy-then-adjust shape (retail cmpwi/mr/beq/addi): default
                // is equip itself, not null.
                u32 parentArg = reinterpret_cast<u32>(equip);
                if (equip != 0)
                    parentArg = reinterpret_cast<u32>(reinterpret_cast<u8*>(equip) + 4);
                ModelDispEquip_SetActParamParent(&holder->actParam, parentArg);
                writeVec3f(tmpA, 0.2f, 0.0f, 0.0f);
                // Word-copy gives retail's lwz/stw schedule (a float copy would
                // emit lfs/stfs).
                struct V3 {
                    u32 w[3];
                };
                *(V3*)&equip->colorR = *(const V3*)tmpA;
                equip->colorA = 0.0f;
                CModelDispParamSlot* mainSlot = CfRes_getArrayElem18Idx(be);
                if ((actor->field_3F08 & 0x1000) != 0) {
                    holder->animModelPtrs[0] = Scn_SetupAnimDefault(equip->somePtr,
                        reinterpret_cast<CModelDispNameParam*>(mainSlot->field_2C->getResourceBase((ResInfoEntry*)mainSlot, 0)));
                    if (holder->animModelPtrs[0] != 0) {
                        reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC4(
                            reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[0]),
                            reinterpret_cast<const char*>(CfObjectMove_getBdatNameCol7(reinterpret_cast<cf::CfObjectMove*>(&actor->move), 0)), 0);
                    }
                }
                if ((actor->field_3F08 & 0x2000) != 0) {
                    holder->animModelPtrs[1] = Scn_SetupAnimDefault(equip->somePtr,
                        reinterpret_cast<CModelDispNameParam*>(mainSlot->field_2C->getResourceBase((ResInfoEntry*)mainSlot, 0)));
                    if (holder->animModelPtrs[1] != 0) {
                        reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC4(
                            reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[1]),
                            reinterpret_cast<const char*>(CfObjectMove_getBdatNameCol7(reinterpret_cast<cf::CfObjectMove*>(&actor->move), 1)), 0);
                    }
                }
                // Retail nests the actParam walk inside both 0x20000 and
                // getAnimFlags() so the two beqs skip the loop as well.
                if ((actor->field_3F08 & 0x20000) != 0) {
                    if (reinterpret_cast<cf::CfObjectModel*>(&actor->move)->CfObjectModel_getAnimFlags() != 0) {
                        __ct__CMcaFile(&mca, reinterpret_cast<cf::CfObjectModel*>(&actor->move)->CfObjectModel_getAnimFlags());
                        holder->unk_55C = (CModelDispObj*)Scn_InitGlobalA(equip->somePtr, mca.mDataAdj, &lbl_eu_80507FF8[8]);
                        for (u8 i = 0; i < 2; i++) {
                            CScnItemModel* am =
                                reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[i]);
                            if (am == 0 || holder->unk_55C == 0)
                                continue;
                            holder->actParams[i].field378 = i;
                            AnimGame_SetStateFlags((cf::CActParamAnimGame*)&holder->actParams[i]);
                            attachAnimObj(&holder->actParams[i], am, holder->unk_55C,
                                          reinterpret_cast<cf::CfObjectModel*>(&actor->move)->CfObjectModel_getAnimFlags());
                            startAnimSlot(reinterpret_cast<CActParamAnim*>(&holder->actParams[i]),
                                          (int)(u32)getAnimModelId(&holder->actParam), 0, -1, 0);
                        }
                    }
                }
                if (actor->field_3F28 == 8) {
                    if ((u32)cf::CfGameManager::getQueuedFileEventCount() >= 0x167) {
                        reinterpret_cast<CScnItemModel*>(actor->field_3F34)->vfunc28(&lbl_eu_80507FF8[0xC], 0);
                    }
                }
                holder->timer = 0x96;
                reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfunc48(equip->alpha);
                reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfunc9C(3, 0);
                equip->state21 = 1;
                ModelDispEquip_StartFadeOut(equip);
            } else if (holder->field_0x00 != 0 && ready == 0) {
                ModelDispEquip_TeardownHolder(equip, holder);
            }
        }
    } else {
        ModelDispEquip_TeardownHolder(equip, holder);
    }
}

// ============================================================
// us-80202078 | ModelDispEquip_SetActParamParent
// ============================================================
// Retail always calls this (never inlines it).
extern "C" void ModelDispEquip_SetActParamParent(CActParamAnim* anim, u32 val) {
    // Callers pass the holder's actParam sub-object (a CActParamAnimGame).
    anim->field04 = val;
    anim->mData.mField24 = val;
}

// ============================================================
// us-80202084 | ModelDispEquip_BuildEquipModel
// ============================================================
// Build the equipment display for the 4th+ equip slot (equipSlot >= 3,
// dispatched from ModelDispEquip_BuildDisplay): resolve the character record, load the 3
// shared equip files + 5 per-slot model files, then construct the display
// model and wire up the anim models (mirror of ModelDispEquip_BuildPartyModel's build tail).
void ModelDispEquip_BuildEquipModel(CModelDispEquip* equip) {
    CActParamHolder* holder = &equip->actParamHolder;
    u32 outType;
    CModelDispFileCtx ctx;
    f32 tmpA[3];
    f32 tmpB[3];
    CModelDispMca mca;
    char buf1[0x20];
    char buf2[0x20];
    char buf3[0x20];
    PartyStateWin_InitMemCounters(&ctx);
    if (holder->field_0x00 != 0) return;

    CtrlObjectParam_GetSlotTableBase();
    u8 charId = (u8)GetCollectedFlagByte((u8)equip->equipSlot);
    if (charId == 0) return;

    CModelDispCharRecord* rec = (CModelDispCharRecord*)CtrlObjectParam_GetCharEntry(charId);
    equip->weaponId = rec->weaponId;
    holder->equipPtrs[1] = bdatPcPartsRes(charId, (s16)(u16)rec->field_0x0E, 1, 0);
    holder->equipPtrs[2] = bdatPcPartsRes(charId, (s16)(u16)rec->field_0x10, 2, 0);
    holder->equipPtrs[3] = bdatPcPartsRes(charId, (s16)(u16)rec->field_0x12, 3, 0);
    holder->equipPtrs[4] = bdatPcPartsRes(charId, (s16)(u16)rec->field_0x14, 4, 0);
    holder->equipPtrs[5] = bdatPcPartsRes(charId, (s16)(u16)rec->field_0x16, 5, 0);

    u32 v6 = bdatResByIndex(equip->weaponId & 0xFFFF);
    holder->equipPtrs[6] = v6;
    s32 allLoaded = 1;
    // Shared equip files 1-3 (slots 6-8): only start a load when the slot has
    // neither data nor an in-flight handle. The "4/0xC/0xD + bits 20-26 == 0x2B"
    // condition picks a variant filename (extra component in the sprintf).
    if (equip->fileSlots[6].data == 0) {
        if (equip->fileSlots[6].handle == 0) {
            u32 ex = (v6 >> 20) & 0x7F;
            if ((charId == 4 || (u16)(charId + 0x10000 - 0xC) <= 1) && ex == 0x2B) {
                sprintf(buf1, &lbl_eu_80507FF8[0x11], charId, ex, 0xa);
            } else {
                sprintf(buf1, &lbl_eu_80507FF8[0x11], charId, 0, 0xa);
            }
            int size = CDeviceFile::getFileSize(buf1, 1);
            u32 alloc = PartyStateWin_PickAllocHandle(&ctx, (u32)size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf1, equip, 0, 0);
            equip->fileSlots[6].handle = fh;
            CDeviceFile::setHandleFlag1(fh);
        }
        allLoaded = 0;
    }
    if (equip->fileSlots[7].data == 0) {
        if (equip->fileSlots[7].handle == 0) {
            u32 ex2 = (holder->equipPtrs[6] >> 20) & 0x7F;
            if ((charId == 4 || (u16)(charId + 0x10000 - 0xC) <= 1) && ex2 == 0x2B) {
                sprintf(buf2, &lbl_eu_80507FF8[0x11], charId, ex2, 0x14);
            } else {
                sprintf(buf2, &lbl_eu_80507FF8[0x11], charId, 0, 0x14);
            }
            int size = CDeviceFile::getFileSize(buf2, 1);
            u32 alloc = PartyStateWin_PickAllocHandle(&ctx, (u32)size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf2, equip, 0, 0);
            equip->fileSlots[7].handle = fh;
            CDeviceFile::setHandleFlag1(fh);
        }
        allLoaded = 0;
    }
    if (equip->fileSlots[8].data == 0) {
        if (equip->fileSlots[8].handle == 0) {
            char* name = BdatTouchStringCell(&lbl_eu_80507FF8[0x2F], &lbl_eu_80507FF8[0x3B], rec->weaponId);
            sprintf(buf3, &lbl_eu_80507FF8[0x44], name + 2);
            if (strlen(buf3) >= 0x15) {
                if (buf3[0xE] != '9') buf3[0xE] = '1';
                buf3[0xF] = '0';
                buf3[0x10] = '1';
            }
            u32 ex3 = (holder->equipPtrs[6] >> 20) & 0x7F;
            if ((charId == 4 || (u16)(charId + 0x10000 - 0xC) <= 1) && ex3 == 0x2B) {
                buf3[0xE] = '3';
            }
            int size = CDeviceFile::getFileSize(buf3, 1);
            if (size >= 0) {
                u32 alloc = PartyStateWin_PickAllocHandle(&ctx, (u32)size);
                CFileHandle* fh = CDeviceFile::readFile(alloc, buf3, equip, 0, 0);
                equip->fileSlots[8].handle = fh;
                CDeviceFile::setHandleFlag1(fh);
            }
        }
        allLoaded = 0;
    }

    // Per-slot equip model files (slots 0-4): charId <= 8 registers the model
    // directly via CfRes_tryResolveToken; larger ids go through the async file load.
    // Buffer declared outside the loop with explicit per-iteration resets:
    // the invariant zero stores hoist into a saved reg (retail r20) instead
    // of being rematerialized each iteration.
    ml::FixStr<64> buf(false);
    // false-init + explicit resets keep the ctor inline (retail emits two
    // zero stores); note MWCC folds any spelling of these constants into
    // identical code.
    for (u32 i = 1; i <= 5; i++) {
        u32 modelId = holder->equipPtrs[i];
        if (modelId == 0) continue;
        buf.mString[0] = '\0';
        buf.mLength = 0;
        if (Tok_FormatStr(buf, modelId, 1, 1) == 0) continue;
        FileSlot* fs = &equip->fileSlots[i - 1];
        if (fs->data != 0) continue;
        allLoaded = 0;
        if (CfRes_isGridLoadIdle() == 0) continue;
        if (charId > 8) {
            if (fs->handle != 0) continue;
            int size = CDeviceFile::getFileSize(buf.mString, 1);
            u32 alloc = PartyStateWin_PickAllocHandle(&ctx, (u32)size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf.mString, equip, 0, 0);
            fs->handle = fh;
            CDeviceFile::setHandleFlag1(fh);
        } else {
            fs->flag = 1;
            fs->data = (u8*)CfRes_tryResolveToken(holder->equipPtrs[i], &outType);
            if (outType == 0xFFFFFFFF) {
                cf::CfGameManager::syncFieldData(charId, 0);
            }
        }
    }

    if (equip->LoadModelArc(charId) == 0) allLoaded = 0;
    if (allLoaded == 0) return;

    // ---- build the display model ----
    // No cached model local: retail reloads holder->field_0x00 (r30-based
    // lwz) before every use; an extra live value shifts the saved-reg pool.
    holder->field_0x00 = Scn_SetupAnim(equip->somePtr, (u32)equip->fileSlots[0].data, -1, 1);
    reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfunc64(0);
    simSetLeafFlag4000(reinterpret_cast<CModelDispObj*>(holder->field_0x00), 1);
    simMarkTree100000(reinterpret_cast<CModelDispObj*>(holder->field_0x00), 1);
    if (holder->field_0x00 == 0) return;
    simAttachModel(reinterpret_cast<CScnItemModel*>(holder->field_0x00),
                  reinterpret_cast<CModelDispNameParam*>(equip->fileSlots[1].data));
    simAttachModel(reinterpret_cast<CScnItemModel*>(holder->field_0x00),
                  reinterpret_cast<CModelDispNameParam*>(equip->fileSlots[2].data));
    simAttachModel(reinterpret_cast<CScnItemModel*>(holder->field_0x00),
                  reinterpret_cast<CModelDispNameParam*>(equip->fileSlots[3].data));
    simAttachModel(reinterpret_cast<CScnItemModel*>(holder->field_0x00),
                  reinterpret_cast<CModelDispNameParam*>(equip->fileSlots[4].data));

    // Pick the anim-model set for the weapon type (2 = off-hand only,
    // 3 = both, 8 = both, anything else = main-hand only).
    // f5/wtype stay untyped-register-friendly: retail holds f5 in r20 across
    // the whole dispatch and the wtype byte in r0.
    CModelDispNameParam* f5 = reinterpret_cast<CModelDispNameParam*>(equip->fileSlots[5].data);
    u8 wtype = (u8)BdatGetU8ByTableKey(&lbl_eu_80507FF8[0x2F], &lbl_eu_80507FF8[0x58], rec->weaponId);
    if (wtype == 8) {
        holder->animModelPtrs[0] = Scn_SetupAnimDefault(equip->somePtr, f5);
        holder->animModelPtrs[1] = Scn_SetupAnimDefault(equip->somePtr, f5);
    } else {
        wtype = (u8)BdatGetU8ByTableKey(&lbl_eu_80507FF8[0x2F], &lbl_eu_80507FF8[0x62], rec->weaponId);
        if (wtype == 3) {
            holder->animModelPtrs[0] = Scn_SetupAnimDefault(equip->somePtr, reinterpret_cast<CModelDispNameParam*>(f5));
            holder->animModelPtrs[1] = Scn_SetupAnimDefault(equip->somePtr, reinterpret_cast<CModelDispNameParam*>(f5));
        } else if (wtype == 2) {
            holder->animModelPtrs[0] = Scn_SetupAnimDefault(equip->somePtr, f5);
        } else {
            holder->animModelPtrs[1] = Scn_SetupAnimDefault(equip->somePtr, f5);
        }
    }

    // Name the anim models and attach them to the display model.
    if (holder->animModelPtrs[0] != 0) {
        u8 sub = (u8)bdatBitFromCol(rec->weaponId, &lbl_eu_80507FF8[0x58], 0);
        if (sub != 0) {
            reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC4(
                reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[0]),
                reinterpret_cast<const char*>(CfModel_GetBdatString(sub)), 0);
        }
    }
    if (holder->animModelPtrs[1] != 0) {
        u8 sub = (u8)bdatBitFromCol(rec->weaponId, &lbl_eu_80507FF8[0x58], 1);
        if (sub != 0) {
            reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC4(
                reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[1]),
                reinterpret_cast<const char*>(CfModel_GetBdatString(sub)), 0);
        }
    }

    u32 f7 = (u32)equip->fileSlots[7].data;
    u32 f6 = (u32)equip->fileSlots[6].data;
    holder->field_0x04 = initMcaFile(equip->somePtr, f7, &lbl_eu_80507FF8[0]);
    holder->field_0x08 = initMcaFile(equip->somePtr, f6, &lbl_eu_80507FF8[4]);
    reinterpret_cast<CActParamAnim*>(&holder->actParam)->initAnimState();
    attachAnimObj(&holder->actParam, reinterpret_cast<CScnItemModel*>(holder->field_0x00),
                  holder->field_0x08, f6);
    pushAnimNode(&holder->actParam, holder->field_0x04, f7);
    holder->actParam.field0C &= ~0x100;
    setAnimSubPos((CActParamAnim*)&holder->actParam, (const CActParamAnimData3*)
                  (const f32*)writeVec3f(tmpB, 0.2f, 0.0f, 0.0f));
    holder->actParam.field0C |= 0x160;
    // Copy-then-adjust shape (retail cmpwi/mr/beq/addi): default is equip
    // itself, not null.
    u32 parentArg = reinterpret_cast<u32>(equip);
    if (equip != 0)
        parentArg = reinterpret_cast<u32>(reinterpret_cast<u8*>(equip) + 4);
    ModelDispEquip_SetActParamParent(&holder->actParam, parentArg);
    writeVec3f(tmpA, 0.2f, 0.0f, 0.0f);
    // Word-copy gives retail's lwz/stw color schedule (float assigns would
    // emit lfs/stfs). f8 is interleaved mid-copy like retail.
    struct V3 {
        u32 w[3];
    };
    *(V3*)&equip->colorR = *(const V3*)tmpA;
    equip->colorA = 0.0f;

    u32 f8 = (u32)equip->fileSlots[8].data;
    __ct__CMcaFile(&mca, f8);
    holder->unk_55C = (CModelDispObj*)Scn_InitGlobalA(equip->somePtr, mca.mDataAdj, &lbl_eu_80507FF8[8]);

    // Wire both anim-model slots into the act-param array and start their anims.
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* am = reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[i]);
        if (am != 0 && holder->unk_55C != 0) {
            holder->actParams[i].field378 = i;
            AnimGame_SetStateFlags((cf::CActParamAnimGame*)&holder->actParams[i]);
            attachAnimObj(&holder->actParams[i], am, holder->unk_55C, f8);
            startAnimSlot(reinterpret_cast<CActParamAnim*>(&holder->actParams[i]), (int)(u32)getAnimModelId(&holder->actParam), 0, -1, 0);
        }
    }

    // Character 8 gets a special greeting at high progress.
    if (charId == 8) {
        if ((u32)cf::CfGameManager::getQueuedFileEventCount() >= 0x167) {
            reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfunc28(&lbl_eu_80507FF8[0xC], 0);
        }
    }

    holder->timer = 0x96;
    reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfunc48(equip->alpha);
    reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfunc9C(3, 0);
    equip->state21 = 1;
    ModelDispEquip_StartFadeOut(equip);
}

// ============================================================
// us-80202914 | ModelDispEquip_LoadModelArc
// ============================================================
// Load the equip model arc: build the packed path token from `param` and
// the manager handle, size the file, pick an alloc handle for the buffer
// (PartyStateWin_PickAllocHandle), and kick the async read into modelFileHandle.
// Path token: param<<20 | 0x78000000 | (rotl(handle,22) into bits 15..21) -
// retail emits slwi + oris + rlwimi for exactly this expression form.
int CModelDispEquip::LoadModelArc(u32 param) {
    CModelDispFileCtx ctx;
    PartyStateWin_InitMemCounters(&ctx);
    if (this->modelData != 0)
        return 1;
    // Positive-condition nesting: retail branches OVER the body to the shared
    // li r3,0 tail (bne/blt), instead of early-returning from inside.
    if (this->modelFileHandle == 0) {
        u32 h = cf::CfGameManager::getBdatEntryColumn(param, 5);
        // false-init + explicit field stores keep MWCC from emitting the
        // out-of-line FixStr(bool) call - retail inlines the two zero stores.
        ml::FixStr<64> buf(false);
        buf.mString[0] = '\0';
        buf.mLength = 0;
        // Token 15: param1 = param, param2 = the column's 7-bit field at 20..26.
        Tok_FormatStr(buf, ((u32)param << 20) | 0x78000000 | (((h >> 20) & 0x7F) << 10), 1, 1);
        int size = CDeviceFile::getFileSize(buf.mString, 1);
        if (size >= 0) {
            u32 alloc = PartyStateWin_PickAllocHandle(&ctx, (u32)size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf.mString, this, 0, 0);
            this->modelFileHandle = fh;
            CDeviceFile::setHandleFlag1(fh);
        }
    }
    return 0;
}

// ============================================================
// us-802029e0 | ModelDispEquip_TickAnim
// ============================================================
// Per-frame tick for the equip display: while the holder is live, a countdown
// timer periodically rolls a random sign that picks one of three anim ids; for
// the two ids with matching anim state the animation is replayed. Then the
// act-param object and both occupied animation-model slots are ticked.
void ModelDispEquip_TickAnim(CModelDispEquip* equip) {
    int i;
    CActParamHolder* holder = &equip->actParamHolder;
    if (equip->actParamHolder.field_0x00 == 0)
        return;
    if (holder->timer <= 0) {
        u32 r = ml::MTRand::getInstance()->rand31();
        s32 sign = (s32)(((r & 1) ^ (r >> 31)) - (r >> 31));
        s32 anim = equipSignAnimTable[sign];
        if ((anim == 0x12 && holder->actParam.field374 == 0) ||
            (anim == 0x7 && holder->actParam.field374 == 0xb)) {
            startAnimSlot(reinterpret_cast<CActParamAnim*>(&holder->actParam), (int)anim, 0, -1, 0);
        }
        holder->timer = 0x96;
    }
    holder->timer--;
    tickAnimFrame(&holder->actParam);
    for (i = 0; i < 2; i++) {
        if (holder->animModelPtrs[i] != 0)
            tickAnimFrame(&holder->actParams[i]);
    }
}

// ============================================================
// us-80202ad8 | OnFileEvent__15CModelDispEquipFP10CEventFile
// ============================================================
// CDeviceFile async-load callback: find the slot whose handle matches the
// event's file handle, hand the loaded buffer to the slot, and clear the
// handle. The 9-slot scan falls back to the dedicated model slot (0x1090),
// whose buffer becomes modelData (only for event type 1).
bool CModelDispEquip::OnFileEvent(CEventFile* event) {
    // h declared before d: MWCC colors locals in declaration order here, and
    // retail wants the buffer temp (d) in r4 with the lbl pointer in r5.
    CFileHandle* h;
    u8* d;
    for (u8 i = 0; i < 9; i++) {
        FileSlot* slot = &fileSlots[i];
        if (slot->handle != event->mFileHandle)
            continue;
        d = slot->handle->mData;
        slot->handle->mData = 0;
        slot->data = d;
        slot->handle = 0;
        return 1;
    }
    h = modelFileHandle;
    if (h == event->mFileHandle) {
        if (event->unk0 == 1) {
            d = h->mData;
            h->mData = 0;
            modelData = d;
            // Two-arg register call: retail passes the old buffer (d, r4)
            // alongside the manager.
            EffSched_LookupA(gEffectSystem, d);
        }
        modelFileHandle = 0;
    }
    return 0;
}

// ============================================================
// us-80202b8c | ModelDispEquip_RearmAnimSlot
// ============================================================
// Per-slot model hooks: if the animation model slot is occupied, stop the old
// model via vtable+0xC8 then re-arm it via vtable+0xC4 with (model, arg, 0).
void ModelDispEquip_RearmAnimSlot(CModelDispEquip* equip, void* arg, int index) {
    CActParamHolder* holder = &equip->actParamHolder;
    if (holder->animModelPtrs[index] != 0) {
        reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC8(
            reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[index]));
        reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC4(
            reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[index]),
            reinterpret_cast<const char*>(arg), 0);
    }
}

void ModelDispEquip_RearmAnimSlotChecked(CModelDispEquip* equip, void* move, void* arg, int index) {
    if (move == 0) return;
    if (CfModel_UpdateBdat(arg) <= 0) return;
    CActParamHolder* holder = &equip->actParamHolder;
    if (holder->animModelPtrs[index] == 0) return;
    // Stop + re-arm the animation-model slot (same shape as ModelDispEquip_RearmAnimSlot),
    // guarded on the move pointer and the name lookup.
    reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC8(
        reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[index]));
    reinterpret_cast<CScnItemModel*>(holder->field_0x00)->vfuncC4(
        reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[index]),
        reinterpret_cast<const char*>(arg), 0);
}

// ============================================================
// us-80202ca8 | ModelDispEquip_SwapPartyEquip
// ============================================================
// Stop the previous equipment model and hand the picked name record to
// ModelDispEquip_RearmAnimSlotChecked: `kind` 0 uses the anim slot (CfObjectMove_getBdatNameCol11), `kind` 1 the
// equipment slot (CfObjectMove_getBdatNameCol7); `subKind` picks the slot index.
void ModelDispEquip_SwapPartyEquip(CModelDispEquip* equip, CModelDispParent* parent,
                              int kind, int subKind) {
    CActParamHolder* holder = &equip->actParamHolder;
    if (holder->field_0x00 != parent->field_0x3A0) return;
    // 12-byte filter triple: retail copies it as one struct value (lis/lwzu/
    // lwz/lwz into r6/r5/r4/r0) before storing to the stack slot.
    CModelDispFilterTbl tbl = *(const CModelDispFilterTbl*)equipFilterTriple;
    CfEnumListHolder lh;
    startEnumObjects(((CModelDispEnumList*)lh.get()), tbl.slot[equip->equipSlot], 0);
    // Fresh enum-list walks: the count check and the slot lookup each re-call
    // get__16CfEnumListHolderFv (retail never reuses the previous result).
    if (((CModelDispEnumList*)lh.get())->field_620 >= 1) {
        CModelDispSlot* slot = getEntryAt(((CModelDispEnumList*)lh.get()), 0);
        cf::CfObjectMove* cfMove = slot->field_04;
        if (cfMove != 0) {
            CModelDispActor* actor = getCfObjectPc(cfMove);
            // Retail initializes res (r5) before idx (r30).
            const char* res = 0;
            int idx = 0;
            // Retail builds the dispatch as cmpwi/beq chains with out-of-line
            // case bodies (switch codegen), sharing one res check per kind.
            switch (kind) {
            case 0:
                switch (subKind) {
                case 0:
                    idx = 0;
                    res = CfObjectMove_getBdatNameCol11(reinterpret_cast<cf::CfObjectMove*>(&actor->move), idx);
                    break;
                case 1:
                    idx = 1;
                    res = CfObjectMove_getBdatNameCol11(reinterpret_cast<cf::CfObjectMove*>(&actor->move), idx);
                    break;
                }
                if (res != 0) ModelDispEquip_RearmAnimSlotChecked(equip, actor, (void*)res, idx);
                break;
            case 1:
                switch (subKind) {
                case 0:
                    idx = 0;
                    res = CfObjectMove_getBdatNameCol7(reinterpret_cast<cf::CfObjectMove*>(&actor->move), idx);
                    break;
                case 1:
                    idx = 1;
                    res = CfObjectMove_getBdatNameCol7(reinterpret_cast<cf::CfObjectMove*>(&actor->move), idx);
                    break;
                }
                if (res != 0) ModelDispEquip_RearmAnimSlotChecked(equip, actor, (void*)res, idx);
                break;
            }
        }
    }
}

// ============================================================
// us-80202e40 | ModelDispEquip_SwapWeaponEquip
// ============================================================
// Swap the equipment display model for `kind` (0/1) and `subKind` (0/1):
// look up the weapon's name record via the Bdat column (string table at
// lbl_eu_80507FF8 + 0x58/0x62) and hand it to ModelDispEquip_RearmAnimSlot.
void ModelDispEquip_SwapWeaponEquip(CModelDispEquip* equip, u32 unused,
                              int kind, int subKind) {
    cf::CfGameManager::getPlayer(0);
    // arg declared before index so MWCC colors arg=r4, index=r31 like retail.
    CModelDispNameParam* arg = 0;
    int index = 0;
    // Retail builds both dispatches as cmpwi/beq chains with out-of-line
    // case bodies (switch codegen), re-checking arg per kind block.
    switch (kind) {
    case 0:
        switch (subKind) {
        case 0:
            index = 0;
            arg = CfModel_GetBdatString((u8)bdatBitFromCol(equip->weaponId, &lbl_eu_80507FF8[0x62], 0));
            break;
        case 1:
            index = 1;
            arg = CfModel_GetBdatString((u8)bdatBitFromCol(equip->weaponId, &lbl_eu_80507FF8[0x62], 1));
            break;
        }
        if (arg != 0)
            ModelDispEquip_RearmAnimSlot(equip, arg, index);
        break;
    case 1:
        switch (subKind) {
        case 0:
            index = 0;
            arg = CfModel_GetBdatString((u8)bdatBitFromCol(equip->weaponId, &lbl_eu_80507FF8[0x58], 0));
            break;
        case 1:
            index = 1;
            arg = CfModel_GetBdatString((u8)bdatBitFromCol(equip->weaponId, &lbl_eu_80507FF8[0x58], 1));
            break;
        }
        if (arg != 0)
            ModelDispEquip_RearmAnimSlot(equip, arg, index);
        break;
    }
}

// ============================================================
// us-80201aa0 | ModelDispEquip_BuildDisplay
// ============================================================
void ModelDispEquip_BuildDisplay(CModelDispEquip* equip) {
    if (equip->equipSlot < 3)
        ((void(*)(CModelDispEquip*))ModelDispEquip_BuildPartyModel)(equip);
    else
        ((void(*)(CModelDispEquip*))ModelDispEquip_BuildEquipModel)(equip);
}

// ============================================================
// us-80202c94 | CModelDispEquip::actParamNop0 (IActParamEvent slot 0)
// ============================================================
// Party slots (0-2) swap the party member's equipment, the rest the weapon.
void CModelDispEquip::actParamNop0(CModelDispParent* parent, int kind, int index) {
    if (equipSlot < 3)
        ModelDispEquip_SwapPartyEquip(this, parent, kind, index);
    else
        ModelDispEquip_SwapWeaponEquip(this, reinterpret_cast<u32>(parent), kind, index);
}

// ============================================================
// us-802017b8 | ModelDispEquip_StepIdleBuildOrTick
// ============================================================
void ModelDispEquip_StepIdleBuildOrTick(CModelDispEquip* equip) {
    if (equip->state21 == 0)
        ((u32(*)(CModelDispEquip*))ModelDispEquip_BuildDisplay)(equip);
    else
        ((void(*)(CModelDispEquip*))ModelDispEquip_TickAnim)(equip);
}

// ============================================================
// us-80202f90 | CModelDispEquip::driveTransition (IActParamEvent slot 7)
// ============================================================
// For each occupied animation-model slot: pull the next chain object off the
// act-param, cache it at actParams[i]+0x4B4, and replay animation `arg`.
void CModelDispEquip::driveTransition(void* src, u32 kind, u32, u32, u32) {
    CActParamHolder* holder = &actParamHolder;
    for (u8 i = 0; i < 2; i++) {
        if (holder->animModelPtrs[i] != 0) {
            void* p = getAnimChain(&holder->actParam);
            holder->actParams[i].field4B4 = reinterpret_cast<u32>(p);
            startAnimSlot(reinterpret_cast<CActParamAnim*>(&holder->actParams[i]), kind, 0, -1, 0);
        }
    }
}

// ============================================================
// us-80203010 | CModelDispEquip::driveRequest (empty override)
// ============================================================
void CModelDispEquip::driveRequest(void*, CfMoveParam*) {}

// ============================================================
// us-80203014 | CModelDispEquip::dispatchRequest (IActParamEvent slot 3)
// ============================================================
// Handle a model-slot command: cmd 2 loads the anim model into the first free
// slot (creating an effect from the model arc, wiring it via the second-base
// adjusted-this call, and caching the vtable+0xA8 chain object); cmd 3 marks
// every occupied slot's effect active (byte +0x59).
// Retail passes the command buffer in r5: the vtable entry forwards
// (this, unused, cmd), so the middle parameter is part of the signature.
// Retail symbol is unmangled (global), so the free function has C linkage.
void CModelDispEquip::dispatchRequest(void* src, const CfMoveReqParam* cmd) {
    CActParamHolder* holder = &actParamHolder;
    if (cmd->field_A == 2) {
        int val = 0xb;
        u8 c = cmd->field_1C[0];
        if ((u8)(c - '0') <= 9)
            val = atoi(cmd->field_1C);
        for (u8 i = 0; i < 2; i++) {
            if (holder->animModelPtrs[i] != 0 &&
                holder->animPtrs[i] == 0) {
                CSchedule* effect =
                    EffRoot_AddSchedReq(gEffectSystem, modelData, somePtr,
                                  val - 1, 1, 0);
                holder->animPtrs[i] = effect;
                if (effect != 0) {
                    // Register as a schedule child: the base conversion
                    // emits retail's null-checked this+8.
                    schedAttachChildSlot(effect, this);
                    void* chain =
                        reinterpret_cast<void*>(reinterpret_cast<CScnItemModel*>(holder->animModelPtrs[i])->vfuncA8());
                    reinterpret_cast<CSchedule*>(
                        holder->animPtrs[i])->field_0x14 =
                        reinterpret_cast<u32>(chain);
                }
            }
        }
    } else if (cmd->field_A == 3) {
        // effect declared before the index for retail scratch coloring.
        CSchedule* effect;
        for (u8 i = 0; i < 2; i++) {
            effect =
                (CSchedule*)holder->animPtrs[i];
            if (effect != 0)
                effect->field_0x59 = 1;
        }
    }
}

// ============================================================
// us-80203138 | CModelDispEquip::driveMoveSounds (empty override)
// ============================================================
void CModelDispEquip::driveMoveSounds(void*, CfMoveSndParam*) {}

// ============================================================
// us-8020313c | CModelDispEquip::OnScheduleDelete (CScheduleChild)
// ============================================================
// A registered effect schedule is being destroyed: forget its slot.
void CModelDispEquip::OnScheduleDelete(CSchedule* pSchedule) {
    CModelDispEquip* equip = this;
    // Holder-base addressing (addi r6,r3,16 + 0xff4(rX) like retail) plus
    // -O4,s keeps the 2-iteration loop rolled as the mtlr/bdnz countdown.
    CActParamHolder* holder = &equip->actParamHolder;
    for (u8 i = 0; i < 2; i++) {
        if (holder->animPtrs[i] == pSchedule) {
            holder->animPtrs[i] = 0;
        }
    }
}

// ============================================================
// us-80203174 | ModelDispEquip_SetEquipSlot
// ============================================================
extern "C" void ModelDispEquip_SetEquipSlot(CModelDispEquip* equip, s32 val) {
    // Calls through a cast pointer to keep MWCC from inlining the empty stub
    ((void(*)(CModelDispEquip*, s32))ModelDispEquip_ResetDisplay)(equip, val);
    if (val >= 0)
        equip->equipSlot = val;
    equip->state21 = 0;
}

// ============================================================
// us-802031b8 | ModelDispEquip_NextEquipSlot
// ============================================================
extern "C" void ModelDispEquip_NextEquipSlot(CModelDispEquip* equip) {
    ((void (*)(CModelDispEquip*))ModelDispEquip_ResetDisplay)(equip);
    equip->equipSlot += 1;
    if (equip->equipSlot >= code80135FDC_getByte_64077())
        equip->equipSlot = 0;
    equip->state21 = 0;
}

// ============================================================
// us-80203214 | ModelDispEquip_PrevEquipSlot
// ============================================================
extern "C" void ModelDispEquip_PrevEquipSlot(CModelDispEquip* equip) {
    ((void (*)(CModelDispEquip*))ModelDispEquip_ResetDisplay)(equip);
    if (--equip->equipSlot < 0)
        equip->equipSlot = code80135FDC_getByte_64077() - 1;
    equip->state21 = 0;
}

// ============================================================
// us-80203268 | ModelDispEquip_FadeAlphaUp
// ============================================================
// Fade alpha up while the act-param sub-object is live; bit 0x20 of the
// act-param flags guards the setTurnScale call.
extern "C" void ModelDispEquip_FadeAlphaUp(CModelDispEquip* equip) {
    if (equip->actParamHolder.field_0x00 != 0) {
        equip->colorA += 0.1f;
        equip->actParamHolder.actParam.field0C &= ~0x20;
        setTurnScale((CActParamAnim*)&equip->actParamHolder.actParam, equip->colorA);
        equip->actParamHolder.actParam.field0C |= 0x20;
    }
}

// ============================================================
// us-802032cc | ModelDispEquip_FadeAlphaDown
// ============================================================
// Fade alpha down (mirror of ModelDispEquip_FadeAlphaUp).
extern "C" void ModelDispEquip_FadeAlphaDown(CModelDispEquip* equip) {
    if (equip->actParamHolder.field_0x00 != 0) {
        equip->colorA -= 0.1f;
        equip->actParamHolder.actParam.field0C &= ~0x20;
        setTurnScale((CActParamAnim*)&equip->actParamHolder.actParam, equip->colorA);
        equip->actParamHolder.actParam.field0C |= 0x20;
    }
}

// ============================================================
// us-80203330 | ModelDispEquip_ScaleHeightUp
// ============================================================
// Ramp scale1[1]/scale2[1] up by the step, clamped at the upper bounds.
extern "C" void ModelDispEquip_ScaleHeightUp(CModelDispEquip* equip) {
    equip->scale1[1] += 0.1f;
    if (equip->scale1[1] > 4.0f)
        equip->scale1[1] = 4.0f;
    equip->scale2[1] += 0.1f;
    if (equip->scale2[1] > 3.5f)
        equip->scale2[1] = 3.5f;
    ScnCamPointAt(Scn_FindCamItem(reinterpret_cast<void*>(equip->somePtr), -1), 0.0f, equip->scale1, equip->scale2);
}

// ============================================================
// us-802033b4 | ModelDispEquip_ScaleHeightDown
// ============================================================
// Ramp scale1[1]/scale2[1] down by the step, clamped at the lower bounds.
extern "C" void ModelDispEquip_ScaleHeightDown(CModelDispEquip* equip) {
    equip->scale1[1] -= 0.1f;
    if (equip->scale1[1] < -1.0f)
        equip->scale1[1] = -1.0f;
    equip->scale2[1] -= 0.1f;
    if (equip->scale2[1] < -1.5f)
        equip->scale2[1] = -1.5f;
    ScnCamPointAt(Scn_FindCamItem(reinterpret_cast<void*>(equip->somePtr), -1), 0.0f, equip->scale1, equip->scale2);
}

// ============================================================
// us-80203438 | ModelDispEquip_ScaleDepthDown
// ============================================================
// Decrement scale1[2] toward lbl_eu_80668294, then sync pose + scales.
extern "C" void ModelDispEquip_ScaleDepthDown(CModelDispEquip* equip) {
    equip->scale1[2] -= 0.1f;
    if (equip->scale1[2] < 2.0f)
        equip->scale1[2] = 2.0f;
    ScnCamPointAt(Scn_FindCamItem(reinterpret_cast<void*>(equip->somePtr), -1), 0.0f, equip->scale1, equip->scale2);
}

// ============================================================
// us-8020349c | ModelDispEquip_ScaleDepthUp
// ============================================================
// Increment scale1[2] toward lbl_eu_80668298 (mirror of ModelDispEquip_ScaleDepthDown).
extern "C" void ModelDispEquip_ScaleDepthUp(CModelDispEquip* equip) {
    equip->scale1[2] += 0.1f;
    if (equip->scale1[2] > 8.0f)
        equip->scale1[2] = 8.0f;
    ScnCamPointAt(Scn_FindCamItem(reinterpret_cast<void*>(equip->somePtr), -1), 0.0f, equip->scale1, equip->scale2);
}

// ============================================================
// us-80203500 | ModelDispEquip_ResetColorStep
// ============================================================
// Re-arm the display: while the holder is live, rebuild the color quad from
// the (step, 1, 1) vector, poke the act-param object with colorA, and push
// the new colors through setAnimSubPos. Then snap scale1/scale2 to the
// sinit-built globals and sync pose + scales (same tail as ModelDispEquip_SyncScalePose).
void ModelDispEquip_ResetColorStep(CModelDispEquip* equip) {
    if (equip->actParamHolder.field_0x00 != 0) {
        struct V3 {
            u32 w[3];
        };
        u32 tmp[4];
        writeVec3f(tmp, 0.2f, 0.0f, 0.0f);
        *(V3*)&equip->colorR = *(const V3*)tmp;
        equip->colorA = 0.0f;
        equip->actParamHolder.actParam.field0C &= ~0x20;
        setTurnScale((CActParamAnim*)&equip->actParamHolder.actParam, equip->colorA);
        equip->actParamHolder.actParam.field0C = (equip->actParamHolder.actParam.field0C | 0x20) & ~0x100;
        setAnimSubPos((CActParamAnim*)&equip->actParamHolder.actParam, (const CActParamAnimData3*)&equip->colorR);
        equip->actParamHolder.actParam.field0C |= 0x100;
    }
    struct V3 {
        u32 w[3];
    };
    *(V3*)equip->scale1 = *(const V3*)equipScaleBaseA;
    *(V3*)equip->scale2 = *(const V3*)equipScaleBaseB;
    ScnCamPointAt(Scn_FindCamItem(reinterpret_cast<void*>(equip->somePtr), -1), 0.0f, equip->scale1, equip->scale2);
}

// ============================================================
// us-802035f8 | ModelDispEquip_ResetColorWhite
// ============================================================
// Same as ModelDispEquip_ResetColorStep but the color quad is built from (1, 1, 1) - used to
// reset the display colors to neutral white.
void ModelDispEquip_ResetColorWhite(CModelDispEquip* equip) {
    if (equip->actParamHolder.field_0x00 != 0) {
        struct V3 {
            u32 w[3];
        };
        u32 tmp[4];
        writeVec3f(tmp, 0.0f, 0.0f, 0.0f);
        *(V3*)&equip->colorR = *(const V3*)tmp;
        equip->colorA = 0.0f;
        equip->actParamHolder.actParam.field0C &= ~0x20;
        setTurnScale((CActParamAnim*)&equip->actParamHolder.actParam, equip->colorA);
        equip->actParamHolder.actParam.field0C = (equip->actParamHolder.actParam.field0C | 0x20) & ~0x100;
        setAnimSubPos((CActParamAnim*)&equip->actParamHolder.actParam, (const CActParamAnimData3*)&equip->colorR);
        equip->actParamHolder.actParam.field0C |= 0x100;
    }
    struct V3 {
        u32 w[3];
    };
    *(V3*)equip->scale1 = *(const V3*)equipScaleBaseA;
    *(V3*)equip->scale2 = *(const V3*)equipScaleBaseB;
    ScnCamPointAt(Scn_FindCamItem(reinterpret_cast<void*>(equip->somePtr), -1), 0.0f, equip->scale1, equip->scale2);
}

// ============================================================
// us-802036f0 | sinit_802019F8
// ============================================================
extern "C" void sinit_802019F8() {
    writeVec3f(equipScaleBaseA, 0.0f, 1.5f, 5.0f);
    writeVec3f(equipScaleBaseB, 0.0f, 1.0f, 0.0f);
}

// ============================================================
// Member function implementations (for thunks / virtual dispatch)
// ============================================================
void CModelDispEquip::resetBase() {
    *(unsigned long*)this = 0;
    *(unsigned long*)((char*)this + 4) = 0;
    ((unsigned char*)this)[8] = 0;
}

