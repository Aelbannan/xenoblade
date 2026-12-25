
#include "monolib/work/CProcess.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/CQuestWindowApi.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/menu/CMenuEnemyState.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "kyoshin/CUIBattleManager.hpp"
#include <nw4r/math.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>

#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include "decomp.h"
#include <revolution/GX.h>
#include <stdio.h>
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"

#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/menu/CMenuPTGauge.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuArtsSelect* CMenuArtsSelect::spInstance;
cf::CfObjectEff* CMenuArtsSelect::spGaugeEffect;

// Cursor position and scale for each slot; slot 4 is the talent art.
static const s16 sCursorPosX[9] = {-214, -164, -114, -64, 0, 64, 114, 164, 214};
static const s16 sCursorPosY[9] = {-154, -154, -154, -154, -146, -154, -154, -154, -154};
static const f32 sCursorScale[9] = {0.8f, 0.8f, 0.8f, 0.8f, 0.9f, 0.8f, 0.8f, 0.8f, 0.8f};
// MNU_battle row with the name and help text of each talent slot mode.
static const s16 sModeTextIds[5] = {1, 2, 3, 4, 1};

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CTagProcessorBase.hpp"

#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/menu/CMenuPTGauge.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/menu/CMenuSelectShop.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuArtsSelect::CMenuArtsSelect(CScn* scn)
    : mScn(scn), mAccessor(nullptr), mSelState(), mBaseLayout(nullptr),
      mBaseAnimIn(nullptr), mBaseAnimOut(nullptr), mCursorLayout(nullptr), mCursorAnimOn(nullptr), mCursorAnimLoop(nullptr),
      mTalentGaugeLayout(nullptr), mTalentGaugeAnimFull(nullptr), mTalentGaugeAnimFullIn(nullptr), unk288(0), mTalentReady(0),
      mTagProcessor(nullptr), mState(ARTS_SELECT_WAIT), mTalentGaugeState(ARTS_SELECT_GAUGE_FILL), mSlot(4), mTalentMode(TALENT_MODE_0), unk32C(0),
      mTargetIndex(0), mOpenMainMenu(0), mHasStatusEA(0), mDisabled(0), mMonadoArtsId(0), mConfirmTimer(0.0f),
      mBattleStarted(0) {
    for (u8 i = 0; i < 9; i++) {
        if (i < 8) {
            mGaugeLayouts[i] = nullptr;
        }
        if (i < 8) {
            mGaugeAnimFull[i] = nullptr;
        }
        if (i < 8) {
            mGaugeAnimFullIn[i] = nullptr;
        }
        if (i < 8) {
            mGaugeStates[i] = ARTS_SELECT_GAUGE_FULL;
        }
        if (i < 8) {
            mSpecialReady[i] = 0;
        }
        mLockLayouts[i] = nullptr;
        mLockAnimIn[i] = nullptr;
        mLockAnimOut[i] = nullptr;
        mLockStates[i] = ARTS_SELECT_LOCK_OFF;
        mRangeLayouts[i] = nullptr;
        mRangeAnimIn[i] = nullptr;
        mRangeStates[i] = ARTS_SELECT_RANGE_OFF;
        mKizunaLayouts[i] = nullptr;
        mKizunaAnim[i] = nullptr;
    }
    for (int i = 0; i < 9; i++) {
        mArtsPanes[i] = nullptr;
        mIconPanes[i] = nullptr;
        mRefPanes[i] = nullptr;
    }
    mSelState.set(-1, -1, -1);
    CMenuArtsSelect::spGaugeEffect = nullptr;
    mPartyCount = 0;
    mHoldMode = 0;
}

CMenuArtsSelect::~CMenuArtsSelect() {}

void CMenuArtsSelect::clearArtsRef() { CMenuArtsSelect::spGaugeEffect = nullptr; }

// Puts the cursor pane onto the selected slot.
inline void CMenuArtsSelect::placeCursor(nw4r::lyt::Pane* pane) {
    nw4r::math::VEC3 trans = pane->GetTranslate();
    trans.x = sCursorPosX[mSlot];
    trans.y = sCursorPosY[mSlot];
    pane->SetTranslate(trans);
    f32 scale = sCursorScale[mSlot];
    pane->SetScale(nw4r::math::VEC2(scale, scale));
}

void CMenuArtsSelect::Init() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x17a00, "CMenuArtsSelect", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    mtl::MemManager::setMemInitFlag(0);
    mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();

    mAccessor = CUICfManager::getArcResourceAccessor();

    buildLayout(&mBaseLayout, mAccessor, "mf15_arts20_base.brlyt");
    bindLayoutAnimTransform(mBaseLayout, &mBaseAnimIn, mAccessor, "mf15_arts20_base_in.brlan");
    bindLayoutAnimTransform(mBaseLayout, &mBaseAnimOut, mAccessor, "mf15_arts20_base_out.brlan");

    {
        nw4r::lyt::Pane* rootPane = mBaseLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, fontObj->getFont());
    }

    {
        nw4r::lyt::Pane* pane = mBaseLayout->GetRootPane()->FindPaneByName("txt_helpmess", true);
        if (pane != nullptr) {
            static_cast<nw4r::lyt::TextBox*>(pane)->SetTagProcessor(mTagProcessor);
        }
    }

    LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject", nullptr, nullptr);
    LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", nullptr, mTagProcessor);

    mBaseLayout->SetAnimationEnable(mBaseAnimOut, false);
    mBaseLayout->SetAnimationEnable(mBaseAnimIn, true);
    mBaseLayout->Animate(0);

    buildLayout(&mCursorLayout, mAccessor, "mf15_arts22_cursor.brlyt");
    bindLayoutAnimTransform(mCursorLayout, &mCursorAnimOn, mAccessor, "mf15_arts22_cursor_on.brlan");
    bindLayoutAnimTransform(mCursorLayout, &mCursorAnimLoop, mAccessor, "mf15_arts22_cursor_roop.brlan");

    placeCursor(mCursorLayout->GetRootPane()->FindPaneByName("nul_arts00", true));
    mCursorLayout->GetRootPane()->SetVisible(false);

    mCursorLayout->SetAnimationEnable(mCursorAnimOn, false);
    mCursorLayout->SetAnimationEnable(mCursorAnimLoop, true);
    mCursorLayout->Animate(0);

    buildLayout(&mTalentGaugeLayout, mAccessor, "mf15_arts26_effect_gage.brlyt");
    bindLayoutAnimTransform(mTalentGaugeLayout, &mTalentGaugeAnimFull, mAccessor, "mf15_arts26_effect_gage_full.brlan");
    bindLayoutAnimTransform(mTalentGaugeLayout, &mTalentGaugeAnimFullIn, mAccessor, "mf15_arts26_effect_gage_full_in.brlan");

    {
        nw4r::math::VEC3 trans = mTalentGaugeLayout->GetRootPane()->FindPaneByName("nul_gage", true)->GetTranslate();
        trans.x = static_cast<f32>(sCursorPosX[4]);
        trans.y = static_cast<f32>(sCursorPosY[4]);
        mTalentGaugeLayout->GetRootPane()->FindPaneByName("nul_gage", true)->SetTranslate(trans);
        f32 s = sCursorScale[4];
        mTalentGaugeLayout->GetRootPane()->FindPaneByName("nul_gage", true)->SetScale(nw4r::math::VEC2(s, s));
    }

    mTalentGaugeLayout->SetAnimationEnable(mTalentGaugeAnimFullIn, false);
    mTalentGaugeLayout->SetAnimationEnable(mTalentGaugeAnimFull, true);
    mTalentGaugeAnimFull->SetFrame(0.0f);
    mTalentGaugeLayout->Animate(0);

    for (s32 i = 0; i < 8; i++) {
        buildLayout(&mGaugeLayouts[i], mAccessor, "mf15_arts26_effect_gage.brlyt");
        bindLayoutAnimTransform(mGaugeLayouts[i], &mGaugeAnimFull[i], mAccessor, "mf15_arts26_effect_gage_full.brlan");
        bindLayoutAnimTransform(mGaugeLayouts[i], &mGaugeAnimFullIn[i], mAccessor, "mf15_arts26_effect_gage_full_in.brlan");

        nw4r::math::VEC3 trans =
            mGaugeLayouts[i]->GetRootPane()->FindPaneByName("nul_gage", true)->GetTranslate();
        s32 lookupIdx = i;
        if (i >= 4) lookupIdx = i + 1;
        trans.x = static_cast<f32>(sCursorPosX[lookupIdx]);
        trans.y = static_cast<f32>(sCursorPosY[lookupIdx]);
        mGaugeLayouts[i]->GetRootPane()->FindPaneByName("nul_gage", true)->SetTranslate(trans);
        f32 s = sCursorScale[lookupIdx];
        mGaugeLayouts[i]->GetRootPane()->FindPaneByName("nul_gage", true)->SetScale(nw4r::math::VEC2(s, s));

        mGaugeLayouts[i]->SetAnimationEnable(mGaugeAnimFullIn[i], false);
        mGaugeLayouts[i]->SetAnimationEnable(mGaugeAnimFull[i], true);

        f32 frame = static_cast<f32>(mGaugeAnimFull[i]->GetFrameSize()) - 1.0f;
        mGaugeAnimFull[i]->SetFrame(frame);

        mGaugeLayouts[i]->Animate(0);

        mSlotRecharged[i] = 1;
    }

    mGaugeFlags = 0;

    for (s32 i = 0; i < 9; i++) {
        buildLayout(&mLockLayouts[i], mAccessor, "mf15_arts28_effect_lock.brlyt");
        bindLayoutAnimTransform(mLockLayouts[i], &mLockAnimIn[i], mAccessor, "mf15_arts28_effect_lock_in.brlan");
        bindLayoutAnimTransform(mLockLayouts[i], &mLockAnimOut[i], mAccessor, "mf15_arts28_effect_lock_out.brlan");

        nw4r::math::VEC3 trans =
            mLockLayouts[i]->GetRootPane()->FindPaneByName("nul_lock", true)->GetTranslate();
        // Position 4 is the talent slot, which comes last here.
        s32 lookupIdx = i;
        if (lookupIdx == 8) {
            lookupIdx = 4;
        } else if (lookupIdx >= 4) {
            lookupIdx++;
        }
        trans.x = static_cast<f32>(sCursorPosX[lookupIdx]);
        trans.y = static_cast<f32>(sCursorPosY[lookupIdx]);
        mLockLayouts[i]->GetRootPane()->FindPaneByName("nul_lock", true)->SetTranslate(trans);
        f32 s = sCursorScale[lookupIdx];
        mLockLayouts[i]->GetRootPane()->FindPaneByName("nul_lock", true)->SetScale(nw4r::math::VEC2(s, s));

        mLockLayouts[i]->SetAnimationEnable(mLockAnimOut[i], false);
        mLockLayouts[i]->SetAnimationEnable(mLockAnimIn[i], true);
        mLockAnimIn[i]->SetFrame(0.0f);
        mLockLayouts[i]->Animate(0);
    }

    mLockFlags = 0;

    for (u8 i = 0; i < 9; i++) {
        buildLayout(&mRangeLayouts[i], mAccessor, "mf15_arts29_effect_range.brlyt");
        bindLayoutAnimTransform(mRangeLayouts[i], &mRangeAnimIn[i], mAccessor, "mf15_arts29_effect_range_in.brlan");

        mRangeLayouts[i]->SetAnimationEnable(mRangeAnimIn[i], true);
        mRangeAnimIn[i]->SetFrame(0.0f);
        mRangeLayouts[i]->Animate(0);

        nw4r::math::VEC3 trans =
            mRangeLayouts[i]->GetRootPane()->FindPaneByName("nul_range", true)->GetTranslate();
        // Position 4 is the talent slot, which comes last here.
        s32 lookupIdx = i;
        if (lookupIdx == 8) {
            lookupIdx = 4;
        } else if (lookupIdx >= 4) {
            lookupIdx++;
        }
        trans.x = static_cast<f32>(sCursorPosX[lookupIdx]);
        trans.y = static_cast<f32>(sCursorPosY[lookupIdx]);
        mRangeLayouts[i]->GetRootPane()->FindPaneByName("nul_range", true)->SetTranslate(trans);
        f32 s = sCursorScale[lookupIdx];
        mRangeLayouts[i]->GetRootPane()->FindPaneByName("nul_range", true)->SetScale(nw4r::math::VEC2(s, s));
    }

    mRangeFlags = 0;

    for (s32 i = 0; i < 9; i++) {
        buildLayout(&mKizunaLayouts[i], mAccessor, "mf15_arts25_effect_kizuna.brlyt");
        bindLayoutAnimTransform(mKizunaLayouts[i], &mKizunaAnim[i], mAccessor, "mf15_arts25_effect_kizuna_in_out.brlan");

        nw4r::math::VEC3 trans =
            mKizunaLayouts[i]->GetRootPane()->FindPaneByName("nul_kizuna", true)->GetTranslate();
        // Position 4 is the talent slot, which comes last here.
        s32 lookupIdx = i;
        if (lookupIdx == 8) {
            lookupIdx = 4;
        } else if (lookupIdx >= 4) {
            lookupIdx++;
        }
        trans.x = static_cast<f32>(sCursorPosX[lookupIdx]);
        trans.y = static_cast<f32>(sCursorPosY[lookupIdx]);
        mKizunaLayouts[i]->GetRootPane()->FindPaneByName("nul_kizuna", true)->SetTranslate(trans);
        f32 s = sCursorScale[lookupIdx];
        mKizunaLayouts[i]->GetRootPane()->FindPaneByName("nul_kizuna", true)->SetScale(nw4r::math::VEC2(s, s));

        mKizunaLayouts[i]->SetAnimationEnable(mKizunaAnim[i], true);

        f32 frame = static_cast<f32>(mKizunaAnim[i]->GetFrameSize()) - 1.0f;
        mKizunaAnim[i]->SetFrame(frame);

        mKizunaLayouts[i]->Animate(0);
    }

    mKizunaFlags = 0;
    mDrawFlags = DRAW_GAUGE_FIRST;

    bindEntryPanes();
    updatePartyList(0);
    mPartyCount = getPartyCount();

    mScn->addRenderCB(this, 0xa, 0);

    mMemRegion.validateHeap();
}

void CMenuArtsSelect::Term() {
    if (CMenuArtsSelect::spGaugeEffect != nullptr) {
        CMenuArtsSelect::spGaugeEffect->mListener = nullptr;
        CMenuArtsSelect::spGaugeEffect->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        CMenuArtsSelect::spGaugeEffect = nullptr;
    }

    CDeviceVI::waitForDrawDone();

    mScn->removeRenderCB(this);

    for (s32 i = 0; i < 9; i++) {
        if (mKizunaLayouts[i] != nullptr) {
            delete mKizunaLayouts[i];
            mKizunaLayouts[i] = nullptr;
        }
        if (mRangeLayouts[i] != nullptr) {
            delete mRangeLayouts[i];
            mRangeLayouts[i] = nullptr;
        }
        if (mLockLayouts[i] != nullptr) {
            delete mLockLayouts[i];
            mLockLayouts[i] = nullptr;
        }
        if (i < 8) {
            if (mGaugeLayouts[i] != nullptr) {
                delete mGaugeLayouts[i];
                mGaugeLayouts[i] = nullptr;
            }
        }
    }

    if (mTalentGaugeLayout != nullptr) {
        delete mTalentGaugeLayout;
        mTalentGaugeLayout = nullptr;
    }
    if (mCursorLayout != nullptr) {
        delete mCursorLayout;
        mCursorLayout = nullptr;
    }
    if (mBaseLayout != nullptr) {
        delete mBaseLayout;
        mBaseLayout = nullptr;
    }
    if (mTagProcessor != nullptr) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
    }

    mMemRegion.deleteRegion();

    CMenuArtsSelect::spInstance = nullptr;

    if (CMenuEnemyState::getInstance() != nullptr) {
        CMenuEnemyState::getInstance()->mSelectCursor.reset();
    }
    if (CMenuBattlePlayerState::getInstance() != nullptr) {
        CMenuBattlePlayerState::getInstance()->mCursor.reset();
    }
    if (mOpenMainMenu != 0) {
        CUICfManager::queueMainMenu();
    }
}

// Name and help text of the selected chain-attack mode.
void CMenuArtsSelect::showModeText() {
    const char* name = BdatTouchStringCell("MNU_battle", "name", sModeTextIds[mTalentMode]);
    const char* help = BdatTouchStringCell("MNU_battle", "help", sModeTextIds[mTalentMode]);
    LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject", name, nullptr);
    LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", help, mTagProcessor);
}

// Name and help text of the player's selected art.
void CMenuArtsSelect::showArtText() {
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player != nullptr) {
        cf::CArtsSet* arts = player->getArtsSet2();
        s32 index = mSlot;
        if (index > 4) index--;
        cf::CArtsParam* param = arts->getParamAt(index);
        const char* help = param->getHelpText();
        LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject", param->mName.c_str(), nullptr);
        LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", help, mTagProcessor);
    }
}

// The slot after this one; the ninth wraps to the first. Name-guess.
static inline s32 nextSlot(s32 slot) {
    if (slot == 8) {
        slot = 0;
    } else {
        slot++;
    }
    return slot;
}

// Name-guess: ARTS_SELECT_GAUGE_FULL_IN of a slot, next to updateSlotGauge and updateSlotHighlight.
inline void CMenuArtsSelect::updateSlotRecast(s32 i) {
    mGaugeFlags |= (1 << i) | (1 << (i + 9));
    cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
    // The recast effect is cut short once the player's arts are
    // silenced or the art starts to recharge.
    bool stop = false;
    if (player != nullptr && player->getArtsSet()->mActiveRow != 0) stop = true;
    cf::CArtsParam* param = player->getArtsSet2()->getParamAt(i);
    if (!stop && param->mIconBase != 0) {
        f32 ratio;
        if (param->getRecast()) {
            ratio = param->mRecastLeft / param->getRecast();
        } else {
            ratio = -1.0f;
        }
        if (ratio > 0.0f) stop = true;
    }
    if (advanceAnimTransform(mGaugeAnimFullIn[i], 1.0f) != 0 || stop) {
        mGaugeStates[i] = ARTS_SELECT_GAUGE_FULL;
        mGaugeLayouts[i]->SetAnimationEnable(mGaugeAnimFullIn[i], false);
        mGaugeLayouts[i]->SetAnimationEnable(mGaugeAnimFull[i], true);
    }
}

void CMenuArtsSelect::Move() {
    char* helpStr;
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }

    mSelState.set(-1, -1, -1);

    if ((gmGameFlags & GAME_MASK_BUSY) || cf::CfGameManager::isSceneStopped() || CMenuSelectShop::getInstance() ||
        getQuestWindow() || CSysWinBuff::getInstance() != nullptr || CMenuEnemyState::getInstance() == nullptr ||
        CMenuBattlePlayerState::getInstance() == nullptr) {
        return;
    }

    updateSlotStates();

    {
        bool visible = isArtsHelpShown();
        mHelpPanes[0]->SetVisible(visible);
        mHelpPanes[1]->SetVisible(visible);
        mHelpPanes[2]->SetVisible(visible);
        mHelpPanes[3]->SetVisible(visible);
        mHelpPanes[4]->SetVisible(visible);
        mHelpPanes[5]->SetVisible(visible);
        mHelpPanes[6]->SetVisible(visible);
    }

    if (mState >= ARTS_SELECT_OPEN) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != nullptr) {
            if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
                if (mBattleStarted == 0) {
                    mBattleStarted = 1;
                    mTalentMode = TALENT_MODE_ARTS;
                    refreshPaneTextures();
                    if (mSlot == 4) {
                        refreshHelpText();
                    }
                }
            } else {
                mBattleStarted = 0;
            }
        }
    }

    switch (mState) {
    case ARTS_SELECT_WAIT:
        mDrawFlags |= DRAW_BASE_ANIMATE;
        if (CUIBattleManager::isReady() != 0) {
            refreshPaneTextures();
            playUISound(0x42);
            mState = ARTS_SELECT_OPENING;
        }
        break;
    case ARTS_SELECT_OPENING:
        mDrawFlags |= DRAW_BASE_ANIMATE;
        if (advanceAnimTransform(mBaseAnimIn, 1.0f) != 0) {
            nw4r::lyt::Pane* cursorRoot = mCursorLayout->GetRootPane();
            cursorRoot->SetVisible(true);
            char* nameStr;
            nameStr =
                BdatTouchStringCell("MNU_battle", "name", 1);
            helpStr =
                BdatTouchStringCell("MNU_battle", "help", 1);
            LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject", nameStr, nullptr);
            LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", helpStr,
                          mTagProcessor);
            mState = ARTS_SELECT_OPEN;
        }
        break;
    case ARTS_SELECT_OPEN:
        updateOpen();
        break;
    case ARTS_SELECT_CLOSING:
        mDrawFlags |= DRAW_BASE_ANIMATE | DRAW_CLOSING;
        if (advanceAnimTransform(mBaseAnimOut, 1.0f) != 0) {
            mRemoveRequest = 1;
        }
        if (mDrawFlags & DRAW_GAUGE) {
            f32 frame = mBaseAnimOut->GetFrame();
            nw4r::lyt::Pane* rootPane = mTalentGaugeLayout->GetRootPane();
            rootPane->SetTranslate(nw4r::math::VEC2(0.0f, -80.0f * frame));
            mDrawFlags |= DRAW_GAUGE_ANIMATE;
        }
        break;
    case ARTS_SELECT_CONFIRM_ANIM:
        updatePageMode();
        break;
    case ARTS_SELECT_TARGET_OPENING:
        if (CMenuEnemyState::getInstance() != nullptr) {
            if (CMenuBattlePlayerState::getInstance() != nullptr) {
                if (CMenuEnemyState::getInstance()->mSelectCursor.isIdle() !=
                    0) {
                    if (CMenuBattlePlayerState::getInstance()->mCursor.isIdle() != 0) {
                        mState = ARTS_SELECT_TARGET_SELECT;
                    }
                }
            }
        }
        break;
    case ARTS_SELECT_TARGET_SELECT:
        handleConfirm();
        break;
    case ARTS_SELECT_TARGET_CLOSING:
        if (CMenuEnemyState::getInstance() != nullptr) {
            if (CMenuBattlePlayerState::getInstance() != nullptr) {
                if (CMenuEnemyState::getInstance()->mSelectCursor.isIdle() !=
                    0) {
                    if (CMenuBattlePlayerState::getInstance()->mCursor.isIdle() != 0) {
                        mCursorLayout->GetRootPane()->SetVisible(true);
                        mState = ARTS_SELECT_OPEN;
                    }
                }
            }
        }
        break;
    case ARTS_SELECT_CONFIRMED:
        advanceConfirmState();
        break;
    }

    if (mState != ARTS_SELECT_WAIT) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != nullptr) {
            if (mState >= ARTS_SELECT_OPEN && !(mDrawFlags & DRAW_CLOSING)) {
                if (mTalentMode == TALENT_MODE_ARTS) {
                    switch (mTalentGaugeState) {
                    case ARTS_SELECT_GAUGE_FILL:
                        driveArtsGauge();
                        break;
                    case ARTS_SELECT_GAUGE_FULL_IN:
                        mDrawFlags |= DRAW_GAUGE_ANIMATE | DRAW_GAUGE;
                        if (advanceAnimTransform(mTalentGaugeAnimFullIn, 1.0f) != 0) {
                            mTalentGaugeState = ARTS_SELECT_GAUGE_FULL;
                        }
                        break;
                    case ARTS_SELECT_GAUGE_FULL:
                        driveTalentGauge();
                        break;
                    }
                }

                for (s32 i = 0; i < 8; i++) {
                    switch (mGaugeStates[i]) {
                    case ARTS_SELECT_GAUGE_FILL:
                        updateSlotGauge(i);
                        break;
                    case ARTS_SELECT_GAUGE_FULL_IN: {
                        updateSlotRecast(i);
                        break;
                    }
                    case ARTS_SELECT_GAUGE_FULL:
                        updateSlotHighlight(i);
                        break;
                    }
                }
            }

            {
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                if (bm->mActorList1.size() == 0) {
                    CPad* pad = cf::CfGameManager::getCurrentPad();
                    u32 bit;
                    if (cf::CfGameManager::isClassicController(-1) != 0) {
                        bit = (pad->mPressedButtonFlags >> 23) & 1;
                    } else {
                        bit = (pad->mPressedButtonFlags >> 10) & 1;
                    }
                    if (bit != 0) {
                        f32 v = actor->getHp();
                        if (v > 0.0f) {
                            mOpenMainMenu = 1;
                        }
                    }
                }
            }
        }

        if (mState >= ARTS_SELECT_OPEN && !(mDrawFlags & DRAW_CLOSING)) {
            for (s32 i = 0; i < 9; i++) {
                switch (mLockStates[i]) {
                case ARTS_SELECT_LOCK_OFF: {
                    mLockFlags &= ~((1 << i) | (1 << (i + 9)));
                    s32 nextIdx = nextSlot(i);
                    if (mArtsPanes[nextIdx]->IsVisible()) {
                        if (checkSlotUsable(i) != 0) {
                            mLockLayouts[i]->SetAnimationEnable(mLockAnimOut[i], false);
                            mLockLayouts[i]->SetAnimationEnable(mLockAnimIn[i], true);
                            mLockAnimIn[i]->SetFrame(0.0f);
                            mLockStates[i] = ARTS_SELECT_LOCK_IN;
                            mLockFlags |= (1 << i) | (1 << (i + 9));
                        }
                    }
                    break;
                }
                case ARTS_SELECT_LOCK_IN: {
                    s32 nextIdx = nextSlot(i);
                    if (mArtsPanes[nextIdx]->IsVisible()) {
                        mLockFlags |= (1 << i) | (1 << (i + 9));
                        if (advanceAnimTransform(mLockAnimIn[i], 1.0f) != 0) {
                            mLockStates[i] = ARTS_SELECT_LOCK_ON;
                        }
                    } else {
                        mLockFlags &= ~((1 << i) | (1 << (i + 9)));
                        mLockStates[i] = ARTS_SELECT_LOCK_OFF;
                    }
                    break;
                }
                case ARTS_SELECT_LOCK_ON:
                    advanceSlotToggle(i);
                    break;
                case ARTS_SELECT_LOCK_OUT:
                    mLockFlags |= (1 << i) | (1 << (i + 9));
                    if (advanceAnimTransform(mLockAnimOut[i], 1.0f) != 0) {
                        mLockStates[i] = ARTS_SELECT_LOCK_OFF;
                    }
                    break;
                }

                switch (mRangeStates[i]) {
                case ARTS_SELECT_RANGE_OFF:
                    mRangeFlags &= ~((1 << i) | (1 << (i + 9)));
                    if (isSlotAvailable(i) != 0) {
                        mRangeStates[i] = ARTS_SELECT_RANGE_IN;
                    }
                    break;
                case ARTS_SELECT_RANGE_IN:
                    mRangeFlags |= (1 << i) | (1 << (i + 9));
                    if (advanceAnimTransform(mRangeAnimIn[i], 1.0f) != 0) {
                        mRangeStates[i] = ARTS_SELECT_RANGE_ON;
                    }
                    break;
                case ARTS_SELECT_RANGE_ON:
                    mRangeFlags |= 1 << i;
                    mRangeFlags &= ~(1 << (i + 9));
                    if (isSlotAvailable(i) == 0) {
                        mRangeStates[i] = ARTS_SELECT_RANGE_OUT;
                    }
                    break;
                case ARTS_SELECT_RANGE_OUT:
                    mRangeFlags |= (1 << i) | (1 << (i + 9));
                    if (AnimRewindFrame(mRangeAnimIn[i],
                                      1.0f) != 0) {
                        mRangeStates[i] = ARTS_SELECT_RANGE_OFF;
                    }
                    break;
                }
            }
        }

        for (s32 i = 0; i < 9; i++) {
            if (advanceAnimTransform(mKizunaAnim[i], 1.0f) != 0) {
                mKizunaFlags &= ~(1 << i);
            } else {
                mKizunaFlags |= 1 << i;
            }
        }
    }

    if (mDrawFlags & (DRAW_BASE_ANIMATE | DRAW_BASE_CHANGED)) {
        mBaseLayout->Animate(0);
    }
    mCursorLayout->Animate(0);
    if (mDrawFlags & DRAW_GAUGE_ANIMATE) {
        mTalentGaugeLayout->Animate(0);
    }

    for (s32 i = 0; i < 9; i++) {
        if (i < 8 && (mGaugeFlags & (1 << (i + 9)))) mGaugeLayouts[i]->Animate(0);
        if (mLockFlags & (1 << (i + 9))) mLockLayouts[i]->Animate(0);
        if (mRangeFlags & (1 << (i + 9))) mRangeLayouts[i]->Animate(0);
        if (mKizunaFlags & (1 << i)) mKizunaLayouts[i]->Animate(0);
    }
}

void CMenuArtsSelect::cbRenderBefore(CScn*) {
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
    if (CMenuSelectShop::getInstance()) {
        return;
    }
    if (getQuestWindow()) {
        return;
    }

    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);

        u32 drawnBit;
        u32 bitI;
        if (mState > ARTS_SELECT_OPENING && !(mDrawFlags & DRAW_CLOSING)) {
            for (s32 i = 0; i < 9; i++) {
                if (mKizunaFlags & (1u << i)) {
                    drawLayout(mKizunaLayouts[i], &drawInfo, 0, 1);
                }
            }
        }

        {
            u32 notDrawn = !(mDrawFlags & DRAW_BASE_DRAWN);
            u32 merged = (mDrawFlags & (DRAW_BASE_ANIMATE | DRAW_BASE_CHANGED)) | notDrawn;
            int visible = merged != 0;
            drawLayout(mBaseLayout, &drawInfo, 0, visible);
        }

        mDrawFlags |= DRAW_BASE_DRAWN;

        if (mState > ARTS_SELECT_OPENING) {
            if (mTalentMode == TALENT_MODE_ARTS) {
                if (mDrawFlags & DRAW_GAUGE) {
                    u32 bit0 = mDrawFlags & DRAW_GAUGE_ANIMATE;
                    u32 notDrawn = !(mDrawFlags & DRAW_GAUGE_DRAWN);
                    u32 merged = bit0 | notDrawn;
                    int visible = merged != 0;
                    drawLayout(mTalentGaugeLayout, &drawInfo, 0, visible);
                    mDrawFlags |= DRAW_GAUGE_DRAWN;
                } else {
                    mDrawFlags &= ~DRAW_GAUGE_DRAWN;
                }
            } else {
                mDrawFlags &= ~DRAW_GAUGE_DRAWN;
            }

            if (!(mDrawFlags & DRAW_CLOSING)) {
                for (s32 i = 0; i < 8; i++) {
                    if (mGaugeFlags & (1u << i)) {
                        u32 drawnBit = 1u << (i + 18);
                        u32 notDrawn = !(mGaugeFlags & drawnBit);
                        u32 merged = notDrawn | (mGaugeFlags & (1u << (i + 9)));
                        int visible = merged != 0;
                        if (mMonadoArtsId == 0) {
                            drawLayout(mGaugeLayouts[i], &drawInfo, 0, visible);
                        }
                        mGaugeFlags |= drawnBit;
                    } else {
                        mGaugeFlags &= ~(1u << (i + 18));
                    }
                }

                for (s32 j = 0; j < 9; j++) {
                    s32 nextIdx = nextSlot(j);
                    if (mArtsPanes[nextIdx]->IsVisible()) {
                        bitI = 1u << j;
                        if (mLockFlags & bitI) {
                            drawnBit = 1u << (j + 18);
                            u32 notDrawn = !(mLockFlags & drawnBit);
                            u32 merged = notDrawn | (mLockFlags & (1u << (j + 9)));
                            int visible = merged != 0;
                            drawLayout(mLockLayouts[j], &drawInfo, 0, visible);
                            mLockFlags |= drawnBit;
                        } else {
                            drawnBit = 1u << (j + 18);
                            mLockFlags &= ~drawnBit;
                        }

                        if (mLockStates[j] == ARTS_SELECT_LOCK_OFF) {
                            if (mRangeFlags & bitI) {
                                u32 notDrawn = !(mRangeFlags & drawnBit);
                                u32 merged = notDrawn | (mRangeFlags & (1u << (j + 9)));
                                int visible = merged != 0;
                                drawLayout(mRangeLayouts[j], &drawInfo, 0, visible);
                                mRangeFlags |= drawnBit;
                            } else {
                                mRangeFlags &= ~drawnBit;
                            }
                        } else {
                            mRangeFlags &= ~drawnBit;
                        }
                    } else {
                            mLockFlags &= ~(1u << (j + 18));
                            mRangeFlags &= ~(1u << (j + 18));
                    }
                }
            }
        }
        drawLayout(mCursorLayout, &drawInfo, 0, 1);
    }
}

void CMenuArtsSelect::releaseEffect(cf::CfObjectEff* eff) {
    if (CMenuArtsSelect::spGaugeEffect == eff) {
        eff->mListener = nullptr;
        CMenuArtsSelect::spGaugeEffect = nullptr;
    }
}

CMenuArtsSelect* CMenuArtsSelect::create(CProcess* parent, CScn* scn) {
    if (CMenuArtsSelect::spInstance != nullptr) {
        return nullptr;
    }
    CMenuArtsSelect* obj = new (CWorkThreadSystem::getWorkMem()) CMenuArtsSelect(scn);
    CMenuArtsSelect::spInstance = obj;
    obj->Regist(parent, false);
    return CMenuArtsSelect::spInstance;
}

void CMenuArtsSelect::setDisabled() { if (CMenuArtsSelect::spInstance != nullptr) CMenuArtsSelect::spInstance->mDisabled = 1; }
bool CMenuArtsSelect::isFinished() { return false; }
CMenuArtsSelect* CMenuArtsSelect::getInstance() { return CMenuArtsSelect::spInstance; }
bool CMenuArtsSelect::isCreated() { return CMenuArtsSelect::spInstance != nullptr; }

// A target is being picked, or the selection stands.
int CMenuArtsSelect::isAvailable() {
    if (CMenuArtsSelect::spInstance != nullptr && CMenuArtsSelect::spInstance->mState >= CMenuArtsSelect::ARTS_SELECT_TARGET_OPENING) {
        return 1;
    }
    return 0;
}
int CMenuArtsSelect::isInteractable() {
    CMenuArtsSelect* menu = CMenuArtsSelect::spInstance;
    if (menu != nullptr) {
        int value = menu->mState;
        if (value != CMenuArtsSelect::ARTS_SELECT_OPENING && value != CMenuArtsSelect::ARTS_SELECT_CLOSING) return 1;
    }
    return 0;
}
CArtsSelectState* CMenuArtsSelect::getSelectState() {
    if (CMenuArtsSelect::spInstance == nullptr) return nullptr;
    return &CMenuArtsSelect::spInstance->mSelState;
}

// The effect 0xB5 that belongs to the talent gauge; it tells the menu when it ends.
void CMenuArtsSelect::createArtsRef() {
    if (CMenuArtsSelect::spInstance != nullptr && CMenuArtsSelect::spGaugeEffect == nullptr) {
        cf::CfObjectEff* ref = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(0xb5));
        CMenuArtsSelect::spGaugeEffect = ref;
        if (ref != nullptr) {
            ref->mListener = CMenuArtsSelect::spInstance;
        }
    }
}

int CMenuArtsSelect::isNotReady() { return CMenuArtsSelect::spInstance == nullptr ? 1 : CMenuArtsSelect::spGaugeEffect == nullptr; }

// Plays the glow of every slot that can be used.
void CMenuArtsSelect::resetSlotAnims() {
    if (CMenuArtsSelect::spInstance == nullptr) return;
    f32 zero = 0.0f;
    for (u32 i = 0; i < 9; i++) {
        if (CMenuArtsSelect::spInstance->isSlotAvailable((u8)i) != 0) continue;
        if (CMenuArtsSelect::spInstance->checkSlotUsable((u8)i) != 0) continue;
        CMenuArtsSelect::spInstance->mKizunaAnim[(u8)i]->SetFrame(zero);
    }
    playUISound(0x9e);
}

// The menu falls back to the talent art while a chain attack runs or the player is down.
static inline bool isPlayerDown() {
    if (cf::CBattleManager::getInstance()->mChainState.mState != cf::CChainState::STATE_IDLE) return true;
    if (cf::CBattleManager::getInstance()->mChain.isActive()) return true;
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != nullptr && actor->getHp() <= 0.0f) return true;
    return false;
}

// Character 1 is in battle state 0xEA, which unlocks one more talent mode.
static inline bool hasExtraTalentMode() {
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor->mDataIndex == cf::CHARA_SHULK) {
        for (int i = 0; i < 104; i++) {
            if (actor->getEntryByIndex(i)->mId == 0xEA) return true;
        }
    }
    return false;
}

// The talent art needs a full arts gauge, except for members 5 and 7.
inline bool CMenuArtsSelect::isTalentGaugeReady() {
    if (mSlot != 4 || mTalentMode != TALENT_MODE_ARTS) return true;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != nullptr) {
        u8 id = player->mDataIndex;
        if (id == 5 || id == 7) return true;
        if (cf::CtrlObjectParamWork::getCharEntry(id)->mParam.getTp() == 100.0f) return true;
    }
    return false;
}

// Whether every slot's kizuna effect has played to its end.
static inline bool isKizunaAnimEnd() {
    if (CMenuArtsSelect::spInstance == nullptr) return true;
    for (int i = 0; i < 9; i++) {
        nw4r::lyt::AnimTransform* anim = CMenuArtsSelect::spInstance->mKizunaAnim[i];
        if (anim->GetFrame() != anim->GetFrameSize() - 1.0f) return false;
    }
    return true;
}

static inline void endKizunaAnim() {
    for (u8 i = 0; i < 9; i++) {
        CMenuArtsSelect::spInstance->mKizunaAnim[i]->SetFrame(CMenuArtsSelect::spInstance->mKizunaAnim[i]->GetFrameSize() - 1.0f);
    }
}

// Per-frame input of the open menu: cursor moves, talent modes and the confirm button.
void CMenuArtsSelect::updateOpen() {
    mDrawFlags &= ~DRAW_BASE_ANIMATE;

    if (CMenuTutorial::isCreated() != 0) return;

    if (shouldClose() != 0) {
        mBaseLayout->SetAnimationEnable(mBaseAnimIn, false);
        mBaseLayout->SetAnimationEnable(mBaseAnimOut, true);
        mCursorLayout->GetRootPane()->SetVisible(false);
        LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject", nullptr, nullptr);
        LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", nullptr, mTagProcessor);
        playUISound(67);
        mState = ARTS_SELECT_CLOSING;
    }

    if (isPlayerDown()) {
        mTalentMode = TALENT_MODE_ARTS;
        refreshPaneTextures();
        if (mSlot == 4) refreshHelpText();
    }

    if (mHasStatusEA == 0) {
        if (hasExtraTalentMode()) mHasStatusEA = 1;
    } else {
        if (!hasExtraTalentMode()) mHasStatusEA = 0;
    }

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor == nullptr) return;

    if (mHoldMode != 0) {
        if (!actor->hasActorStatus(cf::ACTOR_STATE_COMMAND)) mHoldMode = 0;
    }

    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player != nullptr && mHoldMode == 0 && player->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
        bool keep = true;
        if (mSlot == 4 && mTalentMode == TALENT_MODE_0) {
            mTalentMode = TALENT_MODE_ARTS;
            refreshPaneTextures();
            refreshHelpText();
            keep = false;
        }
        if (keep && mTalentMode == TALENT_MODE_START_BATTLE) {
            mTalentMode = TALENT_MODE_ARTS;
            refreshPaneTextures();
            refreshHelpText();
        }
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Another menu's shortcut buttons are held down.
    if (cf::CfGameManager::isClassicController(-1)) {
        if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) ||
            (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZR) ||
            (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) || (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_R)) {
            return;
        }
    } else {
        if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_C) || (pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z)) return;
    }

    u32 left, right, up, down, confirm;
    if (cf::CfGameManager::isClassicController(-1)) {
        left = (pad->mTurboPressButtonFlags >> 2) & 1;
        right = (pad->mTurboPressButtonFlags >> 3) & 1;
        up = pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LEFT;
        down = (pad->mTurboPressButtonFlags >> 1) & 1;
        confirm = (pad->mPressedButtonFlags >> 21) & 1;
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) confirm = 0;
    } else {
        left = (pad->mTurboPressButtonFlags >> 2) & 1;
        right = (pad->mTurboPressButtonFlags >> 3) & 1;
        up = pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LEFT;
        down = (pad->mTurboPressButtonFlags >> 1) & 1;
        confirm = (pad->mPressedButtonFlags >> 4) & 1;
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CORE_B) confirm = 0;
    }

    if (left && !isPlayerDown()) {
        if (mSlot == 4) {
            // The mode can't be switched while the player is unable to act.
            if (!actor->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) &&
                (cf::CBattleManager::getInstance()->isBattleMember(actor) || !actor->hasActorStatus(cf::ACTOR_STATE_FLINCH))) {
                switch (mTalentMode) {
                case TALENT_MODE_0:
                    mTalentMode = TALENT_MODE_ARTS;
                    break;
                case TALENT_MODE_1:
                    mTalentMode = TALENT_MODE_ARTS;
                    break;
                case TALENT_MODE_START_BATTLE:
                    mTalentMode = TALENT_MODE_0;
                    break;
                case TALENT_MODE_CHAIN:
                    mTalentMode = TALENT_MODE_1;
                    break;
                case TALENT_MODE_ARTS:
                    mTalentMode = TALENT_MODE_START_BATTLE;
                    if ((cf::CBattleManager::getInstance()->isBattleMember(actor) || actor->hasActorStatus(cf::ACTOR_STATE_REVIVE)) &&
                        mHoldMode == 0) {
                        mTalentMode = TALENT_MODE_CHAIN;
                    }
                    break;
                }
                refreshPaneTextures();
                if (mTalentMode == TALENT_MODE_ARTS) {
                    refreshHelpText();
                } else {
                    showModeText();
                }
                playUISound(85);
            } else {
                playUISound(5);
            }
        } else {
            mSlot = 4;
            placeCursor(mCursorLayout->GetRootPane()->FindPaneByName("nul_arts00", true));
            if (mTalentMode == TALENT_MODE_ARTS) {
                refreshHelpText();
            } else {
                showModeText();
            }
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
        }
    } else if (right && !isPlayerDown()) {
        if (mSlot == 4) {
            // The mode can't be switched while the player is unable to act.
            if (!actor->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) &&
                (cf::CBattleManager::getInstance()->isBattleMember(actor) || !actor->hasActorStatus(cf::ACTOR_STATE_FLINCH))) {
                switch (mTalentMode) {
                case TALENT_MODE_0:
                    mTalentMode = TALENT_MODE_START_BATTLE;
                    break;
                case TALENT_MODE_1:
                    mTalentMode = TALENT_MODE_CHAIN;
                    break;
                case TALENT_MODE_START_BATTLE:
                    mTalentMode = TALENT_MODE_ARTS;
                    break;
                case TALENT_MODE_CHAIN:
                    mTalentMode = TALENT_MODE_ARTS;
                    break;
                case TALENT_MODE_ARTS:
                    mTalentMode = TALENT_MODE_0;
                    if ((cf::CBattleManager::getInstance()->isBattleMember(actor) || actor->hasActorStatus(cf::ACTOR_STATE_REVIVE)) &&
                        mHoldMode == 0) {
                        mTalentMode = TALENT_MODE_1;
                    }
                    break;
                }
                refreshPaneTextures();
                if (mTalentMode == TALENT_MODE_ARTS) {
                    refreshHelpText();
                } else {
                    showModeText();
                }
                playUISound(85);
            } else {
                playUISound(5);
            }
        }
    } else if (up) {
        cf::CArtsSet* arts = actor->getArtsSet2();
        s8 slot = mSlot - 1;
        while (slot != mSlot) {
            if (slot < 0) slot = 8;
            if (slot == 4) {
                mSlot = 4;
                break;
            }
            if (arts->getParamAt((slot >= 4) ? slot - 1 : slot)->mIconBase != 0) {
                mSlot = slot;
                break;
            }
            slot--;
        }
        placeCursor(mCursorLayout->GetRootPane()->FindPaneByName("nul_arts00", true));
        if (mSlot == 4) {
            if (mTalentMode == TALENT_MODE_ARTS) {
                refreshHelpText();
            } else {
                showModeText();
            }
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
        } else {
            showArtText();
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(false);
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(false);
        }
        playUISound(84);
    } else if (down) {
        cf::CArtsSet* arts = actor->getArtsSet2();
        s8 slot = mSlot + 1;
        while (slot != mSlot) {
            if (slot > 8) slot = 0;
            if (slot == 4) {
                mSlot = 4;
                break;
            }
            if (arts->getParamAt((slot >= 4) ? slot - 1 : slot)->mIconBase != 0) {
                mSlot = slot;
                break;
            }
            slot++;
        }
        placeCursor(mCursorLayout->GetRootPane()->FindPaneByName("nul_arts00", true));
        if (mSlot == 4) {
            if (mTalentMode == TALENT_MODE_ARTS) {
                refreshHelpText();
            } else {
                showModeText();
            }
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
        } else {
            showArtText();
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(false);
            mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(false);
        }
        playUISound(84);
    } else if (confirm) {
        s32 slot = mSlot;
        if (slot == 4) {
            slot = 8;
        } else if (slot >= 4) {
            slot--;
        }
        if (isSlotAvailable(slot) == 0 && checkSlotUsable(slot) == 0 && checkArtUsable() == 0 &&
            isTalentGaugeReady() && checkTalentUse() != 0) {
            cf::CArtsSet* arts = actor->getArtsSet2();
            s32 index = mSlot;
            if (index > 4) index--;
            cf::CArtsParam* param = arts->getParamAt(index);
            if (mSlot != 4 && param->isSpecialKind()) {
                // The art goes to a party member: pick a target first.
                mTargetIndex = 0;
                if (param->hasGauge()) {
                    cf::CtrlObjectParamSlots* slots = cf::CtrlObjectParamWork::getSlots();
                    for (s32 i = 0; i < 3; i++) {
                        s32 id = slots->ids.arr1[i];
                        if (id != actor->mDataIndex &&
                            static_cast<cf::CfObjectActor*>(findPcByDataId(id))->getHp() > 0.0f) {
                            mTargetIndex = i;
                            break;
                        }
                    }
                }
                mCursorLayout->GetRootPane()->SetVisible(false);
                playUISound(95);
                mState = ARTS_SELECT_TARGET_OPENING;
                if (CMenuEnemyState::getInstance() != nullptr) {
                    CMenuEnemyState::getInstance()->setSelectTarget(mTargetIndex);
                    CMenuEnemyState::getInstance()->mSelectCursor.activate();
                }
                if (CMenuBattlePlayerState::getInstance() != nullptr) {
                    CMenuBattlePlayerState::getInstance()->setSelectTarget(mTargetIndex);
                    CMenuBattlePlayerState::getInstance()->mCursor.activate();
                }
            } else {
                if (mSlot == 4) {
                    s8 modeActions[5] = {0, 0, 1, 6, 5};
                    s8 action = modeActions[mTalentMode];
                    mSelState.set(0, action, -1);
                    mHoldMode = 0;
                    if (action == 6 && CMenuPTGauge::getInstance() != nullptr) CMenuPTGauge::tickSP();
                    if (mTalentMode == TALENT_MODE_START_BATTLE) mBattleStarted = 1;
                    if (mTalentMode == TALENT_MODE_ARTS && !isKizunaAnimEnd()) endKizunaAnim();
                } else {
                    s32 artIndex = mSlot;
                    if (artIndex > 4) artIndex--;
                    mSelState.set(1, artIndex, -1);
                }
                playUISound(95);
                mState = ARTS_SELECT_CONFIRM_ANIM;
                mCursorLayout->SetAnimationEnable(mCursorAnimLoop, false);
                mCursorLayout->SetAnimationEnable(mCursorAnimOn, true);
                mCursorAnimOn->SetFrame(0.0f);
                mCursorLayout->Animate(0);
            }
        } else {
            playUISound(5);
        }
    }

    advanceAnimTransform(mCursorAnimLoop, 1.0f);
}

void CMenuArtsSelect::updatePageMode() {
    // In battle the talent slot goes back to the talent art, unless mHoldMode keeps it.
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != nullptr) {
        if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
            if (mSlot == 4) {
                if (mHoldMode == 0) {
                    if (mTalentMode == TALENT_MODE_0) {
                        mTalentMode = TALENT_MODE_ARTS;
                        refreshPaneTextures();
                        refreshHelpText();
                    } else if (mTalentMode == TALENT_MODE_START_BATTLE) {
                        mHoldMode = 1;
                        mTalentMode = TALENT_MODE_0;
                        refreshPaneTextures();
                        showModeText();
                    }
                }
            } else {
                s32 mode = mTalentMode;
                if (mode == 0 || mode == 2) {
                    mTalentMode = TALENT_MODE_ARTS;
                    refreshPaneTextures();
                    if (mode == 0) {
                        showArtText();
                    } else {
                        refreshHelpText();
                    }
                }
            }
        } else if (mTalentMode == TALENT_MODE_1) {
            mTalentMode = TALENT_MODE_0;
            mHoldMode = 0;
            refreshPaneTextures();
            showModeText();
        }
    }

    if (advanceAnimTransform(mCursorAnimOn, 1.0f) != 0) {
        mCursorLayout->SetAnimationEnable(mCursorAnimOn, false);
        mCursorLayout->SetAnimationEnable(mCursorAnimLoop, true);
        mCursorAnimLoop->SetFrame(0.0f);
        mCursorLayout->Animate(0);
        mState = ARTS_SELECT_OPEN;
    }
}

// Back to the slots: the target cursors leave.
inline void CMenuArtsSelect::cancelSelect() {
    playUISound(6);
    mState = ARTS_SELECT_TARGET_CLOSING;
    if (CMenuEnemyState::getInstance() != nullptr) {
        CMenuEnemyState::getInstance()->mSelectCursor.close();
    }
    if (CMenuBattlePlayerState::getInstance() != nullptr) {
        CMenuBattlePlayerState::getInstance()->mCursor.close();
    }
}

// Picks the party member the art goes to: the d-pad moves over the living members in
// screen order, confirm fills mSelState.
void CMenuArtsSelect::handleConfirm() {
    if (shouldClose() != 0) {
        mCursorLayout->GetRootPane()->SetVisible(true);
        cancelSelect();
    }

    s32 slot = mSlot;
    if (slot == 4) {
        slot = 8;
    } else if (slot >= 4) {
        slot--;
    }
    if (checkSlotUsable(slot) != 0) {
        mCursorLayout->GetRootPane()->SetVisible(true);
        cancelSelect();
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Another menu's shortcut buttons are held down.
    if (cf::CfGameManager::isClassicController(-1)) {
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) return;
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZR) return;
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) return;
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) return;
    } else {
        if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_C) || (pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z)) return;
    }

    u32 left, right, up, down, confirm, cancel;
    if (cf::CfGameManager::isClassicController(-1)) {
        left = (pad->mTurboPressButtonFlags >> 2) & 1;
        right = (pad->mTurboPressButtonFlags >> 3) & 1;
        up = pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LEFT;
        down = (pad->mTurboPressButtonFlags >> 1) & 1;
        confirm = (pad->mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPressedButtonFlags >> 22) & 1;
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) confirm = 0;
    } else {
        left = (pad->mTurboPressButtonFlags >> 2) & 1;
        right = (pad->mTurboPressButtonFlags >> 3) & 1;
        up = pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LEFT;
        down = (pad->mTurboPressButtonFlags >> 1) & 1;
        confirm = (pad->mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPressedButtonFlags >> 5) & 1;
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CORE_B) confirm = 0;
    }

    if (left || right || up || down) {
        // Move the target cursor over the living party members, in screen order.
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (mPartyCount <= 1) return;
        if (player == nullptr) return;

        s32 count = 0;
        CScnItemCamera* camera = mScn->findCamera(-1);
        cf::CtrlObjectParamSlots* slots = cf::CtrlObjectParamWork::getSlots();
        bool excludeSelf = false;
        s32 artsIdx = mSlot;
        if (artsIdx == 4) {
            artsIdx = 8;
        } else if (artsIdx >= 4) {
            artsIdx--;
        }
        if (artsIdx < 8) {
            if (player->getArtsSet2()->getParamAt(artsIdx)->hasGauge()) {
                excludeSelf = true;
            }
        }

        u8 order[3];
        f32 screenX[3];
        for (s32 i = 0; i < 3; i++) {
            s32 id = slots->ids.arr1[i];
            cf::CfObjectMove* member = findPcByDataId(id);
            if (member != nullptr && static_cast<cf::CfObjectActor*>(member)->getHp() > 0.0f) {
                if (!excludeSelf || id != player->mDataIndex) {
                    ml::CVec3 screen;
                    CamMan_ProjectToScreen(&screen, camera, *member->getPosVector());
                    screenX[count] = screen.x;
                    order[count] = i;
                    count++;
                }
            }
        }

        bool moved = false;
        if (count >= 2) {
            if (up || down) {
                for (s32 pass = 0; pass < count; pass++) {
                    bool sorted = true;
                    for (s32 i = 0; i < count - 1; i++) {
                        if (screenX[order[i]] > screenX[order[i + 1]]) {
                            u8 moved = order[i];
                            order[i] = order[i + 1];
                            order[i + 1] = moved;
                            sorted = false;
                        }
                    }
                    if (sorted) break;
                }
            }
            s32 cursor = 0;
            for (s32 i = 0; i < count; i++) {
                if (order[i] == mTargetIndex) {
                    cursor = i;
                    break;
                }
            }
            if (up || left) {
                if (--cursor < 0) cursor = count - 1;
            } else {
                if (++cursor >= count) cursor = 0;
            }
            mTargetIndex = order[cursor];
            moved = true;
        } else if (count != 0 && mTargetIndex != order[0]) {
            mTargetIndex = order[0];
            moved = true;
        }
        if (moved) {
            if (CMenuEnemyState::getInstance() != nullptr) {
                CMenuEnemyState::getInstance()->setSelectTarget(mTargetIndex);
            }
            if (CMenuBattlePlayerState::getInstance() != nullptr) {
                CMenuBattlePlayerState::getInstance()->setSelectTarget(mTargetIndex);
            }
            playUISound(0x54);
        }
    } else if (confirm) {
        if (mSlot == 4) {
            u8 modeActions[5] = {0, 0, 1, 6, 5};
            mSelState.set(0, modeActions[mTalentMode], mTargetIndex);
        } else {
            mScn->findCamera(-1);
            u8 target = 0;
            cf::CfObjectMove* member = findPcByDataId(cf::CtrlObjectParamWork::getSlots()->ids.arr1[mTargetIndex]);
            if (member != nullptr) {
                // Which party enumeration does the chosen member come first in?
                CfEnumListHolder holder;
                const u32 partyKinds[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2,
                                       cf::CfObjEnumList::ENUM_MEMBER_3};
                for (u32 i = 0; i < 3; i++) {
                    holder.get()->startEnumObjects(partyKinds[(u8)i], 0);
                    if (holder.get()->mObjList.mCount != 0) {
                        cf::CfObjectModel* first = static_cast<cf::CfObjectModel*>(holder.get()->getEntryAt(0)->object);
                        if (first != nullptr && member->mDataIndex == first->mDataIndex) {
                            target = i;
                            break;
                        }
                    }
                }
            }
            s32 artsIdx = mSlot;
            if (artsIdx > 4) artsIdx--;
            mSelState.set(1, artsIdx, target);
        }

        if (mSlot != 4 || mTalentMode != TALENT_MODE_7 || cf::CBattleManager::getInstance()->mChain.CheckActivateReady(nullptr) != 0) {
            mState = ARTS_SELECT_CONFIRMED;
            if (CMenuEnemyState::getInstance() != nullptr) {
                CMenuEnemyState::getInstance()->mSelectCursor.decide();
            }
            if (CMenuBattlePlayerState::getInstance() != nullptr) {
                CMenuBattlePlayerState::getInstance()->mCursor.decide();
            }
        }
        playUISound(0x5f);
    } else if (cancel) {
        if (CMenuZeal::getInstance() == nullptr) {
            cancelSelect();
        }
    }
}

// Holds the selection for 10 frames, then goes back to the slots.
void CMenuArtsSelect::advanceConfirmState() {
    mConfirmTimer += 1.0f;
    if (mConfirmTimer >= 10.0f) {
        mState = ARTS_SELECT_TARGET_CLOSING;
        mConfirmTimer = 0.0f;
    }

    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(move);
    if (actor != nullptr) {
        if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
            if (mSlot != 4) {
                if (mTalentMode == TALENT_MODE_0 || mTalentMode == TALENT_MODE_START_BATTLE) {
                    s32 mode = mTalentMode;
                    mTalentMode = TALENT_MODE_ARTS;
                    refreshPaneTextures();
                    if (mode == 0) {
                        cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
                        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(pl);
                        if (actor != nullptr) {
                            cf::CArtsSet* arts = actor->getArtsSet2();
                            s32 q = mSlot;
                            if (q > 4) q--;
                            cf::CArtsParam* p = arts->getParamAt(q);
                            const char* name = p->getHelpText();
                            LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject",
                                          p->mName.c_str(), nullptr);
                            LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", name,
                                          mTagProcessor);
                        }
                    } else {
                        refreshHelpText();
                    }
                    mState = ARTS_SELECT_TARGET_CLOSING;
                    mConfirmTimer = 0.0f;
                }
            }
        }
    }
}

void CMenuArtsSelect::driveArtsGauge() {
    // ARTS_SELECT_GAUGE_FILL: the gauge follows the player's talent gauge.
    mDrawFlags |= DRAW_GAUGE;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != nullptr) {
        f32 frameLimit = static_cast<f32>(mTalentGaugeAnimFull->GetFrameSize()) - 1.0f;
        f32 v = frameLimit * actor->getTpRatio();
        if (v != mTalentGaugeAnimFull->GetFrame() || (mDrawFlags & DRAW_GAUGE_FIRST) != 0) {
            mDrawFlags |= DRAW_GAUGE_ANIMATE;
        } else {
            mDrawFlags &= ~DRAW_GAUGE_ANIMATE;
        }
        mTalentGaugeAnimFull->SetFrame(v);
        if (v >= frameLimit) {
            if (mDrawFlags & DRAW_GAUGE_FIRST) {
                mTalentGaugeState = ARTS_SELECT_GAUGE_FULL;
                mDrawFlags &= ~(DRAW_GAUGE_ANIMATE | DRAW_GAUGE);
            } else {
                mTalentGaugeLayout->SetAnimationEnable(mTalentGaugeAnimFull, false);
                mTalentGaugeLayout->SetAnimationEnable(mTalentGaugeAnimFullIn, true);
                playUISound(0x9f);
                mTalentGaugeAnimFullIn->SetFrame(0.0f);
                mTalentGaugeState = ARTS_SELECT_GAUGE_FULL_IN;
                mDrawFlags |= DRAW_GAUGE_ANIMATE | DRAW_GAUGE;
            }
        }

        s32 flag = 0;
        cf::CArtsParam* rc = actor->getArtsSet2()->getArtsParamRC(2, 0);
        if (rc->mIconBase != 0) {
            if (rc->checkUse(actor, 0) & cf::CAttackParam::USE_RUNS) flag = 1;
            if (actor->mDataIndex == cf::CHARA_MELIA && flag != 0 && checkTalentUse() == 0) {
                flag = 0;
            }
        }

        // The gauge glows once the talent art is ready; the pane keeps its alpha.
        CColorS10 back = PaneMatGetS16QuadByName(mTalentGaugeLayout, "pic_gage", 1);
        GXColorS10 color;
        color.a = back.a;
        color.b = 0;
        color.g = 0;
        color.r = 0;
        mTalentReady = 0;
        for (int i = 0; i < 8; i++) {
            if (mSpecialReady[i] != 0) flag = 0;
        }
        if (flag != 0) {
            color.r = 0x14;
            color.g = 0x58;
            color.b = 0xc6;
            color.a = back.a;
            mTalentReady = 1;
        }
        PaneMatSetS16QuadByName(mTalentGaugeLayout, "pic_gage", &color, 1);
        PaneMatSetS16QuadByName(mTalentGaugeLayout, "pic_gage01", &color, 1);
        mDrawFlags &= ~DRAW_GAUGE_FIRST;
    }
}
void CMenuArtsSelect::driveTalentGauge() {
    // ARTS_SELECT_GAUGE_FULL: back to filling once the gauge drops.
    mDrawFlags &= ~(DRAW_GAUGE_ANIMATE | DRAW_GAUGE);

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != nullptr) {
        f32 frameLimit = mTalentGaugeAnimFull->GetFrameMax() - 1.0f;
        f32 v = frameLimit * actor->getTpRatio();
        if (v < frameLimit) {
            mTalentGaugeLayout->SetAnimationEnable(mTalentGaugeAnimFullIn, false);
            mTalentGaugeLayout->SetAnimationEnable(mTalentGaugeAnimFull, true);
            mTalentGaugeState = ARTS_SELECT_GAUGE_FILL;
            CColorS10 back = PaneMatGetS16QuadByName(mTalentGaugeLayout, "pic_gage", 1);
            GXColorS10 color;
            color.a = back.a;
            color.b = 0;
            color.g = 0;
            color.r = 0;
            mTalentReady = 0;
            PaneMatSetS16QuadByName(mTalentGaugeLayout, "pic_gage",
                          &color, 1);
            PaneMatSetS16QuadByName(mTalentGaugeLayout, "pic_gage01",
                          &color, 1);
        } else {
            s32 flag = 0;
            cf::CArtsSet* arts = actor->getArtsSet2();
            cf::CArtsParam* rc = arts->getArtsParamRC(2, 0);
            if (rc->mIconBase != 0) {
                if (rc->checkUse(actor, 0) & cf::CAttackParam::USE_RUNS) flag = 1;
                if (actor->mDataIndex == cf::CHARA_MELIA && flag != 0 && checkTalentUse() == 0) {
                    flag = 0;
                }
            }
            for (int i = 0; i < 8; i++) {
                if (mSpecialReady[i] != 0) flag = 0;
            }
            if (flag != 0) {
                mDrawFlags |= DRAW_GAUGE_ANIMATE | DRAW_GAUGE;
                CColorS10 back = PaneMatGetS16QuadByName(mTalentGaugeLayout, "pic_gage", 1);
                GXColorS10 color;
                color.a = back.a;
                color.b = 0xc6;
                color.g = 0x58;
                color.r = 0x14;
                mTalentReady = 1;
                PaneMatSetS16QuadByName(mTalentGaugeLayout, "pic_gage",
                              &color, 1);
                PaneMatSetS16QuadByName(mTalentGaugeLayout, "pic_gage01",
                              &color, 1);
                mTalentGaugeLayout->SetAnimationEnable(mTalentGaugeAnimFullIn, false);
                mTalentGaugeLayout->SetAnimationEnable(mTalentGaugeAnimFull, true);
                mTalentGaugeAnimFull->SetFrame(0.0f);
            }
        }
    }
}

void CMenuArtsSelect::updateSlotGauge(s32 index) {
    u32 bitB = 1u << (index + 9);
    u32 bitA = 1u << index;
    u32 mask = bitA | bitB;
    mGaugeFlags &= ~mask;

    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(move);
    if (actor != nullptr) {
        cf::CArtsSet* arts = actor->getArtsSet2();
        cf::CArtsParam* info =
            arts->getParamAt(index);
        if (info->mIconBase != 0) {
            f32 max = info->getRecast();
            f32 ratio;
            if (max) {
                max = info->getRecast();
                ratio = info->mRecastLeft / max;
            } else {
                ratio = -1.0f;
            }

            f32 endFrame = static_cast<f32>(mGaugeAnimFull[index]->GetFrameSize()) -
                      1.0f;
            bool wasRunning = true;
            if (ratio > 0.0f) {
                f32 fullFrames = static_cast<f32>(mGaugeAnimFull[index]->GetFrameSize());
                endFrame = endFrame - ratio * fullFrames;
                if (endFrame < 0.0f) endFrame = 0.0f;
                if (mSlotRecharged[index] != 0) {
                    mSlotRecharged[index] = 0;
                }
            } else {
                if (mSlotRecharged[index] == 0) {
                    if (mMonadoArtsId == 0) {
                        playUISound(0x9f);
                    }
                    mSlotRecharged[index] = 1;
                    mGaugeLayouts[index]->SetAnimationEnable(mGaugeAnimFull[index], false);
                    mGaugeLayouts[index]->SetAnimationEnable(mGaugeAnimFullIn[index], true);
                    mGaugeAnimFullIn[index]->SetFrame(0.0f);
                    wasRunning = false;
                    mGaugeStates[index] = ARTS_SELECT_GAUGE_FULL_IN;
                    mGaugeFlags |= mask;
                }
            }

            f32 fullFrames = static_cast<f32>(mGaugeAnimFull[index]->GetFrameSize());
            if (fullFrames - 1.0f > endFrame) {
                mGaugeFlags |= bitA;
            }
            if (endFrame != mGaugeAnimFull[index]->GetFrame()) {
                mGaugeFlags |= bitB;
            } else if (wasRunning) {
                mGaugeFlags &= ~bitB;
            }
            mGaugeAnimFull[index]->SetFrame(endFrame);
        }
    }
}
// The slot's art is charged for its special effect.
static inline bool isArtsSpecialReady(s32 index) {
    if (index < 8) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player != nullptr) {
            cf::CfObjectActor* actor = getObjectActor(player);
            cf::CArtsParam* param = actor->getArtsSet2()->getParamAt(index);
            if (param->mIconBase == 0) return false;
            if (param->checkUse(actor, 0) & cf::CAttackParam::USE_RUNS) return true;
        }
    }
    return false;
}
void CMenuArtsSelect::updateSlotHighlight(s32 index) {
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor == nullptr) return;
    cf::CArtsSet* arts = actor->getArtsSet2();

    if (isArtsSpecialReady(index)) {
        // Light the slot up.
        mGaugeFlags |= (1 << index) | (1 << (index + 9));
        CColorS10 back = PaneMatGetS16QuadByName(mGaugeLayouts[index], "pic_gage", 1);
        GXColorS10 color;
        color.a = back.a;
        color.b = 0xc6;
        color.g = 0x58;
        color.r = 0x14;
        mSpecialReady[index] = 1;
        PaneMatSetS16QuadByName(mGaugeLayouts[index], "pic_gage", &color, 1);
        PaneMatSetS16QuadByName(mGaugeLayouts[index], "pic_gage01", &color, 1);
        mGaugeAnimFull[index]->SetFrame(0.0f);
    } else {
        // Turn the light off and show the recast gauge.
        if (mGaugeFlags & (1 << index)) {
            CColorS10 back = PaneMatGetS16QuadByName(mGaugeLayouts[index], "pic_gage", 1);
            GXColorS10 color;
            color.a = back.a;
            color.b = 0;
            color.g = 0;
            color.r = 0;
            mSpecialReady[index] = 0;
            PaneMatSetS16QuadByName(mGaugeLayouts[index], "pic_gage", &color, 1);
            PaneMatSetS16QuadByName(mGaugeLayouts[index], "pic_gage01", &color, 1);
        }
        mGaugeFlags &= ~((1 << index) | (1 << (index + 9)));

        cf::CArtsParam* param = arts->getParamAt(index);
        f32 ratio;
        if (param->getRecast()) {
            ratio = param->mRecastLeft / param->getRecast();
        } else {
            ratio = -1.0f;
        }
        f32 lastFrame = mGaugeAnimFull[index]->GetFrameSize() - 1.0f;
        if (ratio > 0.0f) {
            mGaugeFlags |= (1 << index) | (1 << (index + 9));
            mGaugeStates[index] = ARTS_SELECT_GAUGE_FILL;
        } else {
            mGaugeAnimFull[index]->SetFrame(lastFrame);
        }
    }
}

// The lock mark goes once the slot can be used again.
void CMenuArtsSelect::advanceSlotToggle(s32 index) {
    s32 nextIdx;
    if (index == 8) {
        nextIdx = 0;
    } else {
        nextIdx = index + 1;
    }
    if (mArtsPanes[nextIdx]->IsVisible()) {
        mLockFlags |= 1 << index;
        mLockFlags &= ~(1 << (index + 9));
        if (checkSlotUsable(index) == 0) {
            mLockLayouts[index]->SetAnimationEnable(mLockAnimIn[index], false);
            mLockLayouts[index]->SetAnimationEnable(mLockAnimOut[index], true);
            mLockAnimOut[index]->SetFrame(0.0f);
            mLockStates[index] = ARTS_SELECT_LOCK_OUT;
            mLockFlags |= (1 << index) | (1 << (index + 9));
        }
    } else {
        mLockFlags &= ~((1 << index) | (1 << (index + 9)));
        mLockStates[index] = ARTS_SELECT_LOCK_OFF;
    }
}
// pc_arts row of the member's talent art. Members 1, 4 and 12 have a second one
// while their gem row is set; member 8's follows the type of the equipped arms.
static inline void getTalentArtId(u16 memberId, u32& code) {
    code = 0;
    switch (memberId) {
    case cf::CHARA_SHULK:
        if (cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK)->getWeaponType() == 0) {
            code = 1;
        } else {
            code = 2;
        }
        break;
    case cf::CHARA_REYN:
        code = 0x13;
        break;
    case cf::CHARA_FIORA:
        code = 0x24;
        break;
    case cf::CHARA_DUNBAN:
    case 0xc:
        if (cf::CtrlObjectParamWork::getCharEntry(memberId)->getWeaponType() == 0) {
            code = 0x29;
        } else {
            code = 0x98;
        }
        break;
    case cf::CHARA_SHARLA:
        code = 0x3d;
        break;
    case cf::CHARA_RIKI:
        code = 0x4f;
        break;
    case cf::CHARA_MELIA:
        code = 0x60;
        break;
    case cf::CHARA_FIORA_MECHON: {
        s16 id = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA_MECHON)->equip.items[4];
        if (id == -1) {
            code = 0x77;
            break;
        }
        CItemData* rec = CItemBlock::getKindItem(ITEM_KIND_LEGG, id);
        if (rec == nullptr || rec->mBits == 0) {
            code = 0x77;
            break;
        }
        BdatHeader* equipList = cf::CfBdat::spItmEquipListFileData;
        switch (BdatGetU8Direct(equipList, "arm_type", BdatGetItemId(rec->mBits >> 20))) {
        case 4:  code = 0x77; break;
        case 5:  code = 0x78; break;
        case 6:  code = 0x79; break;
        case 7:  code = 0x7a; break;
        case 8:  code = 0x7b; break;
        case 9:  code = 0x7c; break;
        case 10: code = 0x7d; break;
        case 11: code = 0x7e; break;
        case 12: code = 0x7f; break;
        default: code = 0x77; break;
        }
        break;
    }
    }
}

// Name and help text of the talent art.
void CMenuArtsSelect::refreshHelpText() {
    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(move);

    if (actor != nullptr) {
        u32 code;
        getTalentArtId(actor->mDataIndex, code);
        if (code != 0) {
            BdatGetU16ByTableKey("pc_arts", "name", code);
            char* nameStr = BdatTouchStringCell("pc_arts", "name", code);
            char* helpStr = BdatTouchStringCell("pc_arts", "help", code);
            LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject", nameStr, nullptr);
            LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", helpStr, mTagProcessor);
        } else {
            LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject", nullptr, nullptr);
            LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", nullptr, mTagProcessor);
        }
    } else {
        LayoutSetTextBoxFmtValue(mBaseLayout, "txt_suject", nullptr, nullptr);
        LayoutSetTextBoxFmtValue(mBaseLayout, "txt_helpmess", nullptr, mTagProcessor);
    }
}

// The textures of the talent slot for the current talent mode.
void CMenuArtsSelect::refreshPaneTextures() {
    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);

    if (move == nullptr) {
        return;
    }

    // System texture ids per talent slot mode (mode 4 takes both from the art).
    u16 iconIds[8] = {0x8c, 0x8d, 0x8e, 0x8f, 0x8c, 0x8c, 0x8c, 0x8c};
    u16 iconBaseIds[8] = {0x88, 0x89, 0x8a, 0x8b, 0x7d, 0x7d, 0x7d, 0x7d};
    u16 iconBaseId = iconBaseIds[mTalentMode];
    u16 iconId = iconIds[mTalentMode];

    if (mTalentMode == TALENT_MODE_ARTS) {
        u32 code;
        getTalentArtId(move->mDataIndex, code);
        iconBaseId = BdatGetU16ByTableKey("pc_arts", "icon_base", code);
        iconId = BdatGetU16ByTableKey("pc_arts", "icon", code);
    }

    if (iconBaseId != 0) {
        TPLPalette* tex = CUIBattleManager::findElemTimg(MakeTplNameSysFile(iconBaseId));
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mBaseLayout, "pic_arts00", tex);
        }
    }
    if (iconId != 0) {
        char* name = MakeTplNameSysFile(iconId);
        TPLPalette* tex;
        if (mTalentMode == TALENT_MODE_ARTS) {
            tex = CUIBattleManager::findPartyTimg(name);
        } else {
            tex = CUIBattleManager::findSysTimg(name);
        }
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mBaseLayout, "pic_icon00", tex);
        }
    }
}

// The palette closes: a scene flag, no target left outside battle, the main menu, or
// CMenuArtsSelect::setDisabled.
int CMenuArtsSelect::shouldClose() {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT) != 0) return 1;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != nullptr) {
        if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0) {
            cf::CActParamAnimGame* subObj = actor->mTarget[0];
            if (subObj != nullptr && (subObj->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE)) return 1;
            int ret = actor->getTargetId();
            if (ret == 0) return 1;
            cf::CfObject* src = findObjectById((int)ret);
            if (src == nullptr) return 1;
            if ((src->mKindFlags & cf::CfObject::KIND_ENE) == 0) return 1;
        }
    }
    if (mOpenMainMenu != 0) return 1;
    return mDisabled;
}

int CMenuArtsSelect::isSlotAvailable(s32 index) {
    // Nonzero when the slot is shown as unavailable.
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor == nullptr) return 0;

    if (actor->mTarget[0] != nullptr && actor->mTarget[0]->mLatchedActionNo != 0) return 1;
    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() && (actor->ring.mFlags & cf::CAIActionRing::RING_STOPPED)) return 1;

    if (index < 8) {
        if (actor->getTargetId() == 0) {
            return actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE);
        }
        cf::CArtsParam* param = actor->getArtsSet2()->getParamAt(index);
        if (param->mIconBase == 0) return 0;
        if (param->checkUse(actor, 0) & cf::CAttackParam::USE_NO_TARGET) return 1;
    } else if (mTalentMode == TALENT_MODE_START_BATTLE) {
        int targetId = actor->getTargetId();
        if (targetId != 0) {
            cf::CfObject* target = findObjectById(targetId);
            if (target != nullptr) {
                // Too far from the target: 30 m for a large one, 25 m otherwise.
                ml::CVec3 diff = *actor->getPosVector() - *target->getPosVector();
                if (target->mKindFlags & cf::CfObject::KIND_AIRBORNE) {
                    if (diff.lenSq() > 900.0f) return 1;
                } else {
                    if (diff.lenSq() > 625.0f) return 1;
                }
            }
        }
    } else if (mTalentMode == TALENT_MODE_ARTS) {
        if (actor->getTargetId() == 0) return 0;
        cf::CArtsParam* param = actor->getArtsSet2()->getArtsParamRC(2, 0);
        if (param->mIconBase == 0) return 0;
        if (param->checkUse(actor, 0) & cf::CAttackParam::USE_NO_TARGET) return 1;
        if (actor->mDataIndex == cf::CHARA_MELIA && !checkTalentUse()) return 1;
    }
    return 0;
}
int CMenuArtsSelect::checkSlotUsable(s32 index) {
    // Nonzero when the slot cannot be used right now.
    if (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_ARTS) return 1;

    if (index < 8) {
        cf::CArtsParam* param;
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != nullptr) {
            param = actor->getArtsSet2()->getParamAt(index);
            if (param->mIconBase == 0) return 1;
            if (param->checkUse(actor, 0) &
                (cf::CAttackParam::USE_NO_TP | cf::CAttackParam::USE_SEALED | cf::CAttackParam::USE_CANNOT_ACT)) return 1;
            if (actor->mTarget[0] != nullptr) {
                u32 flags = actor->mTarget[0]->mMoveFlags;
                if ((flags & cf::CActParamAnimGame::MOVE_IN_WATER) || (flags & cf::CActParamAnimGame::MOVE_FALLING_DEEP)) return 1;
            }
            if (mPartyCount == 1 && param->hasGauge()) return 1;
            if (cf::CBattleManager::getInstance()->mChain.isValid(actor, 0)) return 1;
            if (cf::CBattleManager::getInstance()->mChainState.isArtsBlocked(actor, 0, index)) return 1;

            int targetId = actor->getTargetId();
            if (targetId != 0) {
                cf::CfObject* object = findObjectById(targetId);
                if (object != nullptr) {
                    cf::CfObjectActor* target = getObjectActor(object);
                    if (target != nullptr && (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_OF_LOCK)) return 1;
                }
            }
        }
    } else {
        // The talent slot.
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != nullptr) {
            if (mTalentMode == TALENT_MODE_ARTS) {
                cf::CArtsParam* param = actor->getArtsSet2()->getArtsParamRC(2, 0);
                if (param->mIconBase == 0) return 1;
                if (param->checkUse(actor, 0) & (cf::CAttackParam::USE_SEALED | cf::CAttackParam::USE_CANNOT_ACT)) return 1;
            }
            if (actor->mTarget[0] != nullptr) {
                u32 flags = actor->mTarget[0]->mMoveFlags;
                if ((flags & cf::CActParamAnimGame::MOVE_IN_WATER) || (flags & cf::CActParamAnimGame::MOVE_FALLING_DEEP)) return 1;
            }
            if (cf::CBattleManager::getInstance()->mChain.isValid(actor, 1)) return 1;
            cf::CChainState& chainState = cf::CBattleManager::getInstance()->mChainState;
            if (chainState.isArtsBlocked(actor, 1, 0)) return 1;

            if (mTalentMode != TALENT_MODE_1) {
                int targetId = actor->getTargetId();
                if (targetId != 0) {
                    cf::CfObject* object = findObjectById(targetId);
                    if (object != nullptr) {
                        cf::CfObjectActor* target = getObjectActor(object);
                        if (target != nullptr && (target->mActorFlags & cf::CActorParam::ACTOR_FLAG_OF_LOCK)) return 1;
                    }
                }
                if (mTalentMode == TALENT_MODE_START_BATTLE) {
                    bool locked = !getGameFlag(FLAG_TUTORIAL + 0x1A);
                    if (locked) return 1;
                }
                if (mTalentMode == TALENT_MODE_CHAIN) {
                    bool locked = !getGameFlag(FLAG_TUTORIAL_CHAIN);
                    if (locked) return 1;
                    if (actor->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS)) return 1;
                }
            } else {
                if (chainState.mState != 0) return 1;
                if (actor->isStatusActive(cf::BATTLE_STATUS_SLEEP) || actor->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                    actor->isStatusActive(cf::BATTLE_STATUS_DOWN) || actor->isStatusActive(cf::BATTLE_STATUS_SWAY)) {
                    return 1;
                }
                if (actor->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) || actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) ||
                    actor->isStatusActive(cf::BATTLE_STATUS_RECAST_STANCE) || actor->isStatusActive(0xf0) ||
                    actor->isStatusActive(0xf1)) {
                    return 1;
                }
            }
        }

        if (mTalentMode == TALENT_MODE_CHAIN) {
            cf::CChain& chain = cf::CBattleManager::getInstance()->mChain;
            if (cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue != 300 || !chain.CheckActivateReady(nullptr)) {
                return 1;
            }
        }
    }
    return 0;
}
void CMenuArtsSelect::updateSlotStates() {
    // Character 1: arts 3 to 10 replace the palette by the Monado arts until one is used.
    // The loop also shows the icon of every slot that holds an art.
    mDrawFlags &= ~DRAW_BASE_CHANGED;

    cf::CfObjectActor* actor = getObjectActor(cf::CfGameManager::getPlayer(0));
    cf::CArtsSet* arts = actor->getArtsSet2();

    for (u8 i = 0; i < 8; i++) {
        cf::CArtsParam* param = arts->getParamAt(i);
        u32 artId = param->mArtsId;
        if (mState >= ARTS_SELECT_OPEN && actor->mDataIndex == cf::CHARA_SHULK && artId != 0) {
            if (mMonadoArtsId == 0) {
                if (3 <= artId && artId <= 10) {
                    mMonadoArtsId = static_cast<u16>(artId);
                    if (mSlot == 4) {
                        if (mTalentMode == TALENT_MODE_ARTS) {
                            refreshHelpText();
                        } else {
                            showModeText();
                        }
                    } else {
                        showArtText();
                    }
                    if (CMenuEnemyState::getInstance() != nullptr) {
                        CMenuEnemyState::getInstance()->mSelectCursor.reset();
                    }
                    if (CMenuBattlePlayerState::getInstance() != nullptr) {
                        CMenuBattlePlayerState::getInstance()->mCursor.reset();
                    }
                    mCursorLayout->GetRootPane()->SetVisible(true);
                    mState = ARTS_SELECT_OPEN;
                    mCursorLayout->SetAnimationEnable(mCursorAnimOn, false);
                    mCursorLayout->SetAnimationEnable(mCursorAnimLoop, true);
                    mCursorAnimLoop->SetFrame(0.0f);
                    mCursorLayout->Animate(0);
                }
            } else if (!(3 <= artId && artId <= 10)) {
                if (CMenuEnemyState::getInstance() != nullptr) {
                    CMenuEnemyState::getInstance()->mSelectCursor.reset();
                }
                if (CMenuBattlePlayerState::getInstance() != nullptr) {
                    CMenuBattlePlayerState::getInstance()->mCursor.reset();
                }
                mCursorLayout->GetRootPane()->SetVisible(true);
                mCursorLayout->SetAnimationEnable(mCursorAnimOn, false);
                mCursorLayout->SetAnimationEnable(mCursorAnimLoop, true);
                mCursorAnimLoop->SetFrame(0.0f);
                mCursorLayout->Animate(0);
                mMonadoArtsId = 0;
                mSlot = 4;
                placeCursor(mCursorLayout->GetRootPane()->FindPaneByName("nul_arts00", true));
                if (mTalentMode == TALENT_MODE_ARTS) {
                    refreshHelpText();
                } else {
                    showModeText();
                }
                mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
                mCursorLayout->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
            }
        }

        // Show the slot's icon panes while it holds an art (entry 0 is the talent slot's).
        bool b = param->mIcon;
        mArtsPanes[i + 1]->SetVisible(b);
        mIconPanes[i + 1]->SetVisible(b);
        mRefPanes[i + 1]->SetVisible(b);
        if (b) {
            if (!(mDrawFlags & (1 << (i + 8)))) {
                mDrawFlags |= 1 << (i + 8);
                mDrawFlags |= DRAW_BASE_CHANGED;
            }
            char* texName = MakeTplNameSysFile(param->mIconBase);
            TPLPalette* res = CUIBattleManager::findElemTimg(texName);
            if (res != nullptr) {
                PaneSetTexPalette(mArtsPanes[i + 1], res);
            }
            texName = MakeTplNameSysFile(param->mIcon);
            res = CUIBattleManager::findPartyTimg(texName);
            if (res != nullptr) {
                PaneSetTexPalette(mIconPanes[i + 1], res);
            }
        } else {
            if (mDrawFlags & (1 << (i + 8))) {
                mDrawFlags &= ~(1 << (i + 8));
                mDrawFlags |= DRAW_BASE_CHANGED;
            }
        }
    }
}

// The art in the slot under the cursor can be used now.
int CMenuArtsSelect::checkArtUsable() {
    s32 idx = mSlot;
    if (idx == 4) return 0;
    if (idx >= 4) idx--;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != nullptr) {
        cf::CArtsParam* p = actor->getArtsSet2()->getParamAt(idx);
        if (actor->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) != 0 && p->mArtsId == 0x16) {
            return 0;
        }

        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        if (p->mStType != 0 && actor->mHeldStatusId != 0) {
            s32 battle;
            if (cf::CBattleManager::getInstance()->mChainState.mState != cf::CChainState::STATE_IDLE) {
                battle = 1;
            } else {
                u8 mode = cf::CBattleManager::getInstance()->mChain.mHead.mState;
                s32 inRange = 0;
                if (1 <= mode) {
                    if (mode <= 24) inRange = 1;
                }
                if (inRange) {
                    battle = 1;
                } else {
                    cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
                    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(pl);
                    if (actor != nullptr &&
                        actor->getHp() <=
                            0.0f) {
                        battle = 1;
                    } else {
                        battle = 0;
                    }
                }
            }
            if (!battle && bm->mChainState.mState == cf::CChainState::STATE_IDLE && p->mArtsId != 0x53 &&
                p->mStType == actor->mHeldStatusId) {
                return 0;
            }
        }

        f32 max = p->getRecast();
        f32 ratio;
        if (max) {
            max = p->getRecast();
            ratio = p->mRecastLeft / max;
        } else {
            ratio = -1.0f;
        }
        if (ratio > 0.0f) return 1;
    }
    return 0;
}

// The talent art of character 7 can be used now.
int CMenuArtsSelect::checkTalentUse() {
    if (mSlot != 4 || mTalentMode != TALENT_MODE_ARTS) return 1;
    cf::CfObjectPc* actor = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (actor != nullptr) {
        if ((u8)actor->mDataIndex != cf::CHARA_MELIA) return 1;
        cf::CActParamAnimGame* sub = actor->mTarget[0];
        if (sub == nullptr) return 0;
        int v = cf::CPcEffect07::countWaiting();
        if (sub->isBlending() != 0) {
            if (v > 1) return 1;
        } else {
            if (v > 0) return 1;
        }
    }
    return 0;
}

void CMenuArtsSelect::bindEntryPanes() {
    for (s32 i = 0; i < 9; i++) {
        char buf[0x28];
        sprintf(buf, "pic_arts%02d", i);
        mArtsPanes[i] = mBaseLayout->GetRootPane()->FindPaneByName(buf, true);
        sprintf(buf, "pic_icon%02d", i);
        mIconPanes[i] = mBaseLayout->GetRootPane()->FindPaneByName(buf, true);
        sprintf(buf, "pic_ref%02d", i);
        mRefPanes[i] = mBaseLayout->GetRootPane()->FindPaneByName(buf, true);
    }
    mHelpPanes[0] = mBaseLayout->GetRootPane()->FindPaneByName("pic_messwin00", true);
    mHelpPanes[1] = mBaseLayout->GetRootPane()->FindPaneByName("pic_messwin01", true);
    mHelpPanes[2] = mBaseLayout->GetRootPane()->FindPaneByName("pic_messwin02", true);
    mHelpPanes[3] = mBaseLayout->GetRootPane()->FindPaneByName("pic_messwin03", true);
    mHelpPanes[4] = mBaseLayout->GetRootPane()->FindPaneByName("pic_messwin04", true);
    mHelpPanes[5] = mBaseLayout->GetRootPane()->FindPaneByName("txt_suject", true);
    mHelpPanes[6] = mBaseLayout->GetRootPane()->FindPaneByName("txt_helpmess", true);
}
