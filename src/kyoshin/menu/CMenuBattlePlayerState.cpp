#define CTTASK_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// isSceneLoading has a single canonical declaration in CfGameManager.hpp;
// code_80135FDC.hpp declares ml::epsilon as u32 (line 188);
// CfObjectMove.hpp (via the CBattleManager.hpp include above) declares it
// const float. This TU uses neither copy.

// No isSceneLoading shield is needed around code_80135FDC.hpp.
// CfObjectModel.hpp (via CfObjectActor.hpp) declares this symbol as ml::CVec3;
// code_80135FDC.hpp re-types it as nw4r::math::VEC3 -> MWCC 10563. This TU
// never touches the zero vector, so rename the header-local decl away.
#define zero__Q22ml5CVec3 menuBpsZeroVecDecl5
#include "kyoshin/code_80135FDC.hpp"

// No isSceneLoading shield to undo after the include.
#undef zero__Q22ml5CVec3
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
#include "kyoshin/cf/CtrlObjectParam.hpp"

// Batch 2026-07-14g: menu-bps-cbrender owns cbRenderBefore exclusively.
// Batch 2026-07-14h: menu-bps-move owns Move exclusively; do not touch
// Term / cbRenderBefore.

extern "C" {
extern CMenuBattlePlayerState* spBpsState;
extern u32 gmPauseFlags;
u32 __ptmf_null[3];
// Dead CProcess / UnkClass ctor decls removed; headers own those ctors.
// Base dtor keeps its retail flag-carrying spelling (see destructor).
CMenuBattlePlayerState* __dt__22CMenuBattlePlayerStateFv(CMenuBattlePlayerState* obj, int deleteFlag);
// findObjB28ById is declared (extern "C", s32) by CAIAction.hpp, included
// transitively via CfObjectActor.hpp -> CBattleManager.hpp.
// (memberized: BpsStateUpdateSlotArts -> CMenuBattlePlayerState::BpsStateUpdateSlotArts; declaration moved into class CMenuBattlePlayerState)
//
//
// (memberized: BpsStateActivateSlot -> CMenuBattlePlayerState::BpsStateActivateSlot; declaration moved into class CMenuBattlePlayerState)
//
// (memberized: BpsStateRefreshSlot -> CMenuBattlePlayerState::BpsStateRefreshSlot; declaration moved into class CMenuBattlePlayerState)
//
// Unmangled retail name (extern "C" in code_80135FDC.hpp).
extern char lbl_eu_804FD720[];
extern const f32 lbl_eu_80666F94; // 0.0f
extern const f32 lbl_eu_80666F98; // 110.0f
extern const f32 lbl_eu_80666F9C; // 86.0f
extern const f32 lbl_eu_80666FA0; // -178.0f
}


extern nw4r::lyt::ArcResourceAccessor* UIBattleGetWordEC();


extern void playUISound(u32);

GXColorS10 sBpsPaneColorWhite;
GXColorS10 sBpsPaneColorGold;
GXColorS10 sBpsPaneColorGray;

// Direct-store view
// SetTranslate here; MWCC refuses to inline the header body inside Move.
struct MenuBpsPaneXlate {
    u8 pad00[0x2c];
    f32 mTranslateX;
    f32 mTranslateY;
    f32 mTranslateZ;
};





// Pane mTranslate views: retail inlines SetTranslate here as raw-word x/z
// copies plus a float Y update (out-of-line VEC3/SetTranslate calls do not
// match).
struct MenuBpsPaneWords {
    u8 pad00[0x2c];
    u32 mTranslateX;
    u32 mTranslateY;
    u32 mTranslateZ;
};
struct MenuBpsPaneYf {
    u8 pad00[0x30];
    f32 mTranslateY;
};


// ---------------------------------------------------------------------------
// Retail TU head (0x8010B170): the embedded selection cursor's virtual dtor
// and its free helpers, then the damage-number queue helpers, then the ctor.
// ---------------------------------------------------------------------------
CPcSelectCursor01::~CPcSelectCursor01() {}

// Cursor first-activation: when the state word is clear, set it and clear
// the anim flag (retail bare BtlDmg_CursorActivate).
void CPcSelectCursor01::activate() {
    CPcSelectCursor01* self = this;
    if (self->mState != 0) {
        return;
    }
    self->mState = 1;
    self->mAnimDoneFlag = 0;
}

// Cursor state machine: state 2 -> 3 (damage-up animation), enabling the
// third anim and disabling the first two.
void CPcSelectCursor01::toState3() {
    CPcSelectCursor01* self = this;
    if (self->mState != 2) {
        return;
    }
    self->mState = 3;
    self->mAnimDoneFlag = 0;
    self->mLayout->SetAnimationEnable(self->mAnim2, false);
    self->mLayout->SetAnimationEnable(self->mAnim3, false);
    self->mLayout->SetAnimationEnable(self->mAnim1, true);
}

// Cursor state machine: state 2 -> 4, enabling the second anim and
// disabling the others.
void CPcSelectCursor01::toState4() {
    CPcSelectCursor01* self = this;
    if (self->mState != 2) {
        return;
    }
    self->mState = 4;
    self->mAnimDoneFlag = 0;
    self->mLayout->SetAnimationEnable(self->mAnim3, false);
    self->mLayout->SetAnimationEnable(self->mAnim1, false);
    self->mLayout->SetAnimationEnable(self->mAnim2, true);
}

// Cursor anim-flag getter (retail bare BtlDmg_CursorGetFlag).
u8 CPcSelectCursor01::getFlag() {
    CPcSelectCursor01* self = this;
    return self->mAnimDoneFlag;
}

// Row select: store the row, look up the cursor pane on the layout's root
// and place it at (-178, 110 - 86*row, 0).
void CPcSelectCursor01::setFlag(u8 value) {
    CPcSelectCursor01* self = this;
    self->mSelectedRow = value;
    nw4r::lyt::Pane* pane = self->mLayout->GetRootPane()->FindPaneByName(
        lbl_eu_804FD720 + 0x95, true);
    // Inline VEC3 args so MWCC matches retail lfs/fnmsubs/stfs order.
    pane->SetTranslate(nw4r::math::VEC3(
        -178.0f,
        110.0f - 86.0f * static_cast<f32>(self->mSelectedRow),
        lbl_eu_80666F94));
}

extern "C" void BtlDmg_CursorReset(CPcSelectCursor01* self) {
    self->mState = 0;
    self->mAnim1->SetFrame(lbl_eu_80666F94);
    self->mLayout->Animate();
    self->mAnimDoneFlag = 1;
}
// Damage-number enqueue: compact the non-empty digit slots of the queue to
// the front (via a stack buffer), then append the new digit triple and mark
// the queue filled.
extern "C" void BtlDmg_QueueEnqueue(CMenuBattleDamageQueue* self, u32 v0, u32 v1, u32 v2) {
    CMenuBattleDamageSlot stack[0x20];
    u8 dst = 0;
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageSlot& s = self->mSlots[i];
        if (s.mVal0 != 0 || s.mVal1 != 0 || s.mVal2 != 0) {
            stack[dst] = s;
            s.mVal0 = 0;
            s.mVal1 = 0;
            s.mVal2 = 0;
            dst++;
        }
    }
    if (dst < 0x20) {
        // Retail compiles this copy loop into the unrolled 8-slot bulk +
        // 1-slot tail shape (no memcpy call).
        for (int j = 0; j < dst; j++) {
            self->mSlots[j] = stack[j];
        }
        self->mSlots[dst].mVal0 = v0;
        self->mSlots[dst].mVal1 = v1;
        self->mSlots[dst].mVal2 = v2;
        if (self->mFlag == 0) {
            self->mFlag = 2;
        }
    }
}
// Draw one queued damage number: find the first non-empty digit slot, write
// its three digits into the layout panes, play the hit sound and clear it.
// If every slot is empty, mark the queue idle.
void CMenuBattleDamageQueue::draw() {
    CMenuBattleDamageQueue* self = this;
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageSlot& s = self->mSlots[i];
        if (s.mVal0 == 0 && s.mVal1 == 0 && s.mVal2 == 0) {
            continue;
        }
        self->mFlag = 1;
        setLayoutTextBoxNumber(self->mLayout, lbl_eu_804FD720 + 0xe1,
                                                s.mVal0);
        setLayoutTextBoxNumber(self->mLayout, lbl_eu_804FD720 + 0xe9,
                                                s.mVal1);
        setLayoutTextBoxNumber(self->mLayout, lbl_eu_804FD720 + 0xf0,
                                                s.mVal2);
        s.mVal0 = 0;
        s.mVal1 = 0;
        s.mVal2 = 0;
        playUISound(0xad);
        return;
    }
    self->mFlag = 0;
}

CMenuBattlePlayerState::CMenuBattlePlayerState(CScn* scn)
    : mScn(scn), mFullHpTimer(0.0f), mFullHpSoundPlayed(0), mSkipRender(0) {
    for (u8 i = 0; i < 3; i++) {
        mSlots[i] = CMenuBattlePlayerStateSlot(i);
    }
}

CMenuBattlePlayerState::~CMenuBattlePlayerState() {}


void CMenuBattlePlayerState::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    nw4r::lyt::ArcResourceAccessor* accessor = UIBattleGetWordEC();
    mMemRegion.createRegion(reinterpret_cast<int>(accessor), 0xE00,
                       lbl_eu_804FD720 + 0xF7, 0);

    {
        Class_8045F858 regionGuard(&mMemRegion);
        char* tbl = lbl_eu_804FD720;
        // Loop invariants kept live across the whole pass (retail pins them
        // to nonvolatile f28-f31 / r24-r26).
        const f32 zeroF = 0.0f;
        const f32 yStep = lbl_eu_80666F9C;
        GXColorS10* colA = &sBpsPaneColorWhite;
        GXColorS10* colB = &sBpsPaneColorGold;
        GXColorS10* colC = &sBpsPaneColorGray;

        for (u8 i = 0; i < 3; i++) {
            CMenuBattlePlayerStateSlot& slot = mSlots[i];

            accessor = CUICfManager_getArcResourceAccessor();
            buildLayout(&slot.mActivateLayout, accessor, tbl + 0x10E);

            accessor = CUICfManager_getArcResourceAccessor();
            bindLayoutAnimTransform(slot.mActivateLayout, &slot.mActivateAnim, accessor, tbl + 0x12E);

            slot.mActivateLayout->SetAnimationEnable(slot.mActivateAnim, true);
            slot.mActivateAnim->SetFrame(0.0f);
            slot.mActivateLayout->Animate(0);

            accessor = CUICfManager_getArcResourceAccessor();
            buildLayout(&slot.mTensionLayout, accessor, tbl + 0x151);

            accessor = CUICfManager_getArcResourceAccessor();
            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimHigh, accessor, tbl + 0x174);
            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimMid, accessor, tbl + 0x19A);
            bindLayoutAnimTransform(slot.mTensionLayout, &slot.mTensionAnimLow, accessor, tbl + 0x1C5);

            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimMid, false);
            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimLow, false);
            slot.mTensionLayout->SetAnimationEnable(slot.mTensionAnimHigh, true);
            slot.mTensionAnimHigh->SetFrame(0.0f);
            slot.mTensionLayout->Animate(0);

            accessor = CUICfManager_getArcResourceAccessor();
            buildLayout(&slot.mMainLayout, accessor, tbl + 0x1F0);

            accessor = CUICfManager_getArcResourceAccessor();
            bindLayoutAnimTransform(slot.mMainLayout, &slot.mMainAnim, accessor, tbl + 0x210);

            {
                nw4r::lyt::Pane* rootPane = slot.mMainLayout->GetRootPane();
                u32 fontHandle = (u32)CUICfManager_getPackedFont9C();
                ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)fontHandle);
            }
            {
                u32 fontAccessor = (u32)CUICfManager_getPackedFontD8();
                setLayoutTextBoxFont(slot.mMainLayout, tbl + 0x233, fontAccessor);
                setLayoutTextBoxFont(slot.mMainLayout, tbl + 0x23C, fontAccessor);
            }

            {
                // Bounding-rect query; the four halfwords fan out into the
                // shared color tables (A gets all four, B/C only the last).
                GXColorS10 rect = PaneMatGetS16QuadByName(slot.mMainLayout, tbl + 0x245, 1);
                s16 v0 = rect.r;
                s16 v1 = rect.g;
                s16 v2 = rect.b;
                s16 v3 = rect.a;
                colA->r = v0;
                colA->g = v1;
                colA->b = v2;
                colA->a = v3;
                colB->a = v3;
                colC->a = v3;
            }

            {
                nw4r::lyt::Pane* rp = slot.mMainLayout->GetRootPane();
                slot.mTxtDrLvPane = rp->FindPaneByName(tbl + 0x233, true);
                slot.mTxtDrPane = rp->FindPaneByName(tbl + 0x23C, true);
                slot.mTxtLvNumPane = rp->FindPaneByName(tbl + 0x245, true);
                slot.mHpGaugePane = rp->FindPaneByName(tbl + 0x24C, true);
                slot.mHpGaugeMaxPane = rp->FindPaneByName(tbl + 0x255, true);
                slot.mTensionPane = rp->FindPaneByName(tbl + 0x262, true);
                slot.mTensionGaugePane = rp->FindPaneByName(tbl + 0x26F, true);
                slot.mPartyOnPane = rp->FindPaneByName(tbl + 0x27C, true);
                slot.mArtsEnPane = rp->FindPaneByName(tbl + 0x289, true);
                slot.mTensionStarPane = rp->FindPaneByName(tbl + 0x295, true);
                slot.mLevelStarPane = rp->FindPaneByName(tbl + 0x2A1, true);
                slot.mAutoHealPane = rp->FindPaneByName(tbl + 0x2AE, true);
            }

            slot.mDrawFlags = 7;

            accessor = CUICfManager_getArcResourceAccessor();
            buildLayout(&slot.mFlashLayout, accessor, tbl + 0x2BB);

            accessor = CUICfManager_getArcResourceAccessor();
            bindLayoutAnimTransform(slot.mFlashLayout, &slot.mFlashAnim, accessor, tbl + 0x2DE);

            slot.mFlashLayout->SetAnimationEnable(slot.mFlashAnim, true);
            slot.mFlashAnim->SetFrame(0.0f);
            slot.mFlashLayout->Animate(0);

            accessor = CUICfManager_getArcResourceAccessor();
            buildLayout(&slot.mPartyGaugeLayout, accessor, tbl + 0x304);

            accessor = CUICfManager_getArcResourceAccessor();
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim0, accessor, tbl + 0x323);
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim1, accessor, tbl + 0x347);
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim2, accessor, tbl + 0x36D);
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim3, accessor, tbl + 0x392);
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim4, accessor, tbl + 0x3B6);
            bindLayoutAnimTransform(slot.mPartyGaugeLayout, &slot.mPartyGaugeAnim5, accessor, tbl + 0x3DC);

            slot.mPartyGaugeLayout->UnbindAllAnimation();
            slot.mPartyGaugeLayout->BindAnimation(slot.mPartyGaugeAnim0);
            slot.mPartyGaugeLayout->SetAnimationEnable(slot.mPartyGaugeAnim0, true);
            slot.mPartyGaugeLayout->Animate(0);
            slot.mPartyGaugeLayout->UnbindAllAnimation();

            slot.mQueue = CMenuBattleDamageQueue(CUICfManager_getArcResourceAccessor());

            buildLayout(&slot.mQueue.mLayout,
                           static_cast<nw4r::lyt::ArcResourceAccessor*>(
                               slot.mQueue.field_00),
                           tbl + 0xA2);
            bindLayoutAnimTransform(slot.mQueue.mLayout, &slot.mQueue.field_08,
                           static_cast<nw4r::lyt::ArcResourceAccessor*>(
                               slot.mQueue.field_00),
                           tbl + 0xBC);

            {
                nw4r::lyt::Pane* subRoot = slot.mQueue.mLayout->GetRootPane();
                u32 fontHandle = (u32)CUICfManager_getPackedFont9C();
                ApplyFontToTxtPanes(subRoot, (const nw4r::ut::Font*)fontHandle);
            }

            slot.mQueue.mLayout->SetAnimationEnable(slot.mQueue.field_08, true);
            slot.mQueue.field_08->SetFrame(0.0f);
            slot.mQueue.mLayout->Animate(0);

            {
                nw4r::lyt::Pane* found =
                    slot.mQueue.mLayout->GetRootPane()->FindPaneByName(tbl + 0xD9, true);
                if (found != NULL) {
                    MenuBpsPaneWords* pw =
                        reinterpret_cast<MenuBpsPaneWords*>(found);
                    MenuBpsPaneYf* py = reinterpret_cast<MenuBpsPaneYf*>(found);
                    u32 xw = pw->mTranslateX;
                    u32 zw = pw->mTranslateZ;
                    py->mTranslateY = py->mTranslateY - yStep * i;
                    pw->mTranslateX = xw;
                    pw->mTranslateZ = zw;
                }
            }

            // Drop each layout's root pane by the per-slot Y offset. Retail
            // inlines SetTranslate: raw-word x/z round-trip, float Y update.
            #define MENU_BPS_DROP_PANE(layout) \
            do { \
                nw4r::lyt::Pane* p_##__LINE__ = (layout)->GetRootPane(); \
                MenuBpsPaneWords* pw = reinterpret_cast<MenuBpsPaneWords*>(p_##__LINE__); \
                MenuBpsPaneYf* py = reinterpret_cast<MenuBpsPaneYf*>(p_##__LINE__); \
                u32 xw = pw->mTranslateX; \
                u32 zw = pw->mTranslateZ; \
                py->mTranslateY = py->mTranslateY - yStep * i; \
                pw->mTranslateX = xw; \
                pw->mTranslateZ = zw; \
            } while (0)
            MENU_BPS_DROP_PANE(slot.mActivateLayout);
            MENU_BPS_DROP_PANE(slot.mTensionLayout);
            MENU_BPS_DROP_PANE(slot.mMainLayout);
            MENU_BPS_DROP_PANE(slot.mFlashLayout);
            MENU_BPS_DROP_PANE(slot.mPartyGaugeLayout);
            #undef MENU_BPS_DROP_PANE
        }

        mCursor = CPcSelectCursor01();

        accessor = CUICfManager_getArcResourceAccessor();
        mCursor.mAccessor = accessor;

        handle = mtl::MemManager::getHandleMEM2();
        mCursor.mMemRegion.createRegion(static_cast<int>(handle), 0x2000,
                           lbl_eu_804FD720, 0);

        {
            Class_8045F858 scoped2(&mCursor.mMemRegion);
            mtl::MemManager::setMemInitFlag(false);

            buildLayout(&mCursor.mLayout, accessor, tbl + 0x12);
            bindLayoutAnimTransform(mCursor.mLayout, &mCursor.mAnim1, accessor, tbl + 0x30);
            bindLayoutAnimTransform(mCursor.mLayout, &mCursor.mAnim2, accessor, tbl + 0x51);
            bindLayoutAnimTransform(mCursor.mLayout, &mCursor.mAnim3, accessor, tbl + 0x72);

            mCursor.mLayout->SetAnimationEnable(mCursor.mAnim2, false);
            mCursor.mLayout->SetAnimationEnable(mCursor.mAnim3, false);
            mCursor.mLayout->SetAnimationEnable(mCursor.mAnim1, true);
            mCursor.mLayout->Animate(0);
        }

        void* actors[3];
        {
            cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
            actors[0] = findObjB28ById(party->ids.arr1[0]);
            actors[1] = findObjB28ById(party->ids.arr1[1]);
            actors[2] = findObjB28ById(party->ids.arr1[2]);
        }

        {
            // Fresh NV set for this pass.
            const f32 zeroF2 = 0.0f;
            const f32 oneF = 1.0f;

            for (u8 i = 0; i < 3; i++) {
                cf::CfObjectActor* actor =
                    reinterpret_cast<cf::CfObjectActor*>(actors[i]);
                if (actor == NULL) {
                    continue;
                }
                CMenuBattlePlayerStateSlot& slot = mSlots[i];

                // Retail converts the +0x1E8 getter as signed here (no xoris
                // before the biased lfd); the shared header types the slot
                // u32, so hop through int to keep the signed conversion.
                slot.mTension = static_cast<f32>(static_cast<int>(
                    actor->CActorParam_getSpentCurrency()));
                slot.mTensionMax = static_cast<f32>(
                    actor->CActorParam_getLevelExp());
                if (oneF == slot.mTensionMax) {
                    slot.mTension = zeroF2;
                }
                if (slot.mDisplayedTension < zeroF2) {
                    slot.mDisplayedTension = slot.mTension;
                }
                slot.mSecondCurrency = slot.mPrevSecondCurrency = actor->CActorParam_getSecondCurrency();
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
        void* actors[3];
        actors[0] = NULL;
        actors[1] = NULL;
        actors[2] = NULL;

        cf::CtrlObjectParamSlots* party = CtrlObjectParam_GetSlotTableBase();
        u8 fi = 0;
        while (fi < 3) {
            void* actor = findObjB28ById(party->ids.arr1[fi]);
            actors[fi] = actor;
            if (actor != NULL) {
                aliveCount += 1;
            }
            fi += 1;
        }

        // Gauge/bias NVs intentionally not hoisted as named locals: retail loads
        // int->float biases (lfd) before gauge floats; named f32 NVs force lfs-first.

        for (u8 i = 0; i < 3; i++) {
            cf::CfObjectActor* actor;
            CMenuBattlePlayerStateSlot* slot;
            u32 hp;
            u32 maxHp;
            f32 hpRatio;

            actor = reinterpret_cast<cf::CfObjectActor*>(actors[i]);
            if (actor == NULL) {
                continue;
            }

            // Retail: clrlwi; mulli 0x270; add this; addi +0x74 → &mSlots[i].
            slot = &mSlots[i];
            this->BpsStateUpdateSlotArts(actor, slot);

            hp = static_cast<u32>(actor->CActorParam_getHp());
            maxHp = static_cast<u32>(actor->CActorParam_getDamageScale());

            // Retail: lfs f26, zero pool -- not fmr from a zero NV.
            hpRatio = 0.0f;
            if (hp == 0) {
                goto skip_ratio;
            }
            if (maxHp == 0) {
                goto skip_ratio;
            }
            hpRatio =
                100.0f * (static_cast<f32>(hp) / static_cast<f32>(maxHp));
        skip_ratio:

            slot->mActorByteSnapshot = static_cast<u8>(
                reinterpret_cast<MenuBpsActorFields*>(actor)->mSnapshotByte);
            slot->mActorStatusTable = reinterpret_cast<u32>(
                actor->CActorParam_getStatusTable());

            {
                u32 statusId = actor->CActorParam_getActorLevel();
                if (slot->mLevel != statusId) {
                    slot->mDrawFlags |= 0x1;
                }
            }
            slot->mLevel = actor->CActorParam_getActorLevel();

            if (slot->mHp != hp) {
                goto hp_dirty;
            }
            if (slot->mMaxHp != maxHp) {
                goto hp_dirty;
            }
            goto hp_clean;
        hp_dirty:
            slot->mDrawFlags |= 0x2;
        hp_clean:
            slot->mHp = hp;
            slot->mMaxHp = maxHp;
            slot->mSecondCurrency = actor->CActorParam_getSecondCurrency();
            slot->mHpRatio = hpRatio;

            {
                // Retail converts this getter as signed here (the pad
                // declared it int); hop through int to keep the flavor.
                f32 tB = static_cast<f32>(static_cast<int>(
                    actor->CActorParam_getLevelExp()));
                // Constant on the left → retail fcmpu cr0,fNV,f0 (not f0,fNV).
                if (1.0f == tB) {
                    f32 tB2 = static_cast<f32>(static_cast<int>(
                        actor->CActorParam_getLevelExp()));
                    if (slot->mTensionMax != tB2) {
                        slot->mDrawFlags |= 0x4;
                    }
                    slot->mTension = 0.0f;
                    slot->mTensionMax = 1.0f;
                    goto tension_done;
                }

                {
                    f32 tA = static_cast<f32>(actor->CActorParam_getSpentCurrency());
                    if (slot->mTension != tA) {
                        goto tension_flag;
                    }
                    f32 tB2 = static_cast<f32>(static_cast<int>(
                        actor->CActorParam_getLevelExp()));
                    if (slot->mTensionMax == tB2) {
                        goto tension_store;
                    }
                }
            tension_flag:
                slot->mDrawFlags |= 0x4;
            tension_store:
                slot->mTension =
                    static_cast<f32>(actor->CActorParam_getSpentCurrency());
                slot->mTensionMax = static_cast<f32>(static_cast<int>(
                    actor->CActorParam_getLevelExp()));
            }
        tension_done:

            if (slot->mDisplayedTension < 0.0f) {
                slot->mDisplayedTension = slot->mTension;
            }

            {
                s16* pair = reinterpret_cast<s16*>(
                    actor->CActorParam_getTensionStatus());
                slot->mMode = pair[1];
                slot->mMode2 = pair[0];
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
                            Func800B708C_Ret* handle = reinterpret_cast<Func800B708C_Ret*>(findObjectById(id));
                            if (handle != NULL) {
                                u32 bits = handle->mFlags;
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

            switch (static_cast<s32>(slot->mState)) {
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
                // Retail: ori 0xc0; rlwinm clear PPC bits 21-23 (= 0x700)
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

        switch (static_cast<s32>(mCursor.mState)) {
        case 1:
            if (advanceAnimTransform(mCursor.mAnim1, 1.0f) != 0) {
                mCursor.mAnimDoneFlag = 1;
                mCursor.mState = 2;
                mCursor.mLayout->SetAnimationEnable(mCursor.mAnim1, false);
                mCursor.mLayout->SetAnimationEnable(mCursor.mAnim2, false);
                mCursor.mLayout->SetAnimationEnable(mCursor.mAnim3, true);
                mCursor.mAnim3->SetFrame(0.0f);
            }
            break;
        case 2:
            advanceAnimTransform(mCursor.mAnim3, 1.0f);
            break;
        case 3:
            if (AnimRewindFrame(mCursor.mAnim1, 1.0f) !=
                0) {
                mCursor.mAnimDoneFlag = 1;
                mCursor.mState = 0;
            }
            break;
        case 4:
            if (advanceAnimTransform(mCursor.mAnim2, 1.0f) != 0) {
                mCursor.mAnim2->SetFrame(0.0f);
                mCursor.mLayout->Animate(0);
                mCursor.mLayout->SetAnimationEnable(mCursor.mAnim2, false);
                mCursor.mLayout->SetAnimationEnable(mCursor.mAnim3, false);
                mCursor.mLayout->SetAnimationEnable(mCursor.mAnim1, true);
                mCursor.mState = 3;
            }
            break;
        default:
            break;
        }

        if (mCursor.mState != 0) {
            nw4r::lyt::Pane* pane =
                mCursor.mLayout->GetRootPane()->FindPaneByName(lbl_eu_804FD720 + 0x95,
                                                      true);
            // Retail: fully-inlined VEC3 temp (sp+8) copied into mTranslate;
            // hand-expanded member stores because MWCC will not inline the
            // header ctor/SetTranslate bodies inside this function.
            nw4r::math::VEC3 pos;
            pos.x = lbl_eu_80666FA0;
            pos.y =
                lbl_eu_80666F98 - lbl_eu_80666F9C * static_cast<f32>(mCursor.mSelectedRow);
            pos.z = 0.0f;
            MenuBpsPaneXlate* px =
                reinterpret_cast<MenuBpsPaneXlate*>(pane);
            px->mTranslateX = pos.x;
            px->mTranslateY = pos.y;
            px->mTranslateZ = pos.z;
        }

        mCursor.mLayout->Animate(0);

        if (static_cast<int>(fullHpCount) == static_cast<int>(aliveCount)) {
            f32 t = mFullHpTimer + 1.0f;
            mFullHpTimer = t;
            if (t >= 360.0f) {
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

int BpsStateSingletonToInt() { return (int)spBpsState; }
extern "C" void BpsStateFlag7C9Set(CMenuBattlePlayerState* p) {
    p->mSkipRender = 1;
}
extern "C" void sinit_8010E9F8() { sBpsPaneColorWhite.a = 0xff; sBpsPaneColorWhite.b = 0xff; sBpsPaneColorWhite.g = 0xff; sBpsPaneColorWhite.r = 0xff; sBpsPaneColorGold.a = 0xff; sBpsPaneColorGold.b = 0x5c; sBpsPaneColorGold.g = 0x92; sBpsPaneColorGold.r = 0xb9; sBpsPaneColorGray.a = 0xff; sBpsPaneColorGray.b = 0x50; sBpsPaneColorGray.g = 0x50; sBpsPaneColorGray.r = 0x50; }
// This-adjusting deleting-dtor thunk (secondary base at +0x58):
// retail emits `subi r3, r3, 0x58; b __dt__22CMenuBattlePlayerStateFv`.
// Forwarding deleteFlag untouched keeps the tail call (no bl).
// (thunk-recovery pilot: kept hand-written (named) so hexdiff pairs by name;
// the weak compiler @88@/@92@ twins pair only by offset, which needs exact
// tiling -- re-delete once this TU tiles exactly; padding keeps line count.)
CMenuBattlePlayerState* BpsStateDtorThunk58(void* base, int deleteFlag) {
    return __dt__22CMenuBattlePlayerStateFv(
        reinterpret_cast<CMenuBattlePlayerState*>((char*)base - 0x58),
        deleteFlag);
}
// IScnRender cbRenderBefore thunk (free-pointer call: member is now virtual,
// so a member call would bctrl-dispatch; retail is a direct bl). The fwd decl
// shares the thunk line so extern-C declaration counts are unchanged (pilot).
extern "C" void cbRenderBefore__22CMenuBattlePlayerStateFP4CScn(); extern "C" void BpsStateRenderThunk5C(void* self) { ((void(*)(void*))cbRenderBefore__22CMenuBattlePlayerStateFP4CScn)((char*)self - 0x5c); }
// This-adjusting deleting-dtor thunk (IScnRender base at +0x5c):
// retail emits `subi r3, r3, 0x5c; b __dt__22CMenuBattlePlayerStateFv`.
// Forwarding deleteFlag untouched keeps the tail call (no li/bl). Pad pad pad.
CMenuBattlePlayerState* BpsStateDtorThunk5C(void* base, int deleteFlag) {
    return __dt__22CMenuBattlePlayerStateFv(
        reinterpret_cast<CMenuBattlePlayerState*>((char*)base - 0x5c),
        deleteFlag);
}

// Battle-menu imports (retail unmangled names; see CUIBattleManager.hpp for
// UIBattleReleaseAll semantics - pane/material helpers shared by menu TUs).
void* UIBattleGetTableB8();
void UIBattleReleaseAll();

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
// Target us-8010dbb0: per-slot animation select. Picks an entry from the
// shared battle-UI animation table indexed by the slot number, chosen by
// `mode`; a zero entry (or missing table) resets via UIBattleReleaseAll.
// ---------------------------------------------------------------------------
struct MenuBpsModeEntry {
    u32 mPaletteMode2;
    u32 mPaletteMode34;
    u32 mPaletteMode01;
};

enum BpsSlotAnimMode {
    BPS_SLOT_ANIM_MODE_PALETTE01 = 0,
    BPS_SLOT_ANIM_MODE_PALETTE01_ALT = 1,
    BPS_SLOT_ANIM_MODE_PALETTE2 = 2,
    BPS_SLOT_ANIM_MODE_PALETTE34 = 3,
    BPS_SLOT_ANIM_MODE_PALETTE34_ALT = 4
};

// Default mode: the BpsStateRefreshSlot caller passes no third argument (retail
// leaves r5 stale from an earlier callee), so the parameter defaults.
void BpsStateSelectSlotAnim(CMenuBattlePlayerState* state,
                              CMenuBattlePlayerStateSlot* slot,
                              s32 mode = BPS_SLOT_ANIM_MODE_PALETTE01) {
    MenuBpsModeEntry* table =
        reinterpret_cast<MenuBpsModeEntry*>(UIBattleGetTableB8());
    if (table != NULL) {
        // Retail lowers this as a switch: range tests 0/1 and 3/4 unsigned
        // with deferred case bodies in source order, equality test 2 last.
        u32 sel = 0;
        switch (mode) {
        case BPS_SLOT_ANIM_MODE_PALETTE01:
        case BPS_SLOT_ANIM_MODE_PALETTE01_ALT:
            sel = table[slot->mSlotIndex].mPaletteMode01;
            break;
        case BPS_SLOT_ANIM_MODE_PALETTE2:
            sel = table[slot->mSlotIndex].mPaletteMode2;
            break;
        case BPS_SLOT_ANIM_MODE_PALETTE34:
        case BPS_SLOT_ANIM_MODE_PALETTE34_ALT:
            sel = table[slot->mSlotIndex].mPaletteMode34;
            break;
        }
        if (sel != 0) {
            PaneSetTexPalette(slot->mTensionGaugePane, (TPLPalette*)sel);
            PaneSetTexPalette(slot->mPartyOnPane, (TPLPalette*)sel);
            PaneSetTexPalette(slot->mArtsEnPane, (TPLPalette*)sel);
            PaneSetTexPalette(slot->mTensionStarPane, (TPLPalette*)sel);
        } else {
            UIBattleReleaseAll();
        }
    }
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
    Func800B708C_Ret* handle =
        reinterpret_cast<Func800B708C_Ret*>(findObjectById(id));
    if (handle == NULL) {
        return;
    }
    if ((handle->mFlags & 2) == 0) {
        return;
    }
    u8 idxByte = handle->mPartyId & 0xFF;
    cf::CtrlObjectParamPartyIds party = CtrlObjectParam_GetSlotTableBase()->ids;

    for (u8 i = 0; i < 3; i++) {
        if (idxByte == party.arr1[i]) {
            BtlDmg_QueueEnqueue(&state->mSlots[i].mQueue, a, b, c);
            return;
        }
    }
}

// Battle-party-slot per-frame update: finds the first free arts slot, derives
// an HP-gauge width ratio from a BDAT lookup, and writes it into the
// "N_HpGauge_Max" pane size.
void BpsStateUpdateHpGauge(CMenuBattlePlayerState* self,
                              CMenuBattlePlayerStateSlot* slot) {
    // state load first: retail keeps it in r5 (result takes r6).
    MenuBpsActorState* state =
        reinterpret_cast<MenuBpsActorState*>(slot->mActorStatusTable);
    u32 result = 0;
    // u32 (not u8) so the found-branch idx*4 keeps the 30-bit slwi mask;
    // the u8 range is re-derived at the mMaxHpByIndex index site.
    u32 idx = state->mRowIndex & 0xFF;
    MenuBpsPartyRow* row = &state->rows[idx];

    for (u32 i = 1; i < 6; i++) {
        // Named offset keeps the (i&0xFF)<<5 temp in its own register
        // (retail r5) instead of coalescing it with the lwzx dest r0.
        u32 off = (i & 0xFF) * 0x20;
        if (row->entries[off >> 5].mOccupiedFlag != 0) {
            continue;
        }
        u8 c = slot->mActorByteSnapshot;
        if (c <= 8) {
            // Single named base so MWCC shares one lis/addi(@l) across both
            // string args (retail keeps the table in r5).
            // Dependent-statement chain pins retail's temp birth order:
            // subi(c-1), lis(table), slwi(idx*4), mulli(*25), then adds.
            u32 k = c - 1;
            char* tbl = lbl_eu_804FD720;
            u32 iw = idx * 4;
            k *= 25;
            iw += idx;
            iw += i;
            k += iw;
            char* sA = tbl + 0x415;
            char* sB = tbl + 0x422;
            result = static_cast<u8>(BdatGetU8ByTableKey(sA, sB,
                                                   static_cast<u8>(k))) *
                     100;
        }
        break;
    }

    s32 maxHp = reinterpret_cast<MenuBpsActorState*>(slot->mActorStatusTable)
                    ->mMaxHpByIndex[static_cast<u8>(idx)];
    u32 ok = 0;
    f32 hpF = (f32)maxHp;
    f32 resF = (f32)result;
    f32 ratio;
    // Named-lbl zero/one so the SDA21 relocs keep the retail labels
    // (literals would fold into the TU-local float pool @N).
    if (hpF != 0.0f && resF != 0.0f) {
        ok = 1;
    }
    if (ok) {
        ratio = hpF / resF;
    } else {
        ratio = 0.0f;
    }

    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    if (slot->mActorByteSnapshot > 8) {
        ratio = 0.0f;
    }

    nw4r::lyt::Pane* pane = slot->mHpGaugeMaxPane;
    if (pane != NULL) {
        pane->SetSize(nw4r::lyt::Size(82.0f * ratio,
                                      pane->GetSize().height));
    }
}
// Keep names distinct from Move's extern callees or MWCC DCE's the bl sites.

// Actor field holding the level icon id (fed in as arts-slot entry 0x20).
struct MenuBpsMoveActorFields {
    u8 pad00[0x1530];
    u32 mLevelIconId; // +0x1530: level icon id (u16)
};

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
        const u32 texKey = 0x74696D67;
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
                    BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, lbl_eu_804FD720 + 0x42B, rec->unk0C));
                if (nameId != 0) {
                    char* tex = MakeTplNameSysFile(nameId);
                    u32 bound = reinterpret_cast<u32>(
                        reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(
                            CUICfManager_getArcResourceAccessor())
                            ->GetResource(texKey, tex, NULL));
                    if (bound != 0) {
                        starPane->SetVisible(true);
                        PaneSetTexPalette(starPane, (TPLPalette*)bound);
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
        ids[32] = reinterpret_cast<MenuBpsMoveActorFields*>(actor)->mLevelIconId;

        u32 cur2 = (slot->mLastLevelIconCursor + 1) & 0xFF;
        const u32 texKey2 = 0x74696D67;
        while (true) {
            if ((cur2 & 0xFF) >= 0x21) {
                cur2 = 0;
            }
            u16 v = ids[cur2 & 0xFF];
            if (v != 0) {
                if (static_cast<u8>(cur2) == 0x20) {
                    // Fixed "level up" icon id, no BDAT lookup for entry 0x20.
                    char* tex = MakeTplNameSysFile(0x13D);
                    u32 bound = reinterpret_cast<u32>(
                        reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(
                            CUICfManager_getArcResourceAccessor())
                            ->GetResource(texKey2, tex, NULL));
                    if (bound != 0) {
                        starPane->SetVisible(true);
                        PaneSetTexPalette(starPane, (TPLPalette*)bound);
                        slot->mLastLevelIconCursor =
                                static_cast<u32>(static_cast<u8>(cur2));
                        return;
                    }
                } else {
                    u16 nameId = static_cast<u16>(
                        BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, lbl_eu_804FD720 + 0x42B, v));
                    if (nameId != 0) {
                        char* tex = MakeTplNameSysFile(nameId);
                        u32 bound = reinterpret_cast<u32>(
                            reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(
                                CUICfManager_getArcResourceAccessor())
                                ->GetResource(texKey2, tex, NULL));
                        if (bound != 0) {
                            starPane->SetVisible(true);
                            PaneSetTexPalette(starPane, (TPLPalette*)bound);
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
    u8 gate = slot->mDirtyFlag;
    slot->mDrawFlags &= ~0x03E00000u;
    if (gate == 0 && slot->mQueue.mFlag == 0) {
        return;
    }

    char buf[0x38];
    slot->mDrawFlags = 0xC7;
    u32 prevStatus = slot->mLevel;
    slot->mDrawFlags = 0xC6;
    sprintf(buf, lbl_eu_804FD720 + 0x401, prevStatus);
    SetLayoutSelfText(slot->mTxtDrLvPane, buf, 0);
    SetLayoutSelfText(
        slot->mTxtDrPane,
        BdatTouchStringCell(lbl_eu_804FD720 + 0x406, lbl_eu_804FD720 + 0x410, 2),
        0);

    if (slot->mDrawFlags & 0x2) {
        slot->mDrawFlags &= ~0x2u;
        LayoutSetTextBoxInt(slot->mTxtLvNumPane, slot->mHp);
        LayoutSetTextBoxInt(slot->mHpGaugePane, slot->mMaxHp);
        // Color-set swap keyed on full-HP / dead / other.
        if (slot->mHp == slot->mMaxHp) {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorGold, 1);
        } else if (slot->mHp == 0) {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorGray, 1);
        } else {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorWhite, 1);
        }
    }

    BpsStateUpdateHpGauge(this, slot);

    if (slot->mDrawFlags & 0x4) {
        slot->mDrawFlags &= ~0x4u;
        f32 ratio = slot->mTension / slot->mTensionMax;
        nw4r::lyt::Pane* pane =
            reinterpret_cast<nw4r::lyt::Pane*>(slot->mTensionPane);
        if (pane != NULL) {
            f32 scaled = 10.0f * ratio;
            f32 widthF = 0.5f * scaled;
            // Retail copies the width table onto the stack before indexing.
            f32 widths[5];
            widths[0] = sBpsHpGaugeWidths[0];
            widths[1] = sBpsHpGaugeWidths[1];
            widths[2] = sBpsHpGaugeWidths[2];
            widths[3] = sBpsHpGaugeWidths[3];
            widths[4] = sBpsHpGaugeWidths[4];
            // Signed int convert: MWCC emits inline fctiwz + signed-int->float
            // bias (lbl_eu_80666FB8 == 0x4330000080000000), not __cvt_fp2unsigned.
            s32 w = widthF;
            slot->mQuantizedTensionWidth = w;
            f32 prevMax = pane->GetSize().height;
            // u32 -> f32 goes through a biased double in MWCC.
            f32 frac = ratio - 0.2f * w;
            f32 q = frac / 0.2f;
            f32 val = 14.0f * q + widths[w];
            pane->SetSRTElement(8, val);
            pane->SetSRTElement(9, prevMax);
        }
    }

    slot->mPrevMode = slot->mMode;
    slot->mPrevMode2 = slot->mMode2;
    BpsStateSelectSlotAnim(this, slot, slot->mMode);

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
    reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mFlashAnim)->SetFrame(
0.0f);
    slot->mFlashLayout->GetRootPane()->SetVisible(true);
    slot->mDrawFlags &= ~0x40000000u;
    reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mTensionAnimHigh)->SetFrame(
0.0f);
    reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mTensionAnimMid)->SetFrame(
0.0f);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid, false);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow, false);
    slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimHigh, true);
    reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mTensionAnimHigh)->SetFrame(
0.0f);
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
// ---------------------------------------------------------------------------
// Target us-8010e3b0: per-slot battle-HUD update (state 2 of mState). Refreshes
// level/name text when flagged, redraws HP digits/colors, updates the tension
// gauge, drives the star-pane visibility by HP ratio, advances the mode-change
// jingle, runs the tension state machine (mTensionAnimState) and party-gauge machine
// (mPartyGaugeState), and steps the cursor.
// ---------------------------------------------------------------------------
void CMenuBattlePlayerState::BpsStateRefreshSlot(CMenuBattlePlayerStateSlot* slot) {
    u32 flags = slot->mDrawFlags;
    u32 prevStatus = slot->mLevel;
    // Clear bits 6-10 up front; bit 0 only drops when the refresh runs.
    u32 masked = flags & ~0x7C0u;
    slot->mDrawFlags = masked;
    char* tbl;
    if (flags & 1) {
        // Retail materializes the string table here (inside the branch) but
        // keeps the register live for the whole function.
        tbl = lbl_eu_804FD720;
        slot->mDrawFlags = masked & ~1u;
        char buf[0x10];
        sprintf(buf, tbl + 0x401, prevStatus);
        SetLayoutSelfText(slot->mTxtDrLvPane, buf, 0);
        SetLayoutSelfText(
            slot->mTxtDrPane,
            BdatTouchStringCell(tbl + 0x406, tbl + 0x410, 2),
            0);
    }

    if (slot->mDrawFlags & 2) {
        slot->mDrawFlags &= ~2u;
        LayoutSetTextBoxInt(slot->mTxtLvNumPane, slot->mHp);
        LayoutSetTextBoxInt(slot->mHpGaugePane, slot->mMaxHp);
        // Color-set swap keyed on full-HP / dead / other.
        if (slot->mHp == slot->mMaxHp) {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorGold, 1);
        } else if (slot->mHp == 0) {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorGray, 1);
        } else {
            PaneMatSetS16Quad(slot->mTxtLvNumPane, &sBpsPaneColorWhite, 1);
        }
    }

    BpsStateUpdateHpGauge(this, slot);

    if (slot->mDrawFlags & 4) {
        slot->mDrawFlags &= ~4u;
        f32 ratio = slot->mTension / slot->mTensionMax;
        nw4r::lyt::Pane* pane =
            reinterpret_cast<nw4r::lyt::Pane*>(slot->mTensionPane);
        if (pane != NULL) {
            f32 scaled = 10.0f * ratio;
            f32 widthF = 0.5f * scaled;
            // Retail copies the width table onto the stack before indexing.
            f32 widths[5];
            widths[0] = sBpsHpGaugeWidths[0];
            widths[1] = sBpsHpGaugeWidths[1];
            widths[2] = sBpsHpGaugeWidths[2];
            widths[3] = sBpsHpGaugeWidths[3];
            widths[4] = sBpsHpGaugeWidths[4];
            s32 w = widthF;
            slot->mQuantizedTensionWidth = w;
            f32 prevMax = pane->GetSize().height;
            f32 q = (ratio - 0.2f * w) / 0.2f;
            f32 val = 14.0f * q + widths[w];
            pane->SetSRTElement(8, val);
            pane->SetSRTElement(9, prevMax);
        }
    }

    if (slot->mHpRatio <= 0.0f) {
        // HP empty: light the party/tension stars, hide the arts/heal stars.
        slot->mTensionGaugePane->SetVisible(true);
        slot->mPartyOnPane->SetVisible(true);
        slot->mArtsEnPane->SetVisible(false);
        slot->mTensionStarPane->SetVisible(false);
        nw4r::lyt::Pane* mainRoot = slot->mTensionLayout->GetRootPane();
        mainRoot->SetVisible(false);

        u32 f4 = slot->mDrawFlags;
        if ((f4 & 0x1000) == 0) {
            slot->mDrawFlags = f4 | 0x80;
        }

        u32 mode = slot->mTensionAnimState;
        slot->mDrawFlags = slot->mDrawFlags | 0x1000;
        if (mode != 6) {
            // Reset sequence: park every tension anim, re-arm mTensionAnimHigh, restart.
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimHigh,
                                                                   false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid,
                                                                   false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow,
                                                                   true);
            reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mTensionAnimLow)->SetFrame(
0.0f);
            slot->mTensionLayout->Animate(0);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow,
                                                                   false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid,
                                                                   false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid,
                                                                   true);
            reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mTensionAnimMid)->SetFrame(
0.0f);
            slot->mTensionLayout->Animate(0);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimMid,
                                                                   false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimLow,
                                                                   false);
            slot->mTensionLayout->SetAnimationEnable(slot->mTensionAnimHigh,
                                                                   true);
            reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mTensionAnimHigh)->SetFrame(
0.0f);
            slot->mTensionLayout->Animate(0);
            slot->mTensionAnimState = 6;
        }
        slot->mMode = 0;
        slot->mMode2 = 0;
    } else {
        u32 f5 = slot->mDrawFlags;
        slot->mDrawFlags = f5 & ~0x1000u;
        slot->mTensionGaugePane->SetVisible(false);
        slot->mPartyOnPane->SetVisible(false);
        slot->mArtsEnPane->SetVisible(true);
        slot->mTensionStarPane->SetVisible(true);
        slot->mTensionLayout->GetRootPane()->SetVisible(true);
    }

    {
        u32 curMode = slot->mMode;
        u32 prevMode = slot->mPrevMode;
        if (curMode != prevMode || slot->mMode2 != slot->mPrevMode2) {
            BpsStateSelectSlotAnim(this, slot);

            if (slot->mJingleGate == 0) {
                void* player = cf::CfGameManager::getPlayer(0);
                if (player != NULL) {
            MapFx_ResolveOwner(player);
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            // Inline actor-list occupancy count (retail shape: head in r5,
            // counter r4, cursor r3).
            _reslist_node<cf::CfObjectActor*>* head =
                bm->mActorList1.mStartNodePtr;
            u32 n = 0;
            _reslist_node<cf::CfObjectActor*>* cur = head->mNext;
            while (cur != head) {
                n += 1;
                cur = cur->mNext;
            }
            if (n != 0) {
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
                                    tbl + 0x430, true);
                        flashA->SetVisible(false);
                        nw4r::lyt::Pane* flashB = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                    tbl + 0x43b, true);
                        flashB->SetVisible(true);
                        if (!GetZealObjPtr()) {
                            playUISound(0x63);
                        }
                    } else if (delta > 0) {
                        nw4r::lyt::Pane* flashA = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                    tbl + 0x430, true);
                        flashA->SetVisible(true);
                        nw4r::lyt::Pane* flashB = slot->mFlashLayout->GetRootPane()->FindPaneByName(
                                    tbl + 0x43b, true);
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
            slot->mPrevMode = slot->mMode;
            slot->mPrevMode2 = slot->mMode2;
            slot->mJingleGate = (gmGameFlags >> 26) & 1;
        }
    }}

    if (slot->mDrawFlags & 0x40000000) {
        slot->mDrawFlags = slot->mDrawFlags | 0x400;
        if (advanceAnimTransform(slot->mFlashAnim, 1.0f) != 0) {
            reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mFlashAnim)->SetFrame(
0.0f);
            slot->mDrawFlags = slot->mDrawFlags & ~0x40000000u;
        }
    }

    // Tension anim state machine (mTensionAnimState).
    u32 changed1 = 0;
    switch (static_cast<s32>(slot->mTensionAnimState)) {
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
    switch (static_cast<s32>(slot->mPartyGaugeState)) {
    case 0xB:
        if (slot->mHpRatio > 0.0f) {
            if (slot->mMode == 4) {
                nw4r::lyt::Layout* lay = slot->mPartyGaugeLayout;
                changed2 = 1;
                nw4r::lyt::AnimTransform* anm = slot->mPartyGaugeAnim0;
                lay->Animate(0);
                lay->UnbindAllAnimation();
                lay->BindAnimation(anm);
                lay->SetAnimationEnable(anm, true);
                reinterpret_cast<nw4r::lyt::AnimTransform*>(anm)->SetFrame(
0.0f);
                lay->Animate(0);
                slot->mPartyGaugeState = 0xC;
            } else if (slot->mMode == 0) {
                nw4r::lyt::Layout* lay = slot->mPartyGaugeLayout;
                changed2 = 1;
                nw4r::lyt::AnimTransform* anm = slot->mPartyGaugeAnim3;
                lay->Animate(0);
                lay->UnbindAllAnimation();
                lay->BindAnimation(anm);
                lay->SetAnimationEnable(anm, true);
                reinterpret_cast<nw4r::lyt::AnimTransform*>(anm)->SetFrame(
0.0f);
                lay->Animate(0);
                slot->mPartyGaugeState = 0xF;
            }
        }
        break;
    case 0xC:
        changed2 = 1;
        if (advanceAnimTransform(slot->mPartyGaugeAnim0, 1.0f) != 0) {
            nw4r::lyt::Layout* lay = slot->mPartyGaugeLayout;
            nw4r::lyt::AnimTransform* anm = slot->mPartyGaugeAnim1;
            lay->Animate(0);
            lay->UnbindAllAnimation();
            lay->BindAnimation(anm);
            lay->SetAnimationEnable(anm, true);
            reinterpret_cast<nw4r::lyt::AnimTransform*>(anm)->SetFrame(
0.0f);
            lay->Animate(0);
            slot->mPartyGaugeState = 0xD;
        }
        break;
    case 0xD:
        changed2 = 1;
        advanceAnimTransform(slot->mPartyGaugeAnim1, 1.0f);
        // Retail evaluates the gate as a skip-chain: any failed condition
        // falls straight through to the bind sequence; only all-pass plus
        // hp > 0 jumps past it.
        if (slot->mMode == 4 && slot->mDirtyFlag == 0 && this->mFullHpSoundPlayed == 0) {
            if (slot->mHpRatio > 0.0f) {
                break;
            }
        }
        {
            nw4r::lyt::Layout* lay = slot->mPartyGaugeLayout;
            nw4r::lyt::AnimTransform* anm = slot->mPartyGaugeAnim2;
            lay->Animate(0);
            lay->UnbindAllAnimation();
            lay->BindAnimation(anm);
            lay->SetAnimationEnable(anm, true);
            reinterpret_cast<nw4r::lyt::AnimTransform*>(anm)->SetFrame(
0.0f);
            lay->Animate(0);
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
            nw4r::lyt::Layout* lay = slot->mPartyGaugeLayout;
            nw4r::lyt::AnimTransform* anm = slot->mPartyGaugeAnim4;
            lay->Animate(0);
            lay->UnbindAllAnimation();
            lay->BindAnimation(anm);
            lay->SetAnimationEnable(anm, true);
            reinterpret_cast<nw4r::lyt::AnimTransform*>(anm)->SetFrame(
0.0f);
            lay->Animate(0);
            slot->mPartyGaugeState = 0x10;
        }
        break;
    case 0x10:
        changed2 = 1;
        advanceAnimTransform(slot->mPartyGaugeAnim4, 1.0f);
        // Same skip-chain gate as case 0xD, keyed on mode 0.
        if (slot->mMode == 0 && slot->mDirtyFlag == 0 && this->mFullHpSoundPlayed == 0) {
            if (slot->mHpRatio > 0.0f) {
                break;
            }
        }
        {
            nw4r::lyt::Layout* lay = slot->mPartyGaugeLayout;
            nw4r::lyt::AnimTransform* anm = slot->mPartyGaugeAnim5;
            lay->Animate(0);
            lay->UnbindAllAnimation();
            lay->BindAnimation(anm);
            lay->SetAnimationEnable(anm, true);
            reinterpret_cast<nw4r::lyt::AnimTransform*>(anm)->SetFrame(
0.0f);
            lay->Animate(0);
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
        if (slot->mQueue.mFlag == 1) {
            if (advanceAnimTransform(slot->mQueue.field_08, 1.0f) != 0) {
                slot->mQueue.mFlag = 2;
                reinterpret_cast<nw4r::lyt::AnimTransform*>(slot->mQueue.field_08)->SetFrame(
0.0f);
            }
        } else if (slot->mQueue.mFlag == 2) {
            reinterpret_cast<CMenuBattleDamageQueue*>(&slot->mQueue.field_00)->draw();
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
