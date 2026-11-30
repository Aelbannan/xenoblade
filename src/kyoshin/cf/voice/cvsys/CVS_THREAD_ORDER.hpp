#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_ORDER - voice thread for order/command audio events.
 *
 * Retail __vt__Q22cf16CVS_THREAD_ORDER = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice, GetPriority (override, 0x78), IsReleasable, PlayVoice};
 * base list {__RTTI__Q22cf10CVS_THREAD, 0}. Object size 0x24.
 * Definitions live in kyoshin/code_802B8A3C.cpp.
 */
class CVS_THREAD_ORDER : public CVS_THREAD {
public:
    CVS_THREAD_ORDER(int slot) : mSlot(slot) {}

    static CVS_THREAD_ORDER* create(int slot);

    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void startOrderThreadPlayback();
    void dispatchOrderThreadPlayback();
    void completeOrderThreadVoice();

    int mSlot;  // 0x20: index into the order voice-id table (0..2)
};

} // namespace cf
