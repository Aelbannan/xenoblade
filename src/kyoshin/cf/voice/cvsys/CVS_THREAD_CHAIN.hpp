#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines of a chain attack.
class CVS_THREAD_CHAIN : public CVS_THREAD {
public:
    CVS_THREAD_CHAIN() : mVoiceHandle(nullptr) {}

    static CVS_THREAD_CHAIN* create();

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);
    virtual int GetPriority();

    void clearIdleSlot();

    cf::CfObjectActor* mVoiceHandle;  // 0x20: voice handle (actor whose voice plays; cleared on detach)
};

} // namespace cf

// Plays a line without creating a thread, so it always returns NULL.
cf::CVS_THREAD* chainVoiceLifetimeHandler(cf::CfObjectActor* handle, int flag);
cf::CVS_THREAD* chainVoiceActorTrigger(cf::CfObjectActor* handle, int flag);
