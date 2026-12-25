#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"

#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/menu/CMenuBattleDamageQueue.hpp"
#include "kyoshin/menu/PcCursorState.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <types.h>

namespace cf { class CfObjectActor; }

// The gauges of one party member.
struct CMenuBattlePlayerStateSlot {
    // One numbering for mState, mTensionAnimState and mPartyGaugeState (name-guess), after the animations of
    // "mf71_battle61_pcinfo_caution" and "mf71_battle64_pcinfo_max"
    enum State {
        STATE_CLOSED = 0,
        STATE_OPENING = 1,
        STATE_OPEN = 2,
        STATE_CLOSING = 3,
        STATE_CAUTION_OFF = 6,
        STATE_CAUTION_IN = 7,
        STATE_CAUTION_UNDER50 = 8,
        STATE_CAUTION_OUT = 9,
        STATE_CAUTION_UNDER20 = 10,
        STATE_MAX_OFF = 11,
        STATE_MAX_H_IN = 12,
        STATE_MAX_H_LOOP = 13,
        STATE_MAX_H_OUT = 14,
        STATE_MAX_L_IN = 15,
        STATE_MAX_L_LOOP = 16,
        STATE_MAX_L_OUT = 17
    };

    // name-guess: bits of mDrawFlags. The layouts with a bit are drawn and animated.
    enum DrawFlag {
        DRAW_LEVEL_CHANGED = 0x1,
        DRAW_HP_CHANGED = 0x2,
        DRAW_EXP_CHANGED = 0x4,
        DRAW_ACTIVATE = 0x40,
        DRAW_MAIN = 0x80,
        DRAW_TENSION = 0x100,
        DRAW_PARTY_GAUGE = 0x200,
        DRAW_FLASH = 0x400,
        DRAW_ARTS_ICONS = 0x800, // the main layout, for the next icons
        DRAW_HP_EMPTY = 0x1000, // the member has fallen, the main layout is drawn once for it
        DRAW_FLASH_RUNS = 0x40000000
    };

    CMenuBattlePlayerStateSlot() {}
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
        mState = STATE_CLOSED;
        unk248 = 4;
        mQuantizedTensionWidth = 0;
        mTensionAnimState = STATE_CAUTION_OFF;
        mPartyGaugeState = STATE_MAX_OFF;
        mSlotIndex = index;
        mJingleGate = 0;
        mArtsIconTimer = 0.0f;
        mLastArtsIconCursor = 0;
        mLastLevelIconCursor = 0;
    }
    ~CMenuBattlePlayerStateSlot() {}
    void switchPartyGaugeAnim(nw4r::lyt::AnimTransform* anim);

    nw4r::lyt::Layout* mActivateLayout; // +0x00: activation-transition layout (DRAW_ACTIVATE)
    nw4r::lyt::AnimTransform* mActivateAnim; // +0x04: activation-transition anim (with main anim)
    nw4r::lyt::Layout* mTensionLayout; // +0x08: tension layout (DRAW_TENSION)
    nw4r::lyt::AnimTransform* mTensionAnimHigh; // +0x0C: tension anim for ratio > 50
    nw4r::lyt::AnimTransform* mTensionAnimMid; // +0x10: tension anim for ratio 15..50
    nw4r::lyt::AnimTransform* mTensionAnimLow; // +0x14: tension anim for ratio <= 15
    nw4r::lyt::Layout* mMainLayout; // +0x18: main HUD layout holding panes below (DRAW_MAIN)
    nw4r::lyt::AnimTransform* mMainAnim; // +0x1C: main layout anim (activation/deactivation)
    nw4r::lyt::Layout* mFlashLayout; // +0x20: mode-change flash layout (DRAW_FLASH)
    nw4r::lyt::AnimTransform* mFlashAnim; // +0x24: flash layout anim
    nw4r::lyt::Layout* mPartyGaugeLayout; // +0x28: party-gauge layout (DRAW_PARTY_GAUGE)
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
    // +0x74 rewards
    CMenuBattleDamageQueue mQueue;
    u8 mActorByteSnapshot; // +0x204: low byte of actor+0x3F28, row in the table of the HP gauges
    cf::CActorParamStatusTable* mActorStatusTable; // +0x208: actor status table (getStatusTable)
    u32 mLevel; // +0x20C: actor level snapshot (Txt_Dr_Lv text)
    u32 mHp; // +0x210: current HP
    u32 mMaxHp; // +0x214: current max HP
    u32 mSecondCurrency; // +0x218
    u32 mPrevSecondCurrency; // +0x21C: previous mSecondCurrency
    f32 mHpRatio; // +0x220: HP ratio (0..100)
    f32 mTension; // +0x224: tension-like A
    f32 mTensionMax; // +0x228: tension-like B
    f32 mDisplayedTension; // +0x22C: displayed tension A
    int mMode; // +0x230
    int mPrevMode; // +0x234: previous mMode (mode snapshot)
    int mMode2; // +0x238
    int mPrevMode2; // +0x23C: previous mMode2
    u8 mDirtyFlag; // +0x240: dirty / in-combat gate
    int mState; // +0x244: a State, CLOSED to CLOSING
    u32 unk248; // +0x248: starts at 4
    u32 mQuantizedTensionWidth; // +0x24C: quantized gauge width / anim scratch
    int mTensionAnimState; // +0x250: a State, CAUTION_*
    int mPartyGaugeState; // +0x254: a State, MAX_*
    u32 mSlotIndex; // +0x258: slot index
    u32 mDrawFlags; // +0x25C: a DrawFlag set
    u8 mJingleGate; // +0x260: mode-change jingle gate (from GAME_FLAG_VISION_EVENT)
    f32 mArtsIconTimer; // +0x264
    u32 mLastArtsIconCursor; // +0x268: last matched arts-icon slot cursor
    u32 mLastLevelIconCursor; // +0x26C: last matched level-icon cursor
};

// The cursor that picks a party member.
class CPcSelectCursor01 {
public:
    CPcSelectCursor01()
        : mAccessor(NULL), mLayout(NULL), mAnimIn(NULL), mAnimOn(NULL),
          mAnimLoop(NULL), mIdle(1), mState(PC_CURSOR_CLOSED) {}
    virtual ~CPcSelectCursor01();

    CLayoutRegion mMemRegion; // 0x04
    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x14
    nw4r::lyt::Layout* mLayout; // 0x18
    nw4r::lyt::AnimTransform* mAnimIn; // 0x1C "_in"
    nw4r::lyt::AnimTransform* mAnimOn; // 0x20 "_on"
    nw4r::lyt::AnimTransform* mAnimLoop; // 0x24 "_roop"
    u8 mIdle; // 0x28 no animation runs
    u8 mTarget; // 0x29 party member
    s32 mState; // 0x2C a PcCursorState

    // name-guesses
    void build();
    void stepShow();
    void stepLoop();
    void stepHide();
    void stepDecide();
    void updatePosition();
    void update();

    void activate();
    void close();
    void decide();
    int isIdle();
    void setTarget(u8 value);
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

    CScn* mScn; // 0x60
    CLayoutRegion mMemRegion; // 0x64
    CMenuBattlePlayerStateSlot mSlots[3]; // 0x74
    f32 mFullHpTimer; // 0x7c4: full-HP hold timer
    u8 mFullHpSoundPlayed; // +0x7C8: sound 0x9A has been played
    u8 mSkipRender; // 0x7c9: cbRenderBefore early-out gate (skip render when nonzero)
    CPcSelectCursor01 mCursor; // 0x7cc
    void setSelectTarget(u8 target) { mCursor.setTarget(target); }
    void BpsStateUpdateSlotArts(cf::CfObjectActor* actor, CMenuBattlePlayerStateSlot* slot);
    void BpsStateActivateSlot(CMenuBattlePlayerStateSlot* slot, u32 index);
    void BpsStateRefreshSlot(CMenuBattlePlayerStateSlot* slot);
    // name-guesses
    void refreshLevelText(CMenuBattlePlayerStateSlot* slot);
    void refreshHpText(CMenuBattlePlayerStateSlot* slot);
    void updateTensionGauge(CMenuBattlePlayerStateSlot* slot);
    void updateHpGauge(CMenuBattlePlayerStateSlot* slot);
    void selectSlotAnim(CMenuBattlePlayerStateSlot* slot, s32 mode);
    // Set by CUIBattleManager::releaseAll before the menu is unlinked.
    void setSkipRender();

    // Creates the singleton under `parent` (NULL if it already exists).
    static CMenuBattlePlayerState* create(CProcess* parent, CScn* scn);
    // The live battle player-state menu (spBpsState), or NULL.
    static CMenuBattlePlayerState* getInstance();
    static void queueDamage(int id, u32 a, u32 b, u32 c);
};

struct CMenuBattleDamageQueue;
