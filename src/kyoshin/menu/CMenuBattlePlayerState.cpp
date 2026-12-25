
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include <stdio.h>
#include "decomp.h"
#include "functions.hpp"
#include <nw4r/math.h>
#include <revolution/GX.h>
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

CColorS10 sBpsPaneColorWhite(0xff, 0xff, 0xff, 0xff);
CColorS10 sBpsPaneColorGold(0xb9, 0x92, 0x5c, 0xff);
CColorS10 sBpsPaneColorGray(0x50, 0x50, 0x50, 0xff);
CMenuBattlePlayerState* spBpsState;

CPcSelectCursor01::~CPcSelectCursor01() {}

// Load the cursor layout and its three animations into the cursor's own region.
void CPcSelectCursor01::build() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x2000, "CPcSelectCursor01", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);
    mtl::MemManager::setMemInitFlag(false);

    buildLayout(&mLayout, mAccessor, "mf80_info00_target01_pc.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mAccessor, "mf80_info00_target01_pc_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimOn, mAccessor, "mf80_info00_target01_pc_on.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimLoop, mAccessor, "mf80_info00_target01_pc_roop.brlan");

    mLayout->SetAnimationEnable(mAnimOn, false);
    mLayout->SetAnimationEnable(mAnimLoop, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

// The steps of update().
void CPcSelectCursor01::stepShow() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = PC_CURSOR_OPEN;
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimOn, false);
        mLayout->SetAnimationEnable(mAnimLoop, true);
        mAnimLoop->SetFrame(0.0f);
    }
}

void CPcSelectCursor01::stepLoop() {
    advanceAnimTransform(mAnimLoop, 1.0f);
}

void CPcSelectCursor01::stepHide() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = PC_CURSOR_CLOSED;
    }
}

void CPcSelectCursor01::stepDecide() {
    if (advanceAnimTransform(mAnimOn, 1.0f) != 0) {
        mAnimOn->SetFrame(0.0f);
        mLayout->Animate(0);
        mLayout->SetAnimationEnable(mAnimOn, false);
        mLayout->SetAnimationEnable(mAnimLoop, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mState = PC_CURSOR_CLOSING;
    }
}

// Put the cursor beside the selected row.
void CPcSelectCursor01::updatePosition() {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_crs_side", true);
    pane->SetTranslate(nw4r::math::VEC3(-178.0f, 110.0f - 86.0f * mTarget, 0.0f));
}

void CPcSelectCursor01::update() {
    switch (mState) {
    case PC_CURSOR_OPENING:
        stepShow();
        break;
    case PC_CURSOR_OPEN:
        stepLoop();
        break;
    case PC_CURSOR_CLOSING:
        stepHide();
        break;
    case PC_CURSOR_DECIDED:
        stepDecide();
        break;
    }

    if (mState != PC_CURSOR_CLOSED) {
        updatePosition();
    }

    mLayout->Animate(0);
}

void CPcSelectCursor01::activate() {
    if (mState != PC_CURSOR_CLOSED) {
        return;
    }
    mState = PC_CURSOR_OPENING;
    mIdle = 0;
}

// Cursor state machine: state 2 -> 3 (damage-up animation), enabling the
// third anim and disabling the first two.
void CPcSelectCursor01::close() {
    if (mState != PC_CURSOR_OPEN) {
        return;
    }
    mState = PC_CURSOR_CLOSING;
    mIdle = 0;
    mLayout->SetAnimationEnable(mAnimOn, false);
    mLayout->SetAnimationEnable(mAnimLoop, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
}

// Cursor state machine: state 2 -> 4, enabling the second anim and
// disabling the others.
void CPcSelectCursor01::decide() {
    if (mState != PC_CURSOR_OPEN) {
        return;
    }
    mState = PC_CURSOR_DECIDED;
    mIdle = 0;
    mLayout->SetAnimationEnable(mAnimLoop, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimOn, true);
}

int CPcSelectCursor01::isIdle() {
    return mIdle;
}

// Moves the cursor to a row.
void CPcSelectCursor01::setTarget(u8 value) {
    mTarget = value;
    updatePosition();
}

void CPcSelectCursor01::reset() {
    mState = PC_CURSOR_CLOSED;
    mAnimIn->SetFrame(0.0f);
    mLayout->Animate();
    mIdle = 1;
}
// Load the layout for the rewards; `index` is the party row it belongs to.
void CMenuBattleDamageQueue::build(u8 index) {
    buildLayout(&mLayout, mAccessor, "mf71_battle17_exp01.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mAccessor, "mf71_battle17_exp01_in.brlan");
    ApplyFontToTxtPanes(mLayout->GetRootPane(), CUICfManager::getBattleFont02());
    mLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mLayout->Animate(0);

    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_all", true);
    if (pane != NULL) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y -= 86.0f * index;
        pane->SetTranslate(pos);
    }
}

// Puts a reward behind the waiting ones.
void CMenuBattleDamageQueue::enqueue(u32 exp, u32 ap, u32 pp) {
    CMenuBattleDamageSlot stack[0x20];
    u8 dst = 0;
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageSlot& s = mSlots[i];
        if (s.mExp != 0 || s.mAp != 0 || s.mPp != 0) {
            stack[dst] = s;
            s.mExp = 0;
            s.mAp = 0;
            s.mPp = 0;
            dst++;
        }
    }
    if (dst < 0x20) {
        for (u8 j = 0; j < dst; j++) {
            mSlots[j] = stack[j];
        }
        mSlots[dst].mExp = exp;
        mSlots[dst].mAp = ap;
        mSlots[dst].mPp = pp;
        if (mFlag == 0) {
            mFlag = 2;
        }
    }
}
// Shows the first waiting reward.
void CMenuBattleDamageQueue::draw() {
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageSlot& s = mSlots[i];
        if (s.mExp == 0 && s.mAp == 0 && s.mPp == 0) {
            continue;
        }
        mFlag = 1;
        setLayoutTextBoxNumber(mLayout, "txt_exp",
                                                s.mExp);
        setLayoutTextBoxNumber(mLayout, "txt_ap",
                                                s.mAp);
        setLayoutTextBoxNumber(mLayout, "txt_pp",
                                                s.mPp);
        s.mExp = 0;
        s.mAp = 0;
        s.mPp = 0;
        playUISound(0xad);
        return;
    }
    mFlag = 0;
}

CMenuBattlePlayerState::CMenuBattlePlayerState(CScn* scn)
    : mScn(scn), mFullHpTimer(0.0f), mFullHpSoundPlayed(0), mSkipRender(0) {
    for (u8 i = 0; i < 3; i++) {
        mSlots[i] = CMenuBattlePlayerStateSlot(i);
    }
}

CMenuBattlePlayerState::~CMenuBattlePlayerState() {}

void CMenuBattlePlayerState::Init() {
    mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(CUIBattleManager::getHeap(), 0x10E00, "CMenuBattlePlayerState", 0);

    {
        CLayoutRegionScope regionGuard(&mMemRegion);

        for (u8 i = 0; i < 3; i++) {
            CMenuBattlePlayerStateSlot& slot = mSlots[i];

            buildLayout(&slot.mActivateLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle60_pcinfo_base.brlyt");

            bindLayoutAnimTransform(slot.mActivateLayout, &slot.mActivateAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle60_pcinfo_base_in.brlan");

            slot.mActivateLayout->SetAnimationEnable(slot.mActivateAnim, true);
            slot.mActivateAnim->SetFrame(0.0f);
            slot.mActivateLayout->Animate(0);

            buildLayout(&slot.mTensionLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle61_pcinfo_caution.brlyt");

            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimHigh, CUICfManager::getArcResourceAccessor(),
                "mf71_battle61_pcinfo_caution_in.brlan");
            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimMid, CUICfManager::getArcResourceAccessor(),
                "mf71_battle61_pcinfo_caution_under50.brlan");
            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimLow, CUICfManager::getArcResourceAccessor(),
                "mf71_battle61_pcinfo_caution_under20.brlan");

            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimMid, false);
            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimLow, false);
            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimHigh, true);
            slot.mTensionAnimHigh->SetFrame(0.0f);
            slot.mTensionLayout->Animate(0);

            buildLayout(&slot.mMainLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle62_pcinfo_info.brlyt");

            bindLayoutAnimTransform(slot.mMainLayout, &slot.mMainAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle62_pcinfo_info_in.brlan");

            ApplyFontToTxtPanes(slot.mMainLayout->GetRootPane(), CUICfManager::getBattleFont02());
            setLayoutTextBoxFont(slot.mMainLayout, "txt_lv00", CUICfManager::getBattleFont03());
            setLayoutTextBoxFont(slot.mMainLayout, "txt_lv01", CUICfManager::getBattleFont03());

            sBpsPaneColorWhite = PaneMatGetS16QuadByName(slot.mMainLayout, "txt_hp", 1);
            sBpsPaneColorGold.a = sBpsPaneColorWhite.a;
            sBpsPaneColorGray.a = sBpsPaneColorWhite.a;

            slot.mMainLayout->SetAnimationEnable(slot.mMainAnim, true);
            slot.mMainAnim->SetFrame(0.0f);
            slot.mMainLayout->Animate(0);

            {
                nw4r::lyt::Pane* rp = slot.mMainLayout->GetRootPane();
                slot.mTxtDrLvPane = rp->FindPaneByName("txt_lv00", true);
                slot.mTxtDrPane = rp->FindPaneByName("txt_lv01", true);
                slot.mTxtLvNumPane = rp->FindPaneByName("txt_hp", true);
                slot.mHpGaugePane = rp->FindPaneByName("txt_hp01", true);
                slot.mHpGaugeMaxPane = rp->FindPaneByName("pic_gage_skl", true);
                slot.mTensionPane = rp->FindPaneByName("pic_gage_exp", true);
                slot.mTensionGaugePane = rp->FindPaneByName("pic_face_d00", true);
                slot.mPartyOnPane = rp->FindPaneByName("pic_face_d01", true);
                slot.mArtsEnPane = rp->FindPaneByName("pic_face_00", true);
                slot.mTensionStarPane = rp->FindPaneByName("pic_face_01", true);
                slot.mLevelStarPane = rp->FindPaneByName("pic_status_b", true);
                slot.mAutoHealPane = rp->FindPaneByName("pic_status_g", true);
            }

            slot.mDrawFlags = 7;

            buildLayout(&slot.mFlashLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle63_pcinfo_tension.brlyt");

            bindLayoutAnimTransform(slot.mFlashLayout, &slot.mFlashAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle63_pcinfo_tension_in.brlan");

            slot.mFlashLayout->SetAnimationEnable(slot.mFlashAnim, true);
            slot.mFlashAnim->SetFrame(0.0f);
            slot.mFlashLayout->Animate(0);

            buildLayout(&slot.mPartyGaugeLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle64_pcinfo_max.brlyt");

            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim0, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_h_in.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim1, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_h_roop.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim2, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_h_out.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim3, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_l_in.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim4, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_l_roop.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim5, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_l_out.brlan");

            slot.mPartyGaugeLayout->UnbindAllAnimation();
            slot.mPartyGaugeLayout->BindAnimation(slot.mPartyGaugeAnim0);
            slot.mPartyGaugeLayout->SetAnimationEnable(slot.mPartyGaugeAnim0, true);
            slot.mPartyGaugeLayout->Animate(0);
            slot.mPartyGaugeLayout->UnbindAllAnimation();

            // Drop each layout by the row height.
            nw4r::math::VEC3 pos = slot.mActivateLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mActivateLayout->GetRootPane()->SetTranslate(pos);
            pos = slot.mTensionLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mTensionLayout->GetRootPane()->SetTranslate(pos);
            pos = slot.mMainLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mMainLayout->GetRootPane()->SetTranslate(pos);
            pos = slot.mFlashLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mFlashLayout->GetRootPane()->SetTranslate(pos);
            pos = slot.mPartyGaugeLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mPartyGaugeLayout->GetRootPane()->SetTranslate(pos);

            slot.mQueue = CMenuBattleDamageQueue(CUICfManager::getArcResourceAccessor());

            slot.mQueue.build(i);

        }

        mCursor = CPcSelectCursor01();

        mCursor.mAccessor = CUICfManager::getArcResourceAccessor();
        mCursor.build();

        cf::CfObjectActor* actors[3] = {NULL, NULL, NULL};
        cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
        for (u8 i = 0; i < 3; i++) {
            actors[i] = findPcByDataId(party->ids.arr1[i]);
        }

        {
            for (u8 i = 0; i < 3; i++) {
                cf::CfObjectActor* actor =
                    actors[i];
                if (actor == NULL) {
                    continue;
                }
                CMenuBattlePlayerStateSlot& slot = mSlots[i];

                slot.mTension = static_cast<f32>(actor->getExp());
                slot.mTensionMax =
                    static_cast<f32>(actor->getLevelExp());
                if (1.0f == slot.mTensionMax) {
                    slot.mTension = 0.0f;
                }
                if (slot.mDisplayedTension < 0.0f) {
                    slot.mDisplayedTension = slot.mTension;
                }
                slot.mPrevSecondCurrency = slot.mSecondCurrency = actor->getAp();
                slot.mHp = static_cast<u32>(
                    actor->getHp());
                slot.mMaxHp = static_cast<u32>(
                    actor->getMaxHp());
            }
        }

        mScn->addRenderCB(this, 0xA, 0);

        mMemRegion.validateHeap();
    }
}

void CMenuBattlePlayerState::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);

    for (u8 i = 0; i < 3; i++) {
        CMenuBattlePlayerStateSlot& slot = mSlots[i];

        if (slot.mActivateLayout != NULL) {
            delete slot.mActivateLayout;
            slot.mActivateLayout = NULL;
        }
        if (slot.mTensionLayout != NULL) {
            delete slot.mTensionLayout;
            slot.mTensionLayout = NULL;
        }
        if (slot.mMainLayout != NULL) {
            delete slot.mMainLayout;
            slot.mMainLayout = NULL;
        }
        if (slot.mFlashLayout != NULL) {
            delete slot.mFlashLayout;
            slot.mFlashLayout = NULL;
        }
        if (slot.mPartyGaugeLayout != NULL) {
            delete slot.mPartyGaugeLayout;
            slot.mPartyGaugeLayout = NULL;
        }
        if (slot.mQueue.mLayout != NULL) {
            delete slot.mQueue.mLayout;
            slot.mQueue.mLayout = NULL;
        }
    }

    if (mCursor.mLayout != NULL) {
        delete mCursor.mLayout;
        mCursor.mLayout = NULL;
    }

    mCursor.mMemRegion.deleteRegion();
    mMemRegion.deleteRegion();
    spBpsState = NULL;
}

void CMenuBattlePlayerState::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (mSkipRender != 0) {
        return;
    }
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT)) {
        return;
    }
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }

    {
        u32 fullHpCount = 0;
        u32 aliveCount = 0;
        cf::CfObjectActor* actors[3];
        actors[0] = NULL;
        actors[1] = NULL;
        actors[2] = NULL;

        cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
        for (u8 i = 0; i < 3; i++) {
            actors[i] = findPcByDataId(party->ids.arr1[i]);
            if (actors[i] != NULL) {
                aliveCount += 1;
            }
        }

        for (u8 i = 0; i < 3; i++) {
            cf::CfObjectActor* actor = actors[i];
            if (actor == NULL) {
                continue;
            }

            CMenuBattlePlayerStateSlot* slot = &mSlots[i];
            BpsStateUpdateSlotArts(actor, slot);

            u32 hp = static_cast<u32>(actor->getHp());
            u32 maxHp = static_cast<u32>(actor->getMaxHp());

            f32 hpRatio = 0.0f;
            if (hp != 0 && maxHp != 0) {
                hpRatio =
                    100.0f * (static_cast<f32>(hp) / static_cast<f32>(maxHp));
            }

            slot->mActorByteSnapshot = static_cast<u8>(actor->mDataIndex);
            slot->mActorStatusTable = actor->getStatusTable();

            {
                u32 statusId = actor->getLevel();
                if (slot->mLevel != statusId) {
                    slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_LEVEL_CHANGED;
                }
            }
            slot->mLevel = actor->getLevel();

            if (slot->mHp != hp || slot->mMaxHp != maxHp) {
                slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED;
            }
            slot->mHp = hp;
            slot->mMaxHp = maxHp;
            slot->mSecondCurrency = actor->getAp();
            slot->mHpRatio = hpRatio;

            if (1.0f == static_cast<f32>(actor->getLevelExp())) {
                if (slot->mTensionMax != static_cast<f32>(actor->getLevelExp())) {
                    slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED;
                }
                slot->mTension = 0.0f;
                slot->mTensionMax = 1.0f;
            } else {
                if (slot->mTension != static_cast<f32>(actor->getExp()) ||
                    slot->mTensionMax != static_cast<f32>(actor->getLevelExp())) {
                    slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED;
                }
                slot->mTension = static_cast<f32>(actor->getExp());
                slot->mTensionMax = static_cast<f32>(actor->getLevelExp());
            }

            if (slot->mDisplayedTension < 0.0f) {
                slot->mDisplayedTension = slot->mTension;
            }

            {
                CTensionGauge* gauge = actor->getTensionGauge();
                slot->mMode = gauge->mLevel;
                slot->mMode2 = gauge->mValue;
            }

            {
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                u32 nonempty = bm->mActorList1.size() != 0;
                slot->mDirtyFlag = static_cast<u8>(nonempty);
                if (nonempty == 0) {
                    cf::CfObjectMove* player =
                        cf::CfGameManager::getPlayer(0);
                    if (player != NULL) {
                        int id = player->getTargetId();
                        if (id != 0) {
                            cf::CfObject* handle = findObjectById(id);
                            if (handle != NULL) {
                                if (handle->mKindFlags & cf::CfObject::KIND_ENE) {
                                    slot->mDirtyFlag = 1;
                                }
                            }
                        }
                    }
                }
            }

            if (slot->mPrevSecondCurrency != slot->mSecondCurrency) {
                slot->mPrevSecondCurrency = slot->mSecondCurrency;
                slot->mDirtyFlag = 1;
            }
            if (slot->mDisplayedTension != slot->mTension) {
                slot->mDisplayedTension = slot->mTension;
                slot->mDirtyFlag = 1;
            }
            if (slot->mHp != slot->mMaxHp) {
                slot->mDirtyFlag = 1;
            }

            if (slot->mDirtyFlag == 0) {
                if (slot->mHp == slot->mMaxHp) {
                    fullHpCount += 1;
                }
            }

            switch (slot->mState) {
            case CMenuBattlePlayerStateSlot::STATE_CLOSED:
                BpsStateActivateSlot(slot, i);
                break;
            case CMenuBattlePlayerStateSlot::STATE_OPENING: {
                u32 a = advanceAnimTransform(slot->mActivateAnim, 1.0f);
                u32 b = advanceAnimTransform(slot->mMainAnim, 1.0f);
                slot->mDrawFlags = (slot->mDrawFlags & ~(CMenuBattlePlayerStateSlot::DRAW_TENSION |
                    CMenuBattlePlayerStateSlot::DRAW_PARTY_GAUGE)) |
                    CMenuBattlePlayerStateSlot::DRAW_ACTIVATE | CMenuBattlePlayerStateSlot::DRAW_MAIN;
                if (a != 0 && b != 0) {
                    slot->mState = CMenuBattlePlayerStateSlot::STATE_OPEN;
                }
                break;
            }
            case CMenuBattlePlayerStateSlot::STATE_OPEN:
                BpsStateRefreshSlot(slot);
                break;
            case CMenuBattlePlayerStateSlot::STATE_CLOSING: {
                u32 a = AnimRewindFrame(slot->mActivateAnim,
                                      1.0f);
                u32 b = AnimRewindFrame(slot->mMainAnim,
                                      1.0f);
                slot->mDrawFlags = (slot->mDrawFlags | CMenuBattlePlayerStateSlot::DRAW_ACTIVATE | CMenuBattlePlayerStateSlot::DRAW_MAIN) &
                    ~(CMenuBattlePlayerStateSlot::DRAW_TENSION | CMenuBattlePlayerStateSlot::DRAW_PARTY_GAUGE |
                        CMenuBattlePlayerStateSlot::DRAW_FLASH);
                if (a != 0 && b != 0) {
                    slot->mState = CMenuBattlePlayerStateSlot::STATE_CLOSED;
                }
                break;
            }
            default:
                break;
            }

            if (slot->mState == CMenuBattlePlayerStateSlot::STATE_CLOSED) {
                continue;
            }

            if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_ACTIVATE) {
                slot->mActivateLayout->Animate(0);
            }
            if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_TENSION) {
                slot->mTensionLayout->Animate(0);
            }
            if (slot->mDrawFlags & (CMenuBattlePlayerStateSlot::DRAW_MAIN | CMenuBattlePlayerStateSlot::DRAW_ARTS_ICONS)) {
                slot->mMainLayout->Animate(0);
            }
            if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_FLASH) {
                slot->mFlashLayout->Animate(0);
            }
            if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_PARTY_GAUGE) {
                slot->mPartyGaugeLayout->Animate(0);
            }
        }

        mCursor.update();

        if (static_cast<int>(fullHpCount) == static_cast<int>(aliveCount)) {
            mFullHpTimer += 1.0f;
            if (mFullHpTimer >= 360.0f) {
                if (mFullHpSoundPlayed == 0) {
                    playUISound(0x9a);
                }
                mFullHpSoundPlayed = 1;
            }
        } else {
            mFullHpTimer = 0.0f;
            mFullHpSoundPlayed = 0;
        }
    }
}

void CMenuBattlePlayerState::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (mSkipRender != 0) {
        return;
    }
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT)) {
        return;
    }

    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);

        for (u8 i = 0; i < 3; i++) {
            CMenuBattlePlayerStateSlot& slot = mSlots[i];

            if (slot.mState == CMenuBattlePlayerStateSlot::STATE_CLOSED) {
                continue;
            }

            drawLayout(slot.mActivateLayout, &drawInfo, 0, (slot.mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_ACTIVATE) != 0);

            if (slot.mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_TENSION) {
                drawLayout(slot.mTensionLayout, &drawInfo, 0, 1);
            }
            if (slot.mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_PARTY_GAUGE) {
                drawLayout(slot.mPartyGaugeLayout, &drawInfo, 0, 1);
            }
            drawLayout(slot.mMainLayout, &drawInfo, 0, (slot.mDrawFlags & (CMenuBattlePlayerStateSlot::DRAW_MAIN |
                CMenuBattlePlayerStateSlot::DRAW_ARTS_ICONS)) != 0);
            if (slot.mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_FLASH) {
                drawLayout(slot.mFlashLayout, &drawInfo, 0, 1);
            }

            if (slot.mQueue.mLayout != NULL && slot.mQueue.mFlag != 0) {
                drawLayout(slot.mQueue.mLayout, &drawInfo, 0, 1);
            }
        }

        if (mCursor.mState != PC_CURSOR_CLOSED) {
            drawLayout(mCursor.mLayout, &drawInfo, 0, 1);
        }
    }
}

CMenuBattlePlayerState* CMenuBattlePlayerState::create(CProcess* parent, CScn* scn) {
    if (spBpsState != NULL) {
        return NULL;
    }
    CMenuBattlePlayerState* obj =
        new (CWorkThreadSystem::getWorkMem()) CMenuBattlePlayerState(scn);
    spBpsState = obj;
    obj->Regist(parent, false);
    return spBpsState;
}

CMenuBattlePlayerState* CMenuBattlePlayerState::getInstance() { return spBpsState; }
// Queues a reward for a party member.
void CMenuBattlePlayerState::queueDamage(int id, u32 a, u32 b, u32 c) {
    CMenuBattlePlayerState* state = spBpsState;
    if (state == NULL) {
        return;
    }
    cf::CfObject* handle = findObjectById(id);
    if (handle == NULL) {
        return;
    }
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return;
    }
    u8 idxByte = handle->mDataIndex & 0xFF;
    cf::CtrlObjectParamPartyIds party = cf::CtrlObjectParamWork::getSlots()->ids;

    for (u8 i = 0; i < 3; i++) {
        if (idxByte == party.arr1[i]) {
            state->mSlots[i].mQueue.enqueue(a, b, c);
            return;
        }
    }
}

void CMenuBattlePlayerState::setSkipRender() {
    mSkipRender = 1;
}

// Redraw the "Lv." line when the level changed.
void CMenuBattlePlayerState::refreshLevelText(CMenuBattlePlayerStateSlot* slot) {
    u32 level = slot->mLevel;
    if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_LEVEL_CHANGED) {
        slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_LEVEL_CHANGED;
        char buf[4];
        sprintf(buf, "%02d", level);
        SetLayoutSelfText(slot->mTxtDrLvPane, buf, 0);
        SetLayoutSelfText(slot->mTxtDrPane, BdatTouchStringCell("MNU_party", "name", 2), 0);
    }
}

// Redraw the HP numbers when they changed: gold at full HP, gray when dead.
void CMenuBattlePlayerState::refreshHpText(CMenuBattlePlayerStateSlot* slot) {
    if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED) {
        slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED;
        LayoutSetTextBoxInt(slot->mTxtLvNumPane, slot->mHp);
        LayoutSetTextBoxInt(slot->mHpGaugePane, slot->mMaxHp);
        if (slot->mHp == slot->mMaxHp) {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorGold, 1);
        } else if (slot->mHp == 0) {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorGray, 1);
        } else {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorWhite, 1);
        }
    }
}

// The gauge of the chosen passive skill row: its points against the cost of the next skill.
void CMenuBattlePlayerState::updateHpGauge(CMenuBattlePlayerStateSlot* slot) {
    u32 cost = 0;
    u8 row = slot->mActorStatusTable->mActiveSlot;
    for (u8 i = 1; i < 6; i++) {
        if (slot->mActorStatusTable->slots[row].entries[i].word == 0) {
            if (slot->mActorByteSnapshot <= 8) {
                u8 id = row * 5 + i + (slot->mActorByteSnapshot - 1) * 25;
                cost = static_cast<u8>(BdatGetU8ByTableKey("BTL_PSVskill", "point_PP", id));
                cost *= 100;
            }
            break;
        }
    }

    f32 points = slot->mActorStatusTable->mRowSp[row];
    f32 needed = cost;
    bool valid = points && needed;
    f32 ratio = valid ? points / needed : 0.0f;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    if (slot->mActorByteSnapshot > 8) {
        ratio = 0.0f;
    }

    nw4r::lyt::Pane* pane = slot->mHpGaugeMaxPane;
    if (pane != NULL) {
        nw4r::lyt::Size size;
        size.width = 82.0f * ratio;
        size.height = pane->GetSize().height;
        pane->SetSize(size);
    }
}

// Tension gauge: five steps of 0.2, each starting at its own width and 14 wide.
void CMenuBattlePlayerState::updateTensionGauge(CMenuBattlePlayerStateSlot* slot) {
    f32 ratio = slot->mTension / slot->mTensionMax;
    nw4r::lyt::Pane* pane = slot->mTensionPane;
    if (pane != NULL) {
        f32 widths[5] = {0.0f, 17.0f, 34.0f, 51.0f, 68.0f};
        int step = 0.5f * (10.0f * ratio);
        slot->mQuantizedTensionWidth = step;
        nw4r::lyt::Size size;
        size.width = 14.0f * ((ratio - 0.2f * step) / 0.2f) + widths[step];
        size.height = pane->GetSize().height;
        pane->SetSize(size);
    }
}

// The face of a party member for a mode.
void CMenuBattlePlayerState::selectSlotAnim(CMenuBattlePlayerStateSlot* slot, s32 mode) {
    TPLPalette* (*table)[3] = UIBattleGetFaceTextures();
    if (table != NULL) {
        TPLPalette* sel = NULL;
        switch (mode) {
        case BPS_SLOT_ANIM_MODE_PALETTE01:
        case BPS_SLOT_ANIM_MODE_PALETTE01_ALT:
            sel = table[slot->mSlotIndex][2];
            break;
        case BPS_SLOT_ANIM_MODE_PALETTE2:
            sel = table[slot->mSlotIndex][0];
            break;
        case BPS_SLOT_ANIM_MODE_PALETTE34:
        case BPS_SLOT_ANIM_MODE_PALETTE34_ALT:
            sel = table[slot->mSlotIndex][1];
            break;
        }
        if (sel != 0) {
            PaneSetTexPalette(slot->mTensionGaugePane, sel);
            PaneSetTexPalette(slot->mPartyOnPane, sel);
            PaneSetTexPalette(slot->mArtsEnPane, sel);
            PaneSetTexPalette(slot->mTensionStarPane, sel);
        } else {
            CUIBattleManager::releaseAll();
        }
    }
}

// The debuff icon and the buff icon change once a second, through all that the actor has.
void CMenuBattlePlayerState::BpsStateUpdateSlotArts(cf::CfObjectActor* actor, CMenuBattlePlayerStateSlot* slot) {
    slot->mArtsIconTimer += 1.0f;
    slot->mDrawFlags = slot->mDrawFlags & ~CMenuBattlePlayerStateSlot::DRAW_ARTS_ICONS;
    if (slot->mArtsIconTimer > 60.0f) {
        slot->mDrawFlags = slot->mDrawFlags | CMenuBattlePlayerStateSlot::DRAW_ARTS_ICONS;
        slot->mArtsIconTimer = 0.0f;

        // The next debuff with an icon.
        nw4r::lyt::Pane* starPane = slot->mLevelStarPane;
        starPane->SetVisible(false);

        u32 cursor = (slot->mLastArtsIconCursor + 1) & 0xFF;
        while (true) {
            if ((cursor & 0xFF) >= 0x20) {
                cursor = 0;
            }
            cf::CBattleStateEntry* rec =
                actor->getDebuffEntry(
                    static_cast<int>(cursor & 0xFF));
            if (rec->mFlags != cf::CBattleStateEntry::FLAG_SILENT && rec->mId != 0 && rec->mId != cf::BATTLE_STATUS_FAINT &&
                rec->mId != cf::BATTLE_STATUS_DOWN && rec->mId != cf::BATTLE_STATUS_BREAK) {
                u16 nameId = static_cast<u16>(
                    BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", rec->mId));
                if (nameId != 0) {
                    char* texName = MakeTplNameSysFile(nameId);
                    TPLPalette* bound = static_cast<TPLPalette*>(
                CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, NULL));
                    if (bound != 0) {
                        starPane->SetVisible(true);
                        PaneSetTexPalette(starPane, bound);
                        slot->mLastArtsIconCursor = static_cast<u32>(static_cast<u8>(cursor));
                        break;
                    }
                }
            }
            if (static_cast<int>(static_cast<u8>(cursor)) ==
                static_cast<int>(slot->mLastArtsIconCursor)) {
                break;
            }
            cursor += 1;
        }

        // The next buff with an icon; the status in mHeldStatusId counts as the last one.
        starPane = slot->mAutoHealPane;
        starPane->SetVisible(false);

        u16 ids[33];
        for (u8 j = 0; j < 32; j++) {
            cf::CBattleStateEntry* entry =
                actor->getBuffEntry(j);
            ids[j] = (entry->mFlags == cf::CBattleStateEntry::FLAG_SILENT) ? 0 : entry->mId;
        }
        ids[32] = actor->mHeldStatusId;

        u32 cur2 = (slot->mLastLevelIconCursor + 1) & 0xFF;
        while (true) {
            if ((cur2 & 0xFF) >= 0x21) {
                cur2 = 0;
            }
            u16 v = ids[cur2 & 0xFF];
            if (v != 0) {
                if (static_cast<u8>(cur2) == 0x20) {
                    // The level up icon has a fixed number.
                    char* texName = MakeTplNameSysFile(0x13D);
                    TPLPalette* bound = static_cast<TPLPalette*>(
                CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, NULL));
                    if (bound != 0) {
                        starPane->SetVisible(true);
                        PaneSetTexPalette(starPane, bound);
                        slot->mLastLevelIconCursor =
                                static_cast<u32>(static_cast<u8>(cur2));
                        return;
                    }
                } else {
                    u16 nameId = static_cast<u16>(
                        BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", v));
                    if (nameId != 0) {
                        char* texName = MakeTplNameSysFile(nameId);
                        TPLPalette* bound = static_cast<TPLPalette*>(
                CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, NULL));
                        if (bound != 0) {
                            starPane->SetVisible(true);
                            PaneSetTexPalette(starPane, bound);
                            slot->mLastLevelIconCursor =
                                static_cast<u32>(static_cast<u8>(cur2));
                            return;
                        }
                    }
                }
            }
            if (static_cast<int>(static_cast<u8>(cur2)) ==
                static_cast<int>(slot->mLastLevelIconCursor)) {
                break;
            }
            cur2 += 1;
        }
    }
}
// Fills in the gauges of a party member before they appear.
void CMenuBattlePlayerState::BpsStateActivateSlot(CMenuBattlePlayerStateSlot* slot, u32 index) {
    slot->mDrawFlags &= ~(CMenuBattlePlayerStateSlot::DRAW_ACTIVATE | CMenuBattlePlayerStateSlot::DRAW_MAIN |
        CMenuBattlePlayerStateSlot::DRAW_TENSION | CMenuBattlePlayerStateSlot::DRAW_PARTY_GAUGE | CMenuBattlePlayerStateSlot::DRAW_FLASH);
    if (slot->mDirtyFlag == 0 && slot->mQueue.mFlag == 0) {
        return;
    }

    slot->mDrawFlags = CMenuBattlePlayerStateSlot::DRAW_LEVEL_CHANGED | CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED |
        CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED |
        CMenuBattlePlayerStateSlot::DRAW_ACTIVATE | CMenuBattlePlayerStateSlot::DRAW_MAIN;
    refreshLevelText(slot);
    refreshHpText(slot);
    updateHpGauge(slot);

    if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED) {
        slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED;
        updateTensionGauge(slot);
    }

    slot->mPrevMode = slot->mMode;
    slot->mPrevMode2 = slot->mMode2;
    selectSlotAnim(slot, slot->mMode);

    // Star-pane visibility follows the smoothed HP ratio.
    if (slot->mHpRatio == 0.0f) {
        slot->mTensionGaugePane->SetVisible(true);
        slot->mPartyOnPane->SetVisible(true);
        slot->mArtsEnPane->SetVisible(false);
        slot->mTensionStarPane->SetVisible(false);
        slot->mTensionLayout->GetRootPane()->SetVisible(false);
    } else {
        slot->mTensionGaugePane->SetVisible(false);
        slot->mPartyOnPane->SetVisible(false);
        slot->mArtsEnPane->SetVisible(true);
        slot->mTensionStarPane->SetVisible(true);
        slot->mTensionLayout->GetRootPane()->SetVisible(true);
    }

    slot->mPartyGaugeLayout->UnbindAllAnimation();
    slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_OFF;
    slot->mFlashAnim->SetFrame(0.0f);
    slot->mFlashLayout->GetRootPane()->SetVisible(true);
    slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_FLASH_RUNS;
    slot->mTensionAnimLow->SetFrame(0.0f);
    slot->mTensionAnimMid->SetFrame(0.0f);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid, false);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow, false);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimHigh, true);
    slot->mTensionAnimHigh->SetFrame(0.0f);
    slot->mTensionLayout->Animate(0);
    slot->unk248 = 4;
    slot->mQuantizedTensionWidth = 0;
    slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF;
    slot->mMainLayout->SetAnimationEnable(slot->mMainAnim, true);
    slot->mState = CMenuBattlePlayerStateSlot::STATE_OPENING;
    if (index == 0) {
        playUISound(0x99);
    }
}
// Replace the party gauge's animation and start it from the beginning.
inline void CMenuBattlePlayerStateSlot::switchPartyGaugeAnim(nw4r::lyt::AnimTransform* anim) {
    nw4r::lyt::Layout* layout = mPartyGaugeLayout;
    layout->Animate(0);
    layout->UnbindAllAnimation();
    layout->BindAnimation(anim);
    layout->SetAnimationEnable(anim, true);
    anim->SetFrame(0.0f);
    layout->Animate(0);
}

// The gauges of a party member while they are shown.
void CMenuBattlePlayerState::BpsStateRefreshSlot(CMenuBattlePlayerStateSlot* slot) {
    slot->mDrawFlags &= ~(CMenuBattlePlayerStateSlot::DRAW_ACTIVATE | CMenuBattlePlayerStateSlot::DRAW_MAIN |
        CMenuBattlePlayerStateSlot::DRAW_TENSION | CMenuBattlePlayerStateSlot::DRAW_PARTY_GAUGE | CMenuBattlePlayerStateSlot::DRAW_FLASH);
    refreshLevelText(slot);
    refreshHpText(slot);
    updateHpGauge(slot);

    if (slot->mDrawFlags & 4) {
        slot->mDrawFlags &= ~4u;
        updateTensionGauge(slot);
    }

    if (slot->mHpRatio <= 0.0f) {
        // HP empty: light the party/tension stars, hide the arts/heal stars.
        slot->mTensionGaugePane->SetVisible(true);
        slot->mPartyOnPane->SetVisible(true);
        slot->mArtsEnPane->SetVisible(false);
        slot->mTensionStarPane->SetVisible(false);
        nw4r::lyt::Pane* mainRoot = slot->mTensionLayout->GetRootPane();
        mainRoot->SetVisible(false);

        if ((slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_HP_EMPTY) == 0) {
            slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_MAIN;
        }

        slot->mDrawFlags = slot->mDrawFlags | CMenuBattlePlayerStateSlot::DRAW_HP_EMPTY;
        if (slot->mTensionAnimState != CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF) {
            // Rewind every tension animation, ending on the first one.
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimHigh, false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid, false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow, true);
            slot->mTensionAnimLow->SetFrame(0.0f);
            slot->mTensionLayout->Animate(0);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow, false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimHigh, false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid, true);
            slot->mTensionAnimMid->SetFrame(0.0f);
            slot->mTensionLayout->Animate(0);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid, false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow, false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimHigh, true);
            slot->mTensionAnimHigh->SetFrame(0.0f);
            slot->mTensionLayout->Animate(0);
            slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF;
        }
        slot->mMode = 0;
        slot->mMode2 = 0;
    } else {
        slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_HP_EMPTY;
        slot->mTensionGaugePane->SetVisible(false);
        slot->mPartyOnPane->SetVisible(false);
        slot->mArtsEnPane->SetVisible(true);
        slot->mTensionStarPane->SetVisible(true);
        slot->mTensionLayout->GetRootPane()->SetVisible(true);
    }

    {
        if (slot->mPrevMode != slot->mMode || slot->mPrevMode2 != slot->mMode2) {
            selectSlotAnim(slot, slot->mMode);

            if (slot->mJingleGate == 0) {
                cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
                if (player != NULL) {
                    getObjectActor(player);
                    if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) {
                        s32 delta;
                        if (slot->mPrevMode != slot->mMode) {
                            delta = slot->mPrevMode - slot->mMode;
                        } else {
                            delta = slot->mPrevMode2 - slot->mMode2;
                        }
                        // The mark for a rise or a fall, with its sound.
                        if (delta < 0) {
                            nw4r::lyt::Pane* flashA = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_l", true);
                            flashA->SetVisible(false);
                            nw4r::lyt::Pane* flashB = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_h", true);
                            flashB->SetVisible(true);
                            if (!CMenuZeal::getInstance()) {
                                playUISound(0x63);
                            }
                        } else if (delta > 0) {
                            nw4r::lyt::Pane* flashA = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_l", true);
                            flashA->SetVisible(true);
                            nw4r::lyt::Pane* flashB = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_h", true);
                            flashB->SetVisible(false);
                            if (!CMenuZeal::getInstance()) {
                                playUISound(0x64);
                            }
                        }
                        if (delta != 0) {
                            slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_FLASH_RUNS;
                        }
                    }
                }
            }
            slot->mPrevMode = slot->mMode;
            slot->mPrevMode2 = slot->mMode2;
            slot->mJingleGate = (gmGameFlags >> 26) & 1;
        }
    }

    if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_FLASH_RUNS) {
        slot->mDrawFlags = slot->mDrawFlags | CMenuBattlePlayerStateSlot::DRAW_FLASH;
        if (advanceAnimTransform(slot->mFlashAnim, 1.0f) != 0) {
            slot->mFlashAnim->SetFrame(0.0f);
            slot->mDrawFlags = slot->mDrawFlags & ~CMenuBattlePlayerStateSlot::DRAW_FLASH_RUNS;
        }
    }

    // Tension anim state machine (mTensionAnimState).
    u32 changed1 = 0;
    switch (slot->mTensionAnimState) {
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF:
        if (slot->mHpRatio <= 50.0f) {
            if (slot->mHpRatio > 0.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_IN;
                changed1 = 1;
            }
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_IN:
        changed1 = 1;
        if (advanceAnimTransform(slot->mTensionAnimHigh, 1.0f) != 0) {
            if (slot->mHpRatio <= 15.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER20;
            } else if (slot->mHpRatio <= 50.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER50;
            } else {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT;
            }
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER50:
        changed1 = 1;
        if (advanceAnimTransform(slot->mTensionAnimMid, 1.0f) != 0) {
            if (slot->mHpRatio <= 15.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER20;
            } else if (slot->mHpRatio > 50.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT;
            }
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT:
        changed1 = 1;
        if (AnimRewindFrame(slot->mTensionAnimHigh, 1.0f) != 0) {
            slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER20:
        changed1 = 1;
        if (advanceAnimTransform(slot->mTensionAnimLow, 1.0f) != 0) {
            if (slot->mHpRatio > 50.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT;
            } else if (slot->mHpRatio > 15.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER50;
            } else if (slot->mHpRatio <= 0.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT;
            }
        }
        break;
    default:
        break;
    }
    if (changed1 != 0) {
        slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_TENSION;
    }

    // Party gauge in/out state machine (mPartyGaugeState). Each arm binds the next
    // transform on the shared mPartyGaugeLayout: Animate, reset, BindAnimation,
    // SetAnimationEnable(true), rewind frame, Animate again.
    u32 changed2 = 0;
    switch (slot->mPartyGaugeState) {
    case CMenuBattlePlayerStateSlot::STATE_MAX_OFF:
        if (slot->mHpRatio > 0.0f) {
            if (slot->mMode == 4) {
                changed2 = 1;
                slot->switchPartyGaugeAnim(slot->mPartyGaugeAnim0);
                slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_H_IN;
            } else if (slot->mMode == 0) {
                changed2 = 1;
                slot->switchPartyGaugeAnim(slot->mPartyGaugeAnim3);
                slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_L_IN;
            }
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_H_IN:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim0, 1.0f) != 0) {
            slot->switchPartyGaugeAnim(slot->mPartyGaugeAnim1);
            slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_H_LOOP;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_H_LOOP:
        changed2 = 1;
        advanceAnimTransform(slot->mPartyGaugeAnim1, 1.0f);
        if (slot->mMode != 4 || (slot->mDirtyFlag == 0 && mFullHpSoundPlayed != 0) ||
            slot->mHpRatio <= 0.0f) {
            slot->switchPartyGaugeAnim(slot->mPartyGaugeAnim2);
            slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_H_OUT;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_H_OUT:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim2, 1.0f) != 0) {
            slot->mPartyGaugeLayout->UnbindAllAnimation();
            slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_OFF;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_L_IN:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim3, 1.0f) != 0) {
            slot->switchPartyGaugeAnim(slot->mPartyGaugeAnim4);
            slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_L_LOOP;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_L_LOOP:
        changed2 = 1;
        advanceAnimTransform(slot->mPartyGaugeAnim4, 1.0f);
        if (slot->mMode != 0 || (slot->mDirtyFlag == 0 && mFullHpSoundPlayed != 0) ||
            slot->mHpRatio <= 0.0f) {
            slot->switchPartyGaugeAnim(slot->mPartyGaugeAnim5);
            slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_L_OUT;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_L_OUT:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim5, 1.0f) != 0) {
            slot->mPartyGaugeLayout->UnbindAllAnimation();
            slot->mPartyGaugeState = CMenuBattlePlayerStateSlot::STATE_MAX_OFF;
        }
        break;
    default:
        break;
    }
    if (changed2 != 0) {
        slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_PARTY_GAUGE;
    }

    if (slot->mQueue.mLayout != NULL) {
        switch (slot->mQueue.mFlag) {
        case 1:
            if (advanceAnimTransform(slot->mQueue.mAnimIn, 1.0f) != 0) {
                slot->mQueue.mFlag = 2;
                slot->mQueue.mAnimIn->SetFrame(0.0f);
            }
            break;
        case 2:
            slot->mQueue.draw();
            break;
        }
        slot->mQueue.mLayout->Animate(0);
    }

    // The party gauge has come to its last step: the slot goes on.
    if (slot->mQueue.mFlag == 0 && slot->mDirtyFlag == 0 && mFullHpSoundPlayed != 0 &&
        slot->mPartyGaugeState == CMenuBattlePlayerStateSlot::STATE_MAX_OFF) {
        nw4r::lyt::Pane* fp = slot->mFlashLayout->GetRootPane();
        fp->SetVisible(false);
        slot->mMainLayout->SetAnimationEnable(slot->mMainAnim,
            true);
        slot->mState = CMenuBattlePlayerStateSlot::STATE_CLOSING;
    }
}
