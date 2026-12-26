#pragma once

#include <types.h>

namespace cf { class CfObjectActor; }

namespace cf {
// name-guess: what the player can do for another member at the press of a button.
enum PartyCommand {
    PARTY_COMMAND_NONE = 0,
    PARTY_COMMAND_REVIVE = 1, // a dead member, for one bar of the party gauge
    PARTY_COMMAND_WAKE = 2, // one that is faint, asleep or sways
    PARTY_COMMAND_HELP_UP = 3, // one that is down
    PARTY_COMMAND_VISION_TELL = 4, // warn one of the vision (CVisionTell)
    PARTY_COMMAND_ENCOURAGE = 7, // one with low tension
    PARTY_COMMAND_8 = 8 // never picked
};
}

// The command and the member that pickPartyCommand has chosen. CfObjectImplPc, CAIAction and CtrlRemote ask for it.
struct CfPartyCommandPick {
    // The order of the stores is the same in the constructor of CfObjectImplPc and in its battle change case 27.
    void reset() {
        mCommand = 0;
        mVisionPick = 0;
        mTarget = nullptr;
        mField0 = 0;
    }

    u32 mField0;                  // +0x0 (caller-owned, untouched by the pick)
    s32 mCommand;                 // +0x4 PartyCommand
    s32 mVisionPick;              // +0x8 1 with PARTY_COMMAND_VISION_TELL
    cf::CfObjectActor* mTarget;   // +0xC chosen candidate
};

// Farthest a member may be from the actor.
f32 getPartyCommandRange();

int pickPartyCommand(CfPartyCommandPick* result, cf::CfObjectActor* actor, int mode,
                               cf::CfObjectActor* filter);
