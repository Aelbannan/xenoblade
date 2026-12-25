#pragma once

#include <types.h>
#include "monolib/util.hpp"

void appendTokenText(ml::FixStr<64>& buf, int type, u32 number1, u32 number2, u32 number3);
int ParseDigitStr(const char* str, int digitCount, int* out);
u32 packToken08(u32 mapId, u32 areaId);
u32 packTokenE0(u32 a, u32 b, u32 c);
u32 packToken10(u32 a, u32 b, u32 c);
u32 packToken20(u32 a, u32 b, u32 c);
void unpackToken(u32 packed, u32* out0, u32* out1, u32* out2, u32* out3);
int formatToken(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
ml::FixStr<64>* formatResToken(u32 packed);
u32 getTokenPrefix(const char* str);
u32 parseTokenFile(const char* path);

// name-guess: kinds of a packed token, its top five bits. The others are not named yet.
enum ResTokenKind {
    RES_TOKEN_PC = 2,
    RES_TOKEN_NPC = 3,
    RES_TOKEN_ENE = 4,
    RES_TOKEN_OBJ = 6
};

// Parameters of a packed token (layout: unpackToken). Name-guess; inline in retail:
// CfObjectManager::updateAreas numbers their results as inline call results.
inline u32 Tok_GetParam1(u32 packed) { return (packed >> 20) & 0x7F; }
inline u32 Tok_GetParam2(u32 packed) { return (packed >> 10) & 0x3FF; }
inline u32 Tok_GetParam3(u32 packed) { return packed & 0x3FF; }
