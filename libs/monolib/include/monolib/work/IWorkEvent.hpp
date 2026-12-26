#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"

class CToken;
struct CEventScript;

/* Interface for work events, which provides a set of 31 event handler functions that
get triggered when a certain event happens (such as when loading a file for OnFileEvent).
Deriving classes can override any of these functions to run their own code when the
corresponding event happens.

Of the 31 available event slots, however, only events 1-5 are ever overriden, with the rest
being empty slots that were left in for some dumb reason (tysm monolithsoft <3). Additionally,
out of the 5 overriden events, only OnFileEvent and OnPauseTrigger seem to be used. Script
commands arrive in WorkEvent1, but only from CScnCameraMan::WorkEvent3; CDesktop and CScn pass
events 3 and 4 on, and nothing calls those two in the first place (possibly debug only).

In XC3D, all instances of the unused event functions (including events 1, 3, and 4) are absent,
with the entries for each instead just being 0 in the vtable. This points to the extra 3 overridden
events being unused as well.

Every member is inline: retail has no key function for IWorkEvent, so the
vtable, ~IWorkEvent and the default bodies are weak copies, kept where the
linker first meets them (WorkEvent1..31 / OnFileEvent / OnPauseTrigger in
CGame.o; ~IWorkEvent and the vtable in CTaskGame.o, whose ctor cleanup action
references the dtor). Derived dtors elide the empty base-dtor call; only TUs
compiled with inlining off (CScnItemPool, CMenuUpdate) call it out of line. */
class IWorkEvent {
public:
    virtual ~IWorkEvent() {}
    // A command of the script interpreter (CScriptCode): its values and the key it was registered with.
    virtual bool WorkEvent1(CToken* token, const char* cmd) { return false; }
    virtual bool OnFileEvent(CEventFile* pEventFile) { return false; }
    virtual bool WorkEvent3(CEventScript* pEvent) { return false; }
    virtual bool WorkEvent4() { return false; }
    virtual void OnPauseTrigger(bool paused) {}
    // Completely unused, but still left in...
    virtual bool WorkEvent6() { return false; }
    virtual bool WorkEvent7() { return false; }
    virtual bool WorkEvent8() { return false; }
    virtual bool WorkEvent9() { return false; }
    virtual bool WorkEvent10() { return false; }
    virtual bool WorkEvent11() { return false; }
    virtual bool WorkEvent12() { return false; }
    virtual bool WorkEvent13() { return false; }
    virtual bool WorkEvent14() { return false; }
    virtual bool WorkEvent15() { return false; }
    virtual bool WorkEvent16() { return false; }
    virtual bool WorkEvent17() { return false; }
    virtual bool WorkEvent18() { return false; }
    virtual bool WorkEvent19() { return false; }
    virtual bool WorkEvent20() { return false; }
    virtual bool WorkEvent21() { return false; }
    virtual bool WorkEvent22() { return false; }
    virtual bool WorkEvent23() { return false; }
    virtual bool WorkEvent24() { return false; }
    virtual bool WorkEvent25() { return false; }
    virtual bool WorkEvent26() { return false; }
    virtual bool WorkEvent27() { return false; }
    virtual bool WorkEvent28() { return false; }
    virtual bool WorkEvent29() { return false; }
    virtual bool WorkEvent30() { return false; }
    virtual void WorkEvent31() {}
};
