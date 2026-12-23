#define CTTASK_INLINE_DTOR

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

// isSceneLoading has a single canonical declaration in CfGameManager.hpp;
// code_80135FDC.hpp declares ml::epsilon as u32 (line 188);
// CfObjectMove.hpp (via the CBattleManager.hpp include above) declares it
// const float. This TU uses neither copy.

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
#include "kyoshin/cf/chain/CChainImports.hpp"  // TU imports formerly reached via the fat CBattleManager/chain headers
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"



// Same inline ctor as CMenuVision.cpp / CTitleAHelp.cpp (stores a, b, g, r).
inline CColorS10::CColorS10(s16 _r, s16 _g, s16 _b, s16 _a) {
    a = _a;
    b = _b;
    g = _g;
    r = _r;
}

CColorS10 sBpsPaneColorWhite(0xff, 0xff, 0xff, 0xff);
CColorS10 sBpsPaneColorGold(0xb9, 0x92, 0x5c, 0xff);
CColorS10 sBpsPaneColorGray(0x50, 0x50, 0x50, 0xff);
CMenuBattlePlayerState* spBpsState;








// ---------------------------------------------------------------------------
// Retail TU head (0x8010B170): the embedded selection cursor's virtual dtor
// and its free helpers, then the damage-number queue helpers, then the ctor.
// ---------------------------------------------------------------------------
CPcSelectCursor01::~CPcSelectCursor01() {}

// Load the cursor layout and its three animations into the cursor's own region.
void CPcSelectCursor01::build() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x2000, "CPcSelectCursor01", 0);
    Class_8045F858 regionGuard(&mMemRegion);
    mtl::MemManager::setMemInitFlag(false);

    buildLayout(&mLayout, mAccessor, "mf80_info00_target01_pc.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnim1, mAccessor, "mf80_info00_target01_pc_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnim2, mAccessor, "mf80_info00_target01_pc_on.brlan");
    bindLayoutAnimTransform(mLayout, &mAnim3, mAccessor, "mf80_info00_target01_pc_roop.brlan");

    mLayout->SetAnimationEnable(mAnim2, false);
    mLayout->SetAnimationEnable(mAnim3, false);
    mLayout->SetAnimationEnable(mAnim1, true);
    mLayout->Animate(0);
}

// The steps of update().
void CPcSelectCursor01::stepShow() {
    if (advanceAnimTransform(mAnim1, 1.0f) != 0) {
        mAnimDoneFlag = 1;
        mState = 2;
        mLayout->SetAnimationEnable(mAnim1, false);
        mLayout->SetAnimationEnable(mAnim2, false);
        mLayout->SetAnimationEnable(mAnim3, true);
        mAnim3->SetFrame(0.0f);
    }
}

void CPcSelectCursor01::stepLoop() {
    advanceAnimTransform(mAnim3, 1.0f);
}

void CPcSelectCursor01::stepHide() {
    if (AnimRewindFrame(mAnim1, 1.0f) != 0) {
        mAnimDoneFlag = 1;
        mState = 0;
    }
}

void CPcSelectCursor01::stepDecide() {
    if (advanceAnimTransform(mAnim2, 1.0f) != 0) {
        mAnim2->SetFrame(0.0f);
        mLayout->Animate(0);
        mLayout->SetAnimationEnable(mAnim2, false);
        mLayout->SetAnimationEnable(mAnim3, false);
        mLayout->SetAnimationEnable(mAnim1, true);
        mState = 3;
    }
}

// Put the cursor beside the selected row.
void CPcSelectCursor01::updatePosition() {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_crs_side", true);
    pane->SetTranslate(nw4r::math::VEC3(-178.0f, 110.0f - 86.0f * mSelectedRow, 0.0f));
}

void CPcSelectCursor01::update() {
    switch (mState) {
    case 1:
        stepShow();
        break;
    case 2:
        stepLoop();
        break;
    case 3:
        stepHide();
        break;
    case 4:
        stepDecide();
        break;
    }

    if (mState != 0) {
        updatePosition();
    }

    mLayout->Animate(0);
}

// Cursor first-activation: when the state word is clear, set it and clear
// the anim flag (retail bare BtlDmg_CursorActivate).
void CPcSelectCursor01::activate() {
    if (mState != 0) {
        return;
    }
    mState = 1;
    mAnimDoneFlag = 0;
}

// Cursor state machine: state 2 -> 3 (damage-up animation), enabling the
// third anim and disabling the first two.
void CPcSelectCursor01::toState3() {
    if (mState != 2) {
        return;
    }
    mState = 3;
    mAnimDoneFlag = 0;
    mLayout->SetAnimationEnable(mAnim2, false);
    mLayout->SetAnimationEnable(mAnim3, false);
    mLayout->SetAnimationEnable(mAnim1, true);
}

// Cursor state machine: state 2 -> 4, enabling the second anim and
// disabling the others.
void CPcSelectCursor01::toState4() {
    if (mState != 2) {
        return;
    }
    mState = 4;
    mAnimDoneFlag = 0;
    mLayout->SetAnimationEnable(mAnim3, false);
    mLayout->SetAnimationEnable(mAnim1, false);
    mLayout->SetAnimationEnable(mAnim2, true);
}

// Cursor anim-flag getter (retail bare BtlDmg_CursorGetFlag).
int CPcSelectCursor01::getFlag() {
    return mAnimDoneFlag;
}

// Row select: store the row, look up the cursor pane on the layout's root
// and place it at (-178, 110 - 86*row, 0).
void CPcSelectCursor01::setFlag(u8 value) {
    mSelectedRow = value;
    updatePosition();
}

void CPcSelectCursor01::reset() {
    mState = 0;
    mAnim1->SetFrame(0.0f);
    mLayout->Animate();
    mAnimDoneFlag = 1;
}
// Load the damage-number layout; `index` is the party row it belongs to.
void CMenuBattleDamageQueue::build(u8 index) {
    buildLayout(&mLayout, mAccessor, "mf71_battle17_exp01.brlyt");
    bindLayoutAnimTransform(mLayout, &field_08, mAccessor, "mf71_battle17_exp01_in.brlan");
    ApplyFontToTxtPanes(mLayout->GetRootPane(), CUICfManager_getPackedFont9C());
    mLayout->SetAnimationEnable(field_08, true);
    field_08->SetFrame(0.0f);
    mLayout->Animate(0);

    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_all", true);
    if (pane != NULL) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y -= 86.0f * index;
        pane->SetTranslate(pos);
    }
}

// Damage-number enqueue: compact the non-empty digit slots of the queue to
// the front (via a stack buffer), then append the new digit triple and mark
// the queue filled.
void CMenuBattleDamageQueue::enqueue(u32 v0, u32 v1, u32 v2) {
    CMenuBattleDamageSlot stack[0x20];
    u8 dst = 0;
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageSlot& s = mSlots[i];
        if (s.mVal0 != 0 || s.mVal1 != 0 || s.mVal2 != 0) {
            stack[dst] = s;
            s.mVal0 = 0;
            s.mVal1 = 0;
            s.mVal2 = 0;
            dst++;
        }
    }
    if (dst < 0x20) {
        for (u8 j = 0; j < dst; j++) {
            mSlots[j] = stack[j];
        }
        mSlots[dst].mVal0 = v0;
        mSlots[dst].mVal1 = v1;
        mSlots[dst].mVal2 = v2;
        if (mFlag == 0) {
            mFlag = 2;
        }
    }
}
// Draw one queued damage number: find the first non-empty digit slot, write
// its three digits into the layout panes, play the hit sound and clear it.
// If every slot is empty, mark the queue idle.
void CMenuBattleDamageQueue::draw() {
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageSlot& s = mSlots[i];
        if (s.mVal0 == 0 && s.mVal1 == 0 && s.mVal2 == 0) {
            continue;
        }
        mFlag = 1;
        setLayoutTextBoxNumber(mLayout, "txt_exp",
                                                s.mVal0);
        setLayoutTextBoxNumber(mLayout, "txt_ap",
                                                s.mVal1);
        setLayoutTextBoxNumber(mLayout, "txt_pp",
                                                s.mVal2);
        s.mVal0 = 0;
        s.mVal1 = 0;
        s.mVal2 = 0;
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
    mMemRegion.createRegion(UIBattleGetWordEC(), 0x10E00, "CMenuBattlePlayerState", 0);

    {
        Class_8045F858 regionGuard(&mMemRegion);

        for (u8 i = 0; i < 3; i++) {
            CMenuBattlePlayerStateSlot& slot = mSlots[i];

            buildLayout(&slot.mActivateLayout, CUICfManager_getArcResourceAccessor(), "mf71_battle60_pcinfo_base.brlyt");

            bindLayoutAnimTransform(slot.mActivateLayout, &slot.mActivateAnim, CUICfManager_getArcResourceAccessor(), "mf71_battle60_pcinfo_base_in.brlan");

            slot.mActivateLayout->SetAnimationEnable(slot.mActivateAnim, true);
            slot.mActivateAnim->SetFrame(0.0f);
            slot.mActivateLayout->Animate(0);

            buildLayout(&slot.mTensionLayout, CUICfManager_getArcResourceAccessor(), "mf71_battle61_pcinfo_caution.brlyt");

            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimHigh, CUICfManager_getArcResourceAccessor(), "mf71_battle61_pcinfo_caution_in.brlan");
            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimMid, CUICfManager_getArcResourceAccessor(), "mf71_battle61_pcinfo_caution_under50.brlan");
            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimLow, CUICfManager_getArcResourceAccessor(), "mf71_battle61_pcinfo_caution_under20.brlan");

            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimMid, false);
            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimLow, false);
            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimHigh, true);
            slot.mTensionAnimHigh->SetFrame(0.0f);
            slot.mTensionLayout->Animate(0);

            buildLayout(&slot.mMainLayout, CUICfManager_getArcResourceAccessor(), "mf71_battle62_pcinfo_info.brlyt");

            bindLayoutAnimTransform(slot.mMainLayout, &slot.mMainAnim, CUICfManager_getArcResourceAccessor(), "mf71_battle62_pcinfo_info_in.brlan");

            ApplyFontToTxtPanes(slot.mMainLayout->GetRootPane(), CUICfManager_getPackedFont9C());
            setLayoutTextBoxFont(slot.mMainLayout, "txt_lv00", CUICfManager_getPackedFontD8());
            setLayoutTextBoxFont(slot.mMainLayout, "txt_lv01", CUICfManager_getPackedFontD8());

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

            buildLayout(&slot.mFlashLayout, CUICfManager_getArcResourceAccessor(), "mf71_battle63_pcinfo_tension.brlyt");

            bindLayoutAnimTransform(slot.mFlashLayout, &slot.mFlashAnim, CUICfManager_getArcResourceAccessor(), "mf71_battle63_pcinfo_tension_in.brlan");

            slot.mFlashLayout->SetAnimationEnable(slot.mFlashAnim, true);
            slot.mFlashAnim->SetFrame(0.0f);
            slot.mFlashLayout->Animate(0);

            buildLayout(&slot.mPartyGaugeLayout, CUICfManager_getArcResourceAccessor(), "mf71_battle64_pcinfo_max.brlyt");

            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim0, CUICfManager_getArcResourceAccessor(), "mf71_battle64_pcinfo_max_h_in.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim1, CUICfManager_getArcResourceAccessor(), "mf71_battle64_pcinfo_max_h_roop.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim2, CUICfManager_getArcResourceAccessor(), "mf71_battle64_pcinfo_max_h_out.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim3, CUICfManager_getArcResourceAccessor(), "mf71_battle64_pcinfo_max_l_in.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim4, CUICfManager_getArcResourceAccessor(), "mf71_battle64_pcinfo_max_l_roop.brlan");
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim5, CUICfManager_getArcResourceAccessor(), "mf71_battle64_pcinfo_max_l_out.brlan");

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

            slot.mQueue = CMenuBattleDamageQueue(CUICfManager_getArcResourceAccessor());

            slot.mQueue.build(i);

        }

        mCursor = CPcSelectCursor01();

        mCursor.mAccessor = CUICfManager_getArcResourceAccessor();
        mCursor.build();

        cf::CfObjectActor* actors[3] = {NULL, NULL, NULL};
        cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
        for (u8 i = 0; i < 3; i++) {
            actors[i] = findObjB28ById(party->ids.arr1[i]);
        }

        {
            for (u8 i = 0; i < 3; i++) {
                cf::CfObjectActor* actor =
                    actors[i];
                if (actor == NULL) {
                    continue;
                }
                CMenuBattlePlayerStateSlot& slot = mSlots[i];

                slot.mTension = static_cast<f32>(actor->CActorParam_getSpentCurrency());
                slot.mTensionMax =
                    static_cast<f32>(static_cast<int>(actor->CActorParam_getLevelExp()));
                if (1.0f == slot.mTensionMax) {
                    slot.mTension = 0.0f;
                }
                if (slot.mDisplayedTension < 0.0f) {
                    slot.mDisplayedTension = slot.mTension;
                }
                slot.mPrevSecondCurrency = slot.mSecondCurrency = actor->CActorParam_getSecondCurrency();
                slot.mHp = static_cast<u32>(
                    actor->CActorParam_getHp());
                slot.mMaxHp = static_cast<u32>(
                    actor->CActorParam_getDamageScale());
            }
        }

        mScn->addRenderCB(static_cast<IScnRender*>(this), 0xA, 0);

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
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!IsMenuState621F0()) {
        return;
    }
    if (mSkipRender != 0) {
        return;
    }
    if (gmGameFlags & 0xAFE40000u) {
        return;
    }
    if (cf::CfGameManager::isSceneLoading()) {
        return;
    }

    {
        u32 fullHpCount = 0;
        u32 aliveCount = 0;
        cf::CfObjectActor* actors[3];
        actors[0] = NULL;
        actors[1] = NULL;
        actors[2] = NULL;

        cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
        for (u8 i = 0; i < 3; i++) {
            actors[i] = findObjB28ById(party->ids.arr1[i]);
            if (actors[i] != NULL) {
                aliveCount += 1;
            }
        }

        for (u8 i = 0; i < 3; i++) {
            cf::CfObjectActor* actor;
            CMenuBattlePlayerStateSlot* slot;
            u32 hp;
            u32 maxHp;
            f32 hpRatio;

            actor = actors[i];
            if (actor == NULL) {
                continue;
            }

            slot = &mSlots[i];
            this->BpsStateUpdateSlotArts(actor, slot);

            hp = static_cast<u32>(actor->CActorParam_getHp());
            maxHp = static_cast<u32>(actor->CActorParam_getDamageScale());

            hpRatio = 0.0f;
            if (hp != 0 && maxHp != 0) {
                hpRatio =
                    100.0f * (static_cast<f32>(hp) / static_cast<f32>(maxHp));
            }

            slot->mActorByteSnapshot = static_cast<u8>(actor->unk8C_3);
            slot->mActorStatusTable = actor->CActorParam_getStatusTable();

            {
                u32 statusId = actor->CActorParam_getActorLevel();
                if (slot->mLevel != statusId) {
                    slot->mDrawFlags |= 0x1;
                }
            }
            slot->mLevel = actor->CActorParam_getActorLevel();

            if (slot->mHp != hp || slot->mMaxHp != maxHp) {
                slot->mDrawFlags |= 0x2;
            }
            slot->mHp = hp;
            slot->mMaxHp = maxHp;
            slot->mSecondCurrency = actor->CActorParam_getSecondCurrency();
            slot->mHpRatio = hpRatio;

            {
                // Retail converts this getter as signed here (the pad
                // declared it int); hop through int to keep the flavor.
                f32 tB = static_cast<f32>(static_cast<int>(
                    actor->CActorParam_getLevelExp()));
                if (1.0f == tB) {
                    f32 tB2 = static_cast<f32>(static_cast<int>(
                        actor->CActorParam_getLevelExp()));
                    if (slot->mTensionMax != tB2) {
                        slot->mDrawFlags |= 0x4;
                    }
                    slot->mTension = 0.0f;
                    slot->mTensionMax = 1.0f;
                } else {
                    f32 tA = static_cast<f32>(actor->CActorParam_getSpentCurrency());
                    if (slot->mTension != tA ||
                        slot->mTensionMax != static_cast<f32>(static_cast<int>(
                                                  actor->CActorParam_getLevelExp()))) {
                        slot->mDrawFlags |= 0x4;
                    }
                    slot->mTension =
                        static_cast<f32>(actor->CActorParam_getSpentCurrency());
                    slot->mTensionMax = static_cast<f32>(static_cast<int>(
                        actor->CActorParam_getLevelExp()));
                }
            }

            if (slot->mDisplayedTension < 0.0f) {
                slot->mDisplayedTension = slot->mTension;
            }

            {
                CTensionGauge* gauge = actor->CActorParam_getTensionGauge();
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
                        int id = player->CObjectParam_getSelfObjectId();
                        if (id != 0) {
                            cf::CfObject* handle = findObjectById(id);
                            if (handle != NULL) {
                                u32 bits = handle->unk64;
                                if (bits & 4) {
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
            case 0:
                this->BpsStateActivateSlot(slot, i);
                break;
            case 1: {
                u32 a = advanceAnimTransform(slot->mActivateAnim, 1.0f);
                u32 b = advanceAnimTransform(slot->mMainAnim, 1.0f);
                slot->mDrawFlags = (slot->mDrawFlags & ~0x300u) | 0xC0u;
                if (a != 0 && b != 0) {
                    slot->mState = 2;
                }
                break;
            }
            case 2:
                this->BpsStateRefreshSlot(slot);
                break;
            case 3: {
                u32 a = AnimRewindFrame(slot->mActivateAnim,
                                      1.0f);
                u32 b = AnimRewindFrame(slot->mMainAnim,
                                      1.0f);
                slot->mDrawFlags = (slot->mDrawFlags | 0xC0u) & ~0x700u;
                if (a != 0 && b != 0) {
                    slot->mState = 0;
                }
                break;
            }
            default:
                break;
            }

            if (slot->mState == 0) {
                continue;
            }

            if (slot->mDrawFlags & 0x40) {
                slot->mActivateLayout->Animate(0);
            }
            if (slot->mDrawFlags & 0x100) {
                slot->mTensionLayout->Animate(0);
            }
            if (slot->mDrawFlags & 0x880) {
                slot->mMainLayout->Animate(0);
            }
            if (slot->mDrawFlags & 0x400) {
                slot->mFlashLayout->Animate(0);
            }
            if (slot->mDrawFlags & 0x200) {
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
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!IsMenuState621F0()) {
        return;
    }
    if (mSkipRender != 0) {
        return;
    }
    if (gmGameFlags & 0xAFE40000u) {
        return;
    }

    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);

        for (u8 i = 0; i < 3; i++) {
            CMenuBattlePlayerStateSlot& slot = mSlots[i];

            if (slot.mState == 0) {
                continue;
            }

            drawLayout(slot.mActivateLayout, &drawInfo, 0, (slot.mDrawFlags & 0x40) != 0);

            if (slot.mDrawFlags & 0x100) {
                drawLayout(slot.mTensionLayout, &drawInfo, 0, 1);
            }
            if (slot.mDrawFlags & 0x200) {
                drawLayout(slot.mPartyGaugeLayout, &drawInfo, 0, 1);
            }
            drawLayout(slot.mMainLayout, &drawInfo, 0, (slot.mDrawFlags & 0x880) != 0);
            if (slot.mDrawFlags & 0x400) {
                drawLayout(slot.mFlashLayout, &drawInfo, 0, 1);
            }

            if (slot.mQueue.mLayout != NULL && slot.mQueue.mFlag != 0) {
                drawLayout(slot.mQueue.mLayout, &drawInfo, 0, 1);
            }
        }

        if (mCursor.mState != 0) {
            drawLayout(mCursor.mLayout, &drawInfo, 0, 1);
        }
    }
}

CMenuBattlePlayerState* BpsStateSingletonToInt() { return spBpsState; }
void CMenuBattlePlayerState::setSkipRender() {
    mSkipRender = 1;
}
// ---------------------------------------------------------------------------
// Target us-8010d8a8: singleton factory. Allocates the player-state process
// from work memory, runs its constructor, stores the global pointer, and
// registers it as a child of `parent` (registration happens even when the
// allocation failed, matching retail). Returns NULL when already created.
// ---------------------------------------------------------------------------
CMenuBattlePlayerState* BpsStateCreateSingleton(CProcess* parent, CScn* scn) {
    if (spBpsState != NULL) {
        return NULL;
    }
    CMenuBattlePlayerState* obj =
        new (CWorkThreadSystem::getWorkMem()) CMenuBattlePlayerState(scn);
    spBpsState = obj;
    obj->Regist(parent, false);
    return spBpsState;
}
// ---------------------------------------------------------------------------
// Target us-8010d92c: routes a party-visual update for the acting actor.
// Resolves the actor's handle, requires bit 1 of its +0x64 flags, matches the
// id byte at handle+0x8C against the first three party-table words, and
// forwards to the per-slot updater at (state + i*0x270 + 0xE8).
// ---------------------------------------------------------------------------
extern "C" void BpsStateQueueDamage(int id, u32 a, u32 b, u32 c) {
    CMenuBattlePlayerState* state = spBpsState;
    if (state == NULL) {
        return;
    }
    cf::CfObject* handle = findObjectById(id);
    if (handle == NULL) {
        return;
    }
    if ((handle->unk64 & 2) == 0) {
        return;
    }
    u8 idxByte = handle->unk8C_3 & 0xFF;
    cf::CtrlObjectParamPartyIds party = CtrlObjectParam_GetSlotTableBase()->ids;

    for (u8 i = 0; i < 3; i++) {
        if (idxByte == party.arr1[i]) {
            state->mSlots[i].mQueue.enqueue(a, b, c);
            return;
        }
    }
}

// Redraw the "Lv." line when the level changed.
void CMenuBattlePlayerState::refreshLevelText(CMenuBattlePlayerStateSlot* slot) {
    u32 level = slot->mLevel;
    if (slot->mDrawFlags & 0x1) {
        slot->mDrawFlags &= ~0x1u;
        char buf[4];
        sprintf(buf, "%02d", level);
        SetLayoutSelfText(slot->mTxtDrLvPane, buf, 0);
        SetLayoutSelfText(slot->mTxtDrPane, BdatTouchStringCell("MNU_party", "name", 2), 0);
    }
}

// Redraw the HP numbers when they changed: gold at full HP, gray when dead.
void CMenuBattlePlayerState::refreshHpText(CMenuBattlePlayerStateSlot* slot) {
    if (slot->mDrawFlags & 0x2) {
        slot->mDrawFlags &= ~0x2u;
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

// Battle-party-slot per-frame update: finds the first free arts slot, derives
// an HP-gauge width ratio from a BDAT lookup, and writes it into the
// "N_HpGauge_Max" pane size.
void CMenuBattlePlayerState::updateHpGauge(CMenuBattlePlayerStateSlot* slot) {
    u32 cost = 0;
    u8 row = slot->mActorStatusTable->field_0x89C;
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

    f32 points = slot->mActorStatusTable->data888[row];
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


// ---------------------------------------------------------------------------
// Target us-8010dbb0: per-slot face select. Picks one of the slot's three
// face textures from the battle manager (UIBattleGetTableB8) by `mode`; a
// missing texture resets the battle UI via UIBattleReleaseAll.
// ---------------------------------------------------------------------------
void CMenuBattlePlayerState::selectSlotAnim(CMenuBattlePlayerStateSlot* slot, s32 mode) {
    TPLPalette* (*table)[3] = UIBattleGetTableB8();
    if (table != NULL) {
        // Retail lowers this as a switch: range tests 0/1 and 3/4 unsigned
        // with deferred case bodies in source order, equality test 2 last.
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
            UIBattleReleaseAll();
        }
    }
}

// ---------------------------------------------------------------------------
// Target us-8010dc90: per-actor arts-icon / auto-heal icon refresh for one
// battle-party slot. Advances a wrap-around cursor over the 32 icon slots,
// resolves each occupied slot's icon through the BDAT label table, binds it on
// the shared texture manager under the "timg" key, and lights the matching
// star pane's flag byte. Runs twice: once over the actor's live icon slots
// (mLastArtsIconCursor/mLevelStarPane pane), then over a snapshot plus the level icon at index 0x20
// (mLastLevelIconCursor/mAutoHealPane pane).
// ---------------------------------------------------------------------------
void CMenuBattlePlayerState::BpsStateUpdateSlotArts(cf::CfObjectActor* actor, CMenuBattlePlayerStateSlot* slot) {
    nw4r::lyt::Pane* starPane;

    // Tension timer: raises flag bit 0x800 when it exceeds FDC.
    slot->mArtsIconTimer += 1.0f;
    slot->mDrawFlags = slot->mDrawFlags & ~0x800u;
    if (slot->mArtsIconTimer > 60.0f) {
        slot->mDrawFlags = slot->mDrawFlags | 0x800u;
        slot->mArtsIconTimer = 0.0f;

        // Pass 1: scan the actor's live arts-icon slots from last match + 1,
        // binding the first hit's icon and lighting the level star pane.
        starPane = slot->mLevelStarPane;
        starPane->SetVisible(false);

        u32 cursor = (slot->mLastArtsIconCursor + 1) & 0xFF;
        while (true) {
            if ((cursor & 0xFF) >= 0x20) {
                cursor = 0;
            }
            cf::CBattleStateEntry* rec =
                actor->CBattleState_getEventEntry(
                    static_cast<int>(cursor & 0xFF));
            if (rec->unk30 != 0x800 && rec->unk0C != 0 && rec->unk0C != 0xF &&
                rec->unk0C != 0x10 && rec->unk0C != 0x12) {
                u16 nameId = static_cast<u16>(
                    BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", rec->unk0C));
                if (nameId != 0) {
                    char* tex = MakeTplNameSysFile(nameId);
                    TPLPalette* bound = static_cast<TPLPalette*>(
                CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, tex, NULL));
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

        // Pass 2: snapshot all 32 slots (empty-state slots read as 0), append
        // the actor's level icon as entry 0x20, then scan from last match + 1.
        starPane = slot->mAutoHealPane;
        starPane->SetVisible(false);

        u16 ids[33];
        // u8 counter: retail zero-extends it for the Func21 arg and derives
        // the ids index as j*2 from the extended value.
        for (u8 j = 0; j < 32; j++) {
            cf::CBattleStateEntry* entry =
                actor->CBattleState_fetchStatusEntry(j);
            ids[j] = (entry->unk30 == 0x800u) ? 0 : entry->unk0C;
        }
        ids[32] = actor->unk1528; // battle-state cue id (absolute +0x1530)

        u32 cur2 = (slot->mLastLevelIconCursor + 1) & 0xFF;
        while (true) {
            if ((cur2 & 0xFF) >= 0x21) {
                cur2 = 0;
            }
            u16 v = ids[cur2 & 0xFF];
            if (v != 0) {
                if (static_cast<u8>(cur2) == 0x20) {
                    // Fixed "level up" icon id, no BDAT lookup for entry 0x20.
                    char* tex = MakeTplNameSysFile(0x13D);
                    TPLPalette* bound = static_cast<TPLPalette*>(
                CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, tex, NULL));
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
                        char* tex = MakeTplNameSysFile(nameId);
                        TPLPalette* bound = static_cast<TPLPalette*>(
                CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, tex, NULL));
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
// ---------------------------------------------------------------------------
// Target us-8010df8c: per-slot activation pass. Refreshes the level text and
// name label, redraws HP digits / color set when flagged, updates the HP gauge
// width (quantized through sBpsHpGaugeWidths), advances mode/prev snapshots,
// toggles the party/tension star panes by HP state, resets the tension anims
// and re-arms the per-slot state machine. `index` nonzero suppresses the
// playUISound(0x99) jingle on first activation.
// ---------------------------------------------------------------------------
void CMenuBattlePlayerState::BpsStateActivateSlot(CMenuBattlePlayerStateSlot* slot, u32 index) {
    slot->mDrawFlags &= ~0x7C0u;
    if (slot->mDirtyFlag == 0 && slot->mQueue.mFlag == 0) {
        return;
    }

    slot->mDrawFlags = 0xC7;
    refreshLevelText(slot);
    refreshHpText(slot);
    updateHpGauge(slot);

    if (slot->mDrawFlags & 0x4) {
        slot->mDrawFlags &= ~0x4u;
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
    slot->mPartyGaugeState = 0xB;
    slot->mFlashAnim->SetFrame(0.0f);
    slot->mFlashLayout->GetRootPane()->SetVisible(true);
    slot->mDrawFlags &= ~0x40000000u;
    slot->mTensionAnimLow->SetFrame(0.0f);
    slot->mTensionAnimMid->SetFrame(0.0f);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid, false);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow, false);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimHigh, true);
    slot->mTensionAnimHigh->SetFrame(0.0f);
    slot->mTensionLayout->Animate(0);
    slot->unk248 = 4;
    slot->mQuantizedTensionWidth = 0;
    slot->mTensionAnimState = 6;
    slot->mMainLayout->SetAnimationEnable(slot->mMainAnim, true);
    slot->mState = 1;
    if (index == 0) {
        playUISound(0x99);
    }
}
// Replace the party gauge's animation and start it from the beginning.
inline void switchPartyGaugeAnim(CMenuBattlePlayerStateSlot* slot, nw4r::lyt::AnimTransform* anim) {
    nw4r::lyt::Layout* layout = slot->mPartyGaugeLayout;
    layout->Animate(0);
    layout->UnbindAllAnimation();
    layout->BindAnimation(anim);
    layout->SetAnimationEnable(anim, true);
    anim->SetFrame(0.0f);
    layout->Animate(0);
}

// ---------------------------------------------------------------------------
// Target us-8010e3b0: per-slot battle-HUD update (state 2 of mState). Refreshes
// level/name text when flagged, redraws HP digits/colors, updates the tension
// gauge, drives the star-pane visibility by HP ratio, advances the mode-change
// jingle, runs the tension state machine (mTensionAnimState) and party-gauge machine
// (mPartyGaugeState), and steps the cursor.
// ---------------------------------------------------------------------------
void CMenuBattlePlayerState::BpsStateRefreshSlot(CMenuBattlePlayerStateSlot* slot) {
    slot->mDrawFlags &= ~0x7C0u;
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

        if ((slot->mDrawFlags & 0x1000) == 0) {
            slot->mDrawFlags |= 0x80;
        }

        slot->mDrawFlags = slot->mDrawFlags | 0x1000;
        if (slot->mTensionAnimState != 6) {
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
            slot->mTensionAnimState = 6;
        }
        slot->mMode = 0;
        slot->mMode2 = 0;
    } else {
        slot->mDrawFlags &= ~0x1000u;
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
                    MapFx_ResolveOwner(player);
                    if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) {
                        s32 delta;
                        if (slot->mPrevMode != slot->mMode) {
                            delta = slot->mPrevMode - slot->mMode;
                        } else {
                            delta = slot->mPrevMode2 - slot->mMode2;
                        }
                        // Directional jingle: flash the gauge pane while playing
                        // one of two BDAT-named sub-anims, then a system sound.
                        // Pane::FindPaneByName (+0x3C); retail keeps the returned
                        // pane in r3 and toggles its +0xBB flag byte directly.
                        if (delta < 0) {
                            nw4r::lyt::Pane* flashA = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_l", true);
                            flashA->SetVisible(false);
                            nw4r::lyt::Pane* flashB = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_h", true);
                            flashB->SetVisible(true);
                            if (!GetZealObjPtr()) {
                                playUISound(0x63);
                            }
                        } else if (delta > 0) {
                            nw4r::lyt::Pane* flashA = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_l", true);
                            flashA->SetVisible(true);
                            nw4r::lyt::Pane* flashB = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                        "nul_icon_h", true);
                            flashB->SetVisible(false);
                            if (!GetZealObjPtr()) {
                                playUISound(0x64);
                            }
                        }
                        if (delta != 0) {
                            slot->mDrawFlags |= 0x40000000;
                        }
                    }
                }
            }
            slot->mPrevMode = slot->mMode;
            slot->mPrevMode2 = slot->mMode2;
            slot->mJingleGate = (gmGameFlags >> 26) & 1;
        }
    }

    if (slot->mDrawFlags & 0x40000000) {
        slot->mDrawFlags = slot->mDrawFlags | 0x400;
        if (advanceAnimTransform(slot->mFlashAnim, 1.0f) != 0) {
            slot->mFlashAnim->SetFrame(0.0f);
            slot->mDrawFlags = slot->mDrawFlags & ~0x40000000u;
        }
    }

    // Tension anim state machine (mTensionAnimState).
    u32 changed1 = 0;
    switch (slot->mTensionAnimState) {
    case 6:
        if (slot->mHpRatio <= 50.0f) {
            if (slot->mHpRatio > 0.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = 7;
                changed1 = 1;
            }
        }
        break;
    case 7:
        changed1 = 1;
        if (advanceAnimTransform(slot->mTensionAnimHigh, 1.0f) != 0) {
            if (slot->mHpRatio <= 15.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, true);
                slot->mTensionAnimState = 0xa;
            } else if (slot->mHpRatio <= 50.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, true);
                slot->mTensionAnimState = 8;
            } else {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = 9;
            }
        }
        break;
    case 8:
        changed1 = 1;
        if (advanceAnimTransform(slot->mTensionAnimMid, 1.0f) != 0) {
            if (slot->mHpRatio <= 15.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, true);
                slot->mTensionAnimState = 0xa;
            } else if (slot->mHpRatio > 50.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = 9;
            }
        }
        break;
    case 9:
        changed1 = 1;
        if (AnimRewindFrame(slot->mTensionAnimHigh, 1.0f) != 0) {
            slot->mTensionAnimState = 6;
        }
        break;
    case 0xa:
        changed1 = 1;
        if (advanceAnimTransform(slot->mTensionAnimLow, 1.0f) != 0) {
            if (slot->mHpRatio > 50.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = 9;
            } else if (slot->mHpRatio > 15.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, true);
                slot->mTensionAnimState = 8;
            } else if (slot->mHpRatio <= 0.0f) {
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimMid, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimLow, false);
                slot->mTensionLayout->SetAnimationEnable(
                    slot->mTensionAnimHigh, true);
                slot->mTensionAnimState = 9;
            }
        }
        break;
    default:
        break;
    }
    if (changed1 != 0) {
        slot->mDrawFlags |= 0x100;
    }

    // Party gauge in/out state machine (mPartyGaugeState). Each arm binds the next
    // transform on the shared mPartyGaugeLayout: Animate, reset, BindAnimation,
    // SetAnimationEnable(true), rewind frame, Animate again.
    u32 changed2 = 0;
    switch (slot->mPartyGaugeState) {
    case 0xB:
        if (slot->mHpRatio > 0.0f) {
            if (slot->mMode == 4) {
                changed2 = 1;
                switchPartyGaugeAnim(slot, slot->mPartyGaugeAnim0);
                slot->mPartyGaugeState = 0xC;
            } else if (slot->mMode == 0) {
                changed2 = 1;
                switchPartyGaugeAnim(slot, slot->mPartyGaugeAnim3);
                slot->mPartyGaugeState = 0xF;
            }
        }
        break;
    case 0xC:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim0, 1.0f) != 0) {
            switchPartyGaugeAnim(slot, slot->mPartyGaugeAnim1);
            slot->mPartyGaugeState = 0xD;
        }
        break;
    case 0xD:
        changed2 = 1;
        advanceAnimTransform(slot->mPartyGaugeAnim1, 1.0f);
        if (slot->mMode != 4 || (slot->mDirtyFlag == 0 && mFullHpSoundPlayed != 0) ||
            slot->mHpRatio <= 0.0f) {
            switchPartyGaugeAnim(slot, slot->mPartyGaugeAnim2);
            slot->mPartyGaugeState = 0xE;
        }
        break;
    case 0xE:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim2, 1.0f) != 0) {
            slot->mPartyGaugeLayout->UnbindAllAnimation();
            slot->mPartyGaugeState = 0xB;
        }
        break;
    case 0xF:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim3, 1.0f) != 0) {
            switchPartyGaugeAnim(slot, slot->mPartyGaugeAnim4);
            slot->mPartyGaugeState = 0x10;
        }
        break;
    case 0x10:
        changed2 = 1;
        advanceAnimTransform(slot->mPartyGaugeAnim4, 1.0f);
        if (slot->mMode != 0 || (slot->mDirtyFlag == 0 && mFullHpSoundPlayed != 0) ||
            slot->mHpRatio <= 0.0f) {
            switchPartyGaugeAnim(slot, slot->mPartyGaugeAnim5);
            slot->mPartyGaugeState = 0x11;
        }
        break;
    case 0x11:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim5, 1.0f) != 0) {
            slot->mPartyGaugeLayout->UnbindAllAnimation();
            slot->mPartyGaugeState = 0xB;
        }
        break;
    default:
        break;
    }
    if (changed2 != 0) {
        slot->mDrawFlags |= 0x200;
    }

    if (slot->mQueue.mLayout != NULL) {
        switch (slot->mQueue.mFlag) {
        case 1:
            if (advanceAnimTransform(slot->mQueue.field_08, 1.0f) != 0) {
                slot->mQueue.mFlag = 2;
                slot->mQueue.field_08->SetFrame(0.0f);
            }
            break;
        case 2:
            slot->mQueue.draw();
            break;
        }
        slot->mQueue.mLayout->Animate(0);
    }

    // Once the level-up cursor is armed, swap the gauge layout to its
    // alternate animation set and move the slot to state 3.
    if (slot->mQueue.mFlag == 0 && slot->mDirtyFlag == 0 && this->mFullHpSoundPlayed != 0 &&
        slot->mPartyGaugeState == 0xB) {
        nw4r::lyt::Pane* fp = slot->mFlashLayout->GetRootPane();
        fp->SetVisible(false);
        slot->mMainLayout->SetAnimationEnable(slot->mMainAnim,
            true);
        slot->mState = 3;
    }
}
