// Auto-scaffolded catalog TU for kyoshin/CModelDisp
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/CModelDisp.hpp"
// CfObjectImplMove.hpp (via harness_catalog) declares the canonical extern "C"
// void* form of startEnumObjects; CModelDispEquip.hpp re-declares it with a
// typed prototype, which MWCC rejects as an illegal extern-"C" overload.
// Rename the typed decl out of the way for the include; call sites below then
// bind to the canonical void* form (same retail name).
#define startEnumObjects dispEnumListFill_typed
#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#undef startEnumObjects
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"


CModelDisp::CModelDisp(u8* initParam) : mInitParam((CScn*)initParam) {

    // Both .sdata2 floats are loaded into registers up front, then stored
    // after the flag-byte initialisation (retail load/store grouping).
    mFadeState = FADE_STATE_IDLE;
    mDisplayAlpha = 1.0f;
    mFadeOutTimer = 0.0f;
    mDoneFlag = 1;

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        sub->mModel = NULL;
        sub->mMcaAnim = NULL;
        sub->mStateAnim = NULL;
        sub->unk_55C = NULL;
        sub->timer = 0;
        for (u8 j = 0; j < 2; j++) {
            sub->animModelPtrs[j] = NULL;
        }
        for (u8 j = 0; j < 8; j++) {
            sub->equipPtrs[j] = 0;
        }
    }
}

// Tears down one 0xFF0-stride holder payload: releases both animation-model
// slots and their controllers, unbinds the two act params, flushes the main
// act param, frees all held objects and clears the owner pointer.
void CModelDisp::teardownSlot(CModelDispSub* h) {
    if (h->mModel == NULL) {
        return;
    }
    for (u8 i = 0; i < 2; i++) {
        if (h->animModelPtrs[i] != NULL) {
            // Controller pointer lives in the first word of each act param.
            static_cast<CActParamAnim&>(h->actParams[i]).initAnimState();
        }
    }
    Scn_ReleaseItem(h->unk_55C);
    h->unk_55C = NULL;
    for (u8 i = 0; i < 2; i++) {
        if (h->animModelPtrs[i] != NULL) {
            Scn_ReleaseItem(h->animModelPtrs[i]);
            h->animModelPtrs[i] = NULL;
        }
    }
    h->actParam.releaseAnimObj(h->mMcaAnim);
    h->actParam.releaseAnimObj(h->mStateAnim);
    static_cast<CActParamAnim&>(h->actParam).initAnimState();
    Scn_ReleaseItem(h->mMcaAnim);
    Scn_ReleaseItem(h->mStateAnim);
    Scn_ReleaseItem(h->mModel);
    h->mModel = NULL;
}

// Tears down the three 0xFF0-strided sub-objects via teardownSlot
// (retail stmw frame + indexed loop).
void CModelDisp::teardownAll() {
    for (u8 i = 0; i < 3; i++)
        teardownSlot(&mSubs[i]);
}

int CModelDisp::getDoneFlag() { return mDoneFlag; }

// retail: if (mFadeState == 2) { mFadeState = 3; mDoneFlag = 0; }
void CModelDisp::startFadeIn() {
    if (mFadeState == FADE_STATE_ACTIVE) {
        mFadeState = FADE_STATE_IN;
        mDoneFlag = 0;
    }
}

// Retail 0x801FBFD8: fetches the pose block for this display's init param,
// builds two vec3 temps with writeVec3f, applies them to the pose via
// ScnCamPointAt, then runs the fade-in state (updateSlots).
void CModelDisp::initPoseSlots() {
    f32 vecB[3]; // sp+0x14 in retail
    f32 vecA[3]; // sp+0x08 in retail
    // Retail keeps CScn::findCamera's pose and the FIRST writeVec3f dest
    // pointer live across calls; the SECOND dest flows straight into arg3.
    f32* pVecA;
    CScnItemCamera* pose = mInitParam->findCamera(-1);
    f32* pVecB;
    pVecA = static_cast<f32*>(writeVec3f(&vecA[0], 0.0f, 1.0f, 0.0f));
    pVecB = static_cast<f32*>(writeVec3f(&vecB[0], 0.0f, 1.5f, 5.0f));
    ScnCamPointAt(pose, 0.0f, pVecB, pVecA);
    updateSlots();
}

// Advances mFadeOutTimer by 1.0f each call. When it reaches
// 5.0f, decrements mDisplayAlpha by 0.2f (clamped to
// 0.0f) and calls each sub-object's vmethod (+0x48).
void CModelDisp::driveFadeOut() {
    mFadeOutTimer += 1.0f;
    if (mFadeOutTimer >= 5.0f) {
        mDisplayAlpha -= 0.2f;
        if (mDisplayAlpha < 0.0f) {
            mDisplayAlpha = 0.0f;
            mFadeState = FADE_STATE_ACTIVE;
            mDoneFlag = 1;
        }

        // Iterate over 3 sub-objects and call vmethod (+0x48) on the
        // controller pointer with the current display alpha.
        for (u8 i = 0; i < 3; i++) {
            CModelDispSub* sub = &mSubs[i];
            if (sub->mModel != NULL) {
                sub->mModel->vfunc48(mDisplayAlpha);
            }
        }
    }
}

// Retail: the compiler-emitted member-array teardown destroys the three
// sub-objects, then frees the object when the delete flag is set.
CModelDisp::~CModelDisp() {
}

// Fade-in driver: advances mDisplayAlpha toward lbl_eu_806681E8 (the target
// value); once past it, clamps and calls each active slot's vmethod (+0x48)
// with the current alpha.
void CModelDisp::driveFadeIn() {
    mDisplayAlpha += 0.2f;
    // lhs/right order matters for MWCC's fcmpo operand allocation
    if (mDisplayAlpha > 1.0f) {
        mDisplayAlpha = 1.0f;
        mFadeState = FADE_STATE_IDLE;
        mDoneFlag = 1;
    }

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel != NULL) {
            // vmethod at vtable +0x48 takes the current alpha
            sub->mModel->vfunc48(mDisplayAlpha);
        }
    }
}

// Main per-frame update for the three 0xFF0-strided display slots: resolves
// each slot's actor from the enum list, validates it through the actor's
// controller vtable chain, (re)builds the display model + two animation
// objects, applies per-slot colors, and rearms the slot timer (150 frames).
void CModelDisp::updateSlots() {
    // Scene enum ids for the three party slots.
    u32 names[3] = {0x10, 0x100000, 0x200000};
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* h = &mSubs[i];
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(names[i], 0);
        if (holder.get()->mObjList.mCount == 0) {
            teardownSlot(h);
            continue;
        }
        cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
        if (slot->object == NULL) {
            continue;
        }
        cf::CfObjectPc* actor = getCfObjectPc(static_cast<cf::CfObjectMove*>(slot->object));
        // Retail tests actor twice: once branching on the pointer itself,
        // once materializing ok via the subic/subfe carry trick.
        int ok = actor != NULL;
        cf::CActParamAnimGame* ap;
        nw4r::g3d::ResFileData* modelData = 0;
        if (actor != NULL) {
            modelData = reinterpret_cast<nw4r::g3d::ResFileData*>(actor->field_0x90);
            if (modelData == 0)
                ok = false;
            s16 idx = actor->getSubB0FieldA();
            ResInfoEntry* table = CfRes_getPcGridEntry(idx, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->CfObject_getSlotBits(j) == 0)
                    continue;
                ResInfoEntry* ps = &table[j];
                if (ps->field_0x2C->getResourceBase(ps, actor->unk8C_3) == NULL) {
                    ok = false;
                    break;
                }
            }
            if (actor->field_0x94 == 0 ||
                static_cast<u8*>(actor->CfObjectModel_getAnimState()) == 0)
                ok = false;
            ResInfoEntry* e = CfRes_getArrayElem18Idx(idx);
            if (e->field_0x2C->getResourceBase(e, 0) == NULL)
                ok = false;
            if (e->field_0x2C->isInUse(e) == 0)
                ok = false;
            if (actor->CfObjectModel_getAnimFlags() == 0)
                ok = false;
        }
        // Retail gate: rebuild when the slot is empty and the actor validated
        // (field_00 == NULL && ok); tear down when occupied-but-invalid. Both
        // paths share the trailing holder dtor; the second condition re-tests
        // both values like the retail branch chain.
        if (h->mModel == NULL && ok != false) {
            // Build: create the display model and rebind both anim slots.
            h->mModel = mInitParam->loadModel(modelData, -1, 1);
            h->mModel->vfunc64(0);
            u32 stateBits = actor->CfObject_getSlotBits(1);
            h->equipPtrs[1] = (stateBits >> 10) & 0x3FF;
            s16 idx2 = actor->getSubB0FieldA();
            ResInfoEntry* table2 = CfRes_getPcGridEntry(idx2, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->CfObject_getSlotBits(j) != 0) {
                    ResInfoEntry* ps = &table2[j];
                    nw4r::g3d::ResFileData* p = reinterpret_cast<nw4r::g3d::ResFileData*>(ps->field_0x2C->getResourceBase(ps, actor->unk8C_3));
                    simAttachModel(h->mModel, p);
                    u32 bits = actor->CfObject_getSlotBits(j);
                    h->equipPtrs[j] = (bits >> 10) & 0x3FF;
                }
            }
            h->mMcaAnim = initMcaFile(mInitParam, (u8*)actor->field_0x94,
                                          "BBB");
            h->mStateAnim = initMcaFile(
                mInitParam,
                static_cast<u8*>(actor->CfObjectModel_getAnimState()), "FFF");
            static_cast<CActParamAnim&>(h->actParam).initAnimState();
            h->actParam.attachAnimObj(h->mModel, h->mStateAnim, reinterpret_cast<u32>(actor->CfObjectModel_getAnimState()));
            h->actParam.pushAnimNode(h->mMcaAnim, reinterpret_cast<ActParamStackNode*>(actor->field_0x94));
            // Clear act-param flag bit 8, then restart its chain buffer.
            h->actParam.field0C &= ~0x100;
            startAnimSlot(&h->actParam, 1, 0, -1, 0);
            // Per-slot color triple (subY differs when the weapon id is 6).
            f32 subX = 0.0f;
            f32 subY = 0.0f;
            f32 subZ = 0.0f;
            switch (i) {
            case 0:
                subX = -0.7f;
                break;
            case 1:
                subX = -2.0f;
                subZ = -1.0f;
                break;
            case 2:
                subX = 0.3f;
                subZ = -1.0f;
                break;
            }
            if (actor->unk8C_3 == 6) {
                switch (i) {
                case 0:
                    subY = 0.25f;
                    break;
                case 1:
                    subY = 0.1f;
                    break;
                case 2:
                    subY = 0.1f;
                    break;
                }
            }
            setAnimSubPos(&h->actParam, &ml::CVec3(subX, subY, subZ));
            h->actParam.field0C |= 0x160;
            // +0x04 is an integer word in retail: ModelDispEquip_SetActParamParent stays
            // out of line only with the pointer-to-int conversion in its body.
            h->actParam.field04 = reinterpret_cast<u32>(this);
            h->actParam.mData.mEvent = this;
            ResInfoEntry* e3 = CfRes_getArrayElem18Idx(idx2);
            if (actor->field_0x6C & 0x1000) {
                h->animModelPtrs[0] =
                    mInitParam->loadModel((nw4r::g3d::ResFileData*)e3->field_0x2C->getResourceBase(e3, 0));
                if (h->animModelPtrs[0] != NULL) {
                    h->mModel->vfuncC4(
                        h->animModelPtrs[0],
                        actor->getBdatNameCol7(0), 0);
                }
            }
            if (actor->field_0x6C & 0x2000) {
                h->animModelPtrs[1] =
                    mInitParam->loadModel((nw4r::g3d::ResFileData*)e3->field_0x2C->getResourceBase(e3, 0));
                if (h->animModelPtrs[1] != NULL) {
                    h->mModel->vfuncC4(
                        h->animModelPtrs[1],
                        actor->getBdatNameCol7(1), 0);
                }
            }
            if (actor->field_0x6C & 0x20000 &&
                actor->CfObjectModel_getAnimFlags() != 0) {
                CMcaFile mca((u8*)actor->CfObjectModel_getAnimFlags());
                h->unk_55C = mInitParam->createItemAnim((nw4r::g3d::ResFileData*)mca.mDataAdj, "AAA");
                for (u8 j = 0; j < 2; j++) {
                    CScnItemModel* mp = h->animModelPtrs[j];
                    if (mp != NULL && h->unk_55C != NULL) {
                        h->actParams[j].field378 = j;
                        ap = &h->actParams[j];
                        AnimGame_SetStateFlags(ap);
                        ap->attachAnimObj(mp, h->unk_55C, actor->CfObjectModel_getAnimFlags());
                        startAnimSlot(ap, 1, 0, -1, 0);
                    }
                }
            }
            // Weapon-id-8 gate: announce via the actor's battle sub-object.
            if (actor->unk8C_3 == 8 &&
                cf::CfGameManager::getQueuedFileEventCount() >= 0x167) {
                actor->mSubObj98->vfunc28("core", 0);
            }
            h->timer = 150;
            h->mModel->vfunc48(mDisplayAlpha);
            h->mModel->vfunc9C(3, 0);
            flushSlotAnims();
        } else if (h->mModel != NULL && ok == false) {
            teardownSlot(h);
        }
    }
}

// CScnItemModel slot 0xC4 default: retail keeps this TU's copy (see
// CScnItemModel.hpp).
int CScnItemModel::vfuncC4(CScnItemModel* other, const char* name, const ml::CMat34* mtx) { return 0; }

// Retail 0x801FCAC8: for each active slot, restart its chain buffer once
// (guarded by the signed countdown at +0x550), then flush it via
// tickAnimFrame. Resetting the countdown to 150 throttles the restart.
void CModelDisp::flushSlotAnims() {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == NULL) {
            continue;
        }
        if (sub->timer <= 0) {
            startAnimSlot(&sub->actParam, 1, 0, -1, 0);
            sub->timer = 150;
        }
        sub->actParam.tickAnimFrame();
    }
}

// Slot rebind scan (rebindSlot caller): finds the sub-object whose bound
// model pointer matches param->mModel, enumerates the object list
// filtered by the per-slot type table, and rebinds the matched actor's
// animation slot via rebindSlot. Returns after the first match.
void CModelDisp::actParamNop0(CActParamAnim* param, int enable, int slotIdx) {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == param->mModel) {
            u32 names[3] = {0x10, 0x100000, 0x200000};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(names[i], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
                if (slot->object != NULL) {
                    cf::CfObjectPc* actor = getCfObjectPc(static_cast<cf::CfObjectMove*>(slot->object));
                    const char* res = NULL; // name param from the lookup
                    s32 flag = 0;                    // slot kind for the rebinder
                    // Retail compiles both dispatches as switch statements
                    // (chained cmpi + beq arms).
                    switch (enable) {
                    case 0:
                        switch (slotIdx) {
                        case 0:
                            flag = 0;
                            res = actor->getBdatNameCol11(0);
                            break;
                        case 1:
                            flag = 1;
                            res = actor->getBdatNameCol11(1);
                            break;
                        }
                        if (res != NULL) {
                            rebindSlot(actor, i, res, flag);
                        }
                        break;
                    case 1:
                        switch (slotIdx) {
                        case 0:
                            flag = 0;
                            res = actor->getBdatNameCol7(0);
                            break;
                        case 1:
                            flag = 1;
                            res = actor->getBdatNameCol7(1);
                            break;
                        }
                        if (res != NULL) {
                            rebindSlot(actor, i, res, flag);
                        }
                        break;
                    }
                }
            }
            return;
        }
    }
}

// Slot rebind: when enabled and the arg object reports active (count > 0),
// fetches slot idx's animation-model pointer and rebinds it on field_00's
// model interface (+0xC8 reset, then +0xC4 with the new pointer).
void CModelDisp::rebindSlot(cf::CfObjectPc* actor, s32 idx, const char* name, s32 slotIdx) {
    if (actor == NULL)
        return;
    if (CfModel_UpdateBdat(name) <= 0)
        return;
    {
        // Slot table is addressed word-wise off the sub-object base.
        // animModelPtrs[slotIdx] is the bound model for this slot.
        CModelDispSub* sub = &mSubs[idx];
        if (sub->animModelPtrs[slotIdx] != NULL) {
            sub->mModel->vfuncC8(sub->animModelPtrs[slotIdx]);
            sub->mModel->vfuncC4(sub->animModelPtrs[slotIdx], name, 0);
        }
    }
}

// CScnItemModel slot 0xC8 default: retail keeps this TU's copy (see
// CScnItemModel.hpp).
int CScnItemModel::vfuncC8(CScnItemModel* other) { return 0; }

// Scans sub-objects for one whose mModel matches param's mModel,
// then dispatches getNextChainObj / setParam calls for active slots.
void CModelDisp::driveTransition(CActParamAnim* src, u32 kind, u32, u32, u32) {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == src->mModel) {
            if (sub->animModelPtrs[0] != NULL) {
                sub->actParams[0].field4B4 = sub->actParam.getAnimChain();
                startAnimSlot(&sub->actParams[0], kind, 0, -1, 0);
            }

            if (sub->animModelPtrs[1] != NULL) {
                sub->actParams[1].field4B4 = sub->actParam.getAnimChain();
                startAnimSlot(&sub->actParams[1], kind, 0, -1, 0);
            }

            break;
        }
    }
}

void CModelDisp::startFadeOut() {
    if (mFadeState != FADE_STATE_IDLE) return;
    mFadeState = FADE_STATE_OUT;
    mDoneFlag = 0;
}

// Defined after its callees so -ipa does not fold their bodies into this
// dispatch (retail keeps them as separate bl calls).
// Per-frame state dispatch on mFadeState.
void CModelDisp::tickState() {
    switch (mFadeState) {
    case FADE_STATE_OUT:
        driveFadeOut();
        break;
    case FADE_STATE_ACTIVE:
        updateSlots();
        flushSlotAnims();
        break;
    case FADE_STATE_IN:
        driveFadeIn();
        break;
    }
}
