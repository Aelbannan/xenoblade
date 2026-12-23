#pragma once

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
extern u32 gmGameFlags;

// Tests gmGameFlags through a const view; a const-qualified load is never
// CSE'd with plain reads of the word, so callers keep retail's separate load.
inline bool gmTestGameFlags(u32 mask) {
    const u32& flags = gmGameFlags;
    return (flags & mask) != 0;
}

// CfGameManager mode-flag word (.sbss; sda21 access).
extern u32 gmPauseFlags;

inline int gmTestPauseFlags(u32 mask) {
    const u32& flags = gmPauseFlags;
    return (flags & mask) != 0;
}

// The pause mode CfGameManager::setPauseMode switches on.
inline bool gmIsPauseMode() {
    return gmTestPauseFlags(0x1000000);
}

// Aim-point vector owned by this module (.bss).
extern ml::CVec3 gmAimPoint;

// Layered CProcess hooks removed by teardownGameManager (.sbss).
class CProcess;
extern CProcess* gmResManager;
extern CProcess* gmTaskMain;
extern CProcess* gmPadTask;

// Frame counter ticked by func_8007C8C8 (.sbss).
extern u32 gmFrameCounter;

// Arts-point table applied when a party member joins (.data).
extern u32 gmJoinArtsPointTable[14];
