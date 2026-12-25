#pragma once

#include <types.h>

namespace cf { class CfRes; }

// Packed resource-tag helpers (bodies in CfRes.cpp). A tag packs a kind in
// bits 27..31 and three ids in bits 20..26, 10..19 and 0..9. Kept apart from
// CfRes.hpp so the CfRes pc/reload TUs and other callers can use them without
// the full resource-manager header.

struct CfSpawnRecord;

// name-guess: results of getTagKind, what a file is and whom it belongs to. 2 to 6 are models, 7 to 11 motions,
// 12 to 17 effects, 18 to 22 sounds; those left out here have no known owner.
enum ResTagKind {
    RES_KIND_MODEL_PC = 2,
    RES_KIND_MODEL_NPC = 3,
    RES_KIND_MODEL_ENE = 4,
    RES_KIND_MODEL_WEAPON = 5,
    RES_KIND_MODEL_OBJ = 6,
    RES_KIND_MOTION_PC = 7,
    RES_KIND_MOTION_NPC = 8,
    RES_KIND_MOTION_ENE = 9,
    RES_KIND_MOTION_WEAPON = 11,
    RES_KIND_EFFECT_PC = 15,
    RES_KIND_EFFECT_ENE = 16,
    RES_KIND_EFFECT_NPC = 17,
    RES_KIND_SE_COMMON = 18,
    RES_KIND_SE_MAP = 19,
    RES_KIND_SOUND_PC = 20,
    RES_KIND_SOUND_ENE = 21,
    RES_KIND_SOUND_NPC = 22
};

// name-guess: the functions.
u32 getTagKind(u32 packed);
u32 getTagId1(u32 packed);
u32 getTagId2(u32 packed);
u32 getTagId3(u32 packed);
u32 CfRes_getWeaponId(const CfSpawnRecord* rec);
