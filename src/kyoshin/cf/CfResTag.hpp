#pragma once

#include <types.h>

// Packed resource-tag helpers (bodies in CfRes.cpp). A tag packs a kind in
// bits 27..31 and three ids in bits 20..26, 10..19 and 0..9. Kept apart from
// CfRes.hpp so the CfRes pc/reload TUs and other callers can use them without
// the full resource-manager header.

struct CfSpawnRecord;

u32 CfRes_extractBits27_5(u32 packed);
u32 CfRes_extractBits20_7(u32 packed);
u32 CfRes_extractBits10_10(u32 packed);
u32 CfRes_getAddrLow10(u32 packed);
int CfRes_resolveSelfPacked(u32 packed, int arg2);
int CfRes_isLocalResReady(int inst, u32 packed);
int CfRes_lookupLocalIndex(u32 handle);
int CfRes_tryDelegateLoad1(u32 packed, int op);
u32 CfRes_getField18(const CfSpawnRecord* rec);
