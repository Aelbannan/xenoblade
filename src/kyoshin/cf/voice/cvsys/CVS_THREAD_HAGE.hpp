#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"

namespace cf {

// Voice thread for the "Hage" lines. The two slots hold the speakers.
class CVS_THREAD_HAGE : public CVS_THREAD {
public:
    CVS_THREAD_HAGE(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2)
        : slot1(owner1), slot2(owner2) {}

    static CVS_THREAD_HAGE* create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    // The voice-idle check calls cf::CActorParam slot 138 (vtable 0x2BC) on
    // the owner handle (owners are CActorParam-derived).
    void advanceSlot1();
    void advanceSlot2();
    void onComplete();

    cf::CfObjectActor* slot1;  // 0x20: owner-1 voice handle (slot 1)
    cf::CfObjectActor* slot2;  // 0x24: owner-2 voice handle (slot 2)
};

} // namespace cf
