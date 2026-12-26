#pragma once

#include <types.h>
#include <cstring>
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "kyoshin/cf/IBattleEvent.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/chain/CVisionTell.hpp"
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
        /* 0x04 */ f32 mTimeLeft; // 0x04 seconds; stands still while an actor has the status DOWN or FAINT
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
        s32 hasNamedEnemy(s32 named); // CActorParam::mNamed
        // The two sides of the script command voiceEvent. name-guess
        void startVoiceEvent();
        void endVoiceEvent();
        void clearHateOf(cf::CfObjectActor* target);
        void endBattle();          // name-guess
        void onEnemiesGone();      // name-guess
        bool isBattleMember(cf::CfObjectActor* actor);
        void giveEndlessStatus(cf::CfObjectActor* actor, u16 id); // name-guess
        int getDefeatCount(int key);
        void applyTimeScale(f32 value, int flags);
        void carryOutEffect(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move);
        // name-guess: applies an event of a move or status to the target, 0 when it has no effect. giver and move may be null.
        s32 applyBattleEvent(cf::CfObjectActor* giver, cf::CfObjectActor* target, cf::CBattleStateEntry* evt,
                             cf::CActorMove* move);
        inline void emitHitStatus(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move,
                                  cf::CBattleStateEntry& ev, s32 bonus, u32 status, u16 id, s32 value, bool periodic);
        s32 markImmune(cf::CfObjectActor* actor, cf::CBattleStateEntry* evt, cf::CActorMove* move);
        s32 markResisted(cf::CfObjectActor* actor, cf::CBattleStateEntry* evt, cf::CActorMove* move);
        void runBattleEvent(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, cf::CActorMove* move);
        void preCalcTotalDamage(cf::CfObjectActor* actor, f32* outDamage, u32* outCount);
        void previewBattleDamage(CVisionSub* vision, cf::CfObjectActor* attacker, f32* outDamage, s32* outHits);
        void onActorDefeated(cf::CfObjectActor* target, cf::CfObjectActor* attacker, cf::CActorMove* move);
        CfObjectActor* getFirstActor();
        CfObjectActor* getNextActor(CfObject* obj);
        void removeEnemies(); // name-guess
        s32 workOutEvent(cf::CfObjectActor* giver, cf::CfObjectActor* target, cf::CBattleStateEntry* evt, cf::CActorMove* move);
        void update();
        void registerBattleActor(cf::CfObjectActor* actor);
        void unregisterBattleActor(cf::CfObjectActor* target);
        void startMove(cf::CfObjectActor* actor, u32 param);
        void broadcastHate(cf::CfObjectActor* target, s32 fixed, s32 timed1, s32 timed2, s32 checkId, u32 id);
        // Applies an event an actor causes itself and shows it. name-guess
        void applySelfEvent(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, u32 id, u32 arg = 0);
        void clearActorStatus(cf::CfObjectActor* actor, u32 id);
        // name-guess, after the callers: what raises or lowers the tension, rows of sTensionEvents.
        enum TensionEvent {
            TENSION_EVENT_BATTLE_START_BEST = 0, // start of a chain, or of a battle with the best result in the zeal menu
            TENSION_EVENT_BATTLE_START = 1,
            TENSION_EVENT_FIRST_HIT_BACK = 2, // the first attack of the battle comes from behind
            TENSION_EVENT_CRITICAL = 3,
            TENSION_EVENT_ARTS_ON_DOWN = 4,
            TENSION_EVENT_ARTS_ON_FAINT = 5, // or on a sleeping target
            TENSION_EVENT_ENCOURAGED = 6, // ENCO
            TENSION_EVENT_HELPED = 7, // AWAKE and HELP
            TENSION_EVENT_ARTS_USED = 0xB,
            TENSION_EVENT_MISSED = 0xC,
            TENSION_EVENT_BLOCKED = 0xD, // or the status was resisted
            TENSION_EVENT_GUARDED = 0xE,
            TENSION_EVENT_DOWN = 0x11, // also by sleep, sway and faint
            TENSION_EVENT_BLOWN_AWAY = 0x13,
            TENSION_EVENT_KNOCKED_BACK = 0x14,
            TENSION_EVENT_DEBUFF = 0x15,
            TENSION_EVENT_CRITICAL_TAKEN = 0x16,
            TENSION_EVENT_VISION_DEAD = 0x17, // these five follow VisionChange
            TENSION_EVENT_VISION_STOPPED = 0x18,
            TENSION_EVENT_VISION_TARGET = 0x19,
            TENSION_EVENT_VISION_DAMAGE = 0x1A,
            TENSION_EVENT_VISION_DOWN = 0x1B
        };
        // Changes the tension of the actor, of the other one or of the party by the row of the event and `bonus`.
        void applyTensionEvent(cf::CfObjectActor* actor, cf::CfObjectActor* other, TensionEvent event, s32 bonus);
        // name-guess: a move is worked out first, which only changes the move, so that a vision can do it as well, and
        // carried out when it hits. Both go by the type of the art: a blow, an effect (heals, statuses) or an aura.
        void workOutMove(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void workOutBlow(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void workOutEffect(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void workOutAura(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void rollHit(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void calcMoveDamage(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move); // name-guess
        void workOutEvents(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void carryOutMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move);
        void carryOutBlow(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move);
        void carryOutAura(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move);
        void hitTargets(cf::CfObjectActor* actor);

        u32 getPartyActorCount() const {
            return mPartyActors.size();
        }

        bool isBattleActor(CfObjectActor* actor) {
            return mActors.find(actor) != mActors.end();
        }

        // True while a chain attack is running (chain phase 1..0x18).
        bool isChainActive() const {
            return mChain.isRunning();
        }

        // name-guess: factor on what a target gets back when it is healed. Static, as callers outside the class pass no
        // object.
        static float getHealRate(CfObjectActor* giver, CfObjectActor* target, CActorMove* move);

        // name-guess: whether the actor can't take part in the running chain.
        static bool isOutOfChain(CfObjectActor* actor) {
            return !getInstance()->mChain.canAct(actor);
        }

        // name-guess: whether a member has the turn that a vision gives, tested as not idle.
        static bool isVisionTellRunning() {
            bool idle = getInstance()->mVisionTell.mState == cf::CVisionTell::STATE_IDLE;
            return !idle;
        }

        reslist<CfObjectActor*> mActors; //0x4 all actors of the battle
        reslist<CfObjectActor*> mPartyActors; //0x24
        reslist<CfObjectActor*> mEnemyActors; //0x44
        reslist<IBattleEvent*> mBattleEventList; //0x64
        u32 mFlags; // 0x84 BattleFlag
        float mTimeScaleLeft; // 0x88 seconds until resetTimeScale
        u32 mTimeScaleTargets; // 0x8C what mTimeScale applies to, TimeScaleTarget
        float mTimeScale; // 0x90 speed set by setTimeScale, 1 = normal
        DefeatCounts mDefeats; // 0x94
        CPartyGauge mPartyGauge; //0x194 party gauge (script clearPartyGauge)
        CArtsComboTimer mArtsCombo; //0x19C
        CChain mChain; //0x1A8
        CVisionTell mVisionTell; //0x20C8 turn given to a member during a vision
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

