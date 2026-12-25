#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

namespace cf {

// Voice thread for the answers to orders. Defined in kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.cpp.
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
