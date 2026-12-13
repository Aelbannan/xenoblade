#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/core/CSchedule.hpp"

// C-ABI imports used by createEffect_. These retail symbols are unmangled
// C names, so they are declared extern "C" (as CREvtEffect.hpp does) - a
// plain C++ declaration would make MWCC append a mangling suffix to the
// reloc. isGlobalCamFlagSet__Fi is declared in kyoshin/cf/code_800F42AC.hpp
// (extern "C") and included by the cpp.
extern "C" {


    void* CfRes_findEntryById(void* self, u32 id);
    void* CfRes_findKypEntryA(void* self);
    void* CfModel_GetEffOwner(void* obj);
    void* schedFindEntryByKey(void* effect);

}
void* CfRes_getInstPtr224();
void* CfRes_getInstPtr170();
class CScn;
CScn* CfRes_getScene();

// C-linkage validity check used by updateEffect_/teardownEff__ (returns the
// object when it is still live, 0 when it has been released).
int lookupWorkAtAddr(void* obj);

namespace cf {
class CfObjectEff;
}


namespace cf {

// Minimal 3-component float vector used for the position/rotation copies.
struct CfObjectEffVec3 {
    float x;  // 0x00
    float y;  // 0x04
    float z;  // 0x08
};

struct CfObjectEffChild {
    u16 unk0HighTop : 1; // bit 15
    u16 flag4000 : 1;    // bit 14 (0x4000) - synced with slot-0x160 status
    u16 unk0High : 3;    // bits 13-11
    u16 flag400 : 1;     // bit 10 (0x400) - assigned from a flag in setChildFlag_
    u16 unk0Low : 10;    // bits 9-0
    u8 _pad02[0x14 - 0x02];
    u8* field_14;        // 0x14 - partner object (bindPartnerO_)
    u8* field_18;        // 0x18 - resolved partner object (setTargetObj_)
    ml::CVec3 field_1C;  // 0x1C - position (setMoveTargetVec / snapMoveTarget)
    ml::CVec3 mRot;      // 0x28 - rotation (setRotVec / setMoveHeadAngle)
    u32 unk34[3];
    u32 unk40[4];
    float field_50;      // name-guess: retail setChildF50* writes a float at +0x50
    u8 _pad54[0x59 - 0x54];
    u8 unk59;
    u8 _pad5A[0x5C - 0x5A];
    int unk5C;
};

// Effect sources are ResInfoEntry records (cf. CfRes_getInstPtr170's
// ResInfoEntry* cast in CfResObjImpl.cpp): +0x0C is the validity word
// gating the 0x10/0x11 types, +0x2C is the cf::IResInfo whose vtable slot
// 0x40 (cf::IResInfo::isInUse) validates the entry.

// Bases: public CfObject at 0x00, private CScheduleChild at 0x90 (the effect
// registers itself on its child schedule; ~CSchedule calls OnScheduleDelete).
// Retail vtable (0x1A8): CfObject slots 0x00-0x177, the CScheduleChild
// secondary table at +0x178 ({RTTI, -0x90, @144@dtor, @144@OnScheduleDelete}),
// then CfObjectEff's own appended virtuals at +0x188..+0x1A4.
class CfObjectEff : public CfObject, CScheduleChild {
public:
    // 0x70-0x8F live in CfObject: mTarget70 (packed type/id, top 5 bits =
    // type), field_0x74 (manager counter snapshot), mObjectName/
    // mObjectNameLen (effect name), unk8C_3 (effect count; createEffect_
    // passes count-1), field_0x8E (ptmf-table dispatch counter).
    // 0x90: CScheduleChild sub-object (vptr only).
    CfObjectEffChild* mChildEff;  // 0x94
    u8* mField98;            // 0x98 - object (cleared with mField9C in detachBoundO_)
    u8* mField9C;            // 0x9C - object (bindPartnerO_)
    u8* mFieldA0;            // 0xA0 - target (setTargetObj_)
    u16 mFlagsA4;
    u16 mCountA6;
    u8* mFieldA8;            // 0xA8 - source object (createEffect_)
    u8* mFieldAC;            // 0xAC - partner (bindPartnerO_)
    u8* mFieldB0;            // 0xB0 - object cleared by OnScheduleDelete (slot-0xC dispatch)
    u8 mFieldB4;             // 0xB4 - effect bound flag (createEffect_)
    u8 _padB5[0xB8 - 0xB5];
    u8* mFieldB8;            // 0xB8 - detached target (detachTrgPrt_)
    u8* mFieldBC;            // 0xBC - effect manager override (createEffect_)

    // Per-frame update steps, dispatched through sUpdateFuncs[field_0x8E]
    // while the counter is below 2 (retail ptmf entries {0, -1, fn}: plain
    // non-virtual members).
    void createEffect();
    void decCounterA6();
    static void (CfObjectEff::*sUpdateFuncs[2])();

    CfObjectEff();
    virtual ~CfObjectEff();

    // CfObject overrides (retail .text order).
    virtual int CfObject_initialize(CfObjectImpl* impl);            // 0x58
    virtual void CfObject_releaseMoveTargets();                     // 0x68 (effect cleanup)
    virtual void CfObject_UnkVirtualFunc7();                        // 0x6C (impl slot-0xA8 notify)
    virtual void CfObject_setImpl(CfObjectImpl* impl);              // 0x70
    virtual void setPointEnabled(int flag);                         // 0x158
    virtual void CfObject_pushRefreshValue(float v);                // 0x88
    virtual void CfObject_setMoveTargetVec(const ml::CVec3* vec);   // 0x9C
    virtual void CfObject_syncMoveTarget(const ml::CVec3* vec);     // 0xA8
    virtual void CfObject_snapMoveTarget(const ml::CVec3* pos, float scale); // 0xB4
    virtual void CfObject_applyMoveOffset(const ml::CVec3* vec, float amount); // 0xB8
    virtual void CfObject_setPosXZ(float x, float z);               // 0xA0
    virtual void CfObject_setRotVec(const ml::CVec3* vec);          // 0xBC
    virtual void* CfObject_getField48();                            // 0xC0
    virtual void CfObject_setMoveHeadAngle(float y);                // 0xC4
    virtual float CfObject_getMoveHeadAngle();                      // 0xCC
    virtual void CfObject_syncMoveHead(float deg);                  // 0xD0
    virtual float CfObject_getScaledAngle();                        // 0xD8
    virtual void CfObject_setObjScale(float value);                 // 0xDC
    virtual float CfObject_getObjScale();                           // 0xE0
    virtual void CfObject_UnkVirtualFunc4();                        // 0x60 (per-frame effect update)
    virtual int CfObject_UnkVirtualFunc68(const ml::CVec3* vec);    // 0x160 (enabled flag)
    virtual void CfObject_applyMoveYaw(float deg);                  // 0xD4
    virtual void CfObject_setMoveYaw(float value);                  // 0xC8

    // Appended virtuals (retail vtable +0x188..+0x1A4, declaration order).
    virtual u32 hasChildEffs_();               // +0x188
    virtual void OnScheduleDelete(CSchedule* pSchedule); // +0x18C (also the CScheduleChild slot via @144@)
    virtual void detachChildEf();              // +0x190
    virtual void setEffLockFg_(u32 flag);     // +0x194: retail passes the raw u32 bit (Ene CF90 leaves r4 live); a bool param inserts neg/or/srwi +0xC at callers
    virtual bool detachPrtnrA_(u8* obj);       // +0x198
    virtual bool detachBoundO_(u8* arg);       // +0x19C
    virtual void setChildFlag_(int flag);      // +0x1A0
    virtual bool testFlagA4___(u16 flags);     // +0x1A4
};

} // namespace cf
