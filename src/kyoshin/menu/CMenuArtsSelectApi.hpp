#pragma once

#include <types.h>

// What the battle controllers need of CMenuArtsSelect, without the whole class.

class CMenuArtsSelect;
class CProcess;
class CScn;

// The confirmed selection; all three are -1 while nothing is selected.
struct CArtsSelectState {
    CArtsSelectState() : mKind(-1), mIndex(-1), mTarget(-1) {}

    void set(s8 kind, s8 index, s8 target) {
        mKind = kind;
        mIndex = index;
        mTarget = target;
    }

    s8 mKind;   // 0x0: 0 = pad action (talent page), 1 = arts slot
    s8 mIndex;  // 0x1: pad-action mode or arts slot; -1 = none
    s8 mTarget; // 0x2: chosen party target, or -1
};

