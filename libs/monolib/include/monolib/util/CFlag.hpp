#pragma once

#include <types.h>

// A word of flag bits (class and member names are guesses). Retail has one
// out-of-line copy of each member, used by callers that are over the inline
// budget or built with -inline off: constructor 0x804A0B54, clear 0x800B135C,
// set 0x804A1A30, reset 0x8004BD6C, test 0x8004BAB0.
class CFlag32 {
public:
    CFlag32() {
        mFlags = 0;
    }

    void clear() {
        mFlags = 0;
    }

    void set(u32 mask) {
        mFlags |= mask;
    }

    void reset(u32 mask) {
        mFlags &= ~mask;
    }

    // Sets or clears by condition (retail copy 0x804868C0).
    void set(u32 mask, u32 enable) {
        enable != 0 ? set(mask) : reset(mask);
    }

    bool test(u32 mask) const {
        return (mFlags & mask) != 0;
    }

    // Value of one bit, by its number.
    u32 bit(u32 index) const {
        return (mFlags >> index) & 1;
    }

    // Public: retail reads the word itself where the class is not inlined
    // (CActParamAnim::hasFallenOff, built with -inline off).
    u32 mFlags; //0x0
};

// The halfword form (guess), used by the scene model's node entries. That it is
// a class shows in CScnItemModelNw4r's constructor: retail keeps the temporary
// node pushed into the node table, which a plain u16 member does not.
class CFlag16 {
public:
    CFlag16(u16 flags) : mFlags(flags) {
    }

    void set(u16 mask) {
        mFlags |= mask;
    }

    void reset(u16 mask) {
        mFlags &= ~mask;
    }

    void set(u16 mask, u32 enable) {
        if (enable != 0) {
            set(mask);
        } else {
            reset(mask);
        }
    }

    bool test(u16 mask) const {
        return (mFlags & mask) != 0;
    }

    // Value of one bit, by its number.
    u32 bit(u32 index) const {
        return (mFlags >> index) & 1;
    }

private:
    u16 mFlags; //0x0
};
