#pragma once

#include <types.h>

namespace cf { class CBattleManager; }

// C++-linkage battle helpers defined in CBattleManager.cpp. Their retail
// symbols are mangled, so callers take these declarations from this owner API
// header instead of keeping per-TU extern copies.

// CBattleMan_SetPartyFlagReset / BumpUnk94Key / FindActorByKind /
// RaiseBattleFlag10 / DropBattleFlag10 / RefreshChainEnum are now
// real cf::CBattleManager members in CBattleManager.hpp.
// (line-neutral)
// (line-neutral)
