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
void zeroFirstWord(void* word);
