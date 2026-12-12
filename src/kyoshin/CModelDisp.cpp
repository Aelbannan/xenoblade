// Auto-scaffolded catalog TU for kyoshin/CModelDisp
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/CModelDisp.hpp"
// CfObjectImplMove.hpp (via harness_catalog) declares the canonical extern "C"
// void* form of startEnumObjects; CModelDispEquip.hpp re-declares it with a
// typed prototype, which MWCC rejects as an illegal extern-"C" overload.
// Rename the typed decl out of the way for the include; call sites below then
// bind to the canonical void* form (same retail name).
#define startEnumObjects dispEnumListFill_typed
#define getPlayer__Q22cf13CfGameManagerFi dispGetPlayer_typed
#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#undef startEnumObjects
#undef getPlayer__Q22cf13CfGameManagerFi
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CfObjectMoveHelpers.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

void ModelDispUpdateSlots(CModelDisp* self);
__declspec(noinline) void ModelDispFlushSlotAnims(CModelDisp* self);
__declspec(noinline) void ModelDispDriveFadeIn(CModelDisp* self);
__declspec(noinline) void ModelDispDriveFadeOut(CModelDisp* self);


// Static helper inlined by -ipa file: its inner loops carry PARAMETER bounds,
// so MWCC keeps them as mtctr/bdnz countdown loops even after the call-site
// constants 2/8 are folded (direct constant-bound loops would fully unroll).
static void ClearSubWords(CModelDispSub* sub, int c1, int c2) {
    u8 j;
    for (j = 0; j < c1; j++) {
        (&sub->mFlagFD0)[j] = 0;
    }
    for (j = 0; j < c2; j++) {
        // Retail zeroes 8 words at 0xFD8, spilling 8 bytes past the 0xFF0
        // stride (the tail member is only 0x18 bytes) - reproduced verbatim.
        ((u32*)sub->_FD8)[j] = 0;
    }
}

// Word-clearing view used by the constructor loop. The retail loop base
// pointer walks this + i*0xFF0 (NOT the sub-object base at +8), so the
// cleared words sit at these raw offsets.
struct CModelDispCtorWords {
    u8 _00[0x08];
    void* w08;                     // +0x08
    void* w0C;                     // +0x0C
    void* w10;                     // +0x10
    u8 _14[0x550 - 0x14];
    u32 w550;                      // +0x550
    u32 w554;                      // +0x554
};

#pragma push
#pragma optimize_for_size on
CModelDisp::CModelDisp(u8* initParam) : mInitParam(initParam) {

    // Both .sdata2 floats are loaded into registers up front, then stored
    // after the flag-byte initialisation (retail load/store grouping).
    field_2FD8 = 0;
    field_2FDC = lbl_eu_806681E8;
    field_2FE0 = lbl_eu_806681EC;
    field_2FE4 = 1;

    for (u8 i = 0; i < 3; i++) {
        CModelDispCtorWords* w = (CModelDispCtorWords*)((u8*)this + i * 0xFF0);
        w->w08 = NULL;
        w->w0C = NULL;
        w->w10 = NULL;
        w->w554 = NULL;
        w->w550 = 0;

        // Slot pointers at +0xFC8 and flags at +0xFD0 are cleared word-wise
        // off the +8 payload base (retail recomputes the address per word).
        u32* payload = (u32*)&w->w08;
        for (u8 j = 0; j < 2; j++) {
            payload[(0xFC8 / sizeof(u32)) + j] = 0;
        }
        for (u8 j = 0; j < 8; j++) {
            // Zeroes 8 words at +0xFD8, spilling 8 bytes past the 0xFF0
            // stride - reproduced verbatim from retail.
            payload[(0xFD0 / sizeof(u32)) + j] = 0;
        }
    }
}

// Bind the three 0xFF0-strided slot sub-objects (+8 payload) via
// ModelDispTeardownSlot (retail stmw frame + indexed loop).
// extern "C" keeps the call-site relocs at the retail unmangled name;
// noinline keeps -ipa from folding the body into its callers.
__declspec(noinline) void ModelDispTeardownSlot(void* self, CActParamHolder* h);
// Tears down one 0xFF0-stride holder payload: releases both animation-model
// slots and their controllers, unbinds the two act params, flushes the main
// act param, frees all held objects and clears the owner pointer.
void ModelDispTeardownSlot(void* self, CActParamHolder* h) {
    if (h->field_0x00 == NULL) {
        return;
    }
    for (u8 i = 0; i < 2; i++) {
        if (h->animModelPtrs[i] != NULL) {
            // Controller pointer lives in the first word of each act param.
            reinterpret_cast<CActParamAnim*>(&h->actParams[i])->initAnimState();
        }
    }
    Scn_IsAnimActiveOrNull((CScnItemModel*)h->unk_55C);
    h->unk_55C = NULL;
    for (u8 i = 0; i < 2; i++) {
        if (h->animModelPtrs[i] != NULL) {
            Scn_IsAnimActiveOrNull((CScnItemModel*)h->animModelPtrs[i]);
            h->animModelPtrs[i] = NULL;
        }
    }
    releaseAnimObj(&h->actParam, h->field_0x04);
    releaseAnimObj(&h->actParam, h->field_0x08);
    reinterpret_cast<CActParamAnim*>(&h->actParam)->initAnimState();
    Scn_IsAnimActiveOrNull((CScnItemModel*)h->field_0x04);
    Scn_IsAnimActiveOrNull((CScnItemModel*)h->field_0x08);
    Scn_IsAnimActiveOrNull((CScnItemModel*)h->field_0x00);
    h->field_0x00 = NULL;
}
#pragma pop
#pragma optimize_for_size on  // -O4,s keeps the stmw frame and the rolled loop
void ModelDispTeardownAll(CModelDisp* self) {
    for (u8 i = 0; i < 3; i++)
        ModelDispTeardownSlot(self, (CActParamHolder*)((u8*)self + i * 0xFF0 + 8));
}
#pragma optimize_for_size off

int ModelDispGetDoneFlag(void* self) { return ((CModelDisp*)self)->field_2FE4; }

// retail: if (field_2FD8 == 2) { field_2FD8 = 3; field_2FE4 = 0; }
void ModelDispStartFadeIn(CModelDisp* self) {
    if (self->field_2FD8 == 2) {
        self->field_2FD8 = 3;
        self->field_2FE4 = 0;
    }
}

// Advances field_2FE0 by lbl_eu_806681E8 each call. When it reaches
// lbl_eu_806681F4, decrements field_2FDC by lbl_eu_806681F8 (clamped to
// lbl_eu_806681EC) and calls each sub-object's vmethod (+0x48).
__declspec(noinline) void ModelDispDriveFadeOut(CModelDisp* self) {
    // Inline .sdata2 constants give the retail f-register assignment:
    // increment -> f1, threshold -> f0, timer -> f2.
    f32 t = self->field_2FE0 + lbl_eu_806681E8;
    self->field_2FE0 = t;
    if (t >= lbl_eu_806681F4) {
        // Named locals color in declaration order (f0, f1, f2):
        // floor -> f0, dec -> f1, cur -> f2; cur is assigned before dec so
        // the alpha load emits first (retail order).
        f32 floorV = lbl_eu_806681EC;
        f32 dec;
        f32 cur;
        cur = self->field_2FDC;
        dec = lbl_eu_806681F8;
        f32 a = cur - dec;
        self->field_2FDC = a;
        if (a < floorV) {
            self->field_2FDC = floorV;
            self->field_2FD8 = 2;
            self->field_2FE4 = 1;
        }

        // Iterate over 3 sub-objects and call vmethod (+0x48) on the
        // controller pointer with the current display alpha.
        for (u8 i = 0; i < 3; i++) {
            CModelDispSub* sub = &self->mSubs[i];
            if (sub->mpController != NULL) {
                ((CScnItemModel*)sub->mpController)->vfunc48(self->field_2FDC);
            }
        }
    }
}

// Retail: the compiler-emitted member-array teardown destroys the three
// sub-objects, then frees the object when the delete flag is set.
// -O4,s gives the retail stmw/lmw two-register save frame.
#pragma push
#pragma optimize_for_size on
CModelDisp::~CModelDisp() {
}
#pragma pop

// Fade-in driver: advances field_2FDC toward lbl_eu_806681E8 (the target
// value); once past it, clamps and calls each active slot's vmethod (+0x48)
// with the current alpha.
__declspec(noinline) void ModelDispDriveFadeIn(CModelDisp* self) {
    self->field_2FDC += lbl_eu_806681F8;
    // lhs/right order matters for MWCC's fcmpo operand allocation
    if (self->field_2FDC > lbl_eu_806681E8) {
        self->field_2FDC = lbl_eu_806681E8;
        self->field_2FD8 = 0;
        self->field_2FE4 = 1;
    }

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &self->mSubs[i];
        if (sub->mpController != NULL) {
            // vmethod at vtable +0x48 takes the current alpha
            ((CScnItemModel*)sub->mpController)->vfunc48(self->field_2FDC);
        }
    }
}


#pragma push
#pragma optimize_for_size on
// Main per-frame update for the three 0xFF0-strided display slots: resolves
// each slot's actor from the enum list, validates it through the actor's
// controller vtable chain, (re)builds the display model + two animation
// objects, applies per-slot colors, and rearms the slot timer (150 frames).
__declspec(noinline) void ModelDispUpdateSlots(CModelDisp* self) {
    // The four slot names are adjacent NUL-terminated literals in retail
    // .rodata, in BBB / FFF / AAA / core order.
    u32 names[3];
    // Post-increment loads fold the base materialization into the first
    // access (retail: lis + lwzu + +4/+8 displacements).
    const u32* src = lbl_eu_80507CD0;
    names[0] = *src++;
    names[1] = *src++;
    names[2] = *src++;
    for (u8 i = 0; i < 3; i++) {
        CActParamHolder* h = (CActParamHolder*)((u8*)self + i * 0xFF0 + 8);
        CfEnumListHolder holder;
        startEnumObjects((CModelDispEnumList*)holder.get(), names[i], 0);
        if (((CModelDispEnumList*)holder.get())->field_620 == 0) {
            ModelDispTeardownSlot(self, h);
            continue;
        }
        CModelDispSlot* slot = getEntryAt((CModelDispEnumList*)holder.get(), 0);
        if (slot->field_04 == NULL) {
            continue;
        }
        CModelDispActor* actor = getCfObjectPc(slot->field_04);
        // Retail tests actor twice: once branching on the pointer itself,
        // once materializing ok via the subic/subfe carry trick.
        int ok = actor != NULL;
        CActParamAnimView* ap;
        u32 charId = 0;
        if (actor != NULL) {
            charId = actor->field_3F2C;
            if (charId == 0)
                ok = false;
            s16 idx = CfObjectMove_getSubB0FieldA((cf::CfObjectMove*)&actor->move[0]);
            CModelDispParamSlot* table = CfRes_getPcGridEntry(idx, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (reinterpret_cast<cf::CfObject*>(&actor->move[0])->CfObject_getSlotBits(j) == 0)
                    continue;
                CModelDispParamSlot* ps = &table[j];
                if (reinterpret_cast<CModelDispNameParam*>(ps->field_2C->getResourceBase((ResInfoEntry*)ps, actor->field_3F28)) == NULL) {
                    ok = false;
                    break;
                }
            }
            if (actor->field_3F30 == 0 ||
                reinterpret_cast<u32>(reinterpret_cast<cf::CfObjectModel*>(&actor->move[0])->CfObjectModel_getAnimState()) == 0)
                ok = false;
            CModelDispParamSlot* e = CfRes_getArrayElem18Idx(idx);
            if (e->field_2C->getResourceBase((ResInfoEntry*)e, 0) == NULL)
                ok = false;
            if (e->field_2C->isInUse((ResInfoEntry*)e) == 0)
                ok = false;
            if (reinterpret_cast<cf::CfObjectModel*>(&actor->move[0])->CfObjectModel_getAnimFlags() == 0)
                ok = false;
        }
        // Retail gate: rebuild when the slot is empty and the actor validated
        // (field_00 == NULL && ok); tear down when occupied-but-invalid. Both
        // paths share the trailing holder dtor; the second condition re-tests
        // both values like the retail branch chain.
        if (h->field_0x00 == NULL && ok != false) {
            // Build: create the display model and rebind both anim slots.
            h->field_0x00 = Scn_SetupAnim((u32)self->mInitParam, charId, -1, 1);
            ((CScnItemModel*)h->field_0x00)->vfunc64(0);
            u32 stateBits = reinterpret_cast<cf::CfObject*>(&actor->move[0])->CfObject_getSlotBits(1);
            ((CModelDispSub*)h)->mFlagFD4 = (stateBits >> 10) & 0x3FF;
            s16 idx2 = CfObjectMove_getSubB0FieldA((cf::CfObjectMove*)&actor->move[0]);
            CModelDispParamSlot* table2 = CfRes_getPcGridEntry(idx2, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (reinterpret_cast<cf::CfObject*>(&actor->move[0])->CfObject_getSlotBits(j) != 0) {
                    CModelDispParamSlot* ps = &table2[j];
                    CModelDispNameParam* p = reinterpret_cast<CModelDispNameParam*>(ps->field_2C->getResourceBase((ResInfoEntry*)ps, actor->field_3F28));
                    simAttachModel((CScnItemModel*)h->field_0x00, p);
                    u32 bits = reinterpret_cast<cf::CfObject*>(&actor->move[0])->CfObject_getSlotBits(j);
                    // Slot words are addressed word-wise off the holder base.
                    ((CModelDispSub*)((u32*)h + j))->mFlagFD0 = (bits >> 10) & 0x3FF;
                }
            }
            h->field_0x04 = initMcaFile((u32)self->mInitParam, actor->field_3F30,
                                          (char*)"BBB");
            h->field_0x08 = initMcaFile(
                (u32)self->mInitParam,
                reinterpret_cast<u32>(reinterpret_cast<cf::CfObjectModel*>(&actor->move[0])->CfObjectModel_getAnimState()), (char*)"FFF");
            reinterpret_cast<CActParamAnim*>(&h->actParam)->initAnimState();
            attachAnimObj(&h->actParam, (CScnItemModel*)h->field_0x00,
                          h->field_0x08,
                          reinterpret_cast<u32>(reinterpret_cast<cf::CfObjectModel*>(&actor->move[0])->CfObjectModel_getAnimState()));
            pushAnimNode(&h->actParam, h->field_0x04, actor->field_3F30);
            // Clear act-param flag bit 8, then restart its chain buffer.
            ((CDispHolderWordView*)h)->flags18 &= ~0x100;
            startAnimSlot(reinterpret_cast<CActParamAnim*>(&h->actParam), 1, 0, -1, 0);
            // Per-slot color triple (f1 differs when the weapon id is 6).
            f32 f0 = lbl_eu_806681EC;
            f32 f1 = lbl_eu_806681EC;
            f32 f2 = lbl_eu_806681EC;
            switch (i) {
            case 0:
                f0 = -0.7f;
                break;
            case 1:
                f0 = -2.0f;
                f2 = -1.0f;
                break;
            case 2:
                f0 = 0.3f;
                f2 = -1.0f;
                break;
            }
            if (actor->field_3F28 == 6) {
                switch (i) {
                case 0:
                    f1 = 0.25f;
                    break;
                case 1:
                    f1 = 0.1f;
                    break;
                case 2:
                    f1 = 0.1f;
                    break;
                }
            }
            // 4-element buffer (retail frame reserves 0x10 bytes here; only
            // the RGB triple is stored).
            f32 vec[4];
            vec[0] = f0;
            vec[1] = f1;
            vec[2] = f2;
            setAnimSubPos((CActParamAnim*)&h->actParam, (const CActParamAnimData3*)vec);
            ((CDispHolderWordView*)h)->flags18 |= 0x160;
            ((CDispHolderWordView*)h)->owner10 = self;
            ((CDispHolderWordView*)h)->owner40 = self;
            CModelDispParamSlot* e3 = CfRes_getArrayElem18Idx(idx2);
            if (actor->field_3F08 & 0x1000) {
                h->animModelPtrs[0] =
                    Scn_SetupAnimDefault((u32)self->mInitParam, reinterpret_cast<CModelDispNameParam*>(e3->field_2C->getResourceBase((ResInfoEntry*)e3, 0)));
                if (h->animModelPtrs[0] != NULL) {
                    ((CScnItemModel*)h->field_0x00)->vfuncC4(
                        (CScnItemModel*)h->animModelPtrs[0],
                        reinterpret_cast<const char*>(CfObjectMove_getBdatNameCol7((cf::CfObjectMove*)&actor->move[0], 0)), 0);
                }
            }
            if (actor->field_3F08 & 0x2000) {
                h->animModelPtrs[1] =
                    Scn_SetupAnimDefault((u32)self->mInitParam, reinterpret_cast<CModelDispNameParam*>(e3->field_2C->getResourceBase((ResInfoEntry*)e3, 0)));
                if (h->animModelPtrs[1] != NULL) {
                    ((CScnItemModel*)h->field_0x00)->vfuncC4(
                        (CScnItemModel*)h->animModelPtrs[1],
                        reinterpret_cast<const char*>(CfObjectMove_getBdatNameCol7((cf::CfObjectMove*)&actor->move[0], 1)), 0);
                }
            }
            if (actor->field_3F08 & 0x20000 &&
                reinterpret_cast<cf::CfObjectModel*>(&actor->move[0])->CfObjectModel_getAnimFlags() != 0) {
                CModelDispMca mca;
                __ct__CMcaFile(
                    &mca, reinterpret_cast<cf::CfObjectModel*>(&actor->move[0])->CfObjectModel_getAnimFlags());
                h->unk_55C = (CModelDispObj*)Scn_InitGlobalA((u32)self->mInitParam, mca.mDataAdj,
                                           (char*)"AAA");
                for (u8 j = 0; j < 2; j++) {
                    CScnItemModel* mp = (CScnItemModel*)h->animModelPtrs[j];
                    if (mp != NULL && h->unk_55C != NULL) {
                        ap = &h->actParams[j];
                        ap->field_0x378 = j;
                        AnimGame_SetStateFlags((cf::CActParamAnimGame*)ap);
                        attachAnimObj(
                            ap, mp, h->unk_55C,
                            reinterpret_cast<cf::CfObjectModel*>(&actor->move[0])->CfObjectModel_getAnimFlags());
                        startAnimSlot(reinterpret_cast<CActParamAnim*>(ap), 1, 0, -1, 0);
                    }
                }
            }
            // Weapon-id-8 gate: announce via the actor's battle sub-object.
            if (actor->field_3F28 == 8 &&
                cf::CfGameManager::getQueuedFileEventCount() >= 0x167) {
                reinterpret_cast<CScnItemModel*>(actor->field_3F34)->vfunc28("core", 0);
            }
            h->timer = 150;
            ((CScnItemModel*)h->field_0x00)->vfunc48(self->field_2FDC);
            ((CScnItemModel*)h->field_0x00)->vfunc9C(3, 0);
            ModelDispFlushSlotAnims(self);
        } else if (h->field_0x00 != NULL && ok == false) {
            ModelDispTeardownSlot(self, h);
        }
    }
}
#pragma pop

// Retail 0x801FBFD8: fetches the pose block for this display's init param,
// builds two vec3 temps with writeVec3f, applies them to the pose via
// ScnCamPointAt, then runs the fade-in state (ModelDispUpdateSlots).
// optimize_for_size gives the retail _savegpr_29/_restgpr_29 helper frame
// (-O4,p would emit individual stw/lwz pairs).
#pragma push
#pragma optimize_for_size on
void ModelDispInitPoseSlots(CModelDisp* self) {
    f32 vecB[3]; // sp+0x14 in retail
    f32 vecA[3]; // sp+0x08 in retail
    // Retail keeps Scn_FindCamItem's pose and the FIRST writeVec3f dest
    // pointer live across calls; the SECOND dest flows straight into arg3.
    void* pVecA;
    void* pose = Scn_FindCamItem(self->mInitParam, -1);
    void* pVecB;
    pVecA = writeVec3f(&vecA[0], lbl_eu_806681EC, lbl_eu_806681E8, lbl_eu_806681EC);
    pVecB = writeVec3f(&vecB[0], lbl_eu_806681EC, lbl_eu_806681F0, lbl_eu_806681F4);
    ScnCamPointAt(pose, lbl_eu_806681EC, pVecB, pVecA);
    ModelDispUpdateSlots(self);
}
#pragma pop

// CScnItemModel slot 0xC4 default: retail keeps this TU's copy (see
// CScnItemModel.hpp).
int CScnItemModel::vfuncC4(CScnItemModel* other, const char* name, const ml::CMat34* mtx) { return 0; }

// Retail 0x801FCAC8: for each active slot, restart its chain buffer once
// (guarded by the signed countdown at +0x550), then flush it via
// tickAnimFrame. Resetting the countdown to 150 throttles the restart.
// -O4,s keeps the stmw/lmw four-register save frame.
#pragma push
#pragma optimize_for_size on
__declspec(noinline) void ModelDispFlushSlotAnims(CModelDisp* self) {
    CModelDispSub* sub;
    for (u8 i = 0; i < 3; i++) {
        sub = (CModelDispSub*)((u8*)self + i * 0xFF0);
        CModelDispSub* realSub = &self->mSubs[i];
        if (realSub->mpController == NULL) {
            continue;
        }
        if (realSub->mTimer548 <= 0) {
            startAnimSlot(reinterpret_cast<CActParamAnim*>(&realSub->mObj0C), 1, 0, -1, 0);
            realSub->mTimer548 = 150;
        }
        tickAnimFrame((CActParamAnimView*)((u8*)sub + 0x14));
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on
// Slot rebind scan (ModelDispRebindSlot caller): finds the sub-object whose bound
// model pointer matches param->field_0x3A0, enumerates the object list
// filtered by the per-slot type table, and rebinds the matched actor's
// animation slot via ModelDispRebindSlot. Returns after the first match.
// Defined BEFORE ModelDispRebindSlot and declared noinline so -ipa does not
// fold the callee's body into this dispatch (retail keeps a bl).
// Defined BEFORE ModelDispRebindSlot and declared noinline so -ipa does not
// fold the callee's body into this dispatch (retail keeps a bl).
__declspec(noinline) void ModelDispRebindSlot(CModelDisp* self, s32 enable,
                                                   s32 idx, void* arg,
                                                   s32 slotIdx);
void CModelDisp::actParamNop0(CModelDispParent* param, int enable, int slotIdx) {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &this->mSubs[i];
        if (sub->mpController == param->field_0x3A0) {
            u32 names[3];
            // Post-increment loads fold the base materialization into the
            // first access (retail: lis + lwzu + +4/+8 displacements).
            const u32* src = lbl_eu_80507CDC;
            names[0] = *src++;
            names[1] = *src++;
            names[2] = *src++;
            CfEnumListHolder holder;
            startEnumObjects((CModelDispEnumList*)holder.get(), names[i], 0);
            if (((CModelDispEnumList*)holder.get())->field_620 >= 1) {
                CModelDispSlot* slot = getEntryAt((CModelDispEnumList*)holder.get(), 0);
                if (slot->field_04 != NULL) {
                    CModelDispActor* actor = getCfObjectPc(slot->field_04);
                    const char* res = NULL; // name param from the lookup
                    s32 flag = 0;                    // slot kind for the rebinder
                    // Retail compiles both dispatches as switch statements
                    // (chained cmpi + beq arms).
                    switch (enable) {
                    case 0:
                        switch (slotIdx) {
                        case 0:
                            flag = 0;
                            res = CfObjectMove_getBdatNameCol11((cf::CfObjectMove*)&actor->move[0], 0);
                            break;
                        case 1:
                            flag = 1;
                            res = CfObjectMove_getBdatNameCol11((cf::CfObjectMove*)&actor->move[0], 1);
                            break;
                        }
                        if (res != NULL) {
                            ModelDispRebindSlot(this, (s32)actor, i, (void*)res, flag);
                        }
                        break;
                    case 1:
                        switch (slotIdx) {
                        case 0:
                            flag = 0;
                            res = CfObjectMove_getBdatNameCol7((cf::CfObjectMove*)&actor->move[0], 0);
                            break;
                        case 1:
                            flag = 1;
                            res = CfObjectMove_getBdatNameCol7((cf::CfObjectMove*)&actor->move[0], 1);
                            break;
                        }
                        if (res != NULL) {
                            ModelDispRebindSlot(this, (s32)actor, i, (void*)res, flag);
                        }
                        break;
                    }
                }
            }
            return;
        }
    }
}
#pragma pop

// Slot rebind: when enabled and the arg object reports active (count > 0),
// fetches slot idx's animation-model pointer and rebinds it on field_00's
// model interface (+0xC8 reset, then +0xC4 with the new pointer).
#pragma push
#pragma optimize_for_size on
__declspec(noinline) void ModelDispRebindSlot(CModelDisp* self, s32 enable, s32 idx, void* arg, s32 slotIdx) {
    if (enable == 0)
        return;
    if (CfModel_UpdateBdat(arg) <= 0)
        return;
    {
        // Slot table is addressed word-wise off the sub-object base.
        // mSlotPointers[slotIdx] is the bound model for this slot.
        CModelDispSub* sub = &self->mSubs[idx];
        if (sub->mSlotPointers[slotIdx] != NULL) {
            ((CScnItemModel*)sub->mpController)->vfuncC8((CScnItemModel*)sub->mSlotPointers[slotIdx]);
            ((CScnItemModel*)sub->mpController)->vfuncC4((CScnItemModel*)sub->mSlotPointers[slotIdx], reinterpret_cast<const char*>((CModelDispNameParam*)arg), 0);
        }
    }
}
#pragma pop

// CScnItemModel slot 0xC8 default: retail keeps this TU's copy (see
// CScnItemModel.hpp).
int CScnItemModel::vfuncC8(CScnItemModel* other) { return 0; }

#pragma push
#pragma optimize_for_size on
// Scans sub-objects for one whose mpController matches param's field_0x3A0,
// then dispatches getNextChainObj / setParam calls for active slots.
void CModelDisp::driveTransition(void* src, u32 kind, u32, u32, u32) {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &this->mSubs[i];
        if ((u32)sub->mpController == *(u32*)((u8*)src + 0x3A0)) {
            if (sub->mSlotPointers[0] != NULL) {
                sub->mActParams[0].field4B4 = (u32)getAnimChain(&sub->mObj0C);
                startAnimSlot(reinterpret_cast<CActParamAnim*>(&sub->mActParams[0]), (int)kind, 0, -1, 0);
            }

            if (sub->mSlotPointers[1] != NULL) {
                sub->mActParams[1].field4B4 = (u32)getAnimChain(&sub->mObj0C);
                startAnimSlot(reinterpret_cast<CActParamAnim*>(&sub->mActParams[1]), (int)kind, 0, -1, 0);
            }

            break;
        }
    }
}
#pragma pop

void ModelDispStartFadeOut(void* self) {
    if (((CModelDisp*)self)->field_2FD8 != 0) return;
    ((CModelDisp*)self)->field_2FD8 = 1;
    ((CModelDisp*)self)->field_2FE4 = 0;
}

// Defined after its callees so -ipa does not fold their bodies into this
// dispatch (retail keeps them as separate bl calls).
// Per-frame state dispatch on field_2FD8.
void ModelDispTickState(CModelDisp* self) {
    switch (self->field_2FD8) {
    case 1:
        ModelDispDriveFadeOut(self);
        break;
    case 2:
        ModelDispUpdateSlots(self);
        ModelDispFlushSlotAnims(self);
        break;
    case 3:
        ModelDispDriveFadeIn(self);
        break;
    }
}
