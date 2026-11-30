#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_VISION_TELL - voice thread for vision-tell audio events.
 *
 * Retail __vt__Q22cf22CVS_THREAD_VISION_TELL = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size: 0x28. Fields at 0x20/0x24 hold the two voice owners.
 */
class CVS_THREAD_VISION_TELL : public CVS_THREAD {
public:
    CVS_THREAD_VISION_TELL(CVoiceHandle* h1, CVoiceHandle* h2)
        : field_0x20(h1), field_0x24(h2) {}

    static CVS_THREAD_VISION_TELL* create(CVoiceHandle* h1, CVoiceHandle* h2);

    virtual void DetachThreadVoice(CCharVoice* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void playSlot1();
    void playSlot2();
    void notifyComplete();

    CVoiceHandle* field_0x20;  // 0x20: voice handle pointer (slot 1)
    CVoiceHandle* field_0x24;  // 0x24: voice handle pointer (slot 2)
};

} // namespace cf
