#pragma once

#include <types.h>
#include "kyoshin/cf/CfGameFlag.hpp"

class CScn;

namespace cf {

// Base of every condition for a tutorial help. CHelpManager asks isTriggered() of each one and calls dispatchHelp() to
// show the help.
class CHelp {
public:
    CHelp(u32 seenFlag, u32 tutorialId);

    u32 mSeenFlag;   // 0x0 - game flag that is set once the help was shown
    u32 mTutorialId; // 0x4

    virtual void reset() {}                          // +0x08
    virtual void dispatchHelp();                     // +0x0C
    virtual bool isTriggered() = 0;               // +0x10
    virtual CScn* getScene() { return nullptr; }       // +0x14 scene of the tutorial, null for the default
    virtual bool isForced() { return false; }      // +0x18 open it although another window is open

    // Only shows a notice with which the player can open the tutorial.
    void showTips();

    static bool isTutorialOpen();
};

// A help that is shown when a state begins or ends. The conditions hand the state to setSwitch or changeSwitch in every
// frame.
class CHelpSwitch : public CHelp {
public:
    CHelpSwitch(u32 seenFlag, u32 tutorialId) : CHelp(seenFlag, tutorialId) {}

    virtual void reset();                            // +0x08
    virtual bool setSwitch(u32 flag);                 // +0x1C true on an off->on edge
    virtual bool changeSwitch(u8 flag);               // +0x20 true when the switch changed

    u8 mIsOn; // 0xC the state of the last frame
};

} // namespace cf
