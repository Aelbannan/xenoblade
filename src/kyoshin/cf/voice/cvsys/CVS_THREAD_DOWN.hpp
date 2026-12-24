#pragma once

#include <types.h>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines when a member is knocked down: the owner speaks first,
// then another member answers.
class CVS_THREAD_DOWN : public CVS_THREAD {
public:
    CVS_THREAD_DOWN(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2)
        : slot1(owner1), slot2(owner2) {}

    static CVS_THREAD_DOWN* create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void advanceSlot1();
    void advanceSlot2();
    void onComplete();

    cf::CfObjectActor* slot1;  // 0x20: owner-1 voice handle
    cf::CfObjectActor* slot2;  // 0x24: owner-2 voice handle
};

} // namespace cf
