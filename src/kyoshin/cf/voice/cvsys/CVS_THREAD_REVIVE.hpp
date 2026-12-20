#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_REVIVE - voice thread variant for revival/healing audio.
 *
 * Retail __vt__Q22cf17CVS_THREAD_REVIVE = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override, 0xE6), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size: 0x28. The two slots hold the voice owners.
 */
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

// Direct-play request (defined after the thread class in this TU): plays a
// line without creating a thread node, so it always returns NULL.
cf::CVS_THREAD* ReviveVxInitVoice6E(cf::CfObjectActor* handle, int arg);
cf::CVS_THREAD* ReviveVxInitVoice3C(cf::CfObjectActor* handle);

// C-linkage imports from sibling voice modules (retail-unmangled names).
extern "C" {
    int RequestVoicePlayback(cf::CfObjectMove* voicePtr, int voiceId, int arg);
}
