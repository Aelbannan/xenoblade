#pragma once

#include "monolib/util/flagword.hpp"

// Thin owner-DATA header for kyoshin/cf/CfGameManager.cpp. The definitions
// of these .sdata globals live in CfGameManager.cpp; TUs whose include
// closure carries divergent provisional copies of the same label include
// this instead of re-declaring it locally.

class CScn;
namespace ml {
struct CVec3;
}

// Shared scene object (@sdata21) and event/presentation flag word (.sbss):
// canonical declarations for the whole tree; definitions in CfGameManager.cpp.
// Flag tests go through gmTestGameFlags: retail loads the word once per test.
extern CScn* gmScene;
class CView;
extern CView* gmCurrentView;
extern ml::CFlags<u32> gmGameFlags;
extern u16 gmMapId; // current area id
extern u16 gmAreaId; // current area sub-id
extern s16 gmBattleActorCount;

inline bool gmTestGameFlags(u32 mask) {
    return gmGameFlags.test(mask);
}

// CfGameManager mode-flag word (.sbss; sda21 access).
extern ml::CFlags<u32> gmPauseFlags;

inline int gmTestPauseFlags(u32 mask) {
    return gmPauseFlags.test(mask);
}

// The pause mode CfGameManager::setPauseMode switches on.
inline bool gmIsPauseMode() {
    return gmTestPauseFlags(0x1000000);
}

// Aim-point vector owned by this module (.bss).
extern ml::CVec3 gmLeaderPos;

// Layered CProcess hooks removed by teardownGameManager (.sbss).
class CProcess;
extern CProcess* gmResManager;
extern CProcess* gmTaskMain;
extern CProcess* gmPadTask;

// Frame counter ticked by runFrame (.sbss).
extern u32 gmFrameCounter;

// Arts-point table applied when a party member joins (.data).
extern u32 gmJoinArtsPointTable[14];
