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
#include "kyoshin/cf/code_800F42AC.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt.h>
#include "kyoshin/cf/CfMapEffectManager.hpp"

// Imports used by this unit (data/globals referenced at their retail names).
// Secondary-mode flags bitfield (bit 21 = 0x200000 gated in Move/cbRenderBefore).
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CUICfManager.hpp"
// sdata2 animation frame constants.
// Shared battle ARC resource accessor -- retail calls the unmangled name.


// CLEANUP: renamed all unk fields to descriptive names (see header).

CMenuBattleMode::~CMenuBattleMode() {}

/**
 * Initialises the battle mode layout.
 *
 * Allocates a 0xd00-byte MEM2 region via mLayoutMem, then builds the primary
 * layout (mLayout) and two animation layers (mAnimDefault, mAnimLabel) from the
 * shared battle ARC resource at string offsets 0x10, 0x29, 0x45 respectively.
 * mAnimLabel is disabled at init; mAnimDefault is enabled and its frame set to
 * the initial value. Registers this object as an IScnRender render callback at
 * layer 7 on the owning scene.
 */
void CMenuBattleMode::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0xd00, "CMenuBattleMode", 0);
    // Scoped region guard - destructor releases the region when Init finishes
    CLayoutRegionScope regionGuard(&mLayoutMem);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor, "mf71_battle40_mark.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimDefault, accessor, "mf71_battle40_mark_in.brlan");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimLabel, accessor, "mf71_battle40_mark_roop.brlan");

    mLayout->SetAnimationEnable(mAnimLabel, false);
    mLayout->SetAnimationEnable(mAnimDefault, true);
    mAnimDefault->SetFrame(0.0f);
    mLayout->Animate(0);

    IScnRender* cb = this;
    mScn->addRenderCB(cb, 7, 0);
    mLayoutMem.validateHeap();
}

void CMenuBattleMode::Term() {
    CDeviceVI::waitForDrawDone();

    mScn->removeRenderCB(this);

    if (mLayout) {
        delete mLayout;
        mLayout = 0;
    }

    mLayoutMem.deleteRegion();
    sInstance = nullptr;
}

void CMenuBattleMode::Move() {
    CTaskGame::getInstance();
    // Gate: skip when the task is busy or the global mode bit (0x200000) is set.
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0) {
        return;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0xafa40000)) {
        return;
    }

    switch (mState) {
    case BATTLE_MODE_STATE_IDLE: {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player == 0) {
            break;
        }
        getObjectActor(player);
        if (cf::CBattleManager::getInstance()->mActorList1.size() == 0) {
            break;
        }
        mLayout->SetAnimationEnable(mAnimLabel, false);
        mLayout->SetAnimationEnable(mAnimDefault, true);
        mState = BATTLE_MODE_STATE_DEFAULT_ANIM;
        break;
    }

    case BATTLE_MODE_STATE_DEFAULT_ANIM:
        if (advanceAnimTransform(mAnimDefault, 1.0f)) {
            mLayout->SetAnimationEnable(mAnimDefault, false);
            mLayout->SetAnimationEnable(mAnimLabel, true);
            mAnimLabel->SetFrame(0.0f);
            mState = BATTLE_MODE_STATE_LABEL_ANIM;
        }
        break;

    case BATTLE_MODE_STATE_LABEL_ANIM: {
        advanceAnimTransform(mAnimLabel, 1.0f);
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player == 0) {
            break;
        }
        getObjectActor(player);
        if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) {
            break;
        }
        mLayout->SetAnimationEnable(mAnimLabel, false);
        mLayout->SetAnimationEnable(mAnimDefault, true);
        mState = BATTLE_MODE_STATE_HIDE;
        break;
    }

    case BATTLE_MODE_STATE_HIDE:
        if (AnimRewindFrame(mAnimDefault, 1.0f)) {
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
    // Gate: skip when the task is busy or the global mode bit (0x200000) is set.
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0) {
        return;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0xafa40000)) {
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
    : mScn(scene), mLayout(nullptr), mAnimDefault(nullptr), mAnimLabel(nullptr),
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
