#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>

#include <nw4r/lyt/lyt_animation.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/lyt/lyt_layout.h>

#include <decomp.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
/******************************************************************************
 *
 * CMCEffStart
 *
 ******************************************************************************/
class CMCEffStart {
public:
    CMCEffStart(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffStart();
    virtual void init();
    void update();
    void destroy();
    int isFinished();
    // Starts the in animation; the leaves add their own state.
    virtual void play();
    void updateInAnim();

    u8 mState; // 1 while the animation runs
    u8 mIdle;
    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor; //0x8
    nw4r::lyt::Layout* mLayout;                           //0xc
    nw4r::lyt::AnimTransform* mAnimTrans;                 //0x10
    u8 mLoaded;
    CMCEffStart();
};
/******************************************************************************
 *
 * CMCEffUpRed
 *
 ******************************************************************************/
class CMCEffUpRed : public CMCEffStart {
public:
    CMCEffUpRed(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffUpRed();
    virtual void init();
    virtual void play();
    CMCEffUpRed();
};
/******************************************************************************
 *
 * CMCEffUpBlue
 *
 ******************************************************************************/
class CMCEffUpBlue : public CMCEffStart {
public:
    CMCEffUpBlue(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffUpBlue();
    virtual void init();
    virtual void play();
    CMCEffUpBlue();
};
/******************************************************************************
 *
 * CMCEffUpGreen
 *
 ******************************************************************************/
class CMCEffUpGreen : public CMCEffStart {
public:
    CMCEffUpGreen(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffUpGreen();
    virtual void init();
    virtual void play();
    CMCEffUpGreen();
};
/******************************************************************************
 *
 * CMCEffUpPrm
 *
 ******************************************************************************/
// Struct name is a name-guess.
struct CMCEffUpPrmSlot {
    nw4r::lyt::Layout* layout;           //0x0
    nw4r::lyt::AnimTransform* animTrans; //0x4
    u8 mState;
};

class CMCEffUpPrm {
public:
    CMCEffUpPrm(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffUpPrm();

    u8 unk4;
    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor; //0x8
    CMCEffUpPrmSlot mSlots[8];                               //0xc
    u8 mLoaded;
    void init();
    void update();
    void draw(nw4r::lyt::DrawInfo*);
    void destroy();
    void activateSlots(u32);
    void setTranslate(u32, nw4r::math::VEC3);
    void setNumber(u32, u16);
    CMCEffUpPrm();
};
/******************************************************************************
 *
 * CMCEffSuccess
 *
 ******************************************************************************/
class CMCEffSuccess {
public:
    CMCEffSuccess(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffSuccess();

    u8 mState;
    u8 mIdle;
    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor; //0x8
    nw4r::lyt::Layout* mLayout;                           //0xc
    nw4r::lyt::AnimTransform* mAnimIn;
    nw4r::lyt::AnimTransform* mAnimOut;
    u8 mLoaded;
    // Named after the animation that runs (name-guess).
    enum State {
        EFF_SUCCESS_CLOSED = 0,
        EFF_SUCCESS_IN = 1,
        EFF_SUCCESS_OPEN = 2,
        EFF_SUCCESS_OUT = 3
    };
    virtual void init();
    void update();
    void draw(nw4r::lyt::DrawInfo*);
    void destroy();
    void startIn();
    void startOut();
    void updateIn();
    void updateOut();
    void bindInAnim();
    void bindOutAnim();
    CMCEffSuccess();
};
/******************************************************************************
 *
 * CMCEffFailure
 *
 ******************************************************************************/
class CMCEffFailure : public CMCEffStart {
public:
    CMCEffFailure(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffFailure();
    virtual void init();
    CMCEffFailure();
};
/******************************************************************************
 *
 * CMCEffCrystal
 *
 ******************************************************************************/
class CMCEffCrystal {
public:
    CMCEffCrystal(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffCrystal();
    virtual void init();

    u8 mState;
    u8 mIdle;
    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor; //0x8
    nw4r::lyt::Layout* mTraceLayout;
    nw4r::lyt::AnimTransform* mTraceAnimIn;
    nw4r::lyt::AnimTransform* mTraceAnimOut;
    nw4r::lyt::Layout* mCrystalLayout;
    nw4r::lyt::AnimTransform* mCrystalAnimIn;
    nw4r::lyt::AnimTransform* mCrystalAnimChange;
    nw4r::lyt::AnimTransform* mCrystalAnimSpecial;
    nw4r::lyt::AnimTransform* mCrystalAnimOut;
    nw4r::lyt::Layout* mListLayout;
    nw4r::lyt::AnimTransform* mListAnimLoop;
    u8 mLoaded;
    u16 mSkillId;
    u8 mRank;

    enum CrystalState {
        CRYSTAL_STATE_CLOSED = 0,
        CRYSTAL_STATE_OPENING = 1,
        CRYSTAL_STATE_OPENING_WAIT = 2,
        CRYSTAL_STATE_READY = 3,
        CRYSTAL_STATE_CLOSING = 4,
        CRYSTAL_STATE_CHANGING = 5,
        CRYSTAL_STATE_SPECIAL = 6
    };

    void update();
    void draw(nw4r::lyt::DrawInfo*);
    void destroy();
    int isFinished();
    void startIn();
    void startOut();
    void startChange();
    void startSpecial();
    void setTraceVisible(bool);
    void setCrystalInfo(u16, u8);
    void updateIn();
    void checkInDone();
    void updateOut();
    void updateChange();
    void updateSpecial();
    void bindInAnimTrace();
    void bindOutAnimTrace();
    void bindInAnimCrystal();
    void bindChangeAnim();
    void bindSpecialAnim();
    void bindOutAnim();
    void bindLoopAnim();
    CMCEffCrystal();
};
/******************************************************************************
 *
 * CMCEffUpRank
 *
 ******************************************************************************/
class CMCEffUpRank : public CMCEffStart {
public:
    CMCEffUpRank(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffUpRank();
    virtual void init();
    virtual void play();
    CMCEffUpRank();
};
/******************************************************************************
 *
 * CMCEffDivide
 *
 ******************************************************************************/
class CMCEffDivide : public CMCEffStart {
public:
    CMCEffDivide(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffDivide();
    virtual void init();
    virtual void play();
    CMCEffDivide();
};
/******************************************************************************
 *
 * CMCEffCylinder
 *
 ******************************************************************************/
class CMCEffCylinder {
public:
    CMCEffCylinder(nw4r::lyt::ArcResourceAccessor*);
    virtual ~CMCEffCylinder();

    u8 mState;
    u8 mIdle;
    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor; //0x8
    nw4r::lyt::Layout* mLayout;                           //0xc
    nw4r::lyt::AnimTransform* mAnimIn;
    nw4r::lyt::AnimTransform* mAnimChange;
    nw4r::lyt::AnimTransform* mAnimOut;
    u8 mLoaded;
    // Named after the animation that runs (name-guess).
    enum State {
        EFF_CYLINDER_CLOSED = 0,
        EFF_CYLINDER_IN = 1,
        EFF_CYLINDER_OPEN = 2,
        EFF_CYLINDER_OUT = 3,
        EFF_CYLINDER_CHANGE = 4
    };
    virtual void init();
    void update();
    void draw(nw4r::lyt::DrawInfo*);
    void destroy();
    int isFinished();
    void startIn();
    void startOut();
    void startChange();
    void setNumber(u8);
    void updateIn();
    void updateOut();
    void updateChange();
    void bindInAnim();
    void bindChangeAnim();
    void bindOutAnim();
    CMCEffCylinder();
};
