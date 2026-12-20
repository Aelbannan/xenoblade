#pragma once

#include <types.h>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_FAINT - voice thread variant for the "faint" status.
 *
 * Retail __vt__Q22cf16CVS_THREAD_FAINT = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Total object size: 0x28. The two slots hold the voice owners.
 */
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

// Direct-play request (defined after the thread class in this TU): plays a
// line without creating a thread node, so it always returns NULL.
cf::CVS_THREAD* playFaintVoice(cf::CfObjectActor* handle);
