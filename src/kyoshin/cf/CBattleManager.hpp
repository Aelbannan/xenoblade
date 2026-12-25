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
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "monolib/util/reslist.hpp"

// Lean public header: the class plus the types it holds by value. The
// CBattleManager.cpp-only views and C-linkage imports live in
// kyoshin/cf/CBattleManagerImports.hpp.

namespace cf {
    class CfObject;
    struct CBattleStateEntry;
    struct CActorMove;
    class CActorParam;
    class CfObjectActor;
    class CfObjectEff;
}

namespace cf{
    class UnkClass_80192BF4 {
    public:
        UnkClass_80192BF4();
        void reset();
        void refreshAccum(CActorParam* obj);
        void updateTimer();

        /* 0x00 */ u32 mCount; // 0x00 restarts while the time ran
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

        static void getBattleStateA();
        static void getBattleStateB();
        void resetBattleState();
        void setObserving(u32 value);
        void countDefeat(s32 key);
        s32 findActorByKind(s32 kind);
        void raiseBattleFlag10();
        void dropBattleFlag10();
        void sendActorEvent(cf::CfObjectActor* arg1);
        void refreshChainEnum();
        void onActorsEmpty();
        bool listHasValue(cf::CfObjectActor* actor);
        void clearEventNotify(cf::CfObjectActor* actor, u16 subId);
        int getDefeatCount(int key);
        void applyTimeScale(f32 value, int flags);
        void processBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* arg5, cf::CActorMove* move);
        // Applies an event of a move or status of pc to acc, 0 when it has no effect. name-guess
        s32 applyBattleEvent(cf::CfObjectActor* pc, cf::CfObjectActor* acc, cf::CBattleStateEntry* evt, cf::CActorMove* tgt);
        s32 applyHitStop9(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target);
        s32 applyHitStop10(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target);
        void runBattleEvent(cf::CfObjectActor* accessor, cf::CBattleStateEntry* event, cf::CActorMove* target);
        void preCalcTotalDamage(cf::CfObjectActor* actor, f32* outDamage, u32* outCount);
        void previewBattleDamage(CVisionSub* actor, cf::CActorParam* obj, f32* outDamage, s32* outFlag);
        void spreadChainArtsHits(cf::CfObjectActor* target, cf::CfObjectActor* attacker, cf::CActorMove* move);
        CfObjectActor* getFirstActor();
        CfObjectActor* getNextActor(CfObject* obj);
        void markList3ActorsFlag40();
        s32 emitBattleMoveEvents(cf::CfObjectActor* actorA, cf::CfObjectActor* actorB, cf::CBattleStateEntry* evt, cf::CActorMove* stat);
        void update();
        void registerBattleActor(cf::CfObjectActor* actor);
        void unregisterBattleActor(cf::CfObjectActor* target);
        void initBattleActorState(cf::CfObjectActor* actor, u32 param);
        void broadcastBattleDamage(cf::CfObjectActor* target, s32 arg2, s32 arg3, s32 arg4, s32 checkId, u32 id);
        // Applies an event an actor causes itself and shows it. name-guess
        void applySelfEvent(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, u32 id, u32 arg = 0);
        void clearActorStatus(cf::CfObjectActor* actor, u32 id);
        void applyTensionEvent(cf::CfObjectActor* obj1, cf::CfObjectActor* obj2, s32 idx, s32 addVal);
        void dispatchBattleAI(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move);
        void setupBattleMove(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move);
        void handleBattleMoveEvent(cf::CfObjectActor* attacker, cf::CfObjectActor* enemy, cf::CActorMove* move);
        void handleMoveType45(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move);
        void prepareBattleMove(cf::CfObjectActor* arg1, cf::CfObjectActor* arg2, cf::CActorMove* move);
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
            bool idle = getInstance()->mChainState.mState == 0;
            return !idle;
        }

        //0x0: vtable

        reslist<CfObjectActor*> mActorList1; //0x4
        reslist<CfObjectActor*> mActorList2; //0x24
        reslist<CfObjectActor*> mActorList3; //0x44
        reslist<IBattleEvent*> mBattleEventList; //0x64
        u32 mFlags; // 0x84: 2 = a script observes the battle and beaten enemies are counted
        float mTimeScaleLeft; // 0x88 seconds until resetTimeScale
        u32 mTimeScaleTargets; // 0x8C what mTimeScale applies to, bits of applyTimeScale
        float mTimeScale; // 0x90 speed set by setTimeScale, 1 = normal
        DefeatCounts mDefeats; // 0x94
        UnkClass_8018C5FC mPartyGauge; //0x194 party gauge (script clearPartyGauge)
        UnkClass_80192BF4 unk19C; //0x19C
        CChain mChain; //0x1A8
        CChainState mChainState; //0x20C8 display of the chain attack; name-guess
        CSuddenCommu mSuddenCommu; //0x216C
        CVision mVision; //0x219C

    protected:
        // (spInstance is the real static member declared above)
    };
}

// Both are emitted in the first file that calls them: CtrlEnemy and CfGameManager.
inline void cf::CBattleManager::setFlag(u32 mask, u32 enable) {
    if (enable) mFlags |= mask;
    else mFlags &= ~mask;
}
inline s32 cf::CBattleManager::checkFlag(u32 mask) { return (mFlags & mask) != 0; }

