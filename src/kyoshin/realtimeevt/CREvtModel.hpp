#pragma once

/**
 * @file CREvtModel.hpp
 * cf::CREvtModel - base class of the realtime-event model objects
 * (RTTI "cf::CREvtModel", derives from cf::CREvtObj, kind 3).
 *
 * Derived classes: cf::CREvtModelMap, cf::CREvtModelObj, cf::CREvtModelPc
 * (each also derives from IWorkEvent). The vtable (0x8053167C) and the base
 * list (0x805316C0) are emitted by CREvtModel.cpp; vfunc_0C and vfunc_24 are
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
// from mKind and keeps the record in mPtr1C.
struct CREvtModelParam : CREvtRecord {
    /* 0x08 */ u8 _08[0x0C - 0x08];
    /* 0x0C */ u32 mNameId;           // matched against EvtSeqEffectBind::mNameId
    /* 0x10 */ char mName[0x10];      // model name ("ma.." = map model)
    /* 0x20 */ u32 mResId;            // packed resource token (Tok_Unpack)
    /* 0x24 */ u8 _24[0x28 - 0x24];
    /* 0x28 */ u32 mKind;             // 1 map, 2 pc / npc, 3..6 object categories
    /* 0x2C */ u8 _2C[0x30 - 0x2C];
    /* 0x30 */ u32 mField30;          // sort priority / claimed id / mode word
    /* 0x34 */ u32 mStartStep;        // -1: no start step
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
    virtual void vfunc_04();        // reset the leaf pose of mModel
    virtual void vfunc_08();        // release mPtr28
    virtual CScnItemModel* vfunc_0C();  // returns mModel (CTaskREvtSequence.cpp)
    virtual int vfunc_10();         // (mFlags >> 4) & 1
    virtual int vfunc_14();         // mFlags & 1
    virtual void vfunc_1C();        // per-frame update
    virtual int vfunc_20();         // returns 0
    virtual void vfunc_24();        // empty (CTaskREvtSequence.cpp)
    virtual void setVisible(int visible);
    virtual void setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind);
    virtual void onEvent(u32 visible);  // empty
    virtual int reset();            // releaseAnims() once (flag 0x80)
    virtual void releaseAnims();

    void* evtModelDataPtr();
    int isEvtDataFlagSet();
    void setupShadow(CScnItemModel* pModel);
    void applyHideParts(CScnItemAnim* anim, CScnItemModel* pModel, int flag);
    // Event-sequence hooks, defined in CTaskREvtSequence.cpp (retail text order).
    int checkRunGuard();
    void insertRtEvent();
    int probeEvtSlot(u32* out);
    int claimStep(CTaskREvtSequence* seq, u32 step, u32* out);

    static CREvtModel* create(CREvtModelParam* pData);
    bool isFlag(u32 f) const { return (mFlags & f) != 0; }
    void setFlag(u32 f) { mFlags |= f; }
    void clrFlag(u32 f) { mFlags &= ~f; }

    /* 0x14 */ s32 mField14;            // kind (1 map, 2 pc, 3 obj)
    /* 0x18 */ u32 mFlags;              // 0x400: toggled at the mPtr1C toggle frames
    /* 0x1C */ CREvtModelParam* mPtr1C;  // sequence model record
    /* 0x20 */ CScnItemModel* mModel;
    /* 0x24 */ CScnItemAnim* mData;             // current animation
    /* 0x28 */ CScnItemAnim* mPtr28;            // previous animation
    /* 0x2C */ s32 mField2C;
    /* 0x30 */ s32 mField30;
    /* 0x34 */ int mField34;            // toggle index
};

} // namespace cf

using cf::CREvtModel;

// Pose block returned by getLeafActData and filled by vfunc_04:
// translation at 0x00, rotation at 0x0C.
struct Vec3 {
    float a[3];
};
struct CREvtModelPose {
    /* 0x00 */ Vec3 translate;
    /* 0x0C */ Vec3 rotate;
};
