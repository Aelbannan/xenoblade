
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

extern void playUISound(u32);

// Handlers by mActionIdx and by mGaugeBase.
CMenuPTGaugePtmf sPTGaugeActionDispatch[] = {
    &CMenuPTGauge::PTGaugeDispat,
    &CMenuPTGauge::PTGaugeTickDn,
    &CMenuPTGauge::PTGaugeSpecUp,
};
CMenuPTGaugePtmf sPTGaugeValueDispatch[] = {
    &CMenuPTGauge::PTGaugeClsAct,
    &CMenuPTGauge::PTGaugeEntAct,
    &CMenuPTGauge::PTGaugeClsAnm,
    &CMenuPTGauge::PTGaugeIdlAct,
};

CMenuPTGauge::CMenuPTGauge(CScn* scene)
    : mScn(scene), mLayout(NULL), mAnimDefault(NULL), mAnimOpen(NULL),
      mAnimClose(NULL), mAnimIdle(NULL), mAnimSpecial(NULL), mPhase(0),
      mActionIdx(0), mGaugeBase(0), mGaugePrev(0), mSpecialGaugeTimer(0), mGaugeInit(-1) {}
CMenuPTGauge::~CMenuPTGauge() {}

void CMenuPTGauge::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0x1200, "CMenuPTGauge", 0);
    CLayoutRegionScope regionGuard(&mLayoutMem);

    nw4r::lyt::ArcResourceAccessor* accessor;

    accessor = CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "mf71_battle70_party00.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimDefault, accessor, "mf71_battle70_party00_in.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimOpen, accessor, "mf71_battle70_party00_full_part1.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimClose, accessor, "mf71_battle70_party00_full_part2.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimIdle, accessor, "mf71_battle70_party00_full.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimSpecial, accessor, "mf71_battle70_party00_wait.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());

    mLayout->Animate(0);
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimDefault);
    mLayout->SetAnimationEnable(mAnimDefault, true);

    mScn->addRenderCB(this, 0xa, 0);

    mLayoutMem.validateHeap();
}

void CMenuPTGauge::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);

    if (mLayout != NULL) {
        delete mLayout;
        mLayout = NULL;
    }

    mLayoutMem.deleteRegion();
    CMenuPTGauge::sInstance = NULL;
}

// The gauge comes with a battle and goes when it ends or the party has fallen.
void CMenuPTGauge::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0xAFA40000u) {
        return;
    }

    switch (mPhase) {
    case 0: {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        _reslist_node<cf::CfObjectActor*>* actorNode;
        u32 actorCount;
        _reslist_node<cf::CfObjectActor*>* actorEnd;
        actorEnd = bm->mActorList1.mStartNodePtr;
        actorNode = actorEnd->mNext;
        actorCount = 0;
        while (actorNode != actorEnd) {
            actorNode = actorNode->mNext;
            ++actorCount;
        }
        if (actorCount == 0) {
            break;
        }

        mGaugeBase = 0;
        mActionIdx = 0;
        mPhase = 1;

        if (mLayout != NULL) {
            if (mGaugeInit != 0) {
                mGaugeInit = 0;
                nw4r::lyt::Pane* pane =
                    mLayout->GetRootPane()->FindPaneByName("pic_gage00", true);
                if (pane != NULL) {
                    nw4r::lyt::Size size;
                    // Collapse the gauge pane using the zeroed gauge value.
                    f32 gaugeZero = 0.0f;
                    f32 ratio = gaugeZero / 300.0f;
                    size.width = ratio * 128.0f;
                    size.height = pane->GetSize().height;
                    pane->SetSize(size);
                }
            }
        }
        playUISound(0xa0);
        break;
    }
    case 1: {
        if (advanceAnimTransform(mAnimDefault, 1.0f) != 0) {
            mPhase = 2;
        }
        break;
    }
    case 2: {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        s32 partyVal = bm->mPartyGauge.gaugeValue;

        (this->*sPTGaugeActionDispatch[mActionIdx])(partyVal);

        if (partyVal <= 0) {
            bm = cf::CBattleManager::getInstance();
            _reslist_node<cf::CfObjectActor*>* actorNode;
            u32 actorCount;
            _reslist_node<cf::CfObjectActor*>* actorEnd;
            actorEnd = bm->mActorList1.mStartNodePtr;
            actorNode = actorEnd->mNext;
            actorCount = 0;
            while (actorNode != actorEnd) {
                actorNode = actorNode->mNext;
                ++actorCount;
            }
            if (actorCount == 0) {
                mPhase = 3;
                mLayout->Animate(0);
                mLayout->UnbindAllAnimation();
                mLayout->BindAnimation(mAnimDefault);
                mLayout->SetAnimationEnable(mAnimDefault, true);
                playUISound(0xa1);
                break;
            }
        }

        if (mActionIdx >= 1) {
            break;
        }

        bm = cf::CBattleManager::getInstance();
        if (!bm->mChain.isTryExtend()) {
            break;
        }

        mActionIdx = 2;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimSpecial);
        mLayout->SetAnimationEnable(mAnimSpecial, true);
        mAnimSpecial->SetFrame(0.0f);
        mLayout->Animate(0);
        mGaugePrev = mGaugeBase;
        break;
    }
    case 3: {
        if (AnimRewindFrame(mAnimDefault, 1.0f) != 0) {
            mPhase = 0;
        }
        break;
    }
    default:
        break;
    }

    mLayout->Animate(0);
}

void CMenuPTGauge::cbRenderBefore(CScn*) {
    // getInstance result discarded; feeds static isFlag01Set call schedule
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() != 0 ||
        (gmPauseFlags & 0x200000) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (mPhase == 0) { // gauge not initialised yet
        return;
    }
    if (gmGameFlags & 0xAFA40000u) { // UI suppress composite mask (event/talk/vision)
        return;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE); // disable Z compare, always pass
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

CMenuPTGauge* CMenuPTGauge::create(CProcess* parent, CScn* scene) {
    if (sInstance != NULL) {
        return NULL;
    }
    CMenuPTGauge* gauge = new (CWorkThreadSystem::getWorkMem()) CMenuPTGauge(scene);
    CMenuPTGauge::sInstance = gauge;
    gauge->Regist(parent, false);
    return CMenuPTGauge::sInstance;
}

CMenuPTGauge* CMenuPTGauge::getInstance() {
    return CMenuPTGauge::sInstance;
}

void CMenuPTGauge::tickSP() {
    // When the gauge is active (phase 2) on the default action and the party
    // value hits 300, switch to the special action with a 300-frame counter.
    CMenuPTGauge* gauge = CMenuPTGauge::sInstance;
    if (gauge->mPhase == 2) {
        if (gauge->mActionIdx < 1) {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            if (bm->mPartyGauge.gaugeValue == 0x12c) {
                gauge->mActionIdx = 1;
                gauge->mSpecialGaugeTimer = 0x12c;
            }
        }
    }
}
// The gauge is as wide as the points of the party.
void CMenuPTGauge::PTGaugeDispat(s32 partyVal) {
    if (mLayout != NULL && mGaugeInit != partyVal) {
        mGaugeInit = partyVal;
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName("pic_gage00", true);
        if (pane != NULL) {
            nw4r::lyt::Size size;
            // 300 points fill it.
            size.width = 128.0f * ((float)partyVal / 300.0f);
            size.height = pane->GetSize().height;
            pane->SetSize(size);
        }
    }
    (this->*sPTGaugeValueDispatch[mGaugeBase])(partyVal);
}

// The gauge runs empty with the time.
void CMenuPTGauge::PTGaugeTickDn(s32 partyVal) {
    s32 v = (s32)((f32)mSpecialGaugeTimer - 30.0f);
    mSpecialGaugeTimer = v;
    if (v < 0) {
        mActionIdx = 0;
        mGaugeBase = 0;
        mSpecialGaugeTimer = 0;
    }
    s32 cur = mSpecialGaugeTimer;
    if (mLayout != NULL && mGaugeInit != cur) {
        mGaugeInit = cur;
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName("pic_gage00", true);
        if (pane != NULL) {
            nw4r::lyt::Size size;
            // 128.0f scaled by cur / 300.0f.
            size.width = 128.0f * ((f32)cur / 300.0f);
            size.height = pane->GetSize().height;
            pane->SetSize(size);
        }
    }
}
void CMenuPTGauge::PTGaugeSpecUp(s32 partyVal) {
    // Advance the special animation one frame (result unused).
    advanceAnimTransform(mAnimSpecial, 1.0f);

    // Another chain is possible: the special animation goes on.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (!bm->mChain.isTryExtend()) {
        // Reset to the default action and re-bind the gauge animation for the
        // current party gauge value: >= 300 idle, 200..299 close, < 200 open.
        mActionIdx = 0;
        mAnimSpecial->SetFrame(0.0f);
        mLayout->Animate(0);
        mGaugeBase = mGaugePrev;

        if (partyVal >= 300) {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimIdle);
            mLayout->SetAnimationEnable(mAnimIdle, true);
            mAnimIdle->SetFrame(0.0f);
            mLayout->Animate(0);
        } else if (partyVal >= 200) {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimClose);
            mLayout->SetAnimationEnable(mAnimClose, true);
            mAnimClose->SetFrame(0.0f);
            mLayout->Animate(0);
        } else {
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimOpen);
            mLayout->SetAnimationEnable(mAnimOpen, true);
            mAnimOpen->SetFrame(0.0f);
            mLayout->Animate(0);
        }
    }
}
// The first of the three parts is full.
void CMenuPTGauge::PTGaugeClsAct(s32 partyVal) {
    if ((float)partyVal >= 100.0f) {
        mGaugeBase = 1;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimOpen);
        mLayout->SetAnimationEnable(mAnimOpen, true);
        mAnimOpen->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x65); // SE
    }
}
// The second part is full, or the first one is no longer.
void CMenuPTGauge::PTGaugeEntAct(s32 partyVal) {
    advanceAnimTransform(mAnimOpen, 1.0f);
    if ((float)partyVal >= 200.0f) {
        mGaugeBase = 2;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimClose);
        mLayout->SetAnimationEnable(mAnimClose, true);
        mAnimClose->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x65); // SE
    } else {
        if (partyVal < 100) {
            mGaugeBase = 0;
            mAnimOpen->SetFrame(0.0f);
        }
    }
}

void CMenuPTGauge::PTGaugeClsAnm(s32 partyVal) {
    // Advance the close animation one frame (result unused).
    advanceAnimTransform(mAnimClose, 1.0f);

    if ((float)partyVal >= 300.0f) {
        mGaugeBase = 3;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimIdle);
        mLayout->SetAnimationEnable(mAnimIdle, true);
        mAnimIdle->SetFrame(0.0f);
        mLayout->Animate(0);
        playUISound(0x66);
    } else {
        if (partyVal < 200) {
            mGaugeBase = 1;
            mLayout->Animate(0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimOpen);
            mLayout->SetAnimationEnable(mAnimOpen, true);
            mAnimOpen->SetFrame(0.0f);
            mLayout->Animate(0);
        }
    }
}

// The third part is no longer full.
void CMenuPTGauge::PTGaugeIdlAct(s32 partyVal) {
    // Advance the idle animation one frame (result unused).
    advanceAnimTransform(mAnimIdle, 1.0f);

    if (partyVal < 300) {
        mGaugeBase = 2;
        mLayout->Animate(0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimClose);
        mLayout->SetAnimationEnable(mAnimClose, true);
        mAnimClose->SetFrame(0.0f);
        mLayout->Animate(0);
    }
}

// Live instance
CMenuPTGauge* CMenuPTGauge::sInstance;
