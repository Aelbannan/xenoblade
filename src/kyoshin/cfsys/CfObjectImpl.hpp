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

// The part of a CfObject that differs by its kind; it also receives the events of its actions
// (CActParamAnim::setEventReceiver):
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
    CfObjectImplMove() : mMoveObject(nullptr), mActor(nullptr), mLinkEff(nullptr) {}
    virtual ~CfObjectImplMove() {}

    // IActParamEvent overrides.
    virtual void onHit(CActParamAnim* src);
    virtual void onEffect(CActParamAnim* src, const ActParamEffectRec* rec);
    virtual void onRequest(CActParamAnim* src, const ActParamRequestRec* rec);
    virtual void onSound(CActParamAnim* src, const ActParamSoundRec* rec);
    virtual void onCamShake(CActParamAnim* src, ActParamCamShakeRec* rec);
    virtual void onSetColi(CActParamAnim* src, u32 enabled);
    virtual void onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo);
    // CfObjectImpl overrides.
    virtual void setObject(CfObject* obj);
    virtual void changeTarget(u32 id);
    virtual void onModelReady();
    virtual void onJoinBattle();
    virtual void onLeaveBattle();
    virtual void findTarget();
    virtual void onTargetChanged(u32 id);
    virtual void onStatusStart(const CBattleStateEntry* entry);
    virtual void onStatusEnd(const CBattleStateEntry* entry);
    virtual void startStatusEffect(u32 id);
    virtual void stopStatusEffect(u32 id);
    virtual void stopEndedStatusEffect(u32 id);
    virtual void init();
    virtual void update();
    virtual void vfuncA8(const ml::CVec3* vec) {}
    virtual void release();
    virtual void addModelCallback();

    virtual void updateBattle();                  // +0xD4
    virtual void updateTarget();                // +0xD8
    virtual void updateTalkWindow();                          // +0xDC
    virtual void updateGroundContact();                // +0xE0
    virtual CCharEffect* getCharEffect() = 0;       // +0xE4
    virtual void execCallback(CScnItemModelNw4r* model);        // +0xE8
    virtual void releaseEffect(CfObjectEff* eff);   // +0xEC (IObjectInfo slot 1)

    // name-guess: non-virtual helpers.
    inline void setHideWhenCulled(bool enable); // CfObjectImplMove.cpp
    void applyHideWhenCulled(bool enable);
    void playSplash();
    inline void endMoveStatus(); // CfObjectImplMove.cpp
    inline void removeLinkEffect(); // CfObjectImplMove.cpp
    inline void resumeVisionMove(); // CfObjectImplMove.cpp
    inline void endStatus(u32 id); // CfObjectImplMove.cpp
    // name-guess: weapon model 0 or 1 of the object, null when it has none.
    ::CScnItemModel* getAttachModel(int i) const; // inline, CfObjectImplMove.cpp
    // name-guess: matrix of a joint of the actor's model; the index is kept in mNeckJoint.
    inline ml::CMat34* getJointMtx(const char* name);
    inline void playContactSound(int sndId); // CfObjectImplMove.cpp
    void playFootContact(const ActParamRequestRec* rec);
    void playBodyImpact(const ActParamRequestRec* rec);

    cf::CfObjectMove* mMoveObject;       // 0x14 (the object, getMoveObject)
    cf::CfObjectActor* mActor;              // 0x18 (the object, when it is an actor)
    CfObjectEff* mLinkEff;           // 0x1C name-guess: the ring on the water around the object
    u32 mNeckJoint;                  // 0x20 name-guess: index of the neck joint, -1 = not looked up
    f32 mSplashWait;                 // 0x24 name-guess: time until the next splash
    CCharVoice mVoice;               // 0x28
};

class CfObjectImplPc : public CfObjectImplMove {
public:
    CfObjectImplPc() {
        mPartyCommand.reset();
        mPcEffect = nullptr;
        mAttackerCount = 0;
    }
    virtual ~CfObjectImplPc() {}

    virtual void init();                       // +0xA0
    virtual void release();                        // +0xAC
    virtual void updateBattle();                   // +0xD4
    virtual void updateTarget();                 // +0xD8
    virtual void execCallback(CScnItemModelNw4r* model);         // +0xE8
    virtual void onItemMount(CActParamAnim* parent, int kind, int index); // +0x0C
    virtual void onEffect(CActParamAnim* src, const ActParamEffectRec* rec);       // +0x14
    virtual void onRequest(CActParamAnim* src, const ActParamRequestRec* rec); // +0x18
    virtual void onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo); // +0x28
    virtual void onJoinBattle();                  // +0x78
    virtual void onLeaveBattle();                 // +0x7C
    virtual void onStatusStart(const CBattleStateEntry* entry); // +0x88
    virtual void onStatusEnd(const CBattleStateEntry* entry); // +0x8C
    virtual void stopEndedStatusEffect(u32 id);                // +0x98
    virtual void stopStatusEffect(u32 id);               // +0x94
    virtual void onTargetChanged(u32 id);    // +0x84
    virtual void onModelReady();                    // +0x74
    virtual CCharEffect* getCharEffect();            // +0xE4

    // New virtuals (name-guess).
    virtual void onZealSuccess(u32 result);                     // +0xF0
    virtual void onZealFail();                            // +0xF4
    virtual void setActTargetId(u32 value);             // +0xF8
    virtual u32 getActTargetId() { return mActTargetId; }  // +0xFC

    // name-guess: non-virtual helpers.
    void applyBattleStartSkills();
    int countAttackers();
    void createPcEffect(int slot, CfObjectModel* target, int effectId, u16 interval, u8 flags);

    CCharEffectPc mEffect;         // 0x68
    CfPartyCommandPick mPartyCommand;  // 0x368 what the player can tell a member now
    IPcEffect* mPcEffect;          // 0x378 (CPcEffect07's +4 interface, set for entry 7)
    u32 mAttackerCount;                 // 0x37C enemies that aim at the character
    u32 mActTargetId; // 0x380 name-guess: target of the command FISHING, see onRequest
};

class CfObjectImplWalker : public CfObjectImplPc {
public:
    CfObjectImplWalker() {}

    virtual void init();                       // +0xA0
    virtual void update();                      // +0xA4
    virtual void updateBattle();                   // +0xD4
    virtual void updateTarget();                 // +0xD8
    virtual void updateTalkWindow();                           // +0xDC
    virtual void onHit(CActParamAnim* src);           // +0x10
    virtual void onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo); // +0x28
    virtual void onJoinBattle();                  // +0x78
    virtual void onLeaveBattle();                 // +0x7C
    virtual void onTalkRequested();             // +0x9C
    // New slots (name-guess), in declaration order.
    virtual void startExchangeTalk();                   // +0x100
    virtual void changeTarget(u32 id);       // +0x70
    virtual void startTboxOpening();                    // +0x104
    virtual void onZealSuccess(u32 result);                     // +0xF0
    virtual void onZealFail();                            // +0xF4
    virtual ~CfObjectImplWalker();

    // name-guess: non-virtual helpers.
    void updateTargetSelection();
    void hideOtherNpcs();
    int stepPartyTalk(int talkId, int hasPresetPartner);
    int stepExchangeTalk(int, int);
    void updateTboxOpening();

    int mTalkId;  // 0x384 talk id being played (0 = none)
    int mTalkStep;  // 0x388 PartyTalkStep or ExchangeTalkStep, by FLAG_PARTY_TALK and FLAG_EXCHANGE_TALK
    int mTalkRow;  // 0x38C bdat row of the running talk
    int mIsHighReply;  // 0x390 the reply is the "high" one
    u32 mTalkPartnerId;  // 0x394 object id of the talk partner
    int mHasPresetPartner;  // 0x398 the partner is preset
    u8 mIsOpeningTbox; // 0x39C a chest is being opened (CfGameManager::mOpenTboxId)
    f32 mDownTimer; // 0x3A0 frames since the walker went down; game over after 60 seconds

    // name-guess: the steps of stepPartyTalk.
    enum PartyTalkStep {
        PARTY_TALK_START = 0,
        PARTY_TALK_ANSWER = 1,
        PARTY_TALK_REPLY = 2,
        PARTY_TALK_END = 3
    };

    // name-guess: the steps of stepExchangeTalk.
    enum ExchangeTalkStep {
        EXCHANGE_TALK_START = 0,
        EXCHANGE_TALK_OPEN_WINDOW = 1,
        EXCHANGE_TALK_WINDOW_CLOSED = 2,
        EXCHANGE_TALK_PRESENT = 3,
        EXCHANGE_TALK_GOODBYE = 4,
        EXCHANGE_TALK_END = 5
    };
};

class CfObjectImplNpc : public CfObjectImplMove {
public:
    CfObjectImplNpc() {}
    virtual ~CfObjectImplNpc();

    virtual void onModelReady();           // +0x74
    virtual void init();              // +0xA0
    virtual void update();             // +0xA4
    virtual void vfuncA8(const ml::CVec3* vec); // +0xA8
    virtual void release();               // +0xAC
    virtual void addModelCallback();             // +0xB0
    virtual void updateTalkWindow();                  // +0xDC
    virtual CCharEffect* getCharEffect();   // +0xE4

    CCharEffectNpc mEffect; // 0x68
    s16 mMouthScaleIndex;         // 0x368 index in NpcResNames and sNpcMouthScales, -1 when none
};

class CfObjectImplObj : public CfObjectImplMove {
public:
    CfObjectImplObj() {}
    virtual ~CfObjectImplObj();

    virtual void onRequest(CActParamAnim* src, const ActParamRequestRec* rec); // +0x18
    virtual void init();                                      // +0xA0
    virtual void addModelCallback();                                     // +0xB0
    virtual void updateBattle();                                  // +0xD4
    virtual CCharEffect* getCharEffect();                           // +0xE4

    void showPart(u32 idx); // name-guess

    CCharEffectObj mEffect;     // 0x68
    CPartsChange mPartsChange;  // 0x368
};

class CfObjectImplEne : public CfObjectImplMove, private CScheduleChild {
public:
    CfObjectImplEne() : mArrowEffect(nullptr) {}
    virtual ~CfObjectImplEne();

    virtual void onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo); // +0x28
    virtual void onJoinBattle();                 // +0x78
    virtual void onTargetChanged(u32 id);   // +0x84
    virtual void init();                      // +0xA0
    virtual void update();                     // +0xA4
    virtual void release();                       // +0xAC
    virtual void updateBattle();                  // +0xD4
    virtual CCharEffect* getCharEffect();           // +0xE4
    virtual void execCallback(CScnItemModelNw4r* model);        // +0xE8
    virtual int callGroupToBattle();                // +0x100 name-guess
    virtual void OnScheduleDelete(CSchedule* pSchedule); // +0x104

    // name-guess: called by update (`create` 1) and execCallback (0).
    int syncTargetArrow(int create);

    CCharEffectEne mEffect;   // 0x6C
    CSchedule* mArrowEffect;  // 0x36C name-guess: the arrow that shows the target
};

// Impl of a treasure box (name-guess for its own members).
class CfObjectImplTbox : public CfObjectImplMove {
public:
    typedef void (CfObjectImplTbox::*StateFn)();

    CfObjectImplTbox() : mState(0) { mField70 = 0; }
    virtual ~CfObjectImplTbox();

    virtual void init();
    virtual void release();
    virtual void update();
    virtual void releaseEffect(CfObjectEff* eff);
    // A box has no effects.
    virtual CCharEffect* getCharEffect() { return nullptr; }

    // name-guess: these four.
    void setGlowSignal(s16 signal);
    void updateOnLand();
    void updateInWater();
    void startGlow();

    // The updates, indexed by mState.
    static StateFn sStateFuncs[2];

    u32 pad_68;            // 0x68
    u32 mState;            // 0x6C
    u32 mField70;          // 0x70
    CfObjectEff* mGlow;   // 0x74 the effect that shows the box
    s16 mGlowSignal;       // 0x78 last signal given to mGlow: 1 during a battle, 2 else
};

} // namespace cf
