#pragma once

#include <types.h>
#include <nw4r/lyt.h>

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"

// mPhase: 0 hidden, 1 comes, 2 is shown, 3 goes.

// The party gauge of the battle screen.
class CMenuPTGauge : public IUIBattle, public IWorkEvent, public IScnRender {
public:
    CMenuPTGauge(CScn* scene);
    virtual ~CMenuPTGauge();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuPTGauge* create(CProcess* parent, CScn* scene);
    static CMenuPTGauge* sInstance;

    void updatePoints(s32 points);
    void updateDrain(s32 points);
    void updateWait(s32 points);
    void updateFull0(s32 points);
    void updateFull1(s32 points);
    void updateFull2(s32 points);
    void updateFull3(s32 points);

    static CMenuPTGauge* getInstance();
    static void startDrain();

    CScn* mScn; // 0x60 -- owning scene; addRenderCB target in Init
    CLayoutRegion mLayoutMem; // 0x64 -- layout memory region
    nw4r::lyt::Layout* mLayout; // 0x74 -- layout draw target
    nw4r::lyt::AnimTransform* mAnimIn; // 0x78 the gauge comes; backwards it goes
    nw4r::lyt::AnimTransform* mAnimFull1; // 0x7C one part is full
    nw4r::lyt::AnimTransform* mAnimFull2; // 0x80 two parts are full
    nw4r::lyt::AnimTransform* mAnimFull3; // 0x84 all three are full
    nw4r::lyt::AnimTransform* mAnimWait; // 0x88 another chain is possible
    // mPhase (name-guess)
    enum Phase {
        PHASE_WAIT = 0,
        PHASE_APPEARING = 1,
        PHASE_ACTIVE = 2,
        PHASE_DISAPPEARING = 3
    };

    s32 mPhase; // 0x8C -- a Phase
    // name-guess: what the shown gauge does.
    enum Action {
        ACTION_POINTS = 0, // follows the points of the party
        ACTION_DRAIN = 1,  // runs empty
        ACTION_WAIT = 2    // waits for another chain
    };
    s32 mAction; // 0x90 an Action
    s32 mFullParts; // 0x94 full parts of the gauge, 0 to 3
    s32 mPrevFullParts; // 0x98 mFullParts before ACTION_WAIT
    s32 mDrainPoints; // 0x9C points left while the gauge runs empty, 30 less every frame
    s32 mShownPoints; // 0xA0 points the width of the gauge stands for
};

typedef void (CMenuPTGauge::*CMenuPTGaugePtmf)(s32);
extern CMenuPTGaugePtmf sPTGaugeActionDispatch[];
extern CMenuPTGaugePtmf sPTGaugeValueDispatch[];

