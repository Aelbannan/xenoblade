#pragma once

#include <types.h>

// The confirmed selection of CMenuArtsSelect; all three are -1 while nothing is selected.
struct CArtsSelectState {
    CArtsSelectState() : mKind(-1), mIndex(-1), mTarget(-1) {}

    void set(s8 kind, s8 index, s8 target) {
        mKind = kind;
        mIndex = index;
        mTarget = target;
    }

    // name-guess
    enum Kind {
        KIND_COMMAND = 0, // the talent slot, mIndex is a Command
        KIND_ARTS = 1     // mIndex is one of the eight arts
    };

    // What the talent slot stands for (CtrlPc and CtrlRemote carry it out). name-guess
    enum Command {
        COMMAND_BATTLE = 0,     // starts the battle, or leaves it
        COMMAND_LURE = 1,       // lures one enemy
        COMMAND_TALENT_ART = 5,
        COMMAND_CHAIN = 6       // starts a chain attack
    };

    s8 mKind;   // 0x0: a Kind
    s8 mIndex;  // 0x1: a Command or an art; -1 = none
    s8 mTarget; // 0x2: chosen party target, or -1
};
