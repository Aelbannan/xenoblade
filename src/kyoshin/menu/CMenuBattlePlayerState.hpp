#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_800B06A4Api.hpp"

#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/menu/CMenuBattleDamageQueue.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

namespace cf { class CfObjectActor; }

// Layout for actor fields accessed via byte-offset arithmetic
// (actor is cf::CfObjectPc*, accessed via MenuBpsActorFields offsets)
struct MenuBpsActorFields {
    u8 pad_00[0x3f28];
    u16 mSnapshotByte;  // +0x3f28: low byte snapshotted into CMenuBattlePlayerStateSlot::mActorByteSnapshot
};


// Layout for handle returned by findObjectById
struct Func800B708C_Ret {
    u8 pad_00[0x64];
    u32 mFlags;    // +0x64: bit flags read by Move()/BpsStateQueueDamage
    u8 pad_68[0x8C - 0x68];
    u16 mPartyId;    // +0x8C: low byte = party id matched against the party table
};

// Target of CMenuBattlePlayerStateSlot::mActorStatusTable (actor vf290 result): party
// state table with 0xC4-strided per-index rows.
struct MenuBpsPartyEntry {
    u32 mOccupiedFlag;            // +0x00: nonzero = occupied
    u8 pad_04[0x20 - 0x04];
};
struct MenuBpsPartyRow {
    MenuBpsPartyEntry entries[6]; // stride 0x20; BpsStateUpdateHpGauge scans [1..5]
    u8 pad_C0[0xC4 - 0xC0];       // row stride 0xC4
};
struct MenuBpsActorState {
    MenuBpsPartyRow rows[4]; // +0x00: rows[idx], stride 0xC4
    u8 pad_310[0x888 - 0x310];
    s32 mMaxHpByIndex[4];        // +0x888: per-index values (read as s32 in BpsStateUpdateHpGauge)
    u8 pad_898[0x89C - 0x898];
    u32 mRowIndex;           // +0x89C: low byte is the row index / party count
};

// Per-party slot (stride 0x270). Exception table: member array at 0x74, count 3.
struct CMenuBattlePlayerStateSlot {
    // Default ctor (0x8010BE00, emitted weak after the BPS ctor): only the
    // queue member is constructed.
    CMenuBattlePlayerStateSlot() {}
    // Per-index ctor: the BPS ctor assigns one of these temporaries into
    // each mSlots[i] (retail stages it on the stack, then the implicit
    // operator= copies it over). The pane pointers +0x44..+0x70 are left
    // uninitialised, as in retail.
    CMenuBattlePlayerStateSlot(u8 index) {
        mActivateLayout = NULL;
        mActivateAnim = NULL;
        mTensionLayout = NULL;
        mTensionAnimHigh = NULL;
        mTensionAnimMid = NULL;
        mTensionAnimLow = NULL;
        mMainLayout = NULL;
        mMainAnim = NULL;
        mFlashLayout = NULL;
        mFlashAnim = NULL;
        mPartyGaugeLayout = NULL;
        mPartyGaugeAnim0 = NULL;
        mPartyGaugeAnim1 = NULL;
        mPartyGaugeAnim2 = NULL;
        mPartyGaugeAnim3 = NULL;
        mPartyGaugeAnim4 = NULL;
        mPartyGaugeAnim5 = NULL;
        mActorByteSnapshot = 0;
        mActorStatusTable = 0;
        mLevel = 0;
        mHp = 0;
        mMaxHp = 0;
        mSecondCurrency = 0;
        mPrevSecondCurrency = 0;
        mHpRatio = 0.0f;
        mTension = 0.0f;
        mTensionMax = 0.0f;
        mDisplayedTension = -1.0f;
        mMode = 0;
        mPrevMode = 0;
        mMode2 = 0;
        mPrevMode2 = 0;
        mDrawFlags = 0;
        mDirtyFlag = 0;
        mState = 0;
        unk248 = 4;
        mQuantizedTensionWidth = 0;
        mTensionAnimState = 6;
        mPartyGaugeState = 0xb;
        mSlotIndex = index;
        mJingleGate = 0;
        mArtsIconTimer = 0.0f;
        mLastArtsIconCursor = 0;
        mLastLevelIconCursor = 0;
    }
    // Empty user dtor: retail __construct_array gets a real element dtor
    // (0x8010BF20, emitted weak after the default ctor).
    ~CMenuBattlePlayerStateSlot() {}

    nw4r::lyt::Layout* mActivateLayout; // +0x00: activation-transition layout (flag 0x40)
    nw4r::lyt::AnimTransform* mActivateAnim; // +0x04: activation-transition anim (with main anim)
    nw4r::lyt::Layout* mTensionLayout; // +0x08: tension layout (flag 0x100)
    nw4r::lyt::AnimTransform* mTensionAnimHigh; // +0x0C: tension anim for ratio > 50
    nw4r::lyt::AnimTransform* mTensionAnimMid; // +0x10: tension anim for ratio 15..50
    nw4r::lyt::AnimTransform* mTensionAnimLow; // +0x14: tension anim for ratio <= 15
    nw4r::lyt::Layout* mMainLayout; // +0x18: main HUD layout holding panes below (flag 0x880)
    nw4r::lyt::AnimTransform* mMainAnim; // +0x1C: main layout anim (activation/deactivation)
    nw4r::lyt::Layout* mFlashLayout; // +0x20: mode-change flash layout (flag 0x400)
    nw4r::lyt::AnimTransform* mFlashAnim; // +0x24: flash layout anim
    nw4r::lyt::Layout* mPartyGaugeLayout; // +0x28: party-gauge layout (flag 0x200)
    nw4r::lyt::AnimTransform* mPartyGaugeAnim0; // +0x2C: party-gauge anim sequence A1
    nw4r::lyt::AnimTransform* mPartyGaugeAnim1; // +0x30: party-gauge anim sequence A2
    nw4r::lyt::AnimTransform* mPartyGaugeAnim2; // +0x34: party-gauge anim sequence A3
    nw4r::lyt::AnimTransform* mPartyGaugeAnim3; // +0x38: party-gauge anim sequence B1
    nw4r::lyt::AnimTransform* mPartyGaugeAnim4; // +0x3C: party-gauge anim sequence B2
    nw4r::lyt::AnimTransform* mPartyGaugeAnim5; // +0x40: party-gauge anim sequence B3
    nw4r::lyt::Pane* mTxtDrLvPane; // +0x44: "Txt_Dr_Lv"
    nw4r::lyt::Pane* mTxtDrPane; // +0x48: "Txt_Dr"
    nw4r::lyt::Pane* mTxtLvNumPane; // +0x4C: "Txt_LvNum"
    nw4r::lyt::Pane* mHpGaugePane; // +0x50: "N_HpGauge"
    nw4r::lyt::Pane* mHpGaugeMaxPane; // +0x54: "N_HpGauge_Max"
    nw4r::lyt::Pane* mTensionPane; // +0x58: "N_Tension"
    nw4r::lyt::Pane* mTensionGaugePane; // +0x5C: "N_Tension_Gauge"
    nw4r::lyt::Pane* mPartyOnPane; // +0x60: "N_PartyOn"
    nw4r::lyt::Pane* mArtsEnPane; // +0x64: "N_ArtsEn"
    nw4r::lyt::Pane* mTensionStarPane; // +0x68: "N_Tension_Star"
    nw4r::lyt::Pane* mLevelStarPane; // +0x6C: "N_Level_Star"
    nw4r::lyt::Pane* mAutoHealPane; // +0x70: "N_AutoHeal"
    // +0x74..+0x204: damage-number queue (sub-layout + digit slots); its
    // inline ctor is the whole body of the implicit slot ctor (0x8010BE00).
    CMenuBattleDamageQueue mQueue;
    u8 mActorByteSnapshot; // +0x204: snapshot of actor+0x3f28 (low byte); HP-gauge table index
    u32 mActorStatusTable; // +0x208: actor status-table pointer (MenuBpsActorState*)
    u32 mLevel; // +0x20C: actor level snapshot (Txt_Dr_Lv text)
    u32 mHp; // +0x210: current HP
    u32 mMaxHp; // +0x214: current max HP
    u32 mSecondCurrency; // +0x218
    u32 mPrevSecondCurrency; // +0x21C: previous mSecondCurrency
    f32 mHpRatio; // +0x220: HP ratio (0..100)
    f32 mTension; // +0x224: tension-like A
    f32 mTensionMax; // +0x228: tension-like B
    f32 mDisplayedTension; // +0x22C: displayed tension A
    u32 mMode; // +0x230
    u32 mPrevMode; // +0x234: previous mMode (mode snapshot)
    u32 mMode2; // +0x238
    u32 mPrevMode2; // +0x23C: previous mMode2
    u8 mDirtyFlag; // +0x240: dirty / in-combat gate
    u32 mState; // +0x244: per-slot state (0 activate, 1 transition, 2 refresh, 3 rewind)
    u32 unk248; // +0x248: ctor default 4
    u32 mQuantizedTensionWidth; // +0x24C: quantized gauge width / anim scratch
    u32 mTensionAnimState; // +0x250: ctor default 6
    u32 mPartyGaugeState; // +0x254: ctor default 0xb
    u32 mSlotIndex; // +0x258: slot index
    u32 mDrawFlags; // +0x25C: dirty/draw flag bits (per-layout draw bits + redraw bits)
    u8 mJingleGate; // +0x260: mode-change jingle gate (from gmGameFlags bit 26)
    f32 mArtsIconTimer; // +0x264
    u32 mLastArtsIconCursor; // +0x268: last matched arts-icon slot cursor
    u32 mLastLevelIconCursor; // +0x26C: last matched level-icon cursor
};

// Selection cursor embedded at CMenuBattlePlayerState+0x7CC (vtable
// 0x8052C42C / RTTI 0x80661E20 are this TU's data). The ctor is inline in the
// BPS ctor (vptr, mMemRegion, then the field stores); the virtual dtor is the
// first function of the retail TU (0x8010B170).
class CPcSelectCursor01 {
public:
    CPcSelectCursor01()
        : mAccessor(NULL), mLayout(NULL), mAnim1(NULL), mAnim2(NULL),
          mAnim3(NULL), mAnimDoneFlag(1), mState(0) {}
    virtual ~CPcSelectCursor01();

    UnkClass_8045F564 mMemRegion;         // 0x04 scratch region (0x10 bytes)
    void* mAccessor;                     // 0x14
    nw4r::lyt::Layout* mLayout;           // 0x18
    nw4r::lyt::AnimTransform* mAnim1;     // 0x1C first anim transform
    nw4r::lyt::AnimTransform* mAnim2; // 0x20
    nw4r::lyt::AnimTransform* mAnim3; // 0x24
    u8 mAnimDoneFlag;                        // 0x28 anim-done flag
    u8 mSelectedRow;                        // 0x29 selected row
    s32 mState;                       // 0x2C state word

    void activate();
    void toState3();
    void toState4();
    u8 getFlag();
    void setFlag(u8 value);
    void reset();
}; // size 0x30

enum BpsSlotAnimMode {
    BPS_SLOT_ANIM_MODE_PALETTE01 = 0,
    BPS_SLOT_ANIM_MODE_PALETTE01_ALT = 1,
    BPS_SLOT_ANIM_MODE_PALETTE2 = 2,
    BPS_SLOT_ANIM_MODE_PALETTE34 = 3,
    BPS_SLOT_ANIM_MODE_PALETTE34_ALT = 4
};

class CMenuBattlePlayerState : public IUIBattle,
                               public IWorkEvent,
                               public IScnRender {
public:
    CMenuBattlePlayerState(CScn* scn);
    virtual ~CMenuBattlePlayerState();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    // IWorkEvent @0x58; IScnRender @0x5c (extab)
    CScn* mScn; // 0x60
    UnkClass_8045F564 mMemRegion; // 0x64
    CMenuBattlePlayerStateSlot mSlots[3]; // 0x74
    f32 mFullHpTimer; // 0x7c4: full-HP hold timer
    u8 mFullHpSoundPlayed; // 0x7c8: once-guard for playUISound(0x9a)
    u8 mSkipRender; // 0x7c9: cbRenderBefore early-out gate (skip render when nonzero)
    CPcSelectCursor01 mCursor; // 0x7cc
    void BpsStateUpdateSlotArts(cf::CfObjectActor* actor, CMenuBattlePlayerStateSlot* slot);
    void BpsStateActivateSlot(CMenuBattlePlayerStateSlot* slot, u32 index);
    void BpsStateRefreshSlot(CMenuBattlePlayerStateSlot* slot);
    void updateHpGauge(CMenuBattlePlayerStateSlot* slot);
    // Default mode: the BpsStateRefreshSlot caller passes no third argument
    // (retail leaves r5 stale from an earlier callee), so the parameter defaults.
    void selectSlotAnim(CMenuBattlePlayerStateSlot* slot, s32 mode = BPS_SLOT_ANIM_MODE_PALETTE01);
};

// The live battle player-state menu (spBpsState), or NULL.
CMenuBattlePlayerState* BpsStateSingletonToInt();

// cbRenderBefore is a real virtual member declared above; the render thunk
// declares the retail C-linkage entry locally where its ABI is required.

// BDAT message-table pointer: declared by cf/object/CBattleState.hpp as
// `extern u8* ::cf::CfBdat::spBtlBuffListFileData;`.
// Per-level HP-gauge width table indexed by the quantized gauge value.
extern f32 sBpsHpGaugeWidths[5];

struct CMenuBattleDamageQueue;

// Pane/material helpers from code_80135FDC.cpp not yet declared elsewhere.
// SetLayoutSelfText / BdatTouchStringCell / MakeTplNameSysFile come from code_80135FDC.hpp.
// Unmangled retail symbol (the CUICfManager static emits the mangled name).
