#pragma once
class CMenuZeal* GetZealObjPtr();  // plain retail name (CMenuZeal.cpp)
#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"

namespace nw4r { namespace lyt { class Layout; class AnimTransform; } }
class CScn;

// Zeal (collective) menu screen controller.
class CMenuZeal : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuZeal(CScn* scene, int a3, float f1);
    virtual ~CMenuZeal();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuZeal* create(CProcess* parent, CScn* scene, int a3, float f1);

    // Per-tick step for the gauge, the button blink and the go/verrygood/out
    // animations (5x the creation speed).
    f32 getAnimSpeed() const { return mSpeed; }

    static CMenuZeal* sInstance;

    /* 0x60 */ CScn* mScn;
    /* 0x64 */ nw4r::lyt::Layout* mGaugeLayout;
    /* 0x68 */ nw4r::lyt::AnimTransform* mGaugeAnimIn;
    /* 0x6C */ nw4r::lyt::AnimTransform* mGaugeAnimGo;
    /* 0x70 */ nw4r::lyt::AnimTransform* mGaugeAnimVeryGood;
    /* 0x74 */ nw4r::lyt::AnimTransform* mGaugeAnimOut;
    /* 0x78 */ nw4r::lyt::Layout* mPointerLayout;
    /* 0x7C */ nw4r::lyt::AnimTransform* mPointerAnimIn;
    /* 0x80 */ nw4r::lyt::AnimTransform* mPointerAnimGo;
    /* 0x84 */ nw4r::lyt::AnimTransform* mPointerAnimVeryGood;
    /* 0x88 */ nw4r::lyt::AnimTransform* mPointerAnimOut;
    /* 0x8C */ nw4r::lyt::Layout* mHitLayout;
    /* 0x90 */ nw4r::lyt::AnimTransform* mHitAnimGlowIn;
    /* 0x94 */ f32 mButtonTimer; // blink of the button (name-guess)
    /* 0x98 */ f32 mFrame; // frame of the running animation
    /* 0x9C */ f32 mEffectTimer; // name-guess
    /* 0xA0 */ u8 mDrawHit; // name-guess
    /* 0xA1 */ u8 mPressed; // name-guess
    /* 0xA2 */ u8 _padA2[2];
    /* 0xA4 */ CLayoutRegion mLayoutMem;
    /* 0xB4 */ f32 mSpeed;
    /* 0xB8 */ u32 mKind; // name-guess
    /* 0xBC */ u8 mPointerActive; // name-guess
    /* 0xBD */ u8 mVisible;
    /* 0xBE */ u8 mWaitEffect; // name-guess
    /* 0xBF */ u8 mReplaced; // a new instance took over: Term keeps sInstance (name-guess)
    /* 0xC0 */ f32 mResultTimer; // name-guess
    /* 0xC4 */ int mState; // a State

    // Named after the animation that runs (name-guess).
    enum State {
        ZEAL_IN = 1,
        ZEAL_GO = 2,
        ZEAL_VERY_GOOD = 3,
        ZEAL_OUT = 4,
        ZEAL_PRESSED = 6 // the button was pressed, the result is shown
    };

    int getZealResult();
}; // size: 0xC8

// Collective-window result / effect helpers (CMenuZeal.cpp, C linkage).
void AddZealEffect(CMenuZeal* zeal, int arg2);
