#pragma once

#include <types.h>

// Canonical C++ declarations for the packed-token helpers defined in
// code_800AA008.cpp. Kept separate from code_800AA008.hpp because that header
// also declares formatToken with a different (legacy) linkage view.
u32 packToken08(u32 a, u32 b);
u32 packToken10(u32 a, u32 b, u32 c);
u32 packToken20(u32 a, u32 b, u32 c);
void unpackToken(u32 packed, u32* out0, u32* out1, u32* out2, u32* out3);

// Parameters of a packed token (layout: unpackToken). Name-guess; inline in retail:
// UnkClass_805764CC::updateAreas numbers their results as inline call results.
inline u32 Tok_GetParam1(u32 packed) { return (packed >> 20) & 0x7F; }
inline u32 Tok_GetParam2(u32 packed) { return (packed >> 10) & 0x3FF; }
inline u32 Tok_GetParam3(u32 packed) { return packed & 0x3FF; }
