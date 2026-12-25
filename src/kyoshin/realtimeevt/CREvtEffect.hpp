#pragma once

#include <types.h>
#include "kyoshin/realtimeevt/CREvtRecord.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/cf/EvtSeqApi.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

class CScnItemAnim;
class IEffectAct;

// Param block passed to the CREvtEffect constructor (r4).
struct CREvtParam : CREvtRecord {
    /* 0x08 */ u8 mPad8[0x04];
    /* 0x0C */ u32 mLangInfo;   // language byte in bits 24..31
    /* 0x10 */ u32 mBdatId;
};

namespace nw4r {
namespace g3d {
struct ChrAnmResult;
struct ResFileData;
}
} // namespace nw4r::g3d

namespace cf {

// realtime-event effect (kind 1, 0x144 bytes).
// Bases (retail vtable 0x805322D8 + RTTI base list 0x80532314): public
// cf::CREvtObj at 0x00, private CScheduleChild at 0x14 (it registers itself
// on the effects it spawns; ~CSchedule calls OnScheduleDelete). The direct
// OnScheduleDelete entry is appended after the CScheduleChild vtable.
class CREvtEffect : public CREvtObj, CScheduleChild {
public:
    CREvtEffect(CREvtParam* param);
    virtual ~CREvtEffect();
    virtual void start();
    virtual void releasePrevAnim();
    virtual CScnItemModel* getModel();
    virtual void updateFrame();
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    void refreshChrAnim();
    bool spawnEffect();
    void updateEffects();
    void initModel(nw4r::g3d::ResFileData* src, const EvtSeqEffectBind* bind);

    // CScheduleChild subobject at 0x14
    // The model has three nodes, "effAtr", "eff" and "effTgt". What their animation says at the current
    // frame goes to mAtr*, mEff* and mTgt*; mAtr* are parameters, not a place.
    /* 0x18 */ void* mPtr18;
    /* 0x1C */ CREvtParam* mParam;
    /* 0x20 */ CScnItemModel* mModel;  // built by createScnItemModelNw4r
    /* 0x24 */ CScnItemAnim* mAnim;
    /* 0x28 */ CScnItemAnim* mPrevAnim;
    /* 0x2C */ const EvtSeqEffectBind* mBind;
    /* 0x30 */ CSchedule* mEffects[32];   // the running effects
    /* 0xB0 */ s32 mEffectCount;
    /* 0xB4 */ void* mAtrNode;
    /* 0xB8 */ void* mEffNode;
    /* 0xBC */ void* mTgtNode;
    /* 0xC0 */ s32 mEffNodeId;
    /* 0xC4 */ s32 mAtrNodeId;
    /* 0xC8 */ s32 mTgtNodeId;
    /* 0xCC */ nw4r::math::VEC3 mAtrTranslate;  // y: above 0.95 an effect is spawned
    /* 0xD8 */ nw4r::math::VEC3 mAtrRotate;     // colour
    /* 0xE4 */ nw4r::math::VEC3 mAtrScale;      // y: step interval, z: channel
    /* 0xF0 */ ml::CVec3 mEffScale;
    /* 0xFC */ ml::CVec3 mEffRotate;
    /* 0x108 */ ml::CVec3 mEffTranslate;
    /* 0x114 */ nw4r::math::VEC3 mTgtTranslate;
    /* 0x120 */ ml::CCol4 mColor;
    /* 0x130 */ s32 mLastFrame;
    /* 0x134 */ u8 mSpawned;           // an effect was spawned in this frame
    /* 0x138 */ void* mEffectRes;
    /* 0x13C */ s32 mMonochrome;       // curves "Monochrome" and "MonoRGB" of the animation
    /* 0x140 */ s32 mMonoRgb;
};

} // namespace cf

using cf::CREvtEffect;

// C-linkage imports (retail symbol names - do not "fix" the mangled forms).
// Relocated from CREvtEffect.cpp so every TU that uses these symbols gets them
// from this header instead of inline pseudo-import declarations.


// Bdat / data loading
IEffectAct* EvtSeqFindEventByNameData(u32 nameId);

// Effect system
#include "monolib/effect/EffectRoot.hpp" // gEffectSystem, EffSched_Lookup*, EffRoot_AddSchedReq

// Memory

// Random

