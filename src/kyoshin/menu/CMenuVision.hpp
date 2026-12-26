#pragma once

// The pictures of a vision on the battle screen.

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include <nw4r/lyt.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/CScn.hpp"

struct CMenuVisionEntry {
    // mState, after the animation that runs (name-guess)
    enum State {
        STATE_IDLE = 0,
        STATE_IN = 1,
        STATE_SHOWN = 2,
        STATE_OUT = 3,
        STATE_BRIGHT_OUT = 4,
        STATE_BREAK = 5
    };

    CMenuVisionEntry() {
        mLayout = nullptr;
        mAnimIn = nullptr;
        mAnimOut = nullptr;
        mAnimRebirth = nullptr;
        mAnimBrightOut = nullptr;
        mAnimChangeOut = nullptr;
        mAnimChangeIn = nullptr;
        mAnimBreak = nullptr;
        mAnimTimeStop = nullptr;
        mState = STATE_IDLE;
        mEffectDone = 0;
        mDelay = 0.0f;
    }
    void begin();
    void beginSilent();
    void startBreak();
    void enableBreak();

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
    u8 mEffectDone; // the effect of the break was made
    f32 mDelay; // frames until the break starts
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
    static bool isCreated();

    // The pictures of a vision, for the three functions with flags. name-guess
    enum Picture {
        PICTURE_ATTACKER = 0x1, // mEntries[0]
        PICTURE_ARTS = 0x2,
        PICTURE_TARGET = 0x4,
        PICTURE_DAMAGE = 0x8,
        PICTURE_TIME = 0x10 // mEntries[5]
    };
    static bool isPictureShown(u32 flags);
    static bool isAnyShown();
    static void requestClose();
    static void breakPictures(int flags);
    static void showPictures(int flags);
    static void brightOut(int index);
    void stepBreak(CMenuVisionEntry* entry);
    static CMenuVision* sInstance;

    CScn* mScn;                                   // 0x60
    CLayoutRegion mLayoutMem;                 // 0x64
    CMenuVisionEntry mEntries[6];                 // 0x74, stride 0x30
};
