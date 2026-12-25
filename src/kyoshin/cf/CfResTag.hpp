#pragma once

#include <types.h>

namespace cf { class CfRes; }

// Packed resource-tag helpers (bodies in CfRes.cpp). A tag packs a kind in
// bits 27..31 and three ids in bits 20..26, 10..19 and 0..9. Kept apart from
// CfRes.hpp so the CfRes pc/reload TUs and other callers can use them without
// the full resource-manager header.

struct CfSpawnRecord;

u32 getPackedBits27(u32 packed);
u32 getPackedBits20(u32 packed);
u32 getPackedBits10(u32 packed);
u32 getPackedBits0(u32 packed);
u32 CfRes_getWeaponId(const CfSpawnRecord* rec);
