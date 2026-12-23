#pragma once

#include <types.h>

// Out-of-line helpers over a single u32 flag word, shared by kyoshin and
// monolib. Retail has one copy of each and every caller branches to it:
//   testFlagMask   0x8004BAB0 (CActParamAnim): (*flags & mask) != 0
//   clearFlagMask  0x8004BD6C (CActParamAnim): *flags &= ~mask
//   zeroFirstWord  0x800B135C (code_800B06A4): *word = 0
// The first two keep flat C names until their retail mangled names are known.
extern "C" int testFlagMask(u32* flags, u32 mask);
extern "C" void clearFlagMask(u32* flags, u32 mask);
void zeroFirstWord(u32* word);

namespace ml {

// Bit-flag word with inline members; the three helpers above are its
// out-of-line copies (test, clear, clear all). Global flag words are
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
