#pragma once

#include <types.h>
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfTime.hpp"

namespace cf{
    class CfObjectMove;
    class CfObjectActor;
    class CVS_THREAD;
    struct CActorMove;

    // Manager of the character voices in battle: the game tells it what happens, and it chooses who says something about
    // it. A line that nobody answers is played directly, a conversation is a thread (CVS_THREAD) in a small ring buffer.
    class CCharVoiceMan : public IFactoryEvent {
    public:
        CCharVoiceMan();
        virtual ~CCharVoiceMan();
        virtual void FactoryEvent2(CfObject* obj);

        static void create();
        static void flushAll();
        static void tick();
        static void noteMonadoArts(CfObjectActor* actor);
        static void noteVisionBreaker(CfObjectActor* attacker, CfObjectActor* target);
        static void destroy();
        static void setVoicePause(u8 paused);
        static void clearStoryLine();
        static void enqueueVisionStartVoice(CfObjectActor* actor, CfObjectActor* target);
        static void enqueueVisionTellVoice(CfObjectActor* actor, CfObjectActor* target);
        static void enqueueVisionBreakVoice(int change, CfObjectActor* actor, CfObjectActor* enemy);
        static void enqueueBattleBeginVoice(CfObjectActor* player);
        static void noteBattleBeginEnemy(CfObjectActor* enemy);
        static void enqueueHitVoice(CfObjectActor* target, CfObjectActor* attacker, int heavy);
        static void enqueueDeathVoice(CfObjectActor* actor);
        static int enqueueFaintVoice(CfObjectActor* actor);
        static void enqueueGuardedVoice(CfObjectActor* actor);
        static void countPlayerMiss(CfObjectActor* actor);
        static void clearPlayerMisses(CfObjectActor* actor);
        static void enqueueQuickKillVoice(CfObjectActor* attacker, CfObjectActor* enemy);
        static void enqueueDamageVoice(CfObjectActor* actor, CfObjectActor* attacker, int hpChange);
        static void enqueueHealVoice(CfObjectActor* target, CfObjectActor* giver, CActorMove* move);
        static void enqueueBuffVoice(CfObjectActor* target, CfObjectActor* giver, CActorMove* move);
        static void enqueueTensionVoice(CfObjectActor* actor, int level, int oldLevel);
        static void enqueuePartyGageVoice(int value, int oldValue);
        static void enqueueWakeVoice(CfObjectActor* helper, CfObjectActor* target);
        static void enqueueHelpUpVoice(CfObjectActor* helper, CfObjectActor* target);
        static void enqueueReviveVoice(CfObjectActor* reviver, CfObjectActor* revived);
        static void enqueueEncourageVoice(CfObjectActor* helper, CfObjectActor* target);
        static void enqueueAttackOrderVoice();
        static void enqueueCancelOrderVoice();
        static void enqueueReturnOrderVoice();
        static void enqueueTpVoice(CfObjectActor* actor, f32 tp, f32 oldTp);
        static void noteEscapePressed();
        static void enqueueEscapeVoice(CfObjectActor* actor);
        static void startBattle();
        static void noteBattleWon();
        static void enqueueLevelUpVoice(int actorId);
        static void enqueueAttackVoice(CfObjectActor* actor);
        static void enqueueArtsVoice(CfObjectActor* actor);
        static void enqueueCoolOffVoice(CfObjectActor* actor);
        static void enqueueJumpVoice(CfObjectActor* actor);
        static void enqueueRandomArtsVoice(CfObjectActor* actor, s32 result);
        static void enqueueItemVoice(CfObjectActor* actor);
        static void enqueueTargetChangeVoice(CfObjectActor* actor, u32 oldTargetId, u32 newTargetId);
        static int startChainVoice();
        static int startCommuVoice();
        // See the definition; `mode` 1 refuses a voice of the same priority, 0 replaces it.
        static int claimChannel(int priority, int mode);
        static u8* allocVoiceArena(int size);
        static unsigned int makeVoiceEventId(unsigned int address);
        // Ends a thread by its id.
        static void endVoice(u32 id);
        // Lets a speaker of a thread say a line.
        static int playVoice(u32 id, CfObjectMove* speaker, int voiceId);
        static bool isVoiceActive(u32 id);
        int isBattleGoingWell();
        void updateMonadoArtsVoice();
        void appendNode(CVS_THREAD* node);
        void flushNodes();
        u8 mArena[0x200];  // ring buffer of the threads
        u32 mAllocOffset;  // where the next thread goes
        u32 mHeadOffset;  // where the oldest thread begins
        CVS_THREAD* mNodeHead;
        CVS_THREAD* mNodeTail;
        u8 mActive;  // 0 = no voices
        u8 mPaused;  // no new threads, for a vision
        u8 pad_216[2];
        float mBattleFrames;  // frames since the start of the battle
        u32 mEnemyCount;  // enemies in the battle
        u8 mIsWinning;  // see isBattleGoingWell
        u8 mIsInTrouble;  // more than one member is alive, and all of them are below half of their HP
        u8 mStoryLinePending;  // Shulk says a special line for his next art at this point of the story
        u8 mMonadoArtsPending;  // somebody comments on the art of the Monado that Shulk used
        u32 mPlayerMisses;  // misses of the player character in a row
        u8 mPierceArmourLineSaid;  // see enqueueGuardedVoice
        u8 mEscapePressed;
        u8 mBattleWon;
        u8 pad_22B;
        u32 mVisionBreakerId;  // who made the last move that concerns the vision
        u32 mBattleBeginEnemyId;  // enemy whose first line is due
    };
}
class CScn;
extern u32 sVoiceEventIdCounter;
namespace cf { class CfObjectActor; }
cf::CVS_THREAD* playTargetChangeVoice(cf::CfObjectActor* enemy, u32 oldTargetId, u32 newTargetId);
cf::CVS_THREAD* playEncounterVoice();
class CfObjectManager;
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfTime.hpp"

extern cf::CCharVoiceMan* spCharVoiceMan;
