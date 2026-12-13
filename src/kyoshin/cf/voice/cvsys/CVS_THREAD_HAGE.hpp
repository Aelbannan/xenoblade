#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"

int HpVoice_ValidIter(int iter);

namespace cf {

/**
 * cf::CVS_THREAD_HAGE - voice thread variant for "Hage" (bald/bare) audio.
 *
 * Retail __vt__Q22cf15CVS_THREAD_HAGE = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Total object size: 0x28. The two slots hold the voice owners.
 */
class CVS_THREAD_HAGE : public CVS_THREAD {
public:
    CVS_THREAD_HAGE(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2)
        : field_0x20(owner1), field_0x24(owner2) {}

    static CVS_THREAD_HAGE* create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    // The voice-idle check calls cf::CActorParam slot 138 (vtable 0x2BC) on
    // the owner handle (owners are CActorParam-derived).
    void advanceSlot1();
    void advanceSlot2();
    void onComplete();

    cf::CfObjectActor* field_0x20;  // 0x20: voice handle pointer (slot 1)
    cf::CfObjectActor* field_0x24;  // 0x24: voice handle pointer (slot 2)
};

} // namespace cf
