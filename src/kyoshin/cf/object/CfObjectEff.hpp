#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/core/CSchedule.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"

// C-ABI imports used by createEffect_. These retail symbols are unmangled
// C names, so they are declared extern "C" (as CREvtEffect.hpp does) - a
// plain C++ declaration would make MWCC append a mangling suffix to the
// reloc. isGlobalCamFlagSet__Fi is declared in kyoshin/cf/code_800F42AC.hpp
// (extern "C") and included by the cpp.
extern "C" {


    void* schedFindEntryByKey(void* effect);

}
void* CfRes_getInstPtr224();
char* CfRes_getInstPtr170();
class CScn;
CScn* CfRes_getScene();

// C-linkage validity check used by updateEffect_/teardownEff__ (returns the
// object when it is still live, 0 when it has been released).
int lookupWorkAtAddr(void* obj);

class IEffectAct;
struct ResInfoEntry;
namespace cf {
class CfObjectEff;
class CfObjectModel;
}


namespace cf {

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
    CSchedule* mChildEff;    // 0x94 effect schedule (EffRoot_AddSchedReq)
    u8* mField98;            // 0x98 - object (cleared with mField9C in detachBoundO_)
    CfObjectModel* mField9C; // 0x9C - object (bindPartnerO_)
    CfObjectModel* mFieldA0; // 0xA0 - target (setTargetObj_)
    u16 mFlagsA4;
    u16 mCountA6;
    ResInfoEntry* mFieldA8;  // 0xA8 - source object (createEffect_)
    IEffectAct* mFieldAC;    // 0xAC - partner effect act (bindPartnerO_)
    IObjectInfo* mFieldB0;   // 0xB0 - owner told by OnScheduleDelete / releaseMoveTargets (IObjectInfo::releaseEffect)
    u8 mFieldB4;             // 0xB4 - effect bound flag (createEffect_)
    u8 _padB5[0xB8 - 0xB5];
    IEffectAct* mFieldB8;    // 0xB8 - parked partner (detachTrgPrt_)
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
    virtual void CfObject_UnkVirtualFunc7(const ml::CVec3* vec);                        // 0x6C (impl slot-0xA8 notify)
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
    virtual int CfObject_checkSubReady();    // 0x160 (enabled flag)
    virtual void CfObject_applyMoveYaw(float deg);                  // 0xD4
    virtual void CfObject_setMoveYaw(float value);                  // 0xC8

    // Appended virtuals (retail vtable +0x188..+0x1A4, declaration order).
    virtual u32 hasChildEffs_();               // +0x188
    virtual void OnScheduleDelete(CSchedule* pSchedule); // +0x18C (also the CScheduleChild slot via @144@)
    virtual void detachChildEf();              // +0x190
    virtual void setEffLockFg_(u32 flag);     // +0x194: retail passes the raw u32 bit (Ene CF90 leaves r4 live); a bool param inserts neg/or/srwi +0xC at callers
    virtual bool detachPrtnrA_(CfObjectModel* obj);       // +0x198
    virtual bool detachBoundO_(u8* arg);       // +0x19C
    virtual void setChildFlag_(int flag);      // +0x1A0
    virtual bool testFlagA4___(u16 flags);     // +0x1A4

    // Child-schedule setters (retail names are 13-char truncations).
    void setChildB59__(s8 val);
    void setChildScl__(float first, float second);
    void setChildF50G_(float v);
    void setChildV40__(const f32* src);
    void setChild5CFl_(int flag);
    void setChild34Sc_(const ml::CVec3* scale);
    void bindPartnerO_(CfObjectModel* object, IEffectAct* partner);
    void setTargetObj_(CfObjectModel* target);

    // Effect-chain walkers (static; retail names are 13-char truncations).
    static void notifyDetach_(CfObjectModel* target);
    static void detachTrgPrt_(IEffectAct* act);
    static void reattachTrg__(IEffectAct* parked, IEffectAct* act);
};

} // namespace cf
