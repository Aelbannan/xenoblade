#pragma once

class CActInput;

#include <types.h>
#include "kyoshin/cfsys/CfObjectImplBase.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CCharEffect.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/scn/IScnItemModelCallback.hpp"
#include "kyoshin/cf/CfChainPick.hpp"

namespace ml { struct CMat34; }
namespace cf { class CfObjectActor; }

// The "impl" object to which a CfObject passes its action events
// (CfObject::attachEffect):
// CfObjectImpl : IActParamEvent
// CfObjectImplMove : also IScnItemModelCallback (private) and IObjectInfo
// CfObjectImplPc, CfObjectImplWalker : Pc
// CfObjectImplNpc, CfObjectImplObj, CfObjectImplTbox
// CfObjectImplEne : also CScheduleChild (private)
// The destructors up to CfObjectImplPc are inline, the others are in the files of their
// classes.

namespace cf { class CfObjectActor; class CfObjectMove; }

namespace cf {

class CfObject;
struct CBattleStateEntry;
class IPcEffect;

class CfObjectImplMove : public CfObjectImpl,
                         private IScnItemModelCallback,
                         public IObjectInfo {
public:
    CfObjectImplMove() : mDriver(nullptr), mActor(nullptr), mLinkEff(nullptr) {}
    virtual ~CfObjectImplMove() {}

    // IActParamEvent overrides.
    virtual void onBattleEntry(CActParamAnim* src);
    virtual void driveRequest(CActParamAnim* src, const CfMoveParam* param);
    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param);
    virtual void driveMoveSounds(CActParamAnim* src, const CfMoveSndParam* param);
    virtual void triggerCamShake(CActParamAnim* src, CfMoveCd460Arg* event);
    virtual void matchIdSetRegion(CActParamAnim* src, u32 region);
    virtual void driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId, u32 extra);
    // CfObjectImpl overrides.
    virtual void bindDriver(CfObject* obj);
    virtual void changeTarget(u32 id);
    virtual void startDispatch();
    virtual void sweepReposition();
    virtual void resetStateDriver();
    virtual void findTarget();
    virtual void syncBattleRoster(u32 id);
    virtual void dispatchStart(const CBattleStateEntry* entry);
    virtual void dispatchEvent(const CBattleStateEntry* entry);
    virtual void startStatusEffect(u32 id);
    virtual void stopStatusEffect(u32 id);
    virtual void stopEndedStatusEffect(u32 id);
    virtual void initFields();
    virtual void updateState();
    virtual void noopA8(const ml::CVec3* vec) {}
    virtual void resetFull();
    virtual void addModelCallback();

    virtual void onBattleChange();                  // +0xD4
    virtual void sweepMoveEffects();                // +0xD8
    virtual void updateTalkWindow();                          // +0xDC
    virtual void repositionEffect();                // +0xE0
    virtual CCharEffect* getCharEffect() = 0;       // +0xE4
    virtual void execCallback(CScnItemModelNw4r* model);        // +0xE8
    virtual void releaseEffect(CfObjectEff* eff);   // +0xEC (IObjectInfo slot 1)

    // name-guess: non-virtual helpers.
    inline void setHideWhenCulled(bool enable); // CfObjectImplMove.cpp
    void applyHideWhenCulled(bool enable);
    void presentEffect();
    inline void endMoveStatus(); // CfObjectImplMove.cpp
    inline void removeLinkEffect(); // CfObjectImplMove.cpp
    inline void resumeVisionMove(); // CfObjectImplMove.cpp
    inline void endStatus(u32 id); // CfObjectImplMove.cpp
    // name-guess: the driver's attached part model (0 or 1), NULL when absent.
    ::CScnItemModel* getAttachModel(int i) const; // inline, CfObjectImplMove.cpp
    // name-guess: matrix of a joint of the actor's model; the index is kept in mNeckJoint.
    inline ml::CMat34* getJointMtx(const char* name);
    inline void playContactSound(int sndId); // CfObjectImplMove.cpp
    void groundProbeA(const CfMoveReqParam* param);
    void groundProbeB(const CfMoveReqParam* param);

    cf::CfObjectMove* mDriver;       // 0x14 (bound object's move part, getMoveObject)
    cf::CfObjectActor* mActor;              // 0x18 (owning actor, when the driver has one)
    CfObjectEff* mLinkEff;           // 0x1C (attached effect; releaseEffect drops it)
    u32 mNeckJoint;                  // 0x20 name-guess: index of the neck joint, -1 = not looked up
    f32 mSplashWait;                 // 0x24 name-guess: time until the next splash
    CCharVoice mVoice;               // 0x28
};

class CfObjectImplPc : public CfObjectImplMove {
public:
    enum BattleState {
        PC_BATTLE_STATE_NONE = 0,
        PC_BATTLE_STATE_1 = 1,
        PC_BATTLE_STATE_2 = 2,
        PC_BATTLE_STATE_3 = 3,
        PC_BATTLE_STATE_4 = 4,
        PC_BATTLE_STATE_7 = 7,
        PC_BATTLE_STATE_8 = 8
    };

    CfObjectImplPc() {
        mChainPick.reset();
        mPcEffect = nullptr;
        mBattleActorCount = 0;
    }
    virtual ~CfObjectImplPc() {}

    virtual void initFields();                       // +0xA0
    virtual void resetFull();                        // +0xAC
    virtual void onBattleChange();                   // +0xD4
    virtual void sweepMoveEffects();                 // +0xD8
    virtual void execCallback(CScnItemModelNw4r* model);         // +0xE8
    virtual void onItemMount(CActParamAnim* parent, int kind, int index); // +0x0C
    virtual void driveRequest(CActParamAnim* src, const CfMoveParam* param);       // +0x14
    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param); // +0x18
    virtual void driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId, u32 extra); // +0x28
    virtual void sweepReposition();                  // +0x78
    virtual void resetStateDriver();                 // +0x7C
    virtual void dispatchStart(const CBattleStateEntry* entry); // +0x88
    virtual void dispatchEvent(const CBattleStateEntry* entry); // +0x8C
    virtual void stopEndedStatusEffect(u32 id);                // +0x98
    virtual void stopStatusEffect(u32 id);               // +0x94
    virtual void syncBattleRoster(u32 id);    // +0x84
    virtual void startDispatch();                    // +0x74
    virtual CCharEffect* getCharEffect();            // +0xE4

    // New virtuals (name-guess).
    virtual void onZealSuccess(u32 result);                     // +0xF0
    virtual void onZealFail();                            // +0xF4
    virtual void setActTargetId(u32 value);             // +0xF8
    virtual u32 getActTargetId() { return mActTargetId; }  // +0xFC

    // name-guess: non-virtual helpers.
    void battleStartEffects();
    int battleActorRecount();
    void createPcEffect(int a, CfObjectModel* b, int c, u16 d, u8 e);

    CCharEffectPc mEffect;         // 0x68
    CfChainPickResult mChainPick;  // 0x368 pickChainTarget record (mode / vision pick / target actor)
    IPcEffect* mPcEffect;          // 0x378 (CPcEffect07's +4 interface, set for entry 7)
    u32 mBattleActorCount;                 // 0x37C (battle-actor count)
    u32 mActTargetId; // 0x380 name-guess: target of action 0x1B
};

class CfObjectImplWalker : public CfObjectImplPc {
public:
    CfObjectImplWalker() {}

    virtual void initFields();                       // +0xA0
    virtual void updateState();                      // +0xA4
    virtual void onBattleChange();                   // +0xD4
    virtual void sweepMoveEffects();                 // +0xD8
    virtual void updateTalkWindow();                           // +0xDC
    virtual void onBattleEntry(CActParamAnim* src);           // +0x10
    virtual void driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId, u32 extra); // +0x28
    virtual void sweepReposition();                  // +0x78
    virtual void resetStateDriver();                 // +0x7C
    virtual void onTalkRequested();             // +0x9C
    // New slots (name-guess), in declaration order.
    virtual void tryStartBattle();                   // +0x100
    virtual void changeTarget(u32 id);       // +0x70
    virtual void startTboxOpening();                    // +0x104
    virtual void onZealSuccess(u32 result);                     // +0xF0
    virtual void onZealFail();                            // +0xF4
    virtual ~CfObjectImplWalker();

    // name-guess: non-virtual helpers.
    void dispatchBattleSub();
    void hideOtherNpcs();
    int stepPartyTalk(int battleId, int slot);
    int advanceBattleStep(int a, int b);
    void updateTboxOpening();

    int mTalkId;  // 0x384 talk id being played (0 = none)
    int mTalkStep;  // 0x388 talk step (PartyTalkStep)
    int mTalkRow;  // 0x38C bdat row of the running talk
    int mIsHighReply;  // 0x390 the reply is the "high" one
    u32 mTalkPartnerId;  // 0x394 object id of the talk partner
    int mHasPresetPartner;  // 0x398 the partner is preset
    u8 mIsOpeningTbox; // 0x39C a chest is being opened (CfGameManager::mOpenTboxId)
    f32 mDownTimer; // 0x3A0 frames since the walker went down; game over after 60 seconds

    enum PartyTalkStep {
        PARTY_TALK_STEP_0 = 0,
        PARTY_TALK_STEP_1 = 1,
        PARTY_TALK_STEP_2 = 2,
        PARTY_TALK_STEP_3 = 3,
        PARTY_TALK_STEP_4 = 4,
        PARTY_TALK_STEP_5 = 5
    };
};

class CfObjectImplNpc : public CfObjectImplMove {
public:
    CfObjectImplNpc() {}
    virtual ~CfObjectImplNpc();

    virtual void startDispatch();           // +0x74
    virtual void initFields();              // +0xA0
    virtual void updateState();             // +0xA4
    virtual void noopA8(const ml::CVec3* vec); // +0xA8
    virtual void resetFull();               // +0xAC
    virtual void addModelCallback();             // +0xB0
    virtual void updateTalkWindow();                  // +0xDC
    virtual CCharEffect* getCharEffect();   // +0xE4

    CCharEffectNpc mEffect; // 0x68
    s16 mTalkIndex;         // 0x368 (NpcResNames index, -1 when none)
};

class CfObjectImplObj : public CfObjectImplMove {
public:
    CfObjectImplObj() {}
    virtual ~CfObjectImplObj();

    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param); // +0x18
    virtual void initFields();                                      // +0xA0
    virtual void addModelCallback();                                     // +0xB0
    virtual void onBattleChange();                                  // +0xD4
    virtual CCharEffect* getCharEffect();                           // +0xE4

    void syncSlotState(u32 idx);

    CCharEffectObj mEffect;     // 0x68
    CPartsChange mPartsChange;  // 0x368
};

class CfObjectImplEne : public CfObjectImplMove, private CScheduleChild {
public:
    CfObjectImplEne() : mArrowEffect(nullptr) {}
    virtual ~CfObjectImplEne();

    virtual void driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId, u32 extra); // +0x28
    virtual void sweepReposition();                 // +0x78
    virtual void syncBattleRoster(u32 id);   // +0x84
    virtual void initFields();                      // +0xA0
    virtual void updateState();                     // +0xA4
    virtual void resetFull();                       // +0xAC
    virtual void onBattleChange();                  // +0xD4
    virtual CCharEffect* getCharEffect();           // +0xE4
    virtual void execCallback(CScnItemModelNw4r* model);        // +0xE8
    virtual int scanTimelineCount();                // +0x100
    virtual void OnScheduleDelete(CSchedule* pSchedule); // +0x104

    // name-guess: non-virtual helper shared by updateState and execCallback.
    int syncTargetArrow(int flag);

    CCharEffectEne mEffect;   // 0x6C
    CSchedule* mArrowEffect;  // 0x36C (direction-arrow effect, name-guess)
};

// Impl of a treasure box (name-guess for its own members).
class CfObjectImplTbox : public CfObjectImplMove {
public:
    typedef void (CfObjectImplTbox::*StateFn)();

    CfObjectImplTbox() : mState(0) { mField70 = 0; }
    virtual ~CfObjectImplTbox();

    virtual void initFields();
    virtual void resetFull();
    virtual void updateState();
    virtual void releaseEffect(CfObjectEff* eff);
    // A box has no effects.
    virtual CCharEffect* getCharEffect() { return nullptr; }

    void syncChildState(s16 state);
    void tickFalling();
    void tickLanded();
    void attachChildEffect();

    // Per-state tick handlers, indexed by mState.
    static StateFn sStateFuncs[2];

    u32 pad_68;            // 0x68
    u32 mState;            // 0x6C
    u32 mField70;          // 0x70
    CfObjectEff* mChild;   // 0x74 (attached child effect)
    s16 mChildState;       // 0x78 (last state sent to mChild)
};

} // namespace cf
