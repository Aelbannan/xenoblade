#pragma once

// TU-private imports and layout views for kyoshin/cf/CBattleManager.cpp
// (moved out of the public CBattleManager.hpp so that header stays lean).

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"

#include "kyoshin/cfsys/CfObjectImplMove.hpp"  // canonical extern "C" evalBattleTarget

// --- Standalone function access structs (CBattleManager.cpp) ---

// Intrusive linked-list node: +0x00 = next, +0x04 = unk, +0x08 = data ptr
struct SimpleListNode {
    SimpleListNode* next; // +0x00
    u32 field_4;          // +0x04
    void* data;           // +0x08
};

// Object layout for registerBattleActor's actor param: flags at +0x3374,
// vtable-holder at +0x3ED4 (dispatched as a real virtual on the owning


// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

// Battle event dispatch table entry for sBattleEventTable (12 bytes each)
struct BattleTableEntry {
    u32 selector;
    s16 val;
    s8 byteVal;
    u8 pad_07;
    u32 pad_08;
};

extern "C" void __dl__FPv(void*);
extern "C" void __dla__FPv(void*);

extern u32 sAttackSoundIdTable[];       // attack sound-id table (retail .rodata)

// Same-TU / shared battle helpers with retail-unmangled names (declared in
// CBattleManager.hpp so call sites in this unit emit the retail reloc names
// instead of a namespace-mangled C++ form).
extern "C" void CChain_ForwardVoiceClear(cf::CChain* chain);

// C++-mangled retail import
void* findObjectById(int id);

// Formerly reached through kyoshin/cf/CVisionImports.hpp.
