#pragma once

#include <types.h>
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf{
    class CfObjectMove;
    class CfObjectActor;
    class CVS_THREAD;






    struct CBattleCountAccessor {
        u8 unk0[0x194];
        int field_194;
    };

    // Character-voice manager singleton: registers itself with the factory
    // manager (IFactoryEvent) and owns the per-frame voice-event list plus the
    // ring arena its nodes are allocated from.
    class CCharVoiceMan : public IFactoryEvent {
    public:
        CCharVoiceMan();
        virtual ~CCharVoiceMan();
        virtual void FactoryEvent2(CfObject* obj);
        u8 mArena[0x200];
        u32 mAllocOffset;
        u32 mHeadOffset;
        CVS_THREAD* mNodeHead;
        CVS_THREAD* mNodeTail;
        u8 mActive;
        u8 mPaused;
        u8 unk216[2];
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
        u8 unk22B;
        u32 mPendingActorId;
        u32 mPendingActionId;
    };
}
class CScn;
extern "C" u32 sVoiceEventIdCounter;
extern "C" cf::CVS_THREAD* ErrWin_PlayBattleVoice_5970();
cf::CVS_THREAD* requestOrderConfigVoice();
namespace cf { class CfObjectActor; }
extern "C" int __ptmf_cmpr(void* a, void* b);
extern "C" long __ptmf_test(void* ptmf);
// PMF reference entry owned by CCharVoiceMan.cpp; compared by address via
// __ptmf_cmpr/__ptmf_test, never dispatched here.
typedef void (cf::CVS_THREAD::*VoiceManPmf)();
extern "C" VoiceManPmf voiceNoopPmfEntry;
class UnkClass_805764CC;
extern "C" void unlinkFactoryById(UnkClass_805764CC* owner, cf::IFactoryEvent* event);
extern "C" u8  visionSharedStateFlags;
extern "C" u16 gmGlobalFlag42;
int CCharVoiceMan_EnqueueFaintVoice(cf::CfObjectActor* actor);
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
extern "C" cf::CVS_THREAD* BattleGaugeTierVoiceGate(cf::CfObjectActor* owner, f32 cur, f32 prev);
extern "C" cf::CVS_THREAD* TutorialList_PlayTutorialVoice();

// Battle-voice enqueue API (defined in CCharVoiceMan.cpp; called from CBattleManager).
void CCharVoiceMan_ResetAndAppend();
void CCharVoiceMan_FlagBattleActiveVoice();
void CCharVoiceMan_EnqueueFreqAndLevelVoice(cf::CfObjectActor* actor);
void CCharVoiceMan_CheckAutoTalk(cf::CfObjectActor* actor);
void CCharVoiceMan_HookBattleSlotVoice(cf::CfObjectActor* a, cf::CfObjectActor* b);
void CCharVoiceMan_PushFreshSoundNode(cf::CfObjectActor* actor, cf::CfObjectActor* target);
void CCharVoiceMan_EnqueuePendingActionVoice(int voiceId, cf::CfObjectActor* actor, cf::CfObjectActor* other);
void CCharVoiceMan_EnqueueBattleBeginVoice(cf::CfObjectActor* actor);
void CCharVoiceMan_LatchPendingVoiceId(cf::CfObjectActor* actor);
void CCharVoiceMan_EnqueueBreakAndGaugeVoice(cf::CfObjectActor* target, cf::CfObjectActor* attacker, int flag);
void CCharVoiceMan_TriggerBattleOrPlainVoice(cf::CfObjectActor* actor);
void CCharVoiceMan_HookPendingBattleVoice(cf::CfObjectActor* actor);
void CCharVoiceMan_TickPlayerVoiceCount(cf::CfObjectActor* actor);
void CCharVoiceMan_ClearPlayerVoiceCount(cf::CfObjectActor* actor);
void CCharVoiceMan_PlayPairVoice(cf::CfObjectActor* actor, cf::CfObjectActor* other);
void CCharVoiceMan_EnqueueDamageVoice(cf::CfObjectActor* actor, cf::CfObjectActor* other, int value);
void CCharVoiceMan_EnqueueHurtVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target, void* arg);
void CCharVoiceMan_EnqueueBattleEventVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target, void* arg);
void CCharVoiceMan_EnqueueGaugePairVoice(cf::CfObjectActor* owner, f32 cur, f32 prev);
void CCharVoiceMan_EnqueueDownedActorVoice(cf::CfObjectActor* actor);
void CCharVoiceMan_EnqueueArtsVoice(cf::CfObjectActor* actor, s32 artsSlot);
void CCharVoiceMan_EnqueueItemVoice(cf::CfObjectActor* actor);
int CCharVoiceMan_ForwardNodeCall(u32 nodeId, cf::CfObjectMove* voice, int flag);
void CCharVoiceMan_CreateSingleton();
void CCharVoiceMan_DestroySingleton();
void CCharVoiceMan_ClearFieldFlag();
void CCharVoiceMan_Tick();
