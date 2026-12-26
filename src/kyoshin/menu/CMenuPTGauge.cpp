
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/menu/CMenuPTGauge.hpp"

#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "decomp.h"
#include <revolution/GX.h>
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/CUICfManager.hpp"

// Handlers by mAction and by mFullParts.
CMenuPTGaugePtmf sPTGaugeActionDispatch[] = {
    &CMenuPTGauge::updatePoints,
    &CMenuPTGauge::updateDrain,
    &CMenuPTGauge::updateWait,
};
CMenuPTGaugePtmf sPTGaugeValueDispatch[] = {
    &CMenuPTGauge::updateFull0,
    &CMenuPTGauge::updateFull1,
    &CMenuPTGauge::updateFull2,
    &CMenuPTGauge::updateFull3,
};

CMenuPTGauge::CMenuPTGauge(CScn* scene)
    : mScn(scene), mLayout(nullptr), mAnimIn(nullptr), mAnimFull1(nullptr),
      mAnimFull2(nullptr), mAnimFull3(nullptr), mAnimWait(nullptr), mPhase(PHASE_WAIT),
      mAction(ACTION_POINTS), mFullParts(0), mPrevFullParts(0), mDrainPoints(0), mShownPoints(-1) {}
CMenuPTGauge::~CMenuPTGauge() {}

void CMenuPTGauge::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0x1200, "CMenuPTGauge", 0);
    CLayoutRegionScope regionGuard(&mLayoutMem);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "mf71_battle70_party00.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimIn, accessor, "mf71_battle70_party00_in.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimFull1, accessor, "mf71_battle70_party00_full_part1.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimFull2, accessor, "mf71_battle70_party00_full_part2.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimFull3, accessor, "mf71_battle70_party00_full.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimWait, accessor, "mf71_battle70_party00_wait.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());

    mLayout->Animate(0);
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);

    mScn->addRenderCB(this, 0xa, 0);

    mLayoutMem.validateHeap();
}

void CMenuPTGauge::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }

    mLayoutMem.deleteRegion();
    CMenuPTGauge::sInstance = nullptr;
}

// The gauge comes with a battle and goes when it ends or the party has fallen.
void CMenuPTGauge::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & GAME_MASK_BUSY) {
        return;
    }

    switch (mPhase) {
    case PHASE_WAIT: {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        if (bm->mActors.size() == 0) {
            break;
        }

        mFullParts = 0;
        mAction = ACTION_POINTS;
        mPhase = PHASE_APPEARING;

        if (mLayout != nullptr) {
            if (mShownPoints != 0) {
                mShownPoints = 0;
                nw4r::lyt::Pane* pane =
                    mLayout->GetRootPane()->FindPaneByName("pic_gage00", true);
                if (pane != nullptr) {
                    // The gauge starts empty.
                    f32 gaugeZero = 0.0f;
                    f32 ratio = gaugeZero / 300.0f;
                    nw4r::lyt::Size size;
                    size.width = ratio * 128.0f;
                    size.height = pane->GetSize().height;
                    pane->SetSize(size);
                }
            }
        }
        playUISound(0xa0);
        break;
    }
    case PHASE_APPEARING: {
        if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
            mPhase = PHASE_ACTIVE;
        }
        break;
    }
    case PHASE_ACTIVE: {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        s32 points = bm->mPartyGauge.gaugeValue;

        (this->*sPTGaugeActionDispatch[mAction])(points);

        if (points <= 0) {
            bm = cf::CBattleManager::getInstance();
            if (bm->mActors.size() == 0) {
                mPhase = PHASE_DISAPPEARING;
                mLayout->Animate(0);
                mLayout->UnbindAllAnimation();
                mLayout->BindAnimation(mAnimIn);
                mLayout->SetAnimationEnable(mAnimIn, true);
                playUISound(0xa1);
                break;
            }
        }

        if (mAction >= ACTION_DRAIN) {
            break;
        }

        bm = cf::CBattleManager::getInstance();
        if (!bm->mChain.isSelectingArts()) {
            break;
        }

        mAction = ACTION_WAIT;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimWait);
        mLayout->SetAnimationEnable(mAnimWait, true);
        mAnimWait->SetFrame(0.0f);
        mLayout->Animate(0);
        mPrevFullParts = mFullParts;
        break;
    }
    case PHASE_DISAPPEARING: {
        if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
            mPhase = PHASE_WAIT;
        }
        break;
    }
    default:
        break;
    }

    mLayout->Animate(0);
}

void CMenuPTGauge::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (mPhase == PHASE_WAIT) { // gauge not initialised yet
        return;
    }
    if (gmGameFlags & GAME_MASK_BUSY) { // UI suppress composite mask (event/talk/vision)
        return;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE); // disable Z compare, always pass
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

CMenuPTGauge* CMenuPTGauge::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuPTGauge* gauge = new (CWorkThreadSystem::getWorkMem()) CMenuPTGauge(scene);
    CMenuPTGauge::sInstance = gauge;
    gauge->Regist(parent, false);
    return CMenuPTGauge::sInstance;
}

CMenuPTGauge* CMenuPTGauge::getInstance() {
    return CMenuPTGauge::sInstance;
}

// A full gauge runs empty.
void CMenuPTGauge::startDrain() {
    CMenuPTGauge* gauge = CMenuPTGauge::sInstance;
    if (gauge->mPhase == PHASE_ACTIVE) {
        if (gauge->mAction < ACTION_DRAIN) {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            if (bm->mPartyGauge.gaugeValue == 300) {
                gauge->mAction = ACTION_DRAIN;
                gauge->mDrainPoints = 300;
            }
        }
    }
}
// The gauge is as wide as the points of the party.
void CMenuPTGauge::updatePoints(s32 points) {
    if (mLayout != nullptr && mShownPoints != points) {
        mShownPoints = points;
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName("pic_gage00", true);
        if (pane != nullptr) {
            nw4r::lyt::Size size;
            // 300 points fill it.
            size.width = 128.0f * ((float)points / 300.0f);
            size.height = pane->GetSize().height;
            pane->SetSize(size);
        }
    }
    (this->*sPTGaugeValueDispatch[mFullParts])(points);
}

// The gauge runs empty with the time.
void CMenuPTGauge::updateDrain(s32 points) {
    s32 v = (s32)((f32)mDrainPoints - 30.0f);
    mDrainPoints = v;
    if (v < 0) {
        mAction = ACTION_POINTS;
        mFullParts = 0;
        mDrainPoints = 0;
    }
    s32 left = mDrainPoints;
    if (mLayout != nullptr && mShownPoints != left) {
        mShownPoints = left;
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName("pic_gage00", true);
        if (pane != nullptr) {
            nw4r::lyt::Size size;
            // 300 points fill it.
            size.width = 128.0f * ((f32)left / 300.0f);
            size.height = pane->GetSize().height;
            pane->SetSize(size);
        }
    }
}
void CMenuPTGauge::updateWait(s32 points) {
    advanceAnimTransform(mAnimWait, 1.0f);

    // While another chain is possible the animation goes on.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (!bm->mChain.isSelectingArts()) {
        // Back to the animation for the points of the party.
        mAction = ACTION_POINTS;
        mAnimWait->SetFrame(0.0f);
        mLayout->Animate(0);
        mFullParts = mPrevFullParts;

        if (points >= 300) {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimFull3);
            mLayout->SetAnimationEnable(mAnimFull3, true);
            mAnimFull3->SetFrame(0.0f);
            mLayout->Animate(0);
        } else if (points >= 200) {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimFull2);
            mLayout->SetAnimationEnable(mAnimFull2, true);
            mAnimFull2->SetFrame(0.0f);
            mLayout->Animate(0);
        } else {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimFull1);
            mLayout->SetAnimationEnable(mAnimFull1, true);
            mAnimFull1->SetFrame(0.0f);
            mLayout->Animate(0);
        }
    }
}
// The first of the three parts is full.
void CMenuPTGauge::updateFull0(s32 points) {
    if ((float)points >= 100.0f) {
        mFullParts = 1;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimFull1);
        mLayout->SetAnimationEnable(mAnimFull1, true);
        mAnimFull1->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x65); // SE
    }
}
// The second part is full, or the first one is no longer.
void CMenuPTGauge::updateFull1(s32 points) {
    advanceAnimTransform(mAnimFull1, 1.0f);
    if ((float)points >= 200.0f) {
        mFullParts = 2;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimFull2);
        mLayout->SetAnimationEnable(mAnimFull2, true);
        mAnimFull2->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x65); // SE
    } else {
        if (points < 100) {
            mFullParts = 0;
            mAnimFull1->SetFrame(0.0f);
        }
    }
}

void CMenuPTGauge::updateFull2(s32 points) {
    advanceAnimTransform(mAnimFull2, 1.0f);

    if ((float)points >= 300.0f) {
        mFullParts = 3;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimFull3);
        mLayout->SetAnimationEnable(mAnimFull3, true);
        mAnimFull3->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x66);
    } else {
        if (points < 200) {
            mFullParts = 1;
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimFull1);
            mLayout->SetAnimationEnable(mAnimFull1, true);
            mAnimFull1->SetFrame(0.0f);
            mLayout->Animate(0);
        }
    }
}

// The third part is no longer full.
void CMenuPTGauge::updateFull3(s32 points) {
    advanceAnimTransform(mAnimFull3, 1.0f);

    if (points < 300) {
        mFullParts = 2;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimFull2);
        mLayout->SetAnimationEnable(mAnimFull2, true);
        mAnimFull2->SetFrame(0.0f);
        mLayout->Animate(0);
    }
}

CMenuPTGauge* CMenuPTGauge::sInstance;
