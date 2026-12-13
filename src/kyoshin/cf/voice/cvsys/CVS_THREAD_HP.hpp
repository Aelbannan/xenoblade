#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_HP - voice thread for HP-change audio events.
 *
 * Retail __vt__Q22cf13CVS_THREAD_HP = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override, 0xD2), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size: 0x28.
 */
class CVS_THREAD_HP : public CVS_THREAD {
public:
    CVS_THREAD_HP(cf::CfObjectActor* handle, int voiceId)
        : field_0x20(handle), field_0x24(voiceId) {}

    static CVS_THREAD_HP* create(cf::CfObjectActor* handle, int arg);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void advancePlay();
    void playChange();
    void notifyComplete();

    cf::CfObjectActor* field_0x20;  // 0x20: voice handle pointer (slot 1)
    int field_0x24;            // 0x24: voice ID for HP-change playback
};

} // namespace cf
