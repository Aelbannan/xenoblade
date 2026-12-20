#pragma once

#include <types.h>

// Thin owner-API header for cf::CBattleManager::getInstance()
// (retail symbol getInstance__Q22cf14CBattleManagerFv).
//
// The real declaration is the static member in kyoshin/cf/CBattleManager.hpp
// (defined in kyoshin/cf/CBattleManager.cpp, singleton pointer
// lbl_eu_80663F00). Most caller TUs treat the singleton opaquely and cannot
// include the full CBattleManager class (heavy transitive types / include
// cycles), so this header carries the ONE shared import under the retail
// pre-mangled name with a void* return; callers cast at the use site.
//
// This is the only copy: do not re-declare this symbol in other headers or
// TUs (divergent extern "C" return types trip MWCC 10505, which is what the
// old per-TU #define-renames papered over).
// (removed unused premangled getInstance__Q22cf14CBattleManagerFv)

namespace cf { class CBattleManager; }

// Per-frame battle-manager update (retail-unmangled updateBattleManager, defined
// in kyoshin/cf/CBattleManager.cpp). One shared import; the singleton getter
// above already returns void*, so callers bind without casts.

// Battle event dispatch (retail-unmangled func_800F3970, defined in
// kyoshin/cf/CBattleManager.cpp). One shared import; params are opaque
// pointers so caller TUs with minimal CBattleManager views bind without
// conversions (word-sized args -> identical call-site codegen).

// C++-linkage battle helpers defined in CBattleManager.cpp. Their retail
// symbols are mangled, so callers take these declarations from this owner API
// header instead of keeping per-TU extern copies.

// CBattleMan_SetPartyFlagReset / BumpUnk94Key / FindActorByKind /
// RaiseBattleFlag10 / DropBattleFlag10 / RefreshChainEnum are now
// real cf::CBattleManager members in CBattleManager.hpp.
// (line-neutral)
// (line-neutral)
