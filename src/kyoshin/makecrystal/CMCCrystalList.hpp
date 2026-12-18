#pragma once

#include <types.h>
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

class CFileHandle;

namespace nw4r { namespace lyt {
class DrawInfo;
class Layout;
class AnimTransform;
class AnimResource;
class ArcResourceAccessor;
} }


// Layout text/pane bind helper (retail 0x80137924).

// Pane texture/anim bind helpers used by crystalListUpdateSlot.

// Imports whose retail symbols are unmangled (plain global C++ would be
// mangled by MWCC, e.g. CUICfManager_getPackedFont9C__Fv) - C linkage keeps the call relocs
// bound to the retail names.

/* Crystal list for the makecrystal UI. Manages available crystals and their
   display state. Inherits from IWorkEvent for file-load callbacks.
   novtable: the ctor stores the retail vtable label explicitly. */
class CMCCrystalList : public IWorkEvent {
public:
    CMCCrystalList();
    virtual ~CMCCrystalList();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    u32 crystalListGetDataFlag();
    u32 crystalListIsActive();
    void crystalListDrawIfActive(nw4r::lyt::DrawInfo* drawInfo);

    /* 0x00 */ // IWorkEvent base (vptr)
    /* 0x04 */ UnkClass_8045F564 mMemRegion1;
    /* 0x14 */ UnkClass_8045F564 mMemRegion2;
    /* 0x24 */ CFileHandle* mFileHandle1;
    /* 0x28 */ CFileHandle* mFileHandle2;
    /* 0x2C */ nw4r::lyt::ArcResourceAccessor* mArcResAccessor;
    /* 0x30 */ nw4r::lyt::ArcResourceAccessor* mArcResAccessor2;
    /* 0x34 */ nw4r::lyt::Layout* mLayout;
    /* 0x38 */ nw4r::lyt::AnimTransform* mAnimTrans1;
    /* 0x3C */ nw4r::lyt::AnimTransform* mAnimTrans2;
    /* 0x40 */ nw4r::lyt::AnimTransform* mAnimTrans3;
    /* 0x44 */ nw4r::lyt::AnimTransform* mAnimTrans4;
    /* 0x48 */ nw4r::lyt::AnimResource* mAnimRes5; // root-pane animation resource (SetAnimationEnable(AnimResource&))
    /* 0x4C */ u8 mState;
    /* 0x4D */ u8 mStateIdx;
    /* 0x4E */ u8 mSlotStates[8];
    /* 0x56 */ u8 mDataFlag;
    /* 0x57 */ u8 mIsActive;

    enum State {
        CRYSTAL_LIST_STATE_IDLE = 0,
        CRYSTAL_LIST_STATE_WAIT_ANIM1 = 1,
        CRYSTAL_LIST_STATE_WAIT_ANIM2 = 2,
        CRYSTAL_LIST_STATE_POLL_SLOTS = 3,
        CRYSTAL_LIST_STATE_REWIND_ANIM2 = 4,
        CRYSTAL_LIST_STATE_REWIND_ANIM1 = 5,
        CRYSTAL_LIST_STATE_WAIT_ANIM3 = 6,
        CRYSTAL_LIST_STATE_REWIND_ANIM3 = 7,
        CRYSTAL_LIST_STATE_WAIT_ANIM4 = 8
    };
};

// Free state helpers defined in CMCCrystalList.cpp.
void crystalListLoadFiles(CMCCrystalList* self);
void crystalListState0To1(CMCCrystalList* self);
void crystalListState3To4(CMCCrystalList* self);
void crystalListState3To6(CMCCrystalList* self);
void crystalListState3To7(CMCCrystalList* self);
void crystalListState3To8(CMCCrystalList* self);

// Slot idx's world position, returned by value (hidden result pointer in r3).
extern "C" nw4r::math::VEC3 crystalListAlignSlot(CMCCrystalList* self, u8 idx);
