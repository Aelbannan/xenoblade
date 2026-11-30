#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

// vtable-access helper: exposes the CVoiceHandle vtable method at slot 175
// (offset 0x2BC, the is-active check) as a real virtual so MWCC emits the
// retail r12 dispatch (`lwz r12,0(rS); lwz r12,0x2bc(r12)`).  MWCC places
// declared slot P at vtable offset (P+2)*4 (2 implicit leading slots), so
// declared slot 173 lands at 0x2BC.
#define CVT_PAD4(n)  virtual void v##n##0(); virtual void v##n##1(); virtual void v##n##2(); virtual void v##n##3();
#define CVT_PAD8(n)  CVT_PAD4(n##0) CVT_PAD4(n##1)
#define CVT_PAD16(n) CVT_PAD8(n##0) CVT_PAD8(n##1)
#define CVT_PAD32(n) CVT_PAD16(n##0) CVT_PAD16(n##1)
#define CVT_PAD64(n) CVT_PAD32(n##0) CVT_PAD32(n##1)

struct CVS_THREAD_TENSION_UP_Vtbl {
    CVT_PAD64(0)   // slots 0-63
    CVT_PAD64(1)   // slots 64-127
    CVT_PAD32(2)   // slots 128-159
    CVT_PAD8(3)    // slots 160-167
    CVT_PAD4(4)    // slots 168-171
    virtual void v172();              // slot 172
    virtual int isVoiceActive();      // slot 173 -> vtable offset 0x2BC
};

#undef CVT_PAD4
#undef CVT_PAD8
#undef CVT_PAD16
#undef CVT_PAD32
#undef CVT_PAD64

namespace cf {

/**
 * cf::CVS_THREAD_TENSION_UP - voice thread for tension-up audio events.
 *
 * Retail __vt__Q22cf21CVS_THREAD_TENSION_UP = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size: 0x2C.
 */
class CVS_THREAD_TENSION_UP : public CVS_THREAD {
public:
    CVS_THREAD_TENSION_UP(CVoiceHandle* owner, int index)
        : field_0x20(owner), field_0x24(index), field_0x28(0) {}

    // The owner is the voice handle itself: create() tests its
    // factory-active flag (+0x3F00 bit 1) and stores it in field_0x20.
    static CVS_THREAD_TENSION_UP* create(CVoiceHandle* owner, int index);

    virtual void DetachThreadVoice(CCharVoice* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void update();
    void selectAndPlay();
    void tryRunSlotAction();

    CVoiceHandle* field_0x20;  // 0x20: owning voice handle
    s32 field_0x24;            // 0x24: thread index
    u8 field_0x28;             // 0x28: flag (0 = normal, 1 = reversed)
};

} // namespace cf
