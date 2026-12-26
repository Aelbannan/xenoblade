#pragma once

#include <types.h>

struct CTagProcessor;
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn.hpp"
#include <nw4r/lyt/lyt_layout.h>
#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/menu/CArtsSelectState.hpp"

namespace cf { class CfObjectModel; class CfObjectEff; }

// The arts palette of the battle screen: eight arts and the talent slot in the middle.
class CMenuArtsSelect : public IUIBattle,
                        public IWorkEvent,
                        public IScnRender,
                        public cf::IObjectInfo {
public:
    CMenuArtsSelect(CScn* scn);
    virtual ~CMenuArtsSelect();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    // The gauge effect tells when it is gone.
    virtual void releaseEffect(cf::CfObjectEff* eff);

    void updateOpen();
    void showTalentText();
    void showSlotHelp();
    void stepConfirmAnim();
    void placeCursor(nw4r::lyt::Pane* pane);
    bool isTalentGaugeReady();
    void cancelSelect();
    void showModeText();
    void showArtText();
    void selectTarget();
    void stepConfirmed();
    void stepGaugeFill();
    void updateSlotRecast(s32 i);
    void stepGaugeFull();
    void updateSlotGauge(s32 index);
    void updateSlotHighlight(s32 index);
    void stepLock(s32 index);
    void showTalentArtText();
    void updateTalentIcon();
    bool isSlotOutOfRange(s32 index);
    int checkSlotBlocked(s32 index); // nonzero when the slot is blocked
    void updateArts();
    void findPanes();
    bool shouldClose();
    int checkRecast();
    int checkTalentUse();

    static void clearGaugeEffect();
    static CMenuArtsSelect* create(CProcess* parent, CScn* scn);
    static void setDisabled();
    static bool isFinished();
    static CMenuArtsSelect* getInstance();
    static bool isCreated();
    static bool isAvailable();
    static bool isInteractable();
    static CArtsSelectState* getSelectState();
    static void createGaugeEffect();
    static bool isGaugeEffectGone();
    static void playGlow();

    CScn* mScn; // 0x64
    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x68 the common UI archive
    CLayoutRegion mMemRegion; // 0x6C
    CArtsSelectState mSelState; // 0x7C the confirmed selection
    u8 pad_7F;
    nw4r::lyt::Layout* mBaseLayout; // 0x80
    nw4r::lyt::AnimTransform* mBaseAnimIn; // 0x84
    nw4r::lyt::AnimTransform* mBaseAnimOut; // 0x88
    nw4r::lyt::Layout* mCursorLayout; // 0x8C
    nw4r::lyt::AnimTransform* mCursorAnimOn; // 0x90
    nw4r::lyt::AnimTransform* mCursorAnimLoop; // 0x94
    nw4r::lyt::Layout* mTalentGaugeLayout; // 0x98
    nw4r::lyt::AnimTransform* mTalentGaugeAnimFull; // 0x9C
    nw4r::lyt::AnimTransform* mTalentGaugeAnimFullIn; // 0xA0
    nw4r::lyt::Layout* mGaugeLayouts[8]; // 0xA4 recast gauge of each slot
    nw4r::lyt::AnimTransform* mGaugeAnimFull[8]; // 0xC4
    nw4r::lyt::AnimTransform* mGaugeAnimFullIn[8]; // 0xE4
    nw4r::lyt::Layout* mLockLayouts[9]; // 0x104 the art can't be used
    nw4r::lyt::AnimTransform* mLockAnimIn[9]; // 0x128
    nw4r::lyt::AnimTransform* mLockAnimOut[9]; // 0x14C
    nw4r::lyt::Layout* mRangeLayouts[9]; // 0x170 the target is out of range
    nw4r::lyt::AnimTransform* mRangeAnimIn[9]; // 0x194
    nw4r::lyt::Layout* mKizunaLayouts[9]; // 0x1B8 glow of all slots (CMenuArtsSelect::playGlow)
    nw4r::lyt::AnimTransform* mKizunaAnim[9]; // 0x1DC
    nw4r::lyt::Pane* mArtsPanes[9]; // 0x200 entry 0 is the talent slot
    nw4r::lyt::Pane* mIconPanes[9]; // 0x224
    nw4r::lyt::Pane* mRefPanes[9]; // 0x248
    nw4r::lyt::Pane* mHelpPanes[7]; // 0x26C..0x284 the panes around the help text
    u8 unk288; // 0x288
    u8 mArtRuns[8]; // 0x289..0x290 the action of the art is running (name-guess)
    u8 mTalentArtRuns; // 0x291 the talent art and no other is running (name-guess)
    u8 pad_292[0x294 - 0x292];
    CTagProcessor* mTagProcessor; // 0x294 of the help text
    s32 mState; // 0x298 a State, WAIT to CONFIRMED
    s32 mTalentGaugeState; // 0x29C a State, GAUGE_*
    s32 mGaugeStates[8]; // 0x2A0 State, GAUGE_*
    s32 mLockStates[9]; // 0x2C0 State, LOCK_*
    s32 mRangeStates[9]; // 0x2E4 State, RANGE_*
    u32 mDrawFlags; // 0x308 DrawFlag, and from bit 8 on a bit per slot that shows an art
    u16 mKizunaFlags; // 0x30C bit per slot: the glow is drawn (name-guess)
    u8 pad_30E[0x310 - 0x30E];
    u32 mLockFlags; // 0x310 three bits per slot: draw (0-8), animate (9-17), drawn last frame (18-26)
    u32 mRangeFlags; // 0x314 as mLockFlags
    u32 mGaugeFlags; // 0x318 as mLockFlags
    s32 mPartyCount; // 0x31C
    u8 mHoldMode; // 0x320 keeps TALENT_MODE_BATTLE_START until ACTOR_STATE_COMMAND ends (name-guess)
    u8 pad_321[0x324 - 0x321];
    s32 mSlot; // 0x324 0 to 8; 4 is the talent slot
    // mTalentMode (name-guess), after what the choice makes the player do. Nothing stores 7.
    enum TalentMode {
        TALENT_MODE_BATTLE_START = 0,
        TALENT_MODE_BATTLE_END = 1, // in battle: runs away
        TALENT_MODE_LURE = 2,       // lures the target alone out of its group
        TALENT_MODE_CHAIN = 3,
        TALENT_MODE_ARTS = 4,       // the talent art
        TALENT_MODE_7 = 7
    };

    s32 mTalentMode; // 0x328 what the talent slot does, a TalentMode
    u32 unk32C; // 0x32C
    s32 mTargetIndex; // 0x330 (name-guess)
    bool mOpenMainMenu; // 0x334 the button for the main menu was pressed: the palette closes (name-guess)
    u8 mHasMonadoArts; // 0x335 Shulk's Monado arts are out (name-guess)
    bool mDisabled; // 0x336 set by CMenuArtsSelect::setDisabled: the palette closes (name-guess)
    u8 mSlotRecharged[0x340 - 0x337]; // name-guess
    u16 mMonadoArtsId; // 0x340 the art of Shulk whose Monado arts are shown (name-guess)
    u8 pad_342[0x344 - 0x342];
    f32 mConfirmTimer; // 0x344 frames in ARTS_SELECT_CONFIRMED (name-guess)
    u8 mBattleStarted; // 0x348 ACTOR_STATE_IN_BATTLE has been seen (name-guess)
    // name-guess: bits of mDrawFlags.
    enum DrawFlag {
        DRAW_GAUGE_ANIMATE = 0x1, // the talent gauge has changed
        DRAW_GAUGE = 0x2, // the talent gauge is drawn
        DRAW_GAUGE_FIRST = 0x4, // the gauge follows for the first time: a full one skips "_full_in"
        DRAW_GAUGE_DRAWN = 0x8, // it was drawn before
        DRAW_BASE_ANIMATE = 0x10,
        DRAW_BASE_CHANGED = 0x20, // a slot got or lost its art
        DRAW_BASE_DRAWN = 0x40, // the base layout was drawn before
        DRAW_CLOSING = 0x80
    };

    // One numbering for the menu, the gauges, the lock and the range marks. Names after the
    // animation that runs or the input that is read (name-guess).
    enum State {
        ARTS_SELECT_WAIT = 0,
        ARTS_SELECT_OPENING = 1,
        ARTS_SELECT_OPEN = 2,
        ARTS_SELECT_CLOSING = 3,
        ARTS_SELECT_CONFIRM_ANIM = 4, // a talent mode was picked
        ARTS_SELECT_TARGET_OPENING = 5, // the target cursors appear
        ARTS_SELECT_TARGET_SELECT = 6,
        ARTS_SELECT_TARGET_CLOSING = 7, // the target cursors leave
        ARTS_SELECT_CONFIRMED = 8, // the selection stands until it is used, 10 frames at most
        ARTS_SELECT_GAUGE_FILL = 9, // the gauge follows the recast
        ARTS_SELECT_GAUGE_FULL_IN = 10, // "_full_in" plays once
        ARTS_SELECT_GAUGE_FULL = 11, // "_full" loops
        ARTS_SELECT_LOCK_OFF = 12, // the slot can be used
        ARTS_SELECT_LOCK_IN = 13, // "_in"
        ARTS_SELECT_LOCK_ON = 14,
        ARTS_SELECT_LOCK_OUT = 15, // "_out"
        ARTS_SELECT_RANGE_OFF = 16, // the target is in range
        ARTS_SELECT_RANGE_IN = 17, // "_in"
        ARTS_SELECT_RANGE_ON = 18,
        ARTS_SELECT_RANGE_OUT = 19 // "_in" backwards
    };

    // mSlot of the talent art in the middle; the arts after it are one lower in the set.
    enum { SLOT_TALENT = 4 };

    static CMenuArtsSelect* spInstance;
    // The gauge effect while it lives.
    static cf::CfObjectEff* spGaugeEffect;
};

