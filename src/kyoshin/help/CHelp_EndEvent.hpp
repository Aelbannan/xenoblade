#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"

namespace cf {
class CHelp_EndEvent : public CHelpSwitch {
public:
    CHelp_EndEvent(u32 owner, u32 param, const char* eventName) : CHelpSwitch(owner, param) {
        mEventName = eventName;
    }

    virtual UNKWORD isTriggered();

    const char* mEventName; // 0x10 (mFlag at 0xC from CHelpSwitch) - name-guess: event name matched against gmBdatNameText in isTriggered(); NULL matches on the gmGameFlags bit alone
};

// TIPS variant: same trigger, but dispatchHelp refreshes the party menu instead of queueing the
// tutorial popup. All virtuals are inline, so the vtable is emitted (weak) by
// CHelpManager.o, the TU that constructs it.
class CHelp_EndEventTIPS : public CHelp_EndEvent {
public:
    CHelp_EndEventTIPS(u32 owner, u32 param, const char* eventName) : CHelp_EndEvent(owner, param, eventName) {}

    virtual void dispatchHelp() { refreshPartyMenu(); }
};
}
