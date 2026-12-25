#pragma once

// Real retail MI class: IUIBattle (a CTTask<IUIBattle> at +0x00 with the
// +0x54/+0x55 tail), IWorkEvent at +0x58 and IScnRender at +0x5C.

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include <nw4r/lyt.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/CScn.hpp"

struct CMenuVisionEntry {
    CMenuVisionEntry() {
        mLayout = 0;
        mAnimIn = 0;
        mAnimOut = 0;
        mAnimRebirth = 0;
        mAnimBrightOut = 0;
        mAnimChangeOut = 0;
        mAnimChangeIn = 0;
        mAnimBreak = 0;
        mAnimTimeStop = 0;
        mState = 0;
        mExpired = 0;
        mTimer = 0.0f;
    }

    nw4r::lyt::Layout* mLayout;
    nw4r::lyt::AnimTransform* mAnimIn;
    nw4r::lyt::AnimTransform* mAnimOut;
    nw4r::lyt::AnimTransform* mAnimRebirth;
    nw4r::lyt::AnimTransform* mAnimBrightOut;
    nw4r::lyt::AnimTransform* mAnimChangeOut;
    nw4r::lyt::AnimTransform* mAnimChangeIn;
    nw4r::lyt::AnimTransform* mAnimBreak;
    nw4r::lyt::AnimTransform* mAnimTimeStop;
    int mState;
    u8 mExpired; // name-guess
    f32 mTimer;
};

class CMenuVision : public IUIBattle,
                    public IWorkEvent,
                    public IScnRender {
public:
    CMenuVision(CScn* scn);
    virtual ~CMenuVision();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuVision* create(CProcess* parent, CScn* scn);
    static u32 isCreated();

    static bool isSlotAnimating(u32 flags);
    static bool isAnimating();
    static void activate();
    static void restartSlots(int flags);
    static void driveUpdate(int flags);
    static void resetSlots(int sel);
    void tickExpiry(CMenuVisionEntry* entry);
    static CMenuVision* sInstance;

    CScn* mScn;                                   // 0x60
    CLayoutRegion mLayoutMem;                 // 0x64
    CMenuVisionEntry mEntries[6];                 // 0x74, stride 0x30
};
