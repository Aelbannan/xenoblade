#pragma once

/**
 * @file CREvtModel.hpp
 * cf::CREvtModel - base class of the realtime-event model objects
 * (RTTI "cf::CREvtModel", derives from cf::CREvtObj, kind 3).
 *
 * Derived classes: cf::CREvtModelMap, cf::CREvtModelObj, cf::CREvtModelPc
 * (each also derives from IWorkEvent). The vtable (0x8053167C) and the base
 * list (0x805316C0) are emitted by CREvtModel.cpp; getModel and load are
 * defined in CTaskREvtSequence.cpp (retail text order).
 */

#include <types.h>
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/realtimeevt/CREvtRecord.hpp"

class CScnItemAnim;
class CScnItemModel;
namespace nw4r {
namespace g3d {
struct ResFileData;
}
} // namespace nw4r::g3d

// Model record of the realtime-event sequence (the type-3 table at
// CTaskREvtSequence::field_0xD4). CREvtModel::create picks the model class
// from mKind and keeps the record in mParam.
struct CREvtModelParam : CREvtRecord {
    /* 0x08 */ u8 _08[0x0C - 0x08];
    /* 0x0C */ u32 mNameId;           // matched against EvtSeqEffectBind::mNameId
    /* 0x10 */ char mName[0x10];      // model name ("ma.." = map model)
    /* 0x20 */ u32 mResId;            // packed resource token (unpackToken)
    /* 0x24 */ u8 _24[0x28 - 0x24];
    /* 0x28 */ u32 mKind;             // 1 map, 2 pc / npc, 3..6 object categories
    /* 0x2C */ u8 _2C[0x30 - 0x2C];
    /* 0x30 */ u32 mLoadStep;         // name-guess: step the model has to be loaded for (sorts the load order)
    /* 0x34 */ u32 mLastStep;         // name-guess: the model is released after this step (-1: never)
    /* 0x38 */ u16 mPackedSlots[8];   // two rows of four packed slot halfwords
    /* 0x48 */ char mSuffix[0x10];    // event-name suffix / command-word key
    /* 0x58 */ u32 mFlags;
    /* 0x5C */ struct { s16 mStart; s16 mPeer; } mSlots[4];
    /* 0x6C */ u16 mToggleFrame[4];

    enum Flags {
        FLAG_KEEP_HANDLE = 1,
        FLAG_ARCHIVE_READ = 2,
        FLAG_EXTERNAL_PACK = 0x40
    };
};

namespace cf {

class CTaskREvtSequence;

class CREvtModel : public CREvtObj {
public:
    CREvtModel(CREvtModelParam* pData, int kind);
    virtual ~CREvtModel();
    // The names of the new slots are guesses, like those of CREvtObj.
    virtual void start();                // reset the leaf pose of mModel
    virtual void releasePrevAnim();
    virtual CScnItemModel* getModel();   // returns mModel (CTaskREvtSequence.cpp)
    virtual int isReady();               // (mFlags >> 4) & 1
    virtual int isLoaded();              // mFlags & 1
    virtual void updateFrame();
    virtual int getLoadFileCount();      // returns 0; never called
    virtual void load();                 // empty (CTaskREvtSequence.cpp)
    virtual void setMono(int mono);
    virtual void setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind);
    virtual void setModelVisible(u32 visible);  // empty
    virtual int reset();            // unload() once (flag 0x80)
    virtual void unload();

    void* getName();
    int isParamFlag10();
    void setupShadow(CScnItemModel* pModel);
    void applyHideParts(CScnItemAnim* anim, CScnItemModel* pModel, int flag);
    // Event-sequence hooks, defined in CTaskREvtSequence.cpp (retail text order).
    int releaseAfterLastStep();
    void insertIntoModelList();
    int isLoadDue(s32* out);
    int claimStep(CTaskREvtSequence* seq, u32 step, s32* out);

    static CREvtModel* create(CREvtModelParam* pData);
    bool isFlag(u32 f) const { return (mFlags & f) != 0; }
    void setFlag(u32 f) { mFlags |= f; }
    void clrFlag(u32 f) { mFlags &= ~f; }

    /* 0x14 */ s32 mModelKind;            // kind (1 map, 2 pc, 3 obj)
    /* 0x18 */ u32 mFlags;              // 0x400: toggled at mParam->mToggleFrame
    /* 0x1C */ CREvtModelParam* mParam;  // sequence model record
    /* 0x20 */ CScnItemModel* mModel;
    /* 0x24 */ CScnItemAnim* mAnim;             // current animation
    /* 0x28 */ CScnItemAnim* mPrevAnim;            // previous animation
    /* 0x2C */ s32 mMonochrome;              // curves "Monochrome" and "MonoRGB" of the animation
    /* 0x30 */ s32 mMonoRgb;
    /* 0x34 */ int mToggleIndex;             // next entry of mParam->mToggleFrame
};

} // namespace cf

using cf::CREvtModel;

// Pose block returned by getTransform and filled by start:
// translation at 0x00, rotation at 0x0C.
struct Vec3 {
    float a[3];
};
struct CREvtModelPose {
    /* 0x00 */ Vec3 translate;
    /* 0x0C */ Vec3 rotate;
};
