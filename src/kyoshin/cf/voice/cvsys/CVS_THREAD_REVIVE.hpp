#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines when a member is revived: the owner speaks first, then
// the other one.
class CVS_THREAD_REVIVE : public CVS_THREAD {
public:
    CVS_THREAD_REVIVE(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2)
        : mActor(owner1), mTarget(owner2) {}

    static CVS_THREAD_REVIVE* create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void playSlot1();
    void playSlot2();
    void onComplete();

    cf::CfObjectActor* mActor; // 0x20 speaks first
    cf::CfObjectActor* mTarget; // 0x24 speaks second
};

} // namespace cf

// Plays a line without creating a thread, so it always returns NULL.
cf::CVS_THREAD* ReviveVxInitVoice6E(cf::CfObjectActor* handle, int line);
cf::CVS_THREAD* ReviveVxInitVoice3C(cf::CfObjectActor* handle);
