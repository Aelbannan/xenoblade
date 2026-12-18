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
cf::CVS_THREAD* VisBreak_AllocVoiceHandle();
extern "C" cf::CVS_THREAD* playEhpStartVoice(void* actor);
cf::CVS_THREAD* selectEhpVoicePair(int newCount, int oldCount);
extern "C" int BtlBeg_IsVoiceBit_03A4(void* actor);
extern "C" cf::CVS_THREAD* ReviveVxInitVoice3C();
extern "C" cf::CVS_THREAD* ErrWin_PlayBattleVoice_5970();
cf::CVS_THREAD* requestOrderConfigVoice();
namespace cf { class CfObjectActor; }
extern "C" cf::CVS_THREAD* FindThreadVoiceNode(cf::CfObjectActor* actor);
extern "C" cf::CVS_THREAD* chainVoiceLifetimeHandler(cf::CfObjectActor* actor, int flag);
extern "C" cf::CVS_THREAD* chainVoiceActorTrigger(void* actor, int flag);
extern "C" int __ptmf_cmpr(void* a, void* b);
extern "C" long __ptmf_test(void* ptmf);
// PMF reference entry owned by CCharVoiceMan.cpp; compared by address via
// __ptmf_cmpr/__ptmf_test, never dispatched here.
typedef void (cf::CVS_THREAD::*VoiceManPmf)();
extern "C" VoiceManPmf voiceNoopPmfEntry;
class UnkClass_805764CC;
extern "C" void unlinkFactoryById(UnkClass_805764CC* owner, cf::IFactoryEvent* event);
extern "C" cf::CVS_THREAD* BtlBeg_PlayLine_0344(void* src);
cf::CfObjectActor* HpVoice_FindBySubState(int a);
extern "C" void RunVoiceNodeHandler(cf::CVS_THREAD* node);
extern "C" u8  visionSharedStateFlags;
extern "C" u16 gmGlobalFlag42;
extern "C" cf::CVS_THREAD* playFaintVoice();
int CCharVoiceMan_EnqueueFaintVoice(void);
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
extern "C" cf::CVS_THREAD* BattleGaugeTierVoiceGate();
extern "C" cf::CVS_THREAD* PlayRandomVoice(cf::CfObjectActor* actor);
extern "C" cf::CVS_THREAD* TutorialList_PlayTutorialVoice();
extern "C" cf::CVS_THREAD* ReviveVxInitVoice6E();
extern "C" cf::CVS_THREAD* PartyGage_InitVoiceId_8628(void* actor);

// Battle-voice enqueue API (defined in CCharVoiceMan.cpp; called from CBattleManager).
void CCharVoiceMan_ResetAndAppend();
void CCharVoiceMan_FlagBattleActiveVoice();
void CCharVoiceMan_EnqueueFreqAndLevelVoice(void* actor);
extern "C" {
void CCharVoiceMan_CheckAutoTalk(cf::CfObjectActor* actor);
void CCharVoiceMan_HookBattleSlotVoice(cf::CfObjectActor* a, cf::CfObjectActor* b);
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
void CCharVoiceMan_EnqueueDownedActorVoice(cf::CfObjectActor* actor);
void CCharVoiceMan_EnqueueArtsVoice(cf::CfObjectActor* actor, s32 artsSlot);
void CCharVoiceMan_EnqueueItemVoice(cf::CfObjectActor* actor);
}
