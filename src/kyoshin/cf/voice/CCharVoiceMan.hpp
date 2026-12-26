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

    // Character-voice manager singleton: registers itself with the factory
    // manager (IFactoryEvent) and owns the per-frame voice-event list plus the
    // ring arena its nodes are allocated from.
    class CCharVoiceMan : public IFactoryEvent {
    public:
        CCharVoiceMan();
        virtual ~CCharVoiceMan();
        virtual void FactoryEvent2(CfObject* obj);

        static void create();
        static void flushAll();
        static void tick();
        static void checkAutoTalk(CfObjectActor* actor);
        static void hookBattleSlotVoice(CfObjectActor* a, CfObjectActor* b);
        static void destroy();
        static void releaseVoices(u8 flag);
        static void clearFieldFlag();
        static void pushFreshSoundNode(CfObjectActor* actor, CfObjectActor* target);
        static void pushVisionTellNode(CfObjectActor* actor, CfObjectActor* target);
        static void enqueuePendingActionVoice(int phase, CfObjectActor* actor, CfObjectActor* other);
        static void enqueueBattleBeginVoice(CfObjectActor* actor);
        static void latchPendingVoiceId(CfObjectActor* actor);
        static void enqueueBreakAndGaugeVoice(CfObjectActor* target, CfObjectActor* attacker, int flag);
        static void triggerBattleOrPlainVoice(CfObjectActor* actor);
        static int enqueueFaintVoice(CfObjectActor* actor);
        static void hookPendingBattleVoice(CfObjectActor* actor);
        static void tickPlayerVoiceCount(CfObjectActor* actor);
        static void clearPlayerVoiceCount(CfObjectActor* actor);
        static void playPairVoice(CfObjectActor* actor, CfObjectActor* other);
        static void enqueueDamageVoice(CfObjectActor* actor, CfObjectActor* other, int value);
        static void enqueueHurtVoice(CfObjectActor* actor, CfObjectActor* target, CActorMove* move);
        static void enqueueBattleEventVoice(CfObjectActor* actor, CfObjectActor* target, CActorMove* move);
        static void enqueueGaugeClampVoice(CfObjectActor* actor, int level, int prev);
        static void enqueuePartyGageVoice(int a, int b);
        static void enqueueCtrlActVoiceA(CfObjectActor* actor, CfObjectActor* target);
        static void enqueueCtrlActVoiceB(CfObjectActor* actor, CfObjectActor* target);
        static void enqueueGaugeResultVoice(CfObjectActor* actor, CfObjectActor* target);
        static void enqueueCtrlActVoiceC(CfObjectActor* actor, CfObjectActor* target);
        static void enqueueOrderVoice0();
        static void enqueueOrderVoice1();
        static void enqueueOrderVoice2();
        static void enqueueGaugePairVoice(CfObjectActor* owner, f32 cur, f32 prev);
        static void flagPendingVoice();
        static void flushPendingActorVoice(CfObjectActor* actor);
        static void resetAndAppend();
        static void flagBattleActiveVoice();
        static void playLevelUpVoice(int id);
        static void enqueueDownedActorVoice(CfObjectActor* actor);
        static void enqueueFreqAndLevelVoice(CfObjectActor* actor);
        static void enqueuePcStateVoice(CfObjectActor* actor);
        static void enqueuePcActionVoice(CfObjectActor* actor);
        static void enqueueArtsVoice(CfObjectActor* actor, s32 artsSlot);
        static void enqueueItemVoice(CfObjectActor* actor);
        static void enqueueTargetChangeVoice(CfObjectActor* actor, u32 oldTargetId, u32 newTargetId);
        static int allocChainVoiceId();
        static int allocCommuVoiceId();
        static int dispatchById(int a, int b);
        static u8* allocVoiceArena(int size);
        static unsigned int makeVoiceEventId(unsigned int value);
        static void playNodeById(u32 id);
        static int forwardNodeCall(u32 nodeId, CfObjectMove* voice, int flag);
        static bool isNodeActive(u32 id);
        int checkBattleGauge();
        void updateAutoTalk();
        void appendNode(CVS_THREAD* node);
        void flushNodes();
        u8 mArena[0x200];
        u32 mAllocOffset;
        u32 mHeadOffset;
        CVS_THREAD* mNodeHead;
        CVS_THREAD* mNodeTail;
        u8 mActive;
        u8 mPaused;
        u8 pad_216[2];
        float mVoiceTimer;
        u32 mPrevBattleCount;
        u8 mGaugeState;
        u8 mInteractState;
        u8 mFieldFlag;
        u8 mAutoTalkPending;
        u32 mPcVoiceCount;
        u8 mBattleVoiceLatched;
        u8 mPendingVoice;
        u8 mBattleActive;
        u8 pad_22B;
        u32 mPendingActorId;
        u32 mPendingActionId;
    };
}
class CScn;
extern u32 sVoiceEventIdCounter;
namespace cf { class CfObjectActor; }
cf::CVS_THREAD* playTargetChangeVoice(cf::CfObjectActor* enemy, u32 oldTargetId, u32 newTargetId);
cf::CVS_THREAD* requestOrderConfigVoice();
class CfObjectManager;
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfTime.hpp"

extern cf::CCharVoiceMan* spCharVoiceMan;
