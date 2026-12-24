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



}
class CScn;
CScn* CfRes_getScene();

// C-linkage validity check used by updateEffect_/teardownEff__ (returns the
// object when it is still live, 0 when it has been released).
#include "kyoshin/code_800B06A4Api.hpp"

class IEffectAct;
struct ResInfoEntry;
namespace cf {
class CfObjectEff;
class CfObjectModel;
}


namespace cf {

// Effect sources are ResInfoEntry records (cf. CfRes_getMapObjEntry's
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
    // 0x70-0x8F live in CfObject: mResToken (packed type/id, top 5 bits =
    // type), mObjectId, mObjectName/
    // mObjectNameLen (effect name), mDataIndex (effect count; createEffect_
    // passes count-1), field_0x8E (ptmf-table dispatch counter).
    // 0x90: CScheduleChild sub-object (vptr only).
    CSchedule* mSchedule;    // 0x94 effect schedule (EffRoot_AddSchedReq)
    u8* mResData;            // 0x98 - object (cleared with mCaster in detachResource)
    CfObjectModel* mCaster; // 0x9C - object (setCaster)
    CfObjectModel* mTargetObject; // 0xA0 - target (setTargetObject)
    u16 mEffectFlags;
    u16 mCountDown;
    ResInfoEntry* mResEntry;  // 0xA8 - source object (createEffect_)
    IEffectAct* mCasterAct;    // 0xAC - partner effect act (setCaster)
    IObjectInfo* mListener;   // 0xB0 - owner told by OnScheduleDelete / releaseMoveTargets (IObjectInfo::releaseEffect)
    u8 mIsCreated;             // 0xB4 - effect bound flag (createEffect_)
    u8 _padB5[0xB8 - 0xB5];
    IEffectAct* mParkedAct;    // 0xB8 - parked partner (parkEffectAct)
    CScn* mSceneOverride;          // 0xBC - effect scene override (createEffect_)

    void setResEntry(ResInfoEntry* source) { mResEntry = source; } // name-guess

    // Per-frame update steps, dispatched through sUpdateFuncs[field_0x8E]
    // while the counter is below 2 (retail ptmf entries {0, -1, fn}: plain
    // non-virtual members).
    void createEffect();
    void countDown();
    static void (CfObjectEff::*sUpdateFuncs[2])();

    CfObjectEff();
    virtual ~CfObjectEff();

    // CfObject overrides (retail .text order).
    virtual int initialize(CfObjectImpl* impl);            // 0x58
    virtual void release();                     // 0x68 (effect cleanup)
    virtual void vfunc6C(const ml::CVec3* vec);                        // 0x6C (impl slot-0xA8 notify)
    virtual void setImpl(CfObjectImpl* impl);              // 0x70
    virtual void setVisible(int flag);                         // 0x158
    virtual void setActSpeed(float v);                // 0x88
    virtual void setPos(const ml::CVec3* vec);   // 0x9C
    virtual void warp(const ml::CVec3* vec);     // 0xA8
    virtual void setPosOnGround(const ml::CVec3* pos, float scale); // 0xB4
    virtual void warpToGround(const ml::CVec3* vec, float amount); // 0xB8
    virtual void setPosXZ(float x, float z);               // 0xA0
    virtual void setRot(const ml::CVec3* vec);          // 0xBC
    virtual ml::CVec3* getRot();                            // 0xC0
    virtual void setRotY(float y);                // 0xC4
    virtual float getRotY();                      // 0xCC
    virtual void setRotYDeg(float deg);                  // 0xD0
    virtual float getRotYDeg();                        // 0xD8
    virtual void setObjScale(float value);                 // 0xDC
    virtual float getObjScale();                           // 0xE0
    virtual void update();                        // 0x60 (per-frame effect update)
    virtual int isVisible();    // 0x160 (enabled flag)
    virtual void snapRotYDeg(float deg);                  // 0xD4
    virtual void snapRotY(float value);                  // 0xC8

    // Appended virtuals (retail vtable +0x188..+0x1A4, declaration order).
    virtual u32 hasSchedule();               // +0x188
    virtual void OnScheduleDelete(CSchedule* pSchedule); // +0x18C (also the CScheduleChild slot via @144@)
    virtual void detachSchedule();              // +0x190
    virtual void setScaleLocked(u32 flag);     // +0x194: retail passes the raw u32 bit (Ene CF90 leaves r4 live); a bool param inserts neg/or/srwi +0xC at callers
    virtual bool detachObject(CfObjectModel* obj);       // +0x198
    virtual bool detachResource(u8* arg);       // +0x19C
    virtual void setDestroyFlag(int flag);      // +0x1A0
    virtual bool testEffectFlags(u16 flags);     // +0x1A4

    // Child-schedule setters (retail names are 13-char truncations).
    void setSignal(s8 val);
    void setStepIntervals(float first, float second);
    void setPlaySpeed(float v);
    void setColor(const ml::CCol4* src);
    void setMono(int flag);
    void setScale(const ml::CVec3* scale);
    void setCaster(CfObjectModel* object, IEffectAct* partner);
    void setTargetObject(CfObjectModel* target);

    // Effect-chain walkers (static; retail names are 13-char truncations).
    static void detachFromAll(CfObjectModel* target);
    static void parkEffectAct(IEffectAct* act);
    static void restoreEffectAct(IEffectAct* parked, IEffectAct* act);
};

} // namespace cf
