#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// cf::CfObjectImplEne itself is declared in kyoshin/cfsys/CfObjectImpl.hpp.

namespace cf {

// Battle-actor result of lookupCA0By45C0: u16 flag word at +0xA0 (bit 0 tested
// by CfObjectImplEne::scanTimelineCount).
struct CfObjectImplEneActor {
    u8 _pad00[0xA0];                         // 0x00-0x9F
    u16 field_A0;                            // 0xA0
};

// Object at field_14->field_C4: float written at +0x50C.
// Result of getEffOwner(self->field_14): u16 flag word at +0x45CA.
struct CfObjectImplEneFlag {
    u8 _pad00[0x45CA];                       // 0x00-0x45C9
    u16 field_45CA;                          // 0x45CA
};

// Position block returned by the vtable[0x128] target objects: x/y/z floats.
struct CfImplEnePos {
    u8 _pad00[0x0C];                         // 0x00-0x0B
    float field_0C;                          // 0x0C (x)
    u8 _pad10[0x1C - 0x10];                  // 0x10-0x1B
    float field_1C;                          // 0x1C (y)
    u8 _pad20[0x2C - 0x20];                  // 0x20-0x2B
    float field_2C;                          // 0x2C (z)
};

// Result of CBattleManager::CBattleMan_FetchVisionObj: two id words compared against
// battleObj->field_3F10.
struct CfImplEneTarget {
    u32 field_00;                            // 0x00
    u32 field_04;                            // 0x04
};

} // namespace cf

// ---------------------------------------------------------------------------
// C-ABI imports (retail symbols are unmangled).
// ---------------------------------------------------------------------------
extern "C" {
void CharEffInit(void* a, void* b, void* c);
void attachOwner(void* self, void* owner);
void* lookupCA0By45C0(void* self);
int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
void schedClearFlag15Update(CSchedule* self);
void schedAttachChildSlot(CSchedule* self, CScheduleChild* child);
void schedDetachChildSlot(CSchedule* self, CScheduleChild* child);

void* CfRes_findEntryById(void* self, u32 id);
extern u32 gEffectSystem[];
extern "C" void* EffRoot_AddSchedReq(void* mgr, void* bdat, void* global, int r6, int r7, int r8);
void schedReleaseAllItems(CSchedule* self);

// TU-local view of CREvtEffect.hpp's CEffectInst (only fields touched here).
// Copied verbatim for layout; CREvtEffect.hpp itself is not includable here
// (its __ptmf_null clashes with CVision.hpp's when co-visible).
struct CEffectInst {
    /* 0x00 */ u16 mFlags;
    /* 0x02 */ u8 mPad2[0x12];
    /* 0x14 */ void* mParent;
    /* 0x18 */ u8 mPad18[0x4];
    /* 0x1C */ s32 mRot[3];
    /* 0x28 */ s32 mRotScaled[3];
    /* 0x34 */ s32 mScale[3];
    /* 0x40 */ s32 mScale2[3];
    /* 0x4C */ s32 mFloat4C;
    /* 0x50 */ f32 mPosX;
    /* 0x54 */ u8 mPad54[0x4];
    /* 0x58 */ u8 mPriority;
    /* 0x59 */ u8 mField59;
    /* 0x5A */ u8 mPad5A[0x2];
    /* 0x5C */ s32 mMode;
};

void CPartsChange_ResetBattleEntry(void* obj, int a, int b);
void UIWin_BuildFlagBufRec(u32 a, u32 b, u32 c);
void UIWin_CreateItemMulti(u32 a1, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, u32 a7, u32 a8, u32 a9);
}
void* CfRes_getInstPtr224();
void CfObjectMove_setRegionAttached(void* obj, int flag);

// C++-mangled imports (declared so MWCC emits the retail mangled names).
extern "C" void* getEffOwner____FPv(void* obj);

// findObjectById__Fi is declared (void* return) by code_802B8A3C.hpp via
// CBattleManager.hpp - same mangled name, do not redeclare here.

