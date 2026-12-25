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
    u32 crystalListIsReady();
    u32 crystalListIsIdle();
    void crystalListOpen();
    void crystalListPlayBlIn();
    void crystalListPlayBlOut();
    void crystalListPlayDrop();
    void crystalListClose();
    void crystalListSetSlot(u32 idx, u32 id, u16 countArg); // name-guess: stamp one slot's text/texture (retail 0x80224954)
    void crystalListClearSlots(u32 arg);
    nw4r::math::VEC3 crystalListAlignSlot(u8 idx);
    void crystalListUpdateSlot(u32 idx, u32 val, u8 kind);
    void crystalListRewindDrop();
    void crystalListEndBlIn();
    void crystalListStepIn();
    void crystalListStepInfoIn();
    void crystalListPollSlots();
    void crystalListStepInfoOut();
    void crystalListStepOut();
    void crystalListStepBlIn();
    void crystalListStepBlOut();
    void crystalListStepDrop();
    void crystalListStepSlot(u32 idx);
    void crystalListEnableInAnim();
    void crystalListEnableInfoAnim();
    void crystalListEnableBlAnim();
    void crystalListEnableDropAnim();
    void crystalListDisableAnims();

    /* 0x00 */ // IWorkEvent base (vptr)
    /* 0x04 */ CLayoutRegion mMemRegion1;
    /* 0x14 */ CLayoutRegion mMemRegion2; // icon archive
    /* 0x24 */ CFileHandle* mFileHandle1; // menu/jp/MCCrystalList.arc
    /* 0x28 */ CFileHandle* mFileHandle2; // menu/jp/tpl/CrystalIcon.arc
    /* 0x2C */ nw4r::lyt::ArcResourceAccessor* mArcResAccessor;
    /* 0x30 */ nw4r::lyt::ArcResourceAccessor* mArcResAccessor2;
    /* 0x34 */ nw4r::lyt::Layout* mLayout;
    /* 0x38 */ nw4r::lyt::AnimTransform* mAnimIn; // "_in"
    /* 0x3C */ nw4r::lyt::AnimTransform* mAnimInfoIn; // "_info_in"
    /* 0x40 */ nw4r::lyt::AnimTransform* mAnimBlIn; // "_bl_in"
    /* 0x44 */ nw4r::lyt::AnimTransform* mAnimDrop; // "_drop"
    /* 0x48 */ nw4r::lyt::AnimResource* mAnimHeat; // "_heat", bound to the root pane
    /* 0x4C */ u8 mLoaded;
    /* 0x4D */ u8 mState; // a State
    /* 0x4E */ u8 mSlotStates[8]; // 1 while "_heat" plays on the slot
    /* 0x56 */ u8 mReady;
    /* 0x57 */ u8 mIdle; // no animation runs

    // Named after the animation that runs (name-guess).
    enum State {
        CRYSTAL_LIST_STATE_CLOSED = 0,
        CRYSTAL_LIST_STATE_IN = 1,
        CRYSTAL_LIST_STATE_INFO_IN = 2,
        CRYSTAL_LIST_STATE_OPEN = 3,
        CRYSTAL_LIST_STATE_INFO_OUT = 4,
        CRYSTAL_LIST_STATE_OUT = 5,
        CRYSTAL_LIST_STATE_BL_IN = 6,
        CRYSTAL_LIST_STATE_BL_OUT = 7,
        CRYSTAL_LIST_STATE_DROP = 8
    };
};
