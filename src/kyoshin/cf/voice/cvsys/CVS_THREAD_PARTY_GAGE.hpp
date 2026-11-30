#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * cf::CVS_THREAD_PARTY_GAGE - voice thread for party gauge change events.
 *
 * Retail __vt__Q22cf21CVS_THREAD_PARTY_GAGE = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override, 0x8C), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size: 0x2C.
 */
class CVS_THREAD_PARTY_GAGE : public CVS_THREAD {
public:
    CVS_THREAD_PARTY_GAGE(CVoiceHandle* member, CVoiceHandle* gauge, u32 level)
        : partyMember(member), gaugeData(gauge), thresholdLevel(level) {}

    static CVS_THREAD_PARTY_GAGE* create(int owner1, int owner2);

    virtual void DetachThreadVoice(CCharVoice* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void advanceA();
    void advanceB();
    void notifyDone();

    // Voice handle for the party member character data (offset 0x20).
    CVoiceHandle* partyMember;

    // Voice handle for associated gauge data (offset 0x24).
    CVoiceHandle* gaugeData;

    // Gauge change threshold level (0=low, 1=mid, 2=high) (offset 0x28).
    u32 thresholdLevel;
};

} // namespace cf
