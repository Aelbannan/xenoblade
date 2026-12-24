#pragma once

#include <types.h>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines when a member faints: the owner speaks first, then
// another member answers.
class CVS_THREAD_FAINT : public CVS_THREAD {
public:
    CVS_THREAD_FAINT(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2)
        : slot1(owner1), slot2(owner2) {}

    static CVS_THREAD_FAINT* create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void advanceSlot1();
    void advanceSlot2();
    void onPlaybackComplete();

    cf::CfObjectActor* slot1;  // 0x20: owner-1 voice handle
    cf::CfObjectActor* slot2;  // 0x24: owner-2 voice handle
};

} // namespace cf

// Plays a line without creating a thread, so it always returns NULL.
cf::CVS_THREAD* playFaintVoice(cf::CfObjectActor* handle);
