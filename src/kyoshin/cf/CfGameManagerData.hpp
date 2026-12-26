#pragma once

#include "monolib/util/FixStr.hpp"
#include "monolib/util/flagword.hpp"

// The global variables of kyoshin/cf/CfGameManager.cpp, for files that can not include CfGameManager.hpp.

class CScn;
namespace ml {
struct CVec3;
}

// Bits of gmGameFlags. Where a script command reads or sets the bit, the comment names it.
enum GameStateFlag {
    GAME_FLAG_BIT_01 = 0x2, // meaning not known: tested when an event file is waited for, never set
    GAME_FLAG_MAP_JUMP = 0x4, // startMapJump: the way to another map has begun
    GAME_FLAG_RESTART_BGM = 0x8, // name-guess: updateFieldBgm starts the field music again
    GAME_FLAG_MAP_PRELOADED = 0x10, // see setMapPreloaded
    GAME_FLAG_EVENT_PRELOADED = 0x20, // see setEventPreloaded
    GAME_FLAG_IN_TOWN = 0x40, // see setInTown
    GAME_FLAG_FIELD_READY = 0x80, // name-guess: the party stands on the map; off from startMapJump on
    GAME_FLAG_EVENT_QUIT = 0x100, // name-guess: quitScene fades an event out, its sound commands do nothing
    GAME_FLAG_GAME_OVER = 0x200, // see beginGameOver
    GAME_FLAG_EVENT_SEQUENCE = 0x400, // see beginEventSequence
    GAME_FLAG_MAP_SET_UP = 0x800, // name-guess: CfResBuffer::enterMapArea has run
    GAME_FLAG_MAP_OBJ_LOADED = 0x1000, // name-guess: the file of the map objects is there
    GAME_FLAG_PC_CTRL_OFF = 0x2000, // script command setPcCtrl
    GAME_FLAG_LEADER_ON_VOLUME = 0x4000, // name-guess: the leader stood on a volume when the party was made again
    GAME_FLAG_EVENT_SCRIPT = 0x8000, // name-guess: loadCfEvent, the script of an event is loaded
    GAME_FLAG_INITIALIZED = 0x10000, // see isManagerInitialized
    GAME_FLAG_MAP_ENTERED = 0x20000, // name-guess: enterMap has run once
    GAME_FLAG_EVENT_STARTED = 0x40000, // see startEvent
    GAME_FLAG_GIMMICK_JUMP = 0x80000, // script command clearGimmickJump: a map jump with effects
    GAME_FLAG_RESTORE_SAVE = 0x100000, // name-guess: the party goes where the save has it
    GAME_FLAG_TBOX_OPENING = 0x200000, // name-guess: a treasure box opens
    GAME_FLAG_EVENT = 0x400000, // script command isEvent, see setEventRunning
    GAME_FLAG_BIT_23 = 0x800000, // meaning not known: tested and cleared by the leader, never set
    GAME_FLAG_TALK_EVENT = 0x1000000, // script command isTalkEvent
    GAME_FLAG_REALTIME_EVENT = 0x2000000, // see startRealtimeEvent
    GAME_FLAG_VISION_EVENT = 0x4000000, // script command isVisionEvent
    GAME_FLAG_PARTY_TALK = 0x8000000, // name-guess: with TALK_EVENT, a talk that the leader has with the party
    GAME_FLAG_VOICE_EVENT = 0x10000000, // script command isVoiceEvent
    GAME_FLAG_BIT_29 = 0x20000000, // meaning not known: only in masks, never set
    GAME_FLAG_TIME_STOP = 0x40000000, // name-guess: setTimeStop, the time of the scene stands still
    GAME_FLAG_MINING = 0x80000000, // name-guess: something was mined; off with the next frame that looks for a point

    // Any event, menu or script that keeps the player from acting, see CfGameManager::isInPresentation.
    GAME_MASK_BUSY = GAME_FLAG_EVENT_STARTED | GAME_FLAG_TBOX_OPENING | GAME_FLAG_BIT_23 | GAME_FLAG_TALK_EVENT |
                     GAME_FLAG_REALTIME_EVENT | GAME_FLAG_VISION_EVENT | GAME_FLAG_PARTY_TALK | GAME_FLAG_BIT_29 |
                     GAME_FLAG_MINING,
    // name-guess: any talk of the leader
    GAME_MASK_TALK = GAME_FLAG_BIT_23 | GAME_FLAG_TALK_EVENT | GAME_FLAG_PARTY_TALK,
    GAME_MASK_REALTIME_EVENT = GAME_FLAG_EVENT_SEQUENCE | GAME_FLAG_REALTIME_EVENT, // see CfRes_isInRealtimeEvent
    GAME_MASK_EVENT_SCENE = GAME_FLAG_EVENT_SCRIPT | GAME_FLAG_EVENT_STARTED // see CfGameManager::isEventBusy
};

// Bits of gmPauseFlags.
enum PauseFlag {
    PAUSE_FLAG_EVENT_STARTING = 0x1, // name-guess: the first frames of an event, realtimeEventPlay waits for them
    PAUSE_FLAG_KEEP_FADE = 0x2, // name-guess: the script fades in, not the map change
    PAUSE_FLAG_NPCS_SUSPENDED = 0x4, // see suspendNpcs; never read
    PAUSE_FLAG_VISION_BGM = 0x8, // name-guess: a vision was changed, the battle music is b09
    PAUSE_FLAG_WAIT_POP = 0x10, // script command waitPop
    PAUSE_FLAG_WAIT_NEAR_POP = 0x20, // name-guess: the enemies near the party are loaded first, see isNearPopReady
    PAUSE_FLAG_LOW_MEMORY = 0x40, // name-guess: no room was left for a file
    PAUSE_FLAG_KEEP_PARTY_PLACE = 0x80, // name-guess: CfResBuffer::placeParty does not line the members up
    PAUSE_FLAG_CLOCK_BACK = 0x100, // name-guess: setClock has put the clock three hours back
    PAUSE_FLAG_BIT_09 = 0x200, // meaning not known: holds the awards back, never set
    PAUSE_FLAG_PARTY_PRELOADED = 0x400, // see preloadPartyModels
    PAUSE_FLAG_GAME_OVER = 0x800, // see beginGameOver
    PAUSE_FLAG_KIZUNA_TALK = 0x1000, // script command kizunaTalkStart
    PAUSE_FLAG_MAP_BDAT_LOADED = 0x2000, // name-guess: the bdat file of the map is there
    PAUSE_FLAG_SAVE_EVENT = 0x8000, // name-guess: gCfNandRestoredEventFlag of the save that was loaded
    PAUSE_FLAG_FORCED_PRELOAD = 0x10000, // name-guess: preloadMap with force; scene commands go on in stopped time
    PAUSE_FLAG_PAD_DISABLED = 0x20000, // script command pad_enable
    PAUSE_FLAG_BIT_18 = 0x40000, // meaning not known: no pause button, never set
    PAUSE_FLAG_BIT_19 = 0x80000, // meaning not known: no chain and no defeat, never set
    PAUSE_FLAG_EVENT_SKIP = 0x100000, // script command clearEventSkip, set by quitScene
    PAUSE_FLAG_EXITING = 0x200000, // name-guess: the game is torn down, nothing is drawn
    PAUSE_FLAG_FIELD_BGM_OFF = 0x800000, // name-guess: an event sequence has its own music
    PAUSE_FLAG_PAUSE_MODE = 0x1000000, // see setPauseMode
    PAUSE_FLAG_BIT_25 = 0x2000000, // meaning not known: no map script and no treasure boxes, never set
    PAUSE_FLAG_TIME_SKIP = 0x4000000, // script command isTimeSkip
    PAUSE_FLAG_WEAPON_CHANGED = 0x8000000, // name-guess: an event has changed a weapon
    PAUSE_FLAG_CHECK_EXTENSION = 0x10000000, // name-guess: CfPadTask asks for a Nunchuk or Classic Controller
    PAUSE_FLAG_FIELD_VISION = 0x20000000, // script command setFieldVision
    PAUSE_FLAG_SAVE_DISABLED = 0x40000000 // see CTaskGame::isSaveDisabled
};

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
    return gmTestPauseFlags(PAUSE_FLAG_PAUSE_MODE);
}

extern ml::CVec3 gmLeaderPos; // where the leader stands, see CfGameManager::updateField

// The tasks that teardown removes.
class CProcess;
extern CProcess* gmResManager;
extern CProcess* gmTaskMain;
extern CProcess* gmPadTask;

extern u32 gmFrameCounter;

extern u16 gmLeaderId; // character the player leads
extern u16 gmEnemyHoldFrames; // see CfGameManager::updateField
// Effects and sounds of the leader's jump in and out.
extern u16 gmJumpEffects[2];
extern u16 gmJumpSounds[2];

// Arts points of a character who joins, by character.
extern u32 gmJoinArtsPointTable[14];

extern bool gmSavedInWater;
extern ml::FixStr<32> gmEventName;
