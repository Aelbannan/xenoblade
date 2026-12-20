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


/* Crystal list for the makecrystal UI. Manages available crystals and their
   display state. Inherits from IWorkEvent for file-load callbacks.
*/
class CMCCrystalList : public IWorkEvent {
public:
    CMCCrystalList();
    virtual ~CMCCrystalList();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void crystalListLoadFiles();
    void crystalListDispatch();
    void crystalListDrawIfActive(nw4r::lyt::DrawInfo* drawInfo);
    void crystalListTerm(); // name-guess: full teardown (retail 0x802247C4)
    u32 crystalListGetDataFlag();
    u32 crystalListIsActive();
    void crystalListState0To1();
    void crystalListState3To6();
    void crystalListState3To7();
    void crystalListState3To8();
    void crystalListState3To4();
    void crystalListSetSlot(u32 idx, u32 id, u16 countArg); // name-guess: stamp one slot's text/texture (retail 0x80224954)
    void crystalListClearSlots(u32 arg);
    nw4r::math::VEC3 crystalListAlignSlot(u8 idx);
    void crystalListUpdateSlot(u32 idx, u32 val, u8 kind);
    void crystalListResetAnim4Play();
    void crystalListResetAnim3();
    void crystalListWaitAnim1To2();
    void crystalListWaitAnim2To3();
    void crystalListPollSlots();
    void crystalListRewindAnim2To5();
    void crystalListRewindAnim1To0();
    void crystalListWaitAnim3To3();
    void crystalListRewindAnim3To3();
    void crystalListWaitAnim4To3();
    void crystalListStepSlot(u32 idx);
    void crystalListEnableAnim1();
    void crystalListEnableAnim2();
    void crystalListEnableAnim3();
    void crystalListEnableAnim4();
    void crystalListDisableAnims();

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
