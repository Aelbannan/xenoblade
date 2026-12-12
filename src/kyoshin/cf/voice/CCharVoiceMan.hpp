#pragma once

#include <types.h>
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf{
    class CfObjectMove;
    class CfObjectImplPc18;
    class CfObjectImplPcSub3E9C;
    class CfObjectImplPcED4;
    class CfObjectImplPcBattle4;
    class CVS_THREAD;


    struct CVoiceBtlSlot {
        u32 id0;
        u32 id1;
    };

    struct CVoiceActorBase {
        u8 unk0[0x3E9C];
        u8 moveBase;
    };

    struct CVoiceF3F60Sub {
        u8 unk0[0x18];
        int field_18;
    };
    struct CVoiceF3F60Obj {
        u8 unk0[0x8];
        CVoiceF3F60Sub* field_8;
    };

    struct CVoiceActorState {
        void* vtable;
        u8 mArena[0x3E9C - 4];
        u8 moveBasePlaceholder[4];
        u8 unk3EA0[0x3F00 - 0x3EA0];
        u32 field_3F00;
        u8 unk3F04[4];
        u32 field_3F08;
        u8 unk3F0C[0x1C];
        u16 field_3F28;
        u8 unk3F2A[0x36];
        CVoiceF3F60Obj* field_3F60;
    int CharVoiceMan_TryPlayCharVoice();
    };

    struct CBattleCountAccessor {
        u8 unk0[0x194];
        int field_194;
    };
    struct CVoiceSrcNode {
        u8 pad0[4];
        void* field_4;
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
extern "C" mtl::ALLOC_HANDLE Scn_CallUnk8C_V10(void* src);
extern "C" int BtlBeg_IsVoiceBit_03A4(void* actor);
extern "C" cf::CVS_THREAD* ReviveVxInitVoice3C();
extern "C" cf::CVS_THREAD* ErrWin_PlayBattleVoice_5970();
cf::CVS_THREAD* requestOrderConfigVoice();
struct CVoiceHandle;
extern "C" cf::CVS_THREAD* FindThreadVoiceNode(CVoiceHandle* actor);
extern "C" cf::CVS_THREAD* chainVoiceLifetimeHandler(CVoiceHandle* actor, int flag);
extern "C" cf::CVS_THREAD* chainVoiceActorTrigger(void* actor, int flag);
extern "C" int __ptmf_cmpr(void* a, void* b);
extern "C" long __ptmf_test(void* ptmf);
// PMF reference entry owned by CCharVoiceMan.cpp; compared by address via
// __ptmf_cmpr/__ptmf_test, never dispatched here.
typedef void (cf::CVS_THREAD::*VoiceManPmf)();
extern "C" VoiceManPmf voiceNoopPmfEntry;
extern "C" void* MapFx_ResolveOwner(void* src);
extern "C" void unlinkFactoryById(void* owner, cf::IFactoryEvent* event);
extern "C" cf::CfObjectImplPc18* getCfObjectPc__FPQ22cf12CfObjectMove(void* owner);
extern "C" cf::CVS_THREAD* BtlBeg_PlayLine_0344(void* src);
void* HpVoice_FindBySubState(int a);
extern "C" void RunVoiceNodeHandler(cf::CVS_THREAD* node);
extern "C" u8  visionSharedStateFlags;
extern "C" u16 gmGlobalFlag42;
extern "C" cf::CVS_THREAD* playFaintVoice();
int CCharVoiceMan_EnqueueFaintVoice(void);
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
extern "C" cf::CVS_THREAD* BattleGaugeTierVoiceGate();
extern "C" cf::CVS_THREAD* PlayRandomVoice(CVoiceHandle* actor);
extern "C" cf::CVS_THREAD* TutorialList_PlayTutorialVoice();
extern "C" cf::CVS_THREAD* ReviveVxInitVoice6E();
extern "C" cf::CVS_THREAD* PartyGage_InitVoiceId_8628(void* actor);
