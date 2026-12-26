#pragma once

#include <types.h>

namespace cf { class CfGameManager; }

struct CfResRingHeader;

// name-guess: the commands of the scene, after what their handlers do.
enum SceneCommand {
    SCENE_CMD_STOP = 0,
    SCENE_CMD_CREATE_MAP = 1,
    SCENE_CMD_LOAD_MAP_TABLES = 2,
    SCENE_CMD_CREATE_OBJECT = 3,
    SCENE_CMD_PLACE_PARTY = 4,
    SCENE_CMD_SET_FIELD_LEADER = 5,
    SCENE_CMD_WAIT_FRAMES = 6,
    SCENE_CMD_EMPTY_7 = 7,
    SCENE_CMD_LOAD_EVENT_FILE = 8,
    SCENE_CMD_WAIT_EVENT_FILE = 9,
    SCENE_CMD_LOAD_EVENT_RESOURCES = 10,
    SCENE_CMD_CHANGE_MAP = 11,
    SCENE_CMD_SPAWN_PARTY = 12,
    SCENE_CMD_EMPTY_13 = 13,
    SCENE_CMD_REQUEST_UI = 14,
    SCENE_CMD_SPAWN_LANDMARKS = 15,
    SCENE_CMD_FADE = 16,
    SCENE_CMD_EMPTY_17 = 17,
    SCENE_CMD_END_EVENT = 18,
    SCENE_CMD_END_EVENT_STARTING = 19,
    SCENE_CMD_RESTART_BGM = 20,
    SCENE_CMD_CONTINUE_AT_LANDMARK = 21,
    SCENE_CMD_WAIT_VOICE = 22,
    SCENE_CMD_START_LEADER_ACT = 23,
    SCENE_CMD_WAIT_FADE = 24,
    SCENE_CMD_FADE_IN_MAP = 25,
    SCENE_CMD_REQUEST_ALL_UI = 26,
    SCENE_CMD_WAIT_RESOURCE = 27,
    SCENE_CMD_FINISH_GIMMICK_JUMP = 28,
    SCENE_CMD_CLEAR_GIMMICK_JUMP = 29,
    SCENE_CMD_WAIT_NAND = 30,
    SCENE_CMD_RELEASE_BATTLE_UI = 31,
    SCENE_CMD_OPEN_MINI_MAP = 32,
    SCENE_CMD_STOP_SOUNDS = 33,
    SCENE_CMD_FADE_IN_AND_ENABLE_CTRL = 34,
    SCENE_CMD_WAIT_EVENT_SCRIPT = 35,
    SCENE_CMD_WAIT_NEAR_POP = 36,
    SCENE_CMD_ENABLE_PC_CTRL = 37,
    SCENE_CMD_RETRY_MAP_PRELOAD = 38,
    SCENE_CMD_LOAD_MAP_BDAT = 39,
    SCENE_CMD_WAIT_MAP_BDAT = 40,
    SCENE_CMD_COUNT = 41
};

// name-guess: the colour of a fade as the one data word of its command.
union CfFadeColor {
    u8 rgba[4];
    u32 word;
};

// The commands that wait for the game manager, in a ring of words. pumpCommands takes them out and calls their
// handlers through a table of member functions, so all handlers have the same parameters. A handler returns
// whether the commands behind it wait until the next frame; most of those put their own command back first.
struct CfResBuffer {
    CfResBuffer();
    ~CfResBuffer();
    void clear();

    int pushRec(u8 command, u32 option, u32 data, const u32* args, int count);
    int pushBackwards(u8 command, u32 option, u32 data, const u32* args, int count);
    bool cancelCommand(u32 command);
    bool hasCommand(u32 command);
    void popHeader(CfResRingHeader* header);
    int popRecord(u32* headerOut, u32* dataOut);

    int stopPump(u16, u32, u32*, u32);
    int loadEventFile(u16 isEvent, u32 token, u32*, u32);
    int waitEventFile(u16 isEvent, u32 token, u32* args, u32 count);
    int retryMapPreload(u16 retries, u32 token, u32*, u32);
    int changeMap(u16 mapId, u32 areaId, u32*, u32);
    int continueAtLandmark(u16 landmarkId, u32, u32*, u32);
    int preloadEventResources(u32 isEvent, u32 token);
    int startMap();
    int loadEventResources(u16 isEvent, u32 token, u32*, u32);
    int createMap(u16 option, u32 token, u32*, u32);
    int loadMapTables(u16 mapId, u32 areaId, u32* args, u32 count);
    void enterMapArea();

    // Command pump and the remaining handlers.
    int pumpCommands(u32* waitingCommand);
    int waitEventScript(u16 option, u32 data, u32* args, u32 count);
    int waitNearPop(u16 option, u32 data, u32* args, u32 count);
    int enablePcCtrl(u16 option, u32 data, u32* args, u32 count);
    int spawnParty(u16 option, u32 data, u32* args, u32 count);
    int createObject(u16, u32 data, u32* args, u32);
    int placeParty(u16 option, u32 keepCtrlOff, u32* args, u32 count);
    int setFieldLeader(u16, u32, u32*, u32);
    int emptyCommand13(u16, u32, u32*, u32);
    int emptyCommand7(u16, u32, u32*, u32);
    int waitFrames(u16 framesLeft, u32 data, u32* args, u32 count);
    int requestUi(u16 battle, u32 field, u32*, u32);
    int releaseBattleUi(u16 option, u32 data, u32* args, u32 count);
    int spawnLandmarks(u16, u32, u32*, u32);
    int startFade(u16 frames, u32 color, u32*, u32);
    int stopSounds(u16 frames, u32, u32*, u32);
    int emptyCommand17(u16, u32, u32*, u32);
    int restartBgm(u16, u32, u32*, u32);
    int endEvent(u16 option, u32 data, u32* args, u32 count);
    int endEventStarting(u16 framesLeft, u32 data, u32* args, u32 count);
    int waitVoice(u16 option, u32 data, u32* args, u32 count);
    int startLeaderAct(u16 actId, u32, u32*, u32);
    int waitFade(u16 option, u32 data, u32* args, u32 count);
    int fadeInMap(u16, u32, u32*, u32);
    int finishGimmickJump(u16 framesLeft, u32 data, u32* args, u32 count);
    int waitNand(u16 option, u32 data, u32* args, u32 count);
    int clearGimmickJump(u16, u32, u32*, u32);
    int requestAllUi(u16, u32, u32*, u32);
    int openMiniMap(u16, u32, u32*, u32);
    int waitResource(u16 option, u32 data, u32* args, u32 count);
    int fadeInAndEnableCtrl(u16, u32, u32*, u32);
    int loadMapBdat(u16 option, u32 token, u32*, u32);
    int waitMapBdat(u16 option, u32 data, u32* args, u32 count);

    u32 buffer[0x100];
    u32 mReadIndex;
    int mCount; // words in use
    cf::CfGameManager* mManager;
};

namespace cf {
// name-guess: a map area that stays dark when the party enters it at one step of the story.
struct KeepFadeArea {
    u32 mStoryProgress;
    u16 mMapId;
    u16 mAreaId;
};
} // namespace cf
