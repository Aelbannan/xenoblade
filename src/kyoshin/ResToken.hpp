#pragma once

#include <types.h>
#include "monolib/util.hpp"

void appendTokenText(ml::FixStr<64>& buf, int type, u32 number1, u32 number2, u32 number3);
int ParseDigitStr(const char* str, int digitCount, int* out);
u32 packMapToken(u32 mapId, u32 areaId);
u32 packEventToken(u32 mapId, u32 areaId, u32 eventId);
u32 packPcToken(u32 charaId, u32 variant, u32 part);
u32 packEneToken(u32 number1, u32 number2, u32 number3);
void unpackToken(u32 packed, u32* kind, u32* number1, u32* number2, u32* number3);
int formatToken(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
ml::FixStr<64>* formatResToken(u32 packed);
u32 getTokenKind(const char* str);
u32 parseTokenFile(const char* path);

// name-guess: the kinds of files a packed token can name, its top five bits. After the directories and prefixes
// in sTokFormatTable; those of EG and CC are not understood.
enum ResTokenKind {
    RES_KIND_MAP = 1,             // ma
    RES_KIND_MODEL_PC = 2,        // pc
    RES_KIND_MODEL_NPC = 3,       // np
    RES_KIND_MODEL_ENE = 4,       // en
    RES_KIND_MODEL_WEAPON = 5,    // wp
    RES_KIND_MODEL_OBJ = 6,       // oj
    RES_KIND_MOTION_PC = 7,       // mp
    RES_KIND_MOTION_NPC = 8,      // mn
    RES_KIND_MOTION_ENE = 9,      // me
    RES_KIND_MOTION_OBJ = 10,     // mo
    RES_KIND_MOTION_WEAPON = 11,  // mw
    RES_KIND_EFFECT_MAP = 12,     // em
    RES_KIND_EFFECT_EG = 13,      // eg
    RES_KIND_EFFECT_COMMON = 14,  // er
    RES_KIND_EFFECT_PC = 15,      // ep
    RES_KIND_EFFECT_ENE = 16,     // ee
    RES_KIND_EFFECT_NPC = 17,     // el
    RES_KIND_SE_COMMON = 18,      // ss
    RES_KIND_SE_MAP = 19,         // sm
    RES_KIND_SOUND_PC = 20,       // sp
    RES_KIND_SOUND_ENE = 21,      // se
    RES_KIND_SOUND_NPC = 22,      // sn
    RES_KIND_BGM_FIELD = 23,      // fl
    RES_KIND_BGM_EVENT = 24,      // ve
    RES_KIND_BGM_BATTLE = 25,     // bt
    RES_KIND_BGM_DUNGEON = 26,    // dn
    RES_KIND_BGM_TOWN = 27,       // tw
    RES_KIND_EVENT_SCRIPT = 28,   // vs
    RES_KIND_MAP_OBJECTS = 29,    // md
    RES_KIND_COLLISION = 30,             // cc
    RES_KIND_COUNT = 31
};

// Parameters of a packed token (layout: unpackToken). Name-guess; inline in retail:
// CfObjectManager::updateAreas numbers their results as inline call results.
inline u32 Tok_GetParam1(u32 packed) { return (packed >> 20) & 0x7F; }
inline u32 Tok_GetParam2(u32 packed) { return (packed >> 10) & 0x3FF; }
inline u32 Tok_GetParam3(u32 packed) { return packed & 0x3FF; }
