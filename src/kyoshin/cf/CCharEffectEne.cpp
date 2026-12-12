// Auto-scaffolded catalog TU for kyoshin/cf/CCharEffectEne
// High-level C++ reconstruction from retail ASM.

#include <types.h>
#include "kyoshin/cf/CCharEffectEne.hpp"
#include "kyoshin/cf/CCharEffect.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cfsys/CfObjectImplPc.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

// name-guess: 44-entry id table used by ChEff_LoadNpcA_CD04.
static const u16 sNpcEffectIds[44] = {
    0x0079, 0x0051, 0x0065, 0x0201, 0x0202, 0x0203, 0x0204, 0x0205,
    0x0206, 0x020F, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x00A7, 0x00A6, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0055, 0x0056, 0x0057, 0x0052,
    0x0059, 0x0058, 0x0246, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x005A, 0x0054, 0x0053, 0x0000,
};

// Retail .rodata interleaves an unreferenced "cf::CCharEffectEne" string after each
// table (0x80501EA0/F10/F80) whose producer is not yet decompiled, so these three
// tables stay retail-label externs until it is (OPUS-T-CCHAREFFECTENE-REGAIN).
extern "C" const u16 lbl_eu_80501EB8[44];
extern "C" const u16 lbl_eu_80501F28[44];
extern "C" const u16 lbl_eu_80501F98[44];


extern "C" void setChild34Sc_(void* obj, const void* src);
// setChildF50G_ / simGetLeafDist7B0 are owned by kyoshin/cf/CCharEffect.hpp
// (canonical u8* form); do not redeclare here (MWCC 10197).

// CCharEffectEne layout (inherits CCharEffect, vptr at 0)
struct CCharEffectEne {
    u8 pad_000[0x26C];
    u16 mFlags;
    u8 pad_26E[0x2E];
    cf::CfObjectMove* mManager; // +0x29C: CfObjectMove sub-object (vtable __vt__Q22cf12CfObjectMove); +0x220 = CfObjectMove_loadResourceById
};

cf::CCharEffectEne::CCharEffectEne() {
    mFlags |= 1;
}

cf::CfObjectEff* ChEff_LoadNpcA_CD04(CCharEffectEne* effect, u32 index, s32 mode) {
    cf::CfObjectEff* result = nullptr;
    if (mode < 0) {
        u16 entry = sNpcEffectIds[index];
        if (entry != 0) {
            if (entry < 0x200) {
                result = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(entry));
            } else {
                result = static_cast<cf::CfObjectEff*>(effect->mManager->CfObjectMove_loadResourceById(entry - 0x200));
            }
        }
    } else {
        result = static_cast<cf::CfObjectEff*>(effect->mManager->CfObjectMove_loadResourceById((u32)mode));
    }
    return result;
}

cf::CfObjectEff* ChEff_LoadRes_CD9C(CCharEffectEne* effect, u32 index, s32 mode) {
    cf::CfObjectEff* obj = nullptr;
    if (mode < 0) {
        u16 entry = lbl_eu_80501EB8[index];
        if (entry != 0) {
            obj = static_cast<cf::CfObjectEff*>(effect->mManager->CfObjectMove_loadResourceById(entry));
        }
    } else {
        obj = static_cast<cf::CfObjectEff*>(effect->mManager->CfObjectMove_loadResourceById((u32)mode));
    }
    if (obj != nullptr) {
        bindPartnerO_(obj, (u8*)effect->mManager, (u8*)0);
    }
    return obj;
}

cf::CfObjectEff* ChEff_LoadActorA_CE44(CCharEffectEne* effect, u32 index, s32 mode) {
    cf::CfObjectEff* obj = nullptr;
    if (mode < 0) {
        u16 entry = lbl_eu_80501F28[index];
        if (entry != 0) {
            obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(entry));
        }
    } else {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createBattleActor((u32)mode, 0));
    }
    if (obj != nullptr) {
        bindPartnerO_(obj, (u8*)effect->mManager, (u8*)0);
    }
    return obj;
}

cf::CfObjectEff* ChEff_LoadNpcBind_CED0(CCharEffectEne* effect, u32 index, s32 mode) {
    cf::CfObjectEff* obj = nullptr;
    if (mode < 0) {
        u16 entry = lbl_eu_80501F98[index];
        if (entry != 0) {
            if (entry < 0x200) {
                obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(entry));
                if (obj != nullptr) {
                    bindPartnerO_(obj, (u8*)effect->mManager, (u8*)0);
                }
            } else {
                obj = static_cast<cf::CfObjectEff*>(effect->mManager->CfObjectMove_loadResourceById(entry - 0x200));
            }
        }
    } else {
        obj = static_cast<cf::CfObjectEff*>(effect->mManager->CfObjectMove_loadResourceById((u32)mode));
    }
    return obj;
}

void ChEff_Dispatch_CF90(CCharEffectEne* effect, void* target, u32 type, u32 flags) {
    cf::CfObjectMove* mgr;
    cf::CfObjectImplPcTgt* data;
    void* dataSrc;
    u32 bitFlag, subtype;
    mgr = effect->mManager;
    dataSrc = mgr->mSubObj98;
    if (dataSrc == nullptr) return;
    bitFlag = (flags >> 7) & 1;
    subtype = flags & 0x7F;
    dataSrc = nullptr;
    if (mgr != nullptr) {
        mgr = (cf::CfObjectMove*)((u8*)mgr - 0x3E9C);
    }
    data = nullptr;
    if (type == 0xA || type == 0xC || type == 0xE || type == 0x19 || subtype == 2) {
        data = ((cf::CfObjectImplPc18*)mgr)->field_4594;
    } else if (type == 0xB || type == 0xD || type == 0xF || subtype == 3) {
        data = ((cf::CfObjectImplPc18*)mgr)->field_4598;
    }
    if (data != nullptr) {
        dataSrc = reinterpret_cast<void*>(data->vfA8());
    }
    bindPartnerO_((cf::CfObjectEff*)target, (u8*)effect->mManager, (u8*)(u32)(uintptr_t)dataSrc);
    reinterpret_cast<cf::CfObjectEff*>(target)->setEffLockFg_(bitFlag);
    setChild34Sc_(target, &effect->mManager->mSubObj98->mScale304);
    setChildF50G_(target, simGetLeafDist7B0((CScnItemModel*)effect->mManager->mSubObj98));
}
