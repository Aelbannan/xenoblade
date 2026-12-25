#pragma once

#include <types.h>
#include <cstring>
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "kyoshin/cf/IBattleEvent.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "monolib/util/reslist.hpp"

namespace cf {
    class CfObject;
    struct CBattleStateEntry;
    struct CActorMove;
    class CActorParam;
    class CfObjectActor;
    class CfObjectEff;
}

namespace cf{
    // name-guess: the time in which the next art of a party member has to follow, and the arts that did. The longer
    // the higher the tension of the member. Nothing reads the result.
    class CArtsComboTimer {
    public:
        CArtsComboTimer();
        void reset();
        void countArts(CActorParam* obj);
        void updateTimer();

        /* 0x00 */ u32 mCount; // 0x00 arts used before the time was over
        /* 0x04 */ f32 mTimeLeft; // 0x04 seconds; stands still while an actor has status 0x10 or 0xF
        /* 0x08 */ f32 mTime; // 0x08 what mTimeLeft started from
    };

    // name-guess: how many enemies of one kind were beaten.
    struct DefeatCount {
        s32 key;    // +0x00 row of the enemy table, 0 = free
        u8 count;   // +0x04
        u8 pad[3];  // +0x05..0x07
    };

    // name-guess: the enemies beaten while a script observes the battle (startObserve to endObserve).
    struct DefeatCounts {
        DefeatCounts(){
            // `end` is declared in front of `start` and set behind it: with initialisers the code changes.
            DefeatCount* end;
            DefeatCount* start = mCounts;
            end = mCounts + 32;
            do {
                std::memset(start, 0, sizeof(*start));
                start++;
            } while (start < end);
            clear();
        }

        void clear(){
            std::memset(mCounts, 0, sizeof(mCounts));
        }

        DefeatCount mCounts[32];
    };

    //size: 0x283D8
    class CBattleManager : public IFactoryEvent {
    public:
        // name-guess: bits of mFlags, named after their use.
        enum BattleFlag {
            BATTLE_FLAG_NO_ATTACK_YET = 0x1, // since the player joined
            BATTLE_FLAG_COUNTS_DEFEATS = 0x2, // a script observes the battle
            BATTLE_FLAG_VOICE_EVENT = 0x10,
            BATTLE_FLAG_VISION_ALWAYS = 0x100,
            BATTLE_FLAG_NO_VISION = 0x200, // script vision(false)
            BATTLE_FLAG_VISION_TIME_4 = 0x400, // seconds before the foreseen attack
            BATTLE_FLAG_VISION_TIME_300 = 0x800,
            BATTLE_FLAG_NO_ENEMY_SEARCH = 0x1000,
            BATTLE_FLAG_ROLLS_99 = 0x2000, // rolls 0 and 4 of a move
            BATTLE_FLAG_ROLLS_0 = 0x4000
        };

        // name-guess: what applyTimeScale slows down.
        enum TimeScaleTarget {
            TIME_SCALE_MAP_OBJECTS = 0x1,
            TIME_SCALE_ACTORS = 0x2, // with their effects
            TIME_SCALE_VISION = 0x4, // only the two actors of the vision
            TIME_SCALE_SCENE = 0x8,
            TIME_SCALE_EFFECT_TASK = 0x10,
            TIME_SCALE_CHAIN = 0x13, // during a chain attack: the objects, the actors and the effect task
            TIME_SCALE_VISION_EFFECTS = 0x20,
            TIME_SCALE_OTHER_EFFECTS = 0x40
        };

        CBattleManager();
        virtual ~CBattleManager(); //0x8
        virtual void FactoryEvent2(CfObject* obj); //0x10
        virtual void setFlag(u32 mask, u32 enable); //0x1C
        virtual void clearFlags(u32 mask); //0x20
        virtual void resetStateMask(); //0x24
        virtual s32 checkFlag(u32 mask); //0x28
        virtual int tryEngageVision(CfObjectActor* obj, CActorMove* move); //0x2C
        virtual int setupVision(CfObjectActor* obj, CfObjectActor* obj2); //0x30
        virtual void setTimeScale(float scale, float time, unsigned long targets); //0x34
        virtual void resetTimeScale(); //0x38
        virtual void detachVisionEffect(CfObjectEff* effect); //0x3C

        CVisionSub* getActiveVision();

        static CBattleManager* getInstance();
        CChain* getChain() { return &mChain; }
        CVision* getVision() { return &mVision; }
        // name-guess. Static, as the argument is copied before getInstance is called (applyDamage).
        static bool isVisionState(CVision::StateFunc state) { return getInstance()->mVision.mState == state; }
        static CBattleManager* spInstance;

        static void create();
        static void destroy();
        void resetBattleState();
        void setObserving(u32 value);
        void countDefeat(s32 key);
        s32 findActorByKind(s32 kind);
        // The two sides of the script command voiceEvent. name-guess
        void startVoiceEvent();
        void endVoiceEvent();
        void sendActorEvent(cf::CfObjectActor* target);
        void refreshChainEnum();
        void onActorsEmpty();
        bool isBattleMember(cf::CfObjectActor* actor);
        void clearEventNotify(cf::CfObjectActor* actor, u16 subId);
        int getDefeatCount(int key);
        void applyTimeScale(f32 value, int flags);
        void processBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move);
        // Applies an event of a move or status of pc to acc, 0 when it has no effect. name-guess
        s32 applyBattleEvent(cf::CfObjectActor* pc, cf::CfObjectActor* acc, cf::CBattleStateEntry* evt, cf::CActorMove* tgt);
        inline void emitHitStatus(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move,
                                  cf::CBattleStateEntry& ev, s32 bonus, u32 status, u16 id, s32 value, bool periodic);
        s32 markImmune(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target);
        s32 markResisted(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target);
        void runBattleEvent(cf::CfObjectActor* accessor, cf::CBattleStateEntry* event, cf::CActorMove* target);
        void preCalcTotalDamage(cf::CfObjectActor* actor, f32* outDamage, u32* outCount);
        void previewBattleDamage(CVisionSub* actor, cf::CfObjectActor* obj, f32* outDamage, s32* outFlag);
        void spreadChainArtsHits(cf::CfObjectActor* target, cf::CfObjectActor* attacker, cf::CActorMove* move);
        CfObjectActor* getFirstActor();
        CfObjectActor* getNextActor(CfObject* obj);
        void removeEnemies(); // name-guess
        s32 emitBattleMoveEvents(cf::CfObjectActor* actorA, cf::CfObjectActor* actorB, cf::CBattleStateEntry* evt, cf::CActorMove* stat);
        void update();
        void registerBattleActor(cf::CfObjectActor* actor);
        void unregisterBattleActor(cf::CfObjectActor* target);
        void initBattleActorState(cf::CfObjectActor* actor, u32 param);
        void broadcastHate(cf::CfObjectActor* target, s32 fixed, s32 timed1, s32 timed2, s32 checkId, u32 id);
        // Applies an event an actor causes itself and shows it. name-guess
        void applySelfEvent(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, u32 id, u32 arg = 0);
        void clearActorStatus(cf::CfObjectActor* actor, u32 id);
        void applyTensionEvent(cf::CfObjectActor* obj1, cf::CfObjectActor* obj2, s32 idx, s32 addVal);
        void dispatchBattleAI(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move);
        void setupBattleMove(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move);
        void handleBattleMoveEvent(cf::CfObjectActor* attacker, cf::CfObjectActor* enemy, cf::CActorMove* move);
        void handleMoveType45(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move);
        void prepareBattleMove(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void calcMoveDamage(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move); // name-guess
        void emitBattleEvents(cf::CfObjectActor* attacker_, cf::CfObjectActor* target_, cf::CActorMove* move_);
        void dispatchBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move);
        void updateBattleAction(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void followUpBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move);
        void evalBattleTarget(cf::CfObjectActor* actor);

        // mActorList2 holds the party-side actors (CfObject::mKindFlags & cf::CfObject::KIND_PC).
        u32 getPartyActorCount() const {
            return mActorList2.size();
        }

        // Whether the actor is in mActorList1.
        bool isBattleActor(CfObjectActor* actor) {
            return mActorList1.find(actor) != mActorList1.end();
        }

        // True while a chain attack is running (chain phase 1..0x18).
        bool isChainActive() const {
            u8 phase = mChain.mHead.mState;
            bool active = (cf::CHAIN_STATE_START <= phase && phase <= cf::CHAIN_STATE_END_VOICES);
            return active;
        }

        // Factor on the damage from statuses, chain and arts (obj attacks target with the move `source`). Static, as
        // callers outside the class pass no object.
        static float calcBattleDamage(CfObjectActor* obj, CfObjectActor* target, CActorMove* source);

        // name-guess: whether the actor can't take part in the running chain.
        static bool isOutOfChain(CfObjectActor* actor) {
            return getInstance()->mChain.ValidateTarget(actor) == 0;
        }

        // name-guess: whether a chain is running, tested as not idle.
        static bool isChainRunning() {
            bool idle = getInstance()->mChainState.mState == cf::CChainState::STATE_IDLE;
            return !idle;
        }

        reslist<CfObjectActor*> mActorList1; //0x4
        reslist<CfObjectActor*> mActorList2; //0x24
        reslist<CfObjectActor*> mActorList3; //0x44
        reslist<IBattleEvent*> mBattleEventList; //0x64
        u32 mFlags; // 0x84 BattleFlag
        float mTimeScaleLeft; // 0x88 seconds until resetTimeScale
        u32 mTimeScaleTargets; // 0x8C what mTimeScale applies to, TimeScaleTarget
        float mTimeScale; // 0x90 speed set by setTimeScale, 1 = normal
        DefeatCounts mDefeats; // 0x94
        CPartyGauge mPartyGauge; //0x194 party gauge (script clearPartyGauge)
        CArtsComboTimer mArtsCombo; //0x19C
        CChain mChain; //0x1A8
        CChainState mChainState; //0x20C8 display of the chain attack; name-guess
        CSuddenCommu mSuddenCommu; //0x216C
        CVision mVision; //0x219C

    protected:
    };
}

// Both are emitted in the first file that calls them: CtrlEnemy and CfGameManager.
inline void cf::CBattleManager::setFlag(u32 mask, u32 enable) {
    if (enable) mFlags |= mask;
    else mFlags &= ~mask;
}
inline s32 cf::CBattleManager::checkFlag(u32 mask) { return (mFlags & mask) != 0; }

