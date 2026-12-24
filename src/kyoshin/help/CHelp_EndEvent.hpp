#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_EndEvent : public CHelpSwitch {
public:
    CHelp_EndEvent(u32 seenFlag, u32 tutorialId, const char* eventName) : CHelpSwitch(seenFlag, tutorialId) {
        mEventName = eventName;
    }

    virtual int isTriggered();

    const char* mEventName; // 0x10 (mFlag at 0xC from CHelpSwitch) - name-guess: event name matched against gmBdatNameText in isTriggered(); NULL matches on the gmGameFlags bit alone
};

// TIPS variant: same trigger, but dispatchHelp only shows a notice and does not open the tutorial. All virtuals are inline, so the vtable is emitted (weak) by
// CHelpManager.o, the TU that constructs it.
class CHelp_EndEventTIPS : public CHelp_EndEvent {
public:
    CHelp_EndEventTIPS(u32 seenFlag, u32 tutorialId, const char* eventName) : CHelp_EndEvent(seenFlag, tutorialId, eventName) {}

    virtual void dispatchHelp() { showTips(); }
};
}
