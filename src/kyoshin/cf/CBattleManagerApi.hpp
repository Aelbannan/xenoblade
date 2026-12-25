#pragma once

#include <types.h>


namespace cf { class CBattleManager; }

// Per-frame battle-manager update (retail-unmangled updateBattleManager, defined
// in kyoshin/cf/CBattleManager.cpp). One shared import; the singleton getter
// above already returns void*, so callers bind without casts.

// Battle event dispatch (retail-unmangled applyTensionEvent, defined in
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
