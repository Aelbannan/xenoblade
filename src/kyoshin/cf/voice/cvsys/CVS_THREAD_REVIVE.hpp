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
        : field_0x20(owner1), field_0x24(owner2) {}

    static CVS_THREAD_REVIVE* create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void playSlot1();
    void playSlot2();
    void onComplete();

    cf::CfObjectActor* field_0x20;  // 0x20: voice handle pointer (slot 1)
    cf::CfObjectActor* field_0x24;  // 0x24: voice handle pointer (slot 2)
};

} // namespace cf

// Plays a line without creating a thread, so it always returns NULL.
cf::CVS_THREAD* ReviveVxInitVoice6E(cf::CfObjectActor* handle, int arg);
cf::CVS_THREAD* ReviveVxInitVoice3C(cf::CfObjectActor* handle);
