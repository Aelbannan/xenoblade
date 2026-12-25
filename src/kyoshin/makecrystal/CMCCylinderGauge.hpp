#pragma once

#include <types.h>

#include <nw4r/lyt/lyt_animation.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/lyt/lyt_layout.h>

#include <decomp.h>

class CMCCylinderGauge {
public:
    CMCCylinderGauge(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CMCCylinderGauge();
    void init();
    void update();
    void draw(nw4r::lyt::DrawInfo*);
    void destroy();
    bool isIdle();
    void start();
    void startOut();
    void addFillValue(float);
    void decrementLevel();
    u8 getLevel();
    void setLevel(u8);
    void updateIn();
    void updateFill();
    void updateOut();
    void updateFull();
    void bindInAnim();
    void bindUpAnim();
    void bindFullAnim();
    void bindOutAnim();

    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor; //0x4
    nw4r::lyt::Layout* mLayout;                           //0x8
    nw4r::lyt::AnimTransform* mAnimIn;
    nw4r::lyt::AnimTransform* mAnimUp;
    nw4r::lyt::AnimTransform* mAnimFull;
    nw4r::lyt::AnimTransform* mAnimOut;
    bool mLoaded;
    u32 mState;
    bool mIdle;
    u8 mLevel; // name-guess
    float mFill; // name-guess

    enum State {
        CYLINDER_GAUGE_STATE_IDLE = 0,
        CYLINDER_GAUGE_STATE_IN = 1,
        CYLINDER_GAUGE_STATE_FILL = 2,
        CYLINDER_GAUGE_STATE_OUT = 3,
        CYLINDER_GAUGE_STATE_FULL = 4
    };

    CMCCylinderGauge();
};
