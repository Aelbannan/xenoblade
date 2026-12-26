
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CColorS10.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/MenuUtil.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include <stdio.h>
#include "decomp.h"
#include "kyoshin/cf/CfGameFlag.hpp"
#include <nw4r/math.h>
#include <revolution/GX.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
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
        mIdle = true;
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
        mIdle = true;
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
    mIdle = false;
}

void CPcSelectCursor01::close() {
    if (mState != PC_CURSOR_OPEN) {
        return;
    }
    mState = PC_CURSOR_CLOSING;
    mIdle = false;
    mLayout->SetAnimationEnable(mAnimOn, false);
    mLayout->SetAnimationEnable(mAnimLoop, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
}

void CPcSelectCursor01::decide() {
    if (mState != PC_CURSOR_OPEN) {
        return;
    }
    mState = PC_CURSOR_DECIDED;
    mIdle = false;
    mLayout->SetAnimationEnable(mAnimLoop, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimOn, true);
}

bool CPcSelectCursor01::isIdle() {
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
    mIdle = true;
}
// Load the layout for the rewards; `index` is the party row it belongs to.
void CMenuBattleRewardQueue::build(u8 index) {
    buildLayout(&mLayout, mAccessor, "mf71_battle17_exp01.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mAccessor, "mf71_battle17_exp01_in.brlan");
    ApplyFontToTxtPanes(mLayout->GetRootPane(), CUICfManager::getBattleFont02());
    mLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mLayout->Animate(0);

    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_all", true);
    if (pane != nullptr) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y -= 86.0f * index;
        pane->SetTranslate(pos);
    }
}

// Puts a reward behind the waiting ones.
void CMenuBattleRewardQueue::enqueue(u32 exp, u32 ap, u32 pp) {
    CMenuBattleReward waiting[0x20];
    u8 count = 0;
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleReward& s = mSlots[i];
        if (s.mExp != 0 || s.mAp != 0 || s.mPp != 0) {
            waiting[count] = s;
            s.mExp = 0;
            s.mAp = 0;
            s.mPp = 0;
            count++;
        }
    }
    if (count < 0x20) {
        for (u8 j = 0; j < count; j++) {
            mSlots[j] = waiting[j];
        }
        mSlots[count].mExp = exp;
        mSlots[count].mAp = ap;
        mSlots[count].mPp = pp;
        if (mState == STATE_EMPTY) {
            mState = STATE_WAITING;
        }
    }
}
// Shows the first waiting reward.
void CMenuBattleRewardQueue::showNext() {
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleReward& s = mSlots[i];
        if (s.mExp == 0 && s.mAp == 0 && s.mPp == 0) {
            continue;
        }
        mState = STATE_SHOWN;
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
    mState = STATE_EMPTY;
}

CMenuBattlePlayerState::CMenuBattlePlayerState(CScn* scn)
    : mScn(scn), mIdleTimer(0.0f), mHideAll(0), mSkipRender(0) {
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

            buildLayout(&slot.mBaseLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle60_pcinfo_base.brlyt");

            bindLayoutAnimTransform(slot.mBaseLayout, &slot.mBaseAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle60_pcinfo_base_in.brlan");

            slot.mBaseLayout->SetAnimationEnable(slot.mBaseAnim, true);
            slot.mBaseAnim->SetFrame(0.0f);
            slot.mBaseLayout->Animate(0);

            buildLayout(&slot.mCautionLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle61_pcinfo_caution.brlyt");

            bindLayoutAnimTransform(slot.mCautionLayout, &slot.mCautionInAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle61_pcinfo_caution_in.brlan");
            bindLayoutAnimTransform(slot.mCautionLayout, &slot.mCautionUnder50Anim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle61_pcinfo_caution_under50.brlan");
            bindLayoutAnimTransform(slot.mCautionLayout, &slot.mCautionUnder20Anim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle61_pcinfo_caution_under20.brlan");

            slot.mCautionLayout->SetAnimationEnable(slot.mCautionUnder50Anim, false);
            slot.mCautionLayout->SetAnimationEnable(slot.mCautionUnder20Anim, false);
            slot.mCautionLayout->SetAnimationEnable(slot.mCautionInAnim, true);
            slot.mCautionInAnim->SetFrame(0.0f);
            slot.mCautionLayout->Animate(0);

            buildLayout(&slot.mMainLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle62_pcinfo_info.brlyt");

            bindLayoutAnimTransform(slot.mMainLayout, &slot.mMainAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle62_pcinfo_info_in.brlan");

            ApplyFontToTxtPanes(slot.mMainLayout->GetRootPane(), CUICfManager::getBattleFont02());
            setLayoutTextBoxFont(slot.mMainLayout, "txt_lv00", CUICfManager::getBattleFont03());
            setLayoutTextBoxFont(slot.mMainLayout, "txt_lv01", CUICfManager::getBattleFont03());

            sBpsPaneColorWhite = PaneGetTevColorByName(slot.mMainLayout, "txt_hp", 1);
            sBpsPaneColorGold.a = sBpsPaneColorWhite.a;
            sBpsPaneColorGray.a = sBpsPaneColorWhite.a;

            slot.mMainLayout->SetAnimationEnable(slot.mMainAnim, true);
            slot.mMainAnim->SetFrame(0.0f);
            slot.mMainLayout->Animate(0);

            {
                nw4r::lyt::Pane* rp = slot.mMainLayout->GetRootPane();
                slot.mLevelPane = rp->FindPaneByName("txt_lv00", true);
                slot.mLevelLabelPane = rp->FindPaneByName("txt_lv01", true);
                slot.mHpPane = rp->FindPaneByName("txt_hp", true);
                slot.mMaxHpPane = rp->FindPaneByName("txt_hp01", true);
                slot.mSkillGaugePane = rp->FindPaneByName("pic_gage_skl", true);
                slot.mExpGaugePane = rp->FindPaneByName("pic_gage_exp", true);
                slot.mFallenFacePane0 = rp->FindPaneByName("pic_face_d00", true);
                slot.mFallenFacePane1 = rp->FindPaneByName("pic_face_d01", true);
                slot.mFacePane0 = rp->FindPaneByName("pic_face_00", true);
                slot.mFacePane1 = rp->FindPaneByName("pic_face_01", true);
                slot.mDebuffIconPane = rp->FindPaneByName("pic_status_b", true);
                slot.mBuffIconPane = rp->FindPaneByName("pic_status_g", true);
            }

            slot.mDrawFlags = CMenuBattlePlayerStateSlot::DRAW_LEVEL_CHANGED | CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED |
                CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED;

            buildLayout(&slot.mTensionLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle63_pcinfo_tension.brlyt");

            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle63_pcinfo_tension_in.brlan");

            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnim, true);
            slot.mTensionAnim->SetFrame(0.0f);
            slot.mTensionLayout->Animate(0);

            buildLayout(&slot.mTensionMaxLayout, CUICfManager::getArcResourceAccessor(), "mf71_battle64_pcinfo_max.brlyt");

            bindLayoutAnimTransform(slot.mTensionMaxLayout, &slot.mTensionMaxHighInAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_h_in.brlan");
            bindLayoutAnimTransform(slot.mTensionMaxLayout, &slot.mTensionMaxHighLoopAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_h_roop.brlan");
            bindLayoutAnimTransform(slot.mTensionMaxLayout, &slot.mTensionMaxHighOutAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_h_out.brlan");
            bindLayoutAnimTransform(slot.mTensionMaxLayout, &slot.mTensionMaxLowInAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_l_in.brlan");
            bindLayoutAnimTransform(slot.mTensionMaxLayout, &slot.mTensionMaxLowLoopAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_l_roop.brlan");
            bindLayoutAnimTransform(slot.mTensionMaxLayout, &slot.mTensionMaxLowOutAnim, CUICfManager::getArcResourceAccessor(),
                "mf71_battle64_pcinfo_max_l_out.brlan");

            slot.mTensionMaxLayout->UnbindAllAnimation();
            slot.mTensionMaxLayout->BindAnimation(slot.mTensionMaxHighInAnim);
            slot.mTensionMaxLayout->SetAnimationEnable(slot.mTensionMaxHighInAnim, true);
            slot.mTensionMaxLayout->Animate(0);
            slot.mTensionMaxLayout->UnbindAllAnimation();

            // Drop each layout by the row height.
            nw4r::math::VEC3 pos = slot.mBaseLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mBaseLayout->GetRootPane()->SetTranslate(pos);
            pos = slot.mCautionLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mCautionLayout->GetRootPane()->SetTranslate(pos);
            pos = slot.mMainLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mMainLayout->GetRootPane()->SetTranslate(pos);
            pos = slot.mTensionLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mTensionLayout->GetRootPane()->SetTranslate(pos);
            pos = slot.mTensionMaxLayout->GetRootPane()->GetTranslate();
            pos.y -= 86.0f * i;
            slot.mTensionMaxLayout->GetRootPane()->SetTranslate(pos);

            slot.mRewards = CMenuBattleRewardQueue(CUICfManager::getArcResourceAccessor());

            slot.mRewards.build(i);

        }

        mCursor = CPcSelectCursor01();

        mCursor.mAccessor = CUICfManager::getArcResourceAccessor();
        mCursor.build();

        cf::CfObjectActor* actors[3] = {nullptr, nullptr, nullptr};
        cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
        for (u8 i = 0; i < 3; i++) {
            actors[i] = findPcByDataId(party->ids.battle[i]);
        }

        {
            for (u8 i = 0; i < 3; i++) {
                cf::CfObjectActor* actor =
                    actors[i];
                if (actor == nullptr) {
                    continue;
                }
                CMenuBattlePlayerStateSlot& slot = mSlots[i];

                slot.mExp = static_cast<f32>(actor->getExp());
                slot.mLevelExp =
                    static_cast<f32>(actor->getLevelExp());
                if (1.0f == slot.mLevelExp) {
                    slot.mExp = 0.0f;
                }
                if (slot.mPrevExp < 0.0f) {
                    slot.mPrevExp = slot.mExp;
                }
                slot.mPrevAp = slot.mAp = actor->getAp();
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

        if (slot.mBaseLayout != nullptr) {
            delete slot.mBaseLayout;
            slot.mBaseLayout = nullptr;
        }
        if (slot.mCautionLayout != nullptr) {
            delete slot.mCautionLayout;
            slot.mCautionLayout = nullptr;
        }
        if (slot.mMainLayout != nullptr) {
            delete slot.mMainLayout;
            slot.mMainLayout = nullptr;
        }
        if (slot.mTensionLayout != nullptr) {
            delete slot.mTensionLayout;
            slot.mTensionLayout = nullptr;
        }
        if (slot.mTensionMaxLayout != nullptr) {
            delete slot.mTensionMaxLayout;
            slot.mTensionMaxLayout = nullptr;
        }
        if (slot.mRewards.mLayout != nullptr) {
            delete slot.mRewards.mLayout;
            slot.mRewards.mLayout = nullptr;
        }
    }

    if (mCursor.mLayout != nullptr) {
        delete mCursor.mLayout;
        mCursor.mLayout = nullptr;
    }

    mCursor.mMemRegion.deleteRegion();
    mMemRegion.deleteRegion();
    spBpsState = nullptr;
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
        u32 idleCount = 0;
        u32 memberCount = 0;
        cf::CfObjectActor* actors[3];
        actors[0] = nullptr;
        actors[1] = nullptr;
        actors[2] = nullptr;

        cf::CtrlObjectParamSlots* party = cf::CtrlObjectParamWork::getSlots();
        for (u8 i = 0; i < 3; i++) {
            actors[i] = findPcByDataId(party->ids.battle[i]);
            if (actors[i] != nullptr) {
                memberCount += 1;
            }
        }

        for (u8 i = 0; i < 3; i++) {
            cf::CfObjectActor* actor = actors[i];
            if (actor == nullptr) {
                continue;
            }

            CMenuBattlePlayerStateSlot* slot = &mSlots[i];
            updateStatusIcons(actor, slot);

            u32 hp = static_cast<u32>(actor->getHp());
            u32 maxHp = static_cast<u32>(actor->getMaxHp());

            f32 hpRatio = 0.0f;
            if (hp != 0 && maxHp != 0) {
                hpRatio =
                    100.0f * (static_cast<f32>(hp) / static_cast<f32>(maxHp));
            }

            slot->mCharaId = static_cast<u8>(actor->mDataIndex);
            slot->mSkillTable = actor->getSkillTable();

            {
                u32 level = actor->getLevel();
                if (slot->mLevel != level) {
                    slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_LEVEL_CHANGED;
                }
            }
            slot->mLevel = actor->getLevel();

            if (slot->mHp != hp || slot->mMaxHp != maxHp) {
                slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED;
            }
            slot->mHp = hp;
            slot->mMaxHp = maxHp;
            slot->mAp = actor->getAp();
            slot->mHpRatio = hpRatio;

            if (1.0f == static_cast<f32>(actor->getLevelExp())) {
                if (slot->mLevelExp != static_cast<f32>(actor->getLevelExp())) {
                    slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED;
                }
                slot->mExp = 0.0f;
                slot->mLevelExp = 1.0f;
            } else {
                if (slot->mExp != static_cast<f32>(actor->getExp()) ||
                    slot->mLevelExp != static_cast<f32>(actor->getLevelExp())) {
                    slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED;
                }
                slot->mExp = static_cast<f32>(actor->getExp());
                slot->mLevelExp = static_cast<f32>(actor->getLevelExp());
            }

            if (slot->mPrevExp < 0.0f) {
                slot->mPrevExp = slot->mExp;
            }

            {
                CTensionGauge* gauge = actor->getTensionGauge();
                slot->mTensionLevel = gauge->mLevel;
                slot->mTensionValue = gauge->mValue;
            }

            {
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                u32 inBattle = bm->mActors.size() != 0;
                slot->mKeepShown = static_cast<u8>(inBattle);
                if (inBattle == 0) {
                    cf::CfObjectMove* player =
                        cf::CfGameManager::getPlayer(0);
                    if (player != nullptr) {
                        int id = player->getTargetId();
                        if (id != 0) {
                            cf::CfObject* target = findObjectById(id);
                            if (target != nullptr) {
                                if (target->mKindFlags & cf::CfObject::KIND_ENE) {
                                    slot->mKeepShown = 1;
                                }
                            }
                        }
                    }
                }
            }

            if (slot->mPrevAp != slot->mAp) {
                slot->mPrevAp = slot->mAp;
                slot->mKeepShown = 1;
            }
            if (slot->mPrevExp != slot->mExp) {
                slot->mPrevExp = slot->mExp;
                slot->mKeepShown = 1;
            }
            if (slot->mHp != slot->mMaxHp) {
                slot->mKeepShown = 1;
            }

            if (slot->mKeepShown == 0) {
                if (slot->mHp == slot->mMaxHp) {
                    idleCount += 1;
                }
            }

            switch (slot->mState) {
            case CMenuBattlePlayerStateSlot::STATE_CLOSED:
                openSlot(slot, i);
                break;
            case CMenuBattlePlayerStateSlot::STATE_OPENING: {
                u32 a = advanceAnimTransform(slot->mBaseAnim, 1.0f);
                u32 b = advanceAnimTransform(slot->mMainAnim, 1.0f);
                slot->mDrawFlags = (slot->mDrawFlags & ~(CMenuBattlePlayerStateSlot::DRAW_CAUTION |
                    CMenuBattlePlayerStateSlot::DRAW_TENSION_MAX)) |
                    CMenuBattlePlayerStateSlot::DRAW_BASE | CMenuBattlePlayerStateSlot::DRAW_MAIN;
                if (a != 0 && b != 0) {
                    slot->mState = CMenuBattlePlayerStateSlot::STATE_OPEN;
                }
                break;
            }
            case CMenuBattlePlayerStateSlot::STATE_OPEN:
                updateSlot(slot);
                break;
            case CMenuBattlePlayerStateSlot::STATE_CLOSING: {
                u32 a = AnimRewindFrame(slot->mBaseAnim,
                                      1.0f);
                u32 b = AnimRewindFrame(slot->mMainAnim,
                                      1.0f);
                slot->mDrawFlags = (slot->mDrawFlags | CMenuBattlePlayerStateSlot::DRAW_BASE | CMenuBattlePlayerStateSlot::DRAW_MAIN) &
                    ~(CMenuBattlePlayerStateSlot::DRAW_CAUTION | CMenuBattlePlayerStateSlot::DRAW_TENSION_MAX |
                        CMenuBattlePlayerStateSlot::DRAW_TENSION);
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

            if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_BASE) {
                slot->mBaseLayout->Animate(0);
            }
            if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_CAUTION) {
                slot->mCautionLayout->Animate(0);
            }
            if (slot->mDrawFlags & (CMenuBattlePlayerStateSlot::DRAW_MAIN | CMenuBattlePlayerStateSlot::DRAW_STATUS_ICONS)) {
                slot->mMainLayout->Animate(0);
            }
            if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_TENSION) {
                slot->mTensionLayout->Animate(0);
            }
            if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_TENSION_MAX) {
                slot->mTensionMaxLayout->Animate(0);
            }
        }

        mCursor.update();

        // The gauges go when nobody has needed them for a while.
        if (static_cast<int>(idleCount) == static_cast<int>(memberCount)) {
            mIdleTimer += 1.0f;
            if (mIdleTimer >= 360.0f) {
                if (mHideAll == 0) {
                    playUISound(0x9a);
                }
                mHideAll = 1;
            }
        } else {
            mIdleTimer = 0.0f;
            mHideAll = 0;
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

            drawLayout(slot.mBaseLayout, &drawInfo, 0, (slot.mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_BASE) != 0);

            if (slot.mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_CAUTION) {
                drawLayout(slot.mCautionLayout, &drawInfo, 0, 1);
            }
            if (slot.mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_TENSION_MAX) {
                drawLayout(slot.mTensionMaxLayout, &drawInfo, 0, 1);
            }
            drawLayout(slot.mMainLayout, &drawInfo, 0, (slot.mDrawFlags & (CMenuBattlePlayerStateSlot::DRAW_MAIN |
                CMenuBattlePlayerStateSlot::DRAW_STATUS_ICONS)) != 0);
            if (slot.mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_TENSION) {
                drawLayout(slot.mTensionLayout, &drawInfo, 0, 1);
            }

            if (slot.mRewards.mLayout != nullptr && slot.mRewards.mState != CMenuBattleRewardQueue::STATE_EMPTY) {
                drawLayout(slot.mRewards.mLayout, &drawInfo, 0, 1);
            }
        }

        if (mCursor.mState != PC_CURSOR_CLOSED) {
            drawLayout(mCursor.mLayout, &drawInfo, 0, 1);
        }
    }
}

CMenuBattlePlayerState* CMenuBattlePlayerState::create(CProcess* parent, CScn* scn) {
    if (spBpsState != nullptr) {
        return nullptr;
    }
    CMenuBattlePlayerState* obj =
        new (CWorkThreadSystem::getWorkMem()) CMenuBattlePlayerState(scn);
    spBpsState = obj;
    obj->Regist(parent, false);
    return spBpsState;
}

CMenuBattlePlayerState* CMenuBattlePlayerState::getInstance() { return spBpsState; }
// Queues a reward for a party member.
void CMenuBattlePlayerState::queueReward(int id, u32 exp, u32 ap, u32 pp) {
    CMenuBattlePlayerState* state = spBpsState;
    if (state == nullptr) {
        return;
    }
    cf::CfObject* handle = findObjectById(id);
    if (handle == nullptr) {
        return;
    }
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) {
        return;
    }
    u8 pcId = handle->mDataIndex & 0xFF;
    cf::CtrlObjectParamPartyIds party = cf::CtrlObjectParamWork::getSlots()->ids;

    for (u8 i = 0; i < 3; i++) {
        if (pcId == party.battle[i]) {
            state->mSlots[i].mRewards.enqueue(exp, ap, pp);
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
        SetLayoutSelfText(slot->mLevelPane, buf, nullptr);
        SetLayoutSelfText(slot->mLevelLabelPane, BdatGetStrByTableKey("MNU_party", "name", 2), nullptr);
    }
}

// Redraw the HP numbers when they changed: gold at full HP, gray when dead.
void CMenuBattlePlayerState::refreshHpText(CMenuBattlePlayerStateSlot* slot) {
    if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED) {
        slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED;
        LayoutSetTextBoxInt(slot->mHpPane, slot->mHp);
        LayoutSetTextBoxInt(slot->mMaxHpPane, slot->mMaxHp);
        if (slot->mHp == slot->mMaxHp) {
            PaneSetTevColor(slot->mHpPane, &sBpsPaneColorGold, 1);
        } else if (slot->mHp == 0) {
            PaneSetTevColor(slot->mHpPane, &sBpsPaneColorGray, 1);
        } else {
            PaneSetTevColor(slot->mHpPane, &sBpsPaneColorWhite, 1);
        }
    }
}

// The gauge of the chosen passive skill row: its points against the cost of the next skill.
void CMenuBattlePlayerState::updateSkillGauge(CMenuBattlePlayerStateSlot* slot) {
    u32 cost = 0;
    u8 row = slot->mSkillTable->mActiveSlot;
    for (u8 i = 1; i < 6; i++) {
        if (slot->mSkillTable->slots[row].entries[i].word == 0) {
            if (slot->mCharaId <= 8) {
                u8 id = row * 5 + i + (slot->mCharaId - 1) * 25;
                cost = static_cast<u8>(BdatGetU8ByTableKey("BTL_PSVskill", "point_PP", id));
                cost *= 100;
            }
            break;
        }
    }

    f32 points = slot->mSkillTable->mRowSp[row];
    f32 needed = cost;
    bool valid = points && needed;
    f32 ratio = valid ? points / needed : 0.0f;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    if (slot->mCharaId > 8) {
        ratio = 0.0f;
    }

    nw4r::lyt::Pane* pane = slot->mSkillGaugePane;
    if (pane != nullptr) {
        nw4r::lyt::Size size;
        size.width = 82.0f * ratio;
        size.height = pane->GetSize().height;
        pane->SetSize(size);
    }
}

// Gauge of the experience: five steps of 0.2, each starting at its own width and 14 wide.
void CMenuBattlePlayerState::updateExpGauge(CMenuBattlePlayerStateSlot* slot) {
    f32 ratio = slot->mExp / slot->mLevelExp;
    nw4r::lyt::Pane* pane = slot->mExpGaugePane;
    if (pane != nullptr) {
        f32 widths[5] = {0.0f, 17.0f, 34.0f, 51.0f, 68.0f};
        int step = 0.5f * (10.0f * ratio);
        slot->mExpGaugeStep = step;
        nw4r::lyt::Size size;
        size.width = 14.0f * ((ratio - 0.2f * step) / 0.2f) + widths[step];
        size.height = pane->GetSize().height;
        pane->SetSize(size);
    }
}

// The face of a party member for its tension.
void CMenuBattlePlayerState::selectFace(CMenuBattlePlayerStateSlot* slot, s32 tension) {
    TPLPalette* (*table)[3] = UIBattleGetFaceTextures();
    if (table != nullptr) {
        TPLPalette* sel = nullptr;
        switch (tension) {
        case BPS_TENSION_LOWEST:
        case BPS_TENSION_LOW:
            sel = table[slot->mSlotIndex][2];
            break;
        case BPS_TENSION_NORMAL:
            sel = table[slot->mSlotIndex][0];
            break;
        case BPS_TENSION_HIGH:
        case BPS_TENSION_HIGHEST:
            sel = table[slot->mSlotIndex][1];
            break;
        }
        if (sel != nullptr) {
            PaneSetTexPalette(slot->mFallenFacePane0, sel);
            PaneSetTexPalette(slot->mFallenFacePane1, sel);
            PaneSetTexPalette(slot->mFacePane0, sel);
            PaneSetTexPalette(slot->mFacePane1, sel);
        } else {
            CUIBattleManager::releaseAll();
        }
    }
}

// The debuff icon and the buff icon change once a second, through all that the actor has.
void CMenuBattlePlayerState::updateStatusIcons(cf::CfObjectActor* actor, CMenuBattlePlayerStateSlot* slot) {
    slot->mStatusIconTimer += 1.0f;
    slot->mDrawFlags = slot->mDrawFlags & ~CMenuBattlePlayerStateSlot::DRAW_STATUS_ICONS;
    if (slot->mStatusIconTimer > 60.0f) {
        slot->mDrawFlags = slot->mDrawFlags | CMenuBattlePlayerStateSlot::DRAW_STATUS_ICONS;
        slot->mStatusIconTimer = 0.0f;

        // The next debuff with an icon.
        nw4r::lyt::Pane* iconPane = slot->mDebuffIconPane;
        iconPane->SetVisible(false);

        u32 debuffCursor = (slot->mLastDebuffIconCursor + 1) & 0xFF;
        while (true) {
            if ((debuffCursor & 0xFF) >= 0x20) {
                debuffCursor = 0;
            }
            cf::CBattleStateEntry* entry =
                actor->getDebuffEntry(
                    static_cast<int>(debuffCursor & 0xFF));
            if (entry->mFlags != cf::CBattleStateEntry::FLAG_SILENT && entry->mId != 0 && entry->mId != cf::BATTLE_STATUS_FAINT &&
                entry->mId != cf::BATTLE_STATUS_DOWN && entry->mId != cf::BATTLE_STATUS_BREAK) {
                u16 iconNo = static_cast<u16>(
                    BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", entry->mId));
                if (iconNo != 0) {
                    char* texName = MakeTplNameSysFile(iconNo);
                    TPLPalette* tex = static_cast<TPLPalette*>(
                CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
                    if (tex != nullptr) {
                        iconPane->SetVisible(true);
                        PaneSetTexPalette(iconPane, tex);
                        slot->mLastDebuffIconCursor = static_cast<u32>(static_cast<u8>(debuffCursor));
                        break;
                    }
                }
            }
            if (static_cast<int>(static_cast<u8>(debuffCursor)) ==
                static_cast<int>(slot->mLastDebuffIconCursor)) {
                break;
            }
            debuffCursor += 1;
        }

        // The next buff with an icon; the status in mHeldStatusId counts as the last one.
        iconPane = slot->mBuffIconPane;
        iconPane->SetVisible(false);

        u16 ids[33];
        for (u8 j = 0; j < 32; j++) {
            cf::CBattleStateEntry* entry =
                actor->getBuffEntry(j);
            ids[j] = (entry->mFlags == cf::CBattleStateEntry::FLAG_SILENT) ? 0 : entry->mId;
        }
        ids[32] = actor->mHeldStatusId;

        u32 buffCursor = (slot->mLastBuffIconCursor + 1) & 0xFF;
        while (true) {
            if ((buffCursor & 0xFF) >= 0x21) {
                buffCursor = 0;
            }
            u16 buffId = ids[buffCursor & 0xFF];
            if (buffId != 0) {
                if (static_cast<u8>(buffCursor) == 0x20) {
                    // The held status has an icon of its own.
                    char* texName = MakeTplNameSysFile(0x13D);
                    TPLPalette* tex = static_cast<TPLPalette*>(
                CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
                    if (tex != nullptr) {
                        iconPane->SetVisible(true);
                        PaneSetTexPalette(iconPane, tex);
                        slot->mLastBuffIconCursor =
                                static_cast<u32>(static_cast<u8>(buffCursor));
                        return;
                    }
                } else {
                    u16 iconNo = static_cast<u16>(
                        BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", buffId));
                    if (iconNo != 0) {
                        char* texName = MakeTplNameSysFile(iconNo);
                        TPLPalette* tex = static_cast<TPLPalette*>(
                CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
                        if (tex != nullptr) {
                            iconPane->SetVisible(true);
                            PaneSetTexPalette(iconPane, tex);
                            slot->mLastBuffIconCursor =
                                static_cast<u32>(static_cast<u8>(buffCursor));
                            return;
                        }
                    }
                }
            }
            if (static_cast<int>(static_cast<u8>(buffCursor)) ==
                static_cast<int>(slot->mLastBuffIconCursor)) {
                break;
            }
            buffCursor += 1;
        }
    }
}
// Fills in the gauges of a party member before they appear.
void CMenuBattlePlayerState::openSlot(CMenuBattlePlayerStateSlot* slot, u32 index) {
    slot->mDrawFlags &= ~(CMenuBattlePlayerStateSlot::DRAW_BASE | CMenuBattlePlayerStateSlot::DRAW_MAIN |
        CMenuBattlePlayerStateSlot::DRAW_CAUTION | CMenuBattlePlayerStateSlot::DRAW_TENSION_MAX | CMenuBattlePlayerStateSlot::DRAW_TENSION);
    if (slot->mKeepShown == 0 && slot->mRewards.mState == CMenuBattleRewardQueue::STATE_EMPTY) {
        return;
    }

    slot->mDrawFlags = CMenuBattlePlayerStateSlot::DRAW_LEVEL_CHANGED | CMenuBattlePlayerStateSlot::DRAW_HP_CHANGED |
        CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED |
        CMenuBattlePlayerStateSlot::DRAW_BASE | CMenuBattlePlayerStateSlot::DRAW_MAIN;
    refreshLevelText(slot);
    refreshHpText(slot);
    updateSkillGauge(slot);

    if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED) {
        slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED;
        updateExpGauge(slot);
    }

    slot->mPrevTensionLevel = slot->mTensionLevel;
    slot->mPrevTensionValue = slot->mTensionValue;
    selectFace(slot, slot->mTensionLevel);

    // Without HP the member has the other faces and no warning.
    if (slot->mHpRatio == 0.0f) {
        slot->mFallenFacePane0->SetVisible(true);
        slot->mFallenFacePane1->SetVisible(true);
        slot->mFacePane0->SetVisible(false);
        slot->mFacePane1->SetVisible(false);
        slot->mCautionLayout->GetRootPane()->SetVisible(false);
    } else {
        slot->mFallenFacePane0->SetVisible(false);
        slot->mFallenFacePane1->SetVisible(false);
        slot->mFacePane0->SetVisible(true);
        slot->mFacePane1->SetVisible(true);
        slot->mCautionLayout->GetRootPane()->SetVisible(true);
    }

    slot->mTensionMaxLayout->UnbindAllAnimation();
    slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_OFF;
    slot->mTensionAnim->SetFrame(0.0f);
    slot->mTensionLayout->GetRootPane()->SetVisible(true);
    slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_TENSION_RUNS;
    slot->mCautionUnder20Anim->SetFrame(0.0f);
    slot->mCautionUnder50Anim->SetFrame(0.0f);
    slot->mCautionLayout->SetAnimationEnable(slot->mCautionUnder50Anim, false);
    slot->mCautionLayout->SetAnimationEnable(slot->mCautionUnder20Anim, false);
    slot->mCautionLayout->SetAnimationEnable(slot->mCautionInAnim, true);
    slot->mCautionInAnim->SetFrame(0.0f);
    slot->mCautionLayout->Animate(0);
    slot->unk248 = 4;
    slot->mExpGaugeStep = 0;
    slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF;
    slot->mMainLayout->SetAnimationEnable(slot->mMainAnim, true);
    slot->mState = CMenuBattlePlayerStateSlot::STATE_OPENING;
    if (index == 0) {
        playUISound(0x99);
    }
}
// Replace the animation for the highest or lowest tension and start it from the beginning.
inline void CMenuBattlePlayerStateSlot::switchTensionMaxAnim(nw4r::lyt::AnimTransform* anim) {
    nw4r::lyt::Layout* layout = mTensionMaxLayout;
    layout->Animate(0);
    layout->UnbindAllAnimation();
    layout->BindAnimation(anim);
    layout->SetAnimationEnable(anim, true);
    anim->SetFrame(0.0f);
    layout->Animate(0);
}

// The gauges of a party member while they are shown.
void CMenuBattlePlayerState::updateSlot(CMenuBattlePlayerStateSlot* slot) {
    slot->mDrawFlags &= ~(CMenuBattlePlayerStateSlot::DRAW_BASE | CMenuBattlePlayerStateSlot::DRAW_MAIN |
        CMenuBattlePlayerStateSlot::DRAW_CAUTION | CMenuBattlePlayerStateSlot::DRAW_TENSION_MAX | CMenuBattlePlayerStateSlot::DRAW_TENSION);
    refreshLevelText(slot);
    refreshHpText(slot);
    updateSkillGauge(slot);

    if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED) {
        slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_EXP_CHANGED;
        updateExpGauge(slot);
    }

    if (slot->mHpRatio <= 0.0f) {
        // No HP: show the faces of a fallen member.
        slot->mFallenFacePane0->SetVisible(true);
        slot->mFallenFacePane1->SetVisible(true);
        slot->mFacePane0->SetVisible(false);
        slot->mFacePane1->SetVisible(false);
        nw4r::lyt::Pane* cautionRoot = slot->mCautionLayout->GetRootPane();
        cautionRoot->SetVisible(false);

        if ((slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_HP_EMPTY) == 0) {
            slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_MAIN;
        }

        slot->mDrawFlags = slot->mDrawFlags | CMenuBattlePlayerStateSlot::DRAW_HP_EMPTY;
        if (slot->mCautionState != CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF) {
            // Rewind every animation of the warning, ending on the first one.
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionInAnim, false);
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionUnder50Anim, false);
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionUnder20Anim, true);
            slot->mCautionUnder20Anim->SetFrame(0.0f);
            slot->mCautionLayout->Animate(0);
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionUnder20Anim, false);
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionInAnim, false);
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionUnder50Anim, true);
            slot->mCautionUnder50Anim->SetFrame(0.0f);
            slot->mCautionLayout->Animate(0);
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionUnder50Anim, false);
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionUnder20Anim, false);
            slot->mCautionLayout->SetAnimationEnable(slot->mCautionInAnim, true);
            slot->mCautionInAnim->SetFrame(0.0f);
            slot->mCautionLayout->Animate(0);
            slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF;
        }
        slot->mTensionLevel = 0;
        slot->mTensionValue = 0;
    } else {
        slot->mDrawFlags &= ~CMenuBattlePlayerStateSlot::DRAW_HP_EMPTY;
        slot->mFallenFacePane0->SetVisible(false);
        slot->mFallenFacePane1->SetVisible(false);
        slot->mFacePane0->SetVisible(true);
        slot->mFacePane1->SetVisible(true);
        slot->mCautionLayout->GetRootPane()->SetVisible(true);
    }

    {
        if (slot->mPrevTensionLevel != slot->mTensionLevel || slot->mPrevTensionValue != slot->mTensionValue) {
            selectFace(slot, slot->mTensionLevel);

            if (slot->mWasVision == 0) {
                cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
                if (player != nullptr) {
                    getObjectActor(player);
                    if (cf::CBattleManager::getInstance()->mActors.size() != 0) {
                        s32 delta;
                        if (slot->mPrevTensionLevel != slot->mTensionLevel) {
                            delta = slot->mPrevTensionLevel - slot->mTensionLevel;
                        } else {
                            delta = slot->mPrevTensionValue - slot->mTensionValue;
                        }
                        // The mark for a rise or a fall, with its sound.
                        if (delta < 0) {
                            nw4r::lyt::Pane* fallIcon = slot->mTensionLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_l", true);
                            fallIcon->SetVisible(false);
                            nw4r::lyt::Pane* riseIcon = slot->mTensionLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_h", true);
                            riseIcon->SetVisible(true);
                            if (!CMenuZeal::getInstance()) {
                                playUISound(0x63);
                            }
                        } else if (delta > 0) {
                            nw4r::lyt::Pane* fallIcon = slot->mTensionLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_l", true);
                            fallIcon->SetVisible(true);
                            nw4r::lyt::Pane* riseIcon = slot->mTensionLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_h", true);
                            riseIcon->SetVisible(false);
                            if (!CMenuZeal::getInstance()) {
                                playUISound(0x64);
                            }
                        }
                        if (delta != 0) {
                            slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_TENSION_RUNS;
                        }
                    }
                }
            }
            slot->mPrevTensionLevel = slot->mTensionLevel;
            slot->mPrevTensionValue = slot->mTensionValue;
            slot->mWasVision = (gmGameFlags & GAME_FLAG_VISION_EVENT) != 0;
        }
    }

    if (slot->mDrawFlags & CMenuBattlePlayerStateSlot::DRAW_TENSION_RUNS) {
        slot->mDrawFlags = slot->mDrawFlags | CMenuBattlePlayerStateSlot::DRAW_TENSION;
        if (advanceAnimTransform(slot->mTensionAnim, 1.0f) != 0) {
            slot->mTensionAnim->SetFrame(0.0f);
            slot->mDrawFlags = slot->mDrawFlags & ~CMenuBattlePlayerStateSlot::DRAW_TENSION_RUNS;
        }
    }

    // Warning for low HP (mCautionState).
    u32 drawCaution = 0;
    switch (slot->mCautionState) {
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF:
        if (slot->mHpRatio <= 50.0f) {
            if (slot->mHpRatio > 0.0f) {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_IN;
                drawCaution = 1;
            }
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_IN:
        drawCaution = 1;
        if (advanceAnimTransform(slot->mCautionInAnim, 1.0f) != 0) {
            if (slot->mHpRatio <= 15.0f) {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER20;
            } else if (slot->mHpRatio <= 50.0f) {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER50;
            } else {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT;
            }
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER50:
        drawCaution = 1;
        if (advanceAnimTransform(slot->mCautionUnder50Anim, 1.0f) != 0) {
            if (slot->mHpRatio <= 15.0f) {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER20;
            } else if (slot->mHpRatio > 50.0f) {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT;
            }
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT:
        drawCaution = 1;
        if (AnimRewindFrame(slot->mCautionInAnim, 1.0f) != 0) {
            slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OFF;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER20:
        drawCaution = 1;
        if (advanceAnimTransform(slot->mCautionUnder20Anim, 1.0f) != 0) {
            if (slot->mHpRatio > 50.0f) {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT;
            } else if (slot->mHpRatio > 15.0f) {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_UNDER50;
            } else if (slot->mHpRatio <= 0.0f) {
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder50Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionUnder20Anim, false);
                slot->mCautionLayout->SetAnimationEnable(
                    slot->mCautionInAnim, true);
                slot->mCautionState = CMenuBattlePlayerStateSlot::STATE_CAUTION_OUT;
            }
        }
        break;
    default:
        break;
    }
    if (drawCaution != 0) {
        slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_CAUTION;
    }

    // Highest and lowest tension (mTensionMaxState).
    u32 drawTensionMax = 0;
    switch (slot->mTensionMaxState) {
    case CMenuBattlePlayerStateSlot::STATE_MAX_OFF:
        if (slot->mHpRatio > 0.0f) {
            if (slot->mTensionLevel == BPS_TENSION_HIGHEST) {
                drawTensionMax = 1;
                slot->switchTensionMaxAnim(slot->mTensionMaxHighInAnim);
                slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_H_IN;
            } else if (slot->mTensionLevel == BPS_TENSION_LOWEST) {
                drawTensionMax = 1;
                slot->switchTensionMaxAnim(slot->mTensionMaxLowInAnim);
                slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_L_IN;
            }
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_H_IN:
        drawTensionMax = 1;
        if (advanceAnimTransform(slot->mTensionMaxHighInAnim, 1.0f) != 0) {
            slot->switchTensionMaxAnim(slot->mTensionMaxHighLoopAnim);
            slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_H_LOOP;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_H_LOOP:
        drawTensionMax = 1;
        advanceAnimTransform(slot->mTensionMaxHighLoopAnim, 1.0f);
        if (slot->mTensionLevel != BPS_TENSION_HIGHEST || (slot->mKeepShown == 0 && mHideAll != 0) ||
            slot->mHpRatio <= 0.0f) {
            slot->switchTensionMaxAnim(slot->mTensionMaxHighOutAnim);
            slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_H_OUT;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_H_OUT:
        drawTensionMax = 1;
        if (advanceAnimTransform(slot->mTensionMaxHighOutAnim, 1.0f) != 0) {
            slot->mTensionMaxLayout->UnbindAllAnimation();
            slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_OFF;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_L_IN:
        drawTensionMax = 1;
        if (advanceAnimTransform(slot->mTensionMaxLowInAnim, 1.0f) != 0) {
            slot->switchTensionMaxAnim(slot->mTensionMaxLowLoopAnim);
            slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_L_LOOP;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_L_LOOP:
        drawTensionMax = 1;
        advanceAnimTransform(slot->mTensionMaxLowLoopAnim, 1.0f);
        if (slot->mTensionLevel != BPS_TENSION_LOWEST || (slot->mKeepShown == 0 && mHideAll != 0) ||
            slot->mHpRatio <= 0.0f) {
            slot->switchTensionMaxAnim(slot->mTensionMaxLowOutAnim);
            slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_L_OUT;
        }
        break;
    case CMenuBattlePlayerStateSlot::STATE_MAX_L_OUT:
        drawTensionMax = 1;
        if (advanceAnimTransform(slot->mTensionMaxLowOutAnim, 1.0f) != 0) {
            slot->mTensionMaxLayout->UnbindAllAnimation();
            slot->mTensionMaxState = CMenuBattlePlayerStateSlot::STATE_MAX_OFF;
        }
        break;
    default:
        break;
    }
    if (drawTensionMax != 0) {
        slot->mDrawFlags |= CMenuBattlePlayerStateSlot::DRAW_TENSION_MAX;
    }

    if (slot->mRewards.mLayout != nullptr) {
        switch (slot->mRewards.mState) {
        case CMenuBattleRewardQueue::STATE_SHOWN:
            if (advanceAnimTransform(slot->mRewards.mAnimIn, 1.0f) != 0) {
                slot->mRewards.mState = CMenuBattleRewardQueue::STATE_WAITING;
                slot->mRewards.mAnimIn->SetFrame(0.0f);
            }
            break;
        case CMenuBattleRewardQueue::STATE_WAITING:
            slot->mRewards.showNext();
            break;
        }
        slot->mRewards.mLayout->Animate(0);
    }

    // Nothing is left to show: the slot closes.
    if (slot->mRewards.mState == CMenuBattleRewardQueue::STATE_EMPTY && slot->mKeepShown == 0 && mHideAll != 0 &&
        slot->mTensionMaxState == CMenuBattlePlayerStateSlot::STATE_MAX_OFF) {
        nw4r::lyt::Pane* tensionRoot = slot->mTensionLayout->GetRootPane();
        tensionRoot->SetVisible(false);
        slot->mMainLayout->SetAnimationEnable(slot->mMainAnim,
            true);
        slot->mState = CMenuBattlePlayerStateSlot::STATE_CLOSING;
    }
}
