#pragma once

#include <types.h>

namespace ml {

// CFlag32/CFlag16 (util/CFlag.hpp) is a second type: retail emits its copies before a unit's template instances, CFlags<T>'s among them.
// Bit-flag word with inline members. Global flag words are
// constructed at run time (CfGameManager's static initialiser), and a test
// followed by an update reads the word twice. The default constructor clears the
// word, and retail calls it and the copy assignment out of line in CfCam.
// name-guess: the class and member names.
template <typename T>
struct CFlags {
    T mBits;

    CFlags() : mBits(0) {}
    CFlags(T bits) : mBits(bits) {}
    CFlags& operator=(const CFlags& other) {
        mBits = other.mBits;
        return *this;
    }

    operator T() { return mBits; }
    operator T() const { return mBits; }
    void operator=(T bits) { mBits = bits; }
    void operator|=(T mask) { mBits |= mask; }
    void operator&=(T mask) { mBits &= mask; }

    int test(T mask) const { return (mBits & mask) != 0; }
    void set(T mask) { mBits |= mask; }
    void clear(T mask) { mBits &= ~mask; }
    void set(T mask, bool enable) {
        if (enable) {
            set(mask);
        } else {
            clear(mask);
        }
    }
};

} // namespace ml
