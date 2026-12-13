#pragma once

#include <types.h>
#include "kyoshin/cf/voice/CCharVoice.hpp"
namespace cf {
class CfObjectMove;
class CfObjectActor;
}
#include <new>

// ── Helper types for voice-ID selector functions ──────────────────────────

// Equipment data returned by vtable method at index 0xA9.
struct UnkEquipData {
    u8 _00[0x28];
    u16 subState;
    u8 _2A[0x4D];
    u8 field_0x77;
};

struct UnkWorkObj {
    u8 _00[0x50];
    UnkEquipData* field_0x50;
};

namespace cf {

class CCharVoice;

// cf::CVS_THREAD -- abstract base of every character-voice thread.
//
// Retail __vt__Q22cf10CVS_THREAD (CVS_THREAD.o .data+0x18) is
// {RTTI, 0, PlayThreadVoice, DetachThreadVoice, 0, IsReleasable, PlayVoice}:
// slot +0x10 is pure, there is no virtual dtor and __RTTI__Q22cf10CVS_THREAD
// has no base list. Every CVS_THREAD_* subclass derives publicly from it
// (base list {__RTTI__Q22cf10CVS_THREAD, 0}). The member names are chosen
// names; retail has none.
class CVS_THREAD {
public:
    // 0x00-0x0B: installed voice-event handler ptmf. Subclasses install
    // their own state handlers here.
    void (CVS_THREAD::*mState)();
    CVS_THREAD* mNext;          // 0x0C  CCharVoiceMan node list (ctor zeroes it)
    cf::CfObjectMove* mTarget;        // 0x10  playing voice (released by DetachThreadVoice)
    s32 mTargetSub;             // 0x14
    u32 mId;                    // 0x18  CCharVoiceMan_MakeVoiceEventId(...)
    // vptr at 0x1C (MWCC places it where the first virtual is declared)

    CVS_THREAD();                                            // CVS_THREAD.cpp

    // Idle state handler: mState holds &voiceNoop when no state is
    // installed (retail ptmf {0, -1, voiceNoop}; defined in CCharVoice.cpp).
    void voiceNoop();

    virtual void PlayThreadVoice();                          // +0x08  CVS_THREAD.cpp
    virtual void DetachThreadVoice(cf::CfObjectMove* voice);       // +0x0C  CVS_THREAD.cpp
    // Slot +0x10: each create() passes this class's value to
    // CCharVoiceMan_DispatchById, which compares it against the live nodes.
    virtual int GetPriority() = 0;                           // +0x10  pure
    virtual bool IsReleasable();                             // +0x14  CCharVoiceMan.cpp
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);   // +0x18  CCharVoiceMan.cpp
};

} // namespace cf

// Non-virtual CVS_THREAD helpers (CVS_THREAD.cpp). Their retail names are
// unmangled placeholders, so they keep C linkage until they are memberised.
extern "C" {
int  IsThreadVoiceActive(cf::CVS_THREAD* thread);
int  TryRequestVoice(cf::CVS_THREAD* thread, cf::CfObjectMove* voice, int voiceId);
void StopThreadVoice(cf::CVS_THREAD* thread);
void releaseThreadVoice(cf::CVS_THREAD* thread);
int  RequestVoicePlayback(cf::CfObjectMove* voice, int voiceId, int priority);
}

// MWCC member-function-pointer runtime helpers (compare / probe).
extern "C" int __ptmf_cmpr(void* a, void* b);
extern "C" long __ptmf_test(void* ptmf);

// Node sweep entry point: invokes each voice-event node's stored handler.
extern "C" void RunVoiceNodeHandler(cf::CVS_THREAD* node);

unsigned int CCharVoiceMan_MakeVoiceEventId(unsigned int value);

// Priority gate shared by every create(): returns 0 when a live node has a
// higher priority (or an equal one and mode == 1); definition in
// CCharVoiceMan.cpp.
int CCharVoiceMan_DispatchById(int priority, int mode);

// Voice-thread arena allocator (CCharVoiceMan.cpp).
extern "C" u8* CCharVoiceMan_AllocVoiceArena(int size);

// Equipment-category table lookup + category check used by CheckEquipVoiceTarget.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
