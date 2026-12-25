#pragma once

#include "monolib/util/FixStr.hpp"
#include "monolib/util/flagword.hpp"

// The global variables of kyoshin/cf/CfGameManager.cpp, for files that can not include CfGameManager.hpp.

class CScn;
namespace ml {
struct CVec3;
}

// The scene and the flag words of the game, defined in CfGameManager.cpp. Flags are tested with gmTestGameFlags: the
// word is read once for each test.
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

// Layered CProcess hooks removed by teardown (.sbss).
class CProcess;
extern CProcess* gmResManager;
extern CProcess* gmTaskMain;
extern CProcess* gmPadTask;

extern u32 gmFrameCounter;

// Arts-point table applied when a party member joins (.data).
extern u32 gmJoinArtsPointTable[14];

extern u8 gmSavedInWater;
extern ml::FixStr<32> gmEventName;
