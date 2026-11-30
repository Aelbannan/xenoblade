#pragma once

#include <types.h>
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include <new>

// ── Helper types for voice-ID selector functions ──────────────────────────

// Target pointer chain: obj->field_0x3F60 -> field_0x08 -> field_0x18
struct UnkTargetInner {
    u8 _00[0x18];
    s32 field_0x18;
};

struct UnkTarget {
    u8 _00[8];
    UnkTargetInner* field_0x08;
};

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

// Extended voice-handle covering the target field at 0x3F60.
// Low-offset fields mirror CVS_THREAD layout for shared access.
// Canonical definition: the embedded CCharVoice lives at +0x3E9C and the
// manager flags at +0x3F00 (bit 1 = thread factory active). Subclass
// headers must NOT redefine this type -- it is shared by every
// CVS_THREAD_* variant TU.
struct CVoiceHandle {
    u32* vtable;                         // 0x00
    u32 unk4;                            // 0x04
    u32 unk8;                            // 0x08
    u32 unkC;                            // 0x0C
    u32 unk10;                           // 0x10
    u32 unk14;                           // 0x14
    u32 unk18;                           // 0x18
    u8 _pad[0x3374 - 0x1C];             // 0x1C-0x3373
    u32 field_0x3374;                   // 0x3374: handle state flags
    u8 _padB[0x3E9C - 0x3378];          // 0x3378-0x3E9B
    cf::CCharVoice voice;                // 0x3E9C-0x3EDB: embedded voice object
    u8 _pad2[0x3F00 - 0x3EDC];          // 0x3EDC-0x3EFF
    u32 field_0x3F00;                    // 0x3F00: manager flags (bit 1 = factory active)
    u8 _pad3a[0x3F28 - 0x3F04];         // 0x3F04-0x3F27
    u16 field_0x3F28;                   // 0x3F28: sub-state id matched against voice tables
    u8 _pad3b[0x3F60 - 0x3F2A];         // 0x3F2A-0x3F5F
    UnkTarget* unkTarget;                // 0x3F60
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
    CCharVoice* mTarget;        // 0x10  playing voice (released by DetachThreadVoice)
    s32 mTargetSub;             // 0x14
    u32 mId;                    // 0x18  CCharVoiceMan_MakeVoiceEventId(...)
    // vptr at 0x1C (MWCC places it where the first virtual is declared)

    CVS_THREAD();                                            // CVS_THREAD.cpp

    virtual void PlayThreadVoice();                          // +0x08  CVS_THREAD.cpp
    virtual void DetachThreadVoice(CCharVoice* voice);       // +0x0C  CVS_THREAD.cpp
    // Slot +0x10: each create() passes this class's value to
    // CCharVoiceMan_DispatchById, which compares it against the live nodes.
    virtual int GetPriority() = 0;                           // +0x10  pure
    virtual bool IsReleasable();                             // +0x14  CCharVoiceMan.cpp
    virtual int PlayVoice(CCharVoice* voice, int voiceId);   // +0x18  CCharVoiceMan.cpp
};

} // namespace cf

// Non-virtual CVS_THREAD helpers (CVS_THREAD.cpp). Their retail names are
// unmangled placeholders, so they keep C linkage until they are memberised.
extern "C" {
int  IsThreadVoiceActive(cf::CVS_THREAD* thread);
int  TryRequestVoice(cf::CVS_THREAD* thread, cf::CCharVoice* voice, int voiceId);
void StopThreadVoice(cf::CVS_THREAD* thread);
void releaseThreadVoice(cf::CVS_THREAD* thread);
}

// MWCC member-function-pointer runtime helpers (compare / probe).
extern "C" int __ptmf_cmpr(void* a, void* b);
extern "C" long __ptmf_test(void* ptmf);

// Node sweep entry point: invokes each voice-event node's stored handler.
extern "C" void RunVoiceNodeHandler(void* node);

// ── Scene-audio volume constants (sdata2 floats used by RequestVoicePlayback) ────
extern float lbl_eu_80668C88;   // base volume
extern float lbl_eu_80662CB0;   // scale multiplier
extern float lbl_eu_80662CB4;   // pan/pitch constant, normal branch
extern float lbl_eu_80662CB8;   // pan/pitch constant, flag branch

unsigned int CCharVoiceMan_MakeVoiceEventId(unsigned int value);

// Priority gate shared by every create(): returns 0 when a live node has a
// higher priority (or an equal one and mode == 1); definition in
// CCharVoiceMan.cpp.
int CCharVoiceMan_DispatchById(int priority, int mode);

// Voice-thread arena allocator (CCharVoiceMan.cpp).
extern "C" u8* CCharVoiceMan_AllocVoiceArena(int size);

// Equipment-category table lookup + category check used by CheckEquipVoiceTarget.
extern "C" void* CtrlObjectParam_GetCharEntry(u32 index);
extern "C" u32 CtrlObjectParam_GetCurrentRowKey(void* mgr);
