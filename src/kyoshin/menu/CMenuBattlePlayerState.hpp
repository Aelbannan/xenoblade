#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"

#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/menu/CMenuBattleRewardQueue.hpp"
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
    // One numbering for mState, mCautionState and mTensionMaxState (name-guess), after the animations of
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
        DRAW_BASE = 0x40,
        DRAW_MAIN = 0x80,
        DRAW_CAUTION = 0x100,
        DRAW_TENSION_MAX = 0x200,
        DRAW_TENSION = 0x400,
        DRAW_STATUS_ICONS = 0x800, // the main layout, for the next icons
        DRAW_HP_EMPTY = 0x1000, // the member has fallen, the main layout is drawn once for it
        DRAW_TENSION_RUNS = 0x40000000
    };

    CMenuBattlePlayerStateSlot() {}
    CMenuBattlePlayerStateSlot(u8 index) {
        mBaseLayout = nullptr;
        mBaseAnim = nullptr;
        mCautionLayout = nullptr;
        mCautionInAnim = nullptr;
        mCautionUnder50Anim = nullptr;
        mCautionUnder20Anim = nullptr;
        mMainLayout = nullptr;
        mMainAnim = nullptr;
        mTensionLayout = nullptr;
        mTensionAnim = nullptr;
        mTensionMaxLayout = nullptr;
        mTensionMaxHighInAnim = nullptr;
        mTensionMaxHighLoopAnim = nullptr;
        mTensionMaxHighOutAnim = nullptr;
        mTensionMaxLowInAnim = nullptr;
        mTensionMaxLowLoopAnim = nullptr;
        mTensionMaxLowOutAnim = nullptr;
        mCharaId = 0;
        mActorStatusTable = nullptr;
        mLevel = 0;
        mHp = 0;
        mMaxHp = 0;
        mAp = 0;
        mPrevAp = 0;
        mHpRatio = 0.0f;
        mExp = 0.0f;
        mLevelExp = 0.0f;
        mPrevExp = -1.0f;
        mTensionLevel = 0;
        mPrevTensionLevel = 0;
        mTensionValue = 0;
        mPrevTensionValue = 0;
        mDrawFlags = 0;
        mKeepShown = 0;
        mState = STATE_CLOSED;
        unk248 = 4;
        mExpGaugeStep = 0;
        mCautionState = STATE_CAUTION_OFF;
        mTensionMaxState = STATE_MAX_OFF;
        mSlotIndex = index;
        mJingleGate = 0;
        mStatusIconTimer = 0.0f;
        mLastDebuffIconCursor = 0;
        mLastBuffIconCursor = 0;
    }
    ~CMenuBattlePlayerStateSlot() {}
    void switchTensionMaxAnim(nw4r::lyt::AnimTransform* anim);

    nw4r::lyt::Layout* mBaseLayout; // +0x00: "pcinfo_base" (DRAW_BASE)
    nw4r::lyt::AnimTransform* mBaseAnim; // +0x04: its "in"
    nw4r::lyt::Layout* mCautionLayout; // +0x08: "pcinfo_caution", low HP (DRAW_CAUTION)
    nw4r::lyt::AnimTransform* mCautionInAnim; // +0x0C
    nw4r::lyt::AnimTransform* mCautionUnder50Anim; // +0x10
    nw4r::lyt::AnimTransform* mCautionUnder20Anim; // +0x14
    nw4r::lyt::Layout* mMainLayout; // +0x18: "pcinfo_info", with the panes below (DRAW_MAIN)
    nw4r::lyt::AnimTransform* mMainAnim; // +0x1C: its "in"
    nw4r::lyt::Layout* mTensionLayout; // +0x20: "pcinfo_tension", the mark for a rise or a fall (DRAW_TENSION)
    nw4r::lyt::AnimTransform* mTensionAnim; // +0x24: its "in"
    nw4r::lyt::Layout* mTensionMaxLayout; // +0x28: "pcinfo_max", for the highest and the lowest tension (DRAW_TENSION_MAX)
    nw4r::lyt::AnimTransform* mTensionMaxHighInAnim; // +0x2C: "h_in"
    nw4r::lyt::AnimTransform* mTensionMaxHighLoopAnim; // +0x30: "h_roop"
    nw4r::lyt::AnimTransform* mTensionMaxHighOutAnim; // +0x34: "h_out"
    nw4r::lyt::AnimTransform* mTensionMaxLowInAnim; // +0x38: "l_in"
    nw4r::lyt::AnimTransform* mTensionMaxLowLoopAnim; // +0x3C: "l_roop"
    nw4r::lyt::AnimTransform* mTensionMaxLowOutAnim; // +0x40: "l_out"
    nw4r::lyt::Pane* mLevelPane; // +0x44: "txt_lv00"
    nw4r::lyt::Pane* mLevelLabelPane; // +0x48: "txt_lv01"
    nw4r::lyt::Pane* mHpPane; // +0x4C: "txt_hp"
    nw4r::lyt::Pane* mMaxHpPane; // +0x50: "txt_hp01"
    nw4r::lyt::Pane* mSkillGaugePane; // +0x54: "pic_gage_skl"
    nw4r::lyt::Pane* mExpGaugePane; // +0x58: "pic_gage_exp"
    nw4r::lyt::Pane* mFallenFacePane0; // +0x5C: "pic_face_d00", shown without HP
    nw4r::lyt::Pane* mFallenFacePane1; // +0x60: "pic_face_d01"
    nw4r::lyt::Pane* mFacePane0; // +0x64: "pic_face_00"
    nw4r::lyt::Pane* mFacePane1; // +0x68: "pic_face_01"
    nw4r::lyt::Pane* mDebuffIconPane; // +0x6C: "pic_status_b"
    nw4r::lyt::Pane* mBuffIconPane; // +0x70: "pic_status_g"
    // +0x74 rewards
    CMenuBattleRewardQueue mRewards;
    u8 mCharaId; // +0x204: character of the member
    cf::CActorParamStatusTable* mActorStatusTable; // +0x208: actor status table (getStatusTable)
    u32 mLevel; // +0x20C
    u32 mHp; // +0x210: current HP
    u32 mMaxHp; // +0x214: current max HP
    u32 mAp; // +0x218
    u32 mPrevAp; // +0x21C
    f32 mHpRatio; // +0x220: HP ratio (0..100)
    f32 mExp; // +0x224: experience
    f32 mLevelExp; // +0x228: experience that the next level needs, 1 when there is none
    f32 mPrevExp; // +0x22C: mExp before, -1 at first
    int mTensionLevel; // +0x230: a BpsTension
    int mPrevTensionLevel; // +0x234
    int mTensionValue; // +0x238: points within the level
    int mPrevTensionValue; // +0x23C
    u8 mKeepShown; // +0x240: in battle, HP not full, or experience or AP have changed
    int mState; // +0x244: a State, CLOSED to CLOSING
    u32 unk248; // +0x248: starts at 4
    u32 mExpGaugeStep; // +0x24C: step of the experience gauge, 0 to 4
    int mCautionState; // +0x250: a State, CAUTION_*
    int mTensionMaxState; // +0x254: a State, MAX_*
    u32 mSlotIndex; // +0x258: slot index
    u32 mDrawFlags; // +0x25C: a DrawFlag set
    u8 mJingleGate; // +0x260: no mark for a new tension (from GAME_FLAG_VISION_EVENT)
    f32 mStatusIconTimer; // +0x264
    u32 mLastDebuffIconCursor; // +0x268: status whose icon was shown last
    u32 mLastBuffIconCursor; // +0x26C: status whose icon was shown last
};

// The cursor that picks a party member.
class CPcSelectCursor01 {
public:
    CPcSelectCursor01()
        : mAccessor(nullptr), mLayout(nullptr), mAnimIn(nullptr), mAnimOn(nullptr),
          mAnimLoop(nullptr), mIdle(true), mState(PC_CURSOR_CLOSED) {}
    virtual ~CPcSelectCursor01();

    CLayoutRegion mMemRegion; // 0x04
    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x14
    nw4r::lyt::Layout* mLayout; // 0x18
    nw4r::lyt::AnimTransform* mAnimIn; // 0x1C "_in"
    nw4r::lyt::AnimTransform* mAnimOn; // 0x20 "_on"
    nw4r::lyt::AnimTransform* mAnimLoop; // 0x24 "_roop"
    bool mIdle; // 0x28 no animation runs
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
    bool isIdle();
    void setTarget(u8 value);
    void reset();
}; // size 0x30

// name-guess: levels of the tension, see CTensionGauge::mLevel. Two of them share a face at each end.
enum BpsTension {
    BPS_TENSION_LOWEST = 0,
    BPS_TENSION_LOW = 1,
    BPS_TENSION_NORMAL = 2,
    BPS_TENSION_HIGH = 3,
    BPS_TENSION_HIGHEST = 4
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
    void updateStatusIcons(cf::CfObjectActor* actor, CMenuBattlePlayerStateSlot* slot);
    void BpsStateActivateSlot(CMenuBattlePlayerStateSlot* slot, u32 index);
    void BpsStateRefreshSlot(CMenuBattlePlayerStateSlot* slot);
    // name-guesses
    void refreshLevelText(CMenuBattlePlayerStateSlot* slot);
    void refreshHpText(CMenuBattlePlayerStateSlot* slot);
    void updateExpGauge(CMenuBattlePlayerStateSlot* slot);
    void updateSkillGauge(CMenuBattlePlayerStateSlot* slot);
    void selectFace(CMenuBattlePlayerStateSlot* slot, s32 tension);
    // Set by CUIBattleManager::releaseAll before the menu is unlinked.
    void setSkipRender();

    // Creates the singleton under `parent` (NULL if it already exists).
    static CMenuBattlePlayerState* create(CProcess* parent, CScn* scn);
    // The live battle player-state menu (spBpsState), or NULL.
    static CMenuBattlePlayerState* getInstance();
    static void queueReward(int id, u32 exp, u32 ap, u32 pp); // name-guess
};

struct CMenuBattleRewardQueue;
