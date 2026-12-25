#pragma once

#include <types.h>
#include "monolib/util.hpp"

void appendTokenText(ml::FixStr<64>& buf, int type, u32 arg1, u32 arg2, u32 arg3);
int ParseDigitStr(const char* str, int digitCount, int* out);
u32 packToken08(u32 a, u32 b);
u32 packTokenE0(u32 a, u32 b, u32 c);
u32 packToken10(u32 a, u32 b, u32 c);
u32 packToken20(u32 a, u32 b, u32 c);
void unpackToken(u32 packed, u32* out0, u32* out1, u32* out2, u32* out3);
int formatToken(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
ml::FixStr<64>* formatResToken(u32 packed);
u32 getTokenPrefix(const char* str);
// Retail symbol is unmangled (parseTokenFile), so C linkage: every caller's
// reloc must use the plain name.
u32 parseTokenFile(const char* path);
