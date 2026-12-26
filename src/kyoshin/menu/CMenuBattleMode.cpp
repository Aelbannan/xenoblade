#include "kyoshin/menu/CMenuBattleMode.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/CTaskGame.hpp"
#include <types.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CVisionSub.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt.h>
#include "kyoshin/cf/CfMapEffectManager.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuBattleMode::~CMenuBattleMode() {}

void CMenuBattleMode::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0xd00, "CMenuBattleMode", 0);
    CLayoutRegionScope regionGuard(&mLayoutMem);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "mf71_battle40_mark.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimIn, accessor, "mf71_battle40_mark_in.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimLoop, accessor, "mf71_battle40_mark_roop.brlan");

    mLayout->SetAnimationEnable(mAnimLoop, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mLayout->Animate(0);

    mScn->addRenderCB(this, 7, 0);
    mLayoutMem.validateHeap();
}

void CMenuBattleMode::Term() {
    CDeviceVI::waitForDrawDone();

    mScn->removeRenderCB(this);

    if (mLayout) {
        delete mLayout;
        mLayout = nullptr;
    }

    mLayoutMem.deleteRegion();
    sInstance = nullptr;
}

void CMenuBattleMode::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) {
        return;
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_MASK_BUSY)) {
        return;
    }

    switch (mState) {
    case BATTLE_MODE_STATE_IDLE: {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player == nullptr) {
            break;
        }
        getObjectActor(player);
        if (cf::CBattleManager::getInstance()->mActors.size() == 0) {
            break;
        }
        mLayout->SetAnimationEnable(mAnimLoop, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mState = BATTLE_MODE_STATE_IN;
        break;
    }

    case BATTLE_MODE_STATE_IN:
        if (advanceAnimTransform(mAnimIn, 1.0f)) {
            mLayout->SetAnimationEnable(mAnimIn, false);
            mLayout->SetAnimationEnable(mAnimLoop, true);
            mAnimLoop->SetFrame(0.0f);
            mState = BATTLE_MODE_STATE_LOOP;
        }
        break;

    case BATTLE_MODE_STATE_LOOP: {
        advanceAnimTransform(mAnimLoop, 1.0f);
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player == nullptr) {
            break;
        }
        getObjectActor(player);
        if (cf::CBattleManager::getInstance()->mActors.size() != 0) {
            break;
        }
        mLayout->SetAnimationEnable(mAnimLoop, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mState = BATTLE_MODE_STATE_OUT;
        break;
    }

    case BATTLE_MODE_STATE_OUT:
        if (AnimRewindFrame(mAnimIn, 1.0f)) {
            mState = BATTLE_MODE_STATE_IDLE;
        }
        break;

    default:
        break;
    }

    if (mState != BATTLE_MODE_STATE_IDLE) {
        mLayout->Animate(0);
    }
}

void CMenuBattleMode::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) {
        return;
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_MASK_BUSY)) {
        return;
    }
    if (mState == BATTLE_MODE_STATE_IDLE) {
        return;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);  // disable Z compare, always pass
    {
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        drawLayout(mLayout, &drawInfo, 0, 1);
    }
}

CMenuBattleMode* CMenuBattleMode::sInstance;

inline CMenuBattleMode::CMenuBattleMode(CScn* scene)
    : mScn(scene), mLayout(nullptr), mAnimIn(nullptr), mAnimLoop(nullptr),
      mState(BATTLE_MODE_STATE_IDLE) {}

CMenuBattleMode* CMenuBattleMode::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuBattleMode* menu = new (CWorkThreadSystem::getWorkMem()) CMenuBattleMode(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}
