#pragma once

#include <types.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/MenuUtil.hpp"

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

    void loadFiles();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term(); // name-guess
    bool isReady();
    u32 isIdle();
    void open();
    void playBlIn();
    void playBlOut();
    void playDrop();
    void close();
    void setSlot(u32 idx, u32 skillId, u16 value); // name-guess: shows one skill
    void clearSlots(u32 keepHeat);
    nw4r::math::VEC3 getSlotPos(u8 idx);
    void showHeat(u32 idx, u32 value, u8 heat);
    void resetDrop();
    void finishBlIn();
    void stepIn();
    void stepInfoIn();
    void stepSlots();
    void stepInfoOut();
    void stepOut();
    void stepBlIn();
    void stepBlOut();
    void stepDrop();
    void stepSlot(u32 idx);
    void enableInAnim();
    void enableInfoAnim();
    void enableBlAnim();
    void enableDropAnim();
    void enableHeatAnim();

    /* 0x00 */
    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CLayoutRegion mIconMemRegion; // icon archive
    /* 0x24 */ CFileHandle* mArcFile; // menu/jp/MCCrystalList.arc
    /* 0x28 */ CFileHandle* mIconFile; // menu/jp/tpl/CrystalIcon.arc
    /* 0x2C */ nw4r::lyt::ArcResourceAccessor* mArcResAccessor;
    /* 0x30 */ nw4r::lyt::ArcResourceAccessor* mIconArcResAccessor;
    /* 0x34 */ nw4r::lyt::Layout* mLayout;
    /* 0x38 */ nw4r::lyt::AnimTransform* mAnimIn; // "_in"
    /* 0x3C */ nw4r::lyt::AnimTransform* mAnimInfoIn; // "_info_in"
    /* 0x40 */ nw4r::lyt::AnimTransform* mAnimBlIn; // "_bl_in"
    /* 0x44 */ nw4r::lyt::AnimTransform* mAnimDrop; // "_drop"
    /* 0x48 */ nw4r::lyt::AnimResource* mAnimHeat; // "_heat", bound to the root pane
    /* 0x4C */ u8 mLoaded;
    /* 0x4D */ u8 mState; // a State
    /* 0x4E */ u8 mHeatPlaying[8]; // 1 while "_heat" plays on the slot
    /* 0x56 */ bool mReady;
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
