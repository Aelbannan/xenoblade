#pragma once

#include <types.h>

namespace cf { class CfGameManager; }

// Game-manager command ring (0x40C, owned at CfGameManager::mResBuffer). pumpCommands takes the records out
// and calls their handlers through a table of member functions, so all handlers
// have the same parameters.
struct CfResRingHeader;

// name-guess: the colour of a fade as the one data word of its command.
union CfFadeColor {
    u8 rgba[4];
    u32 word;
};

struct CfResBuffer {
    CfResBuffer();
    ~CfResBuffer();
    void clear();

    int pushRec(u8 key, u32 cmd, u32 data, const u32* args, int count);
    int pushBackwards(u8 key, u32 cmd, u32 data, const u32* args, int count);
    bool markKey(u32 key);
    bool findKey(u32 key);
    void popHeader(CfResRingHeader* header);
    int popRecord(u32* headerOut, u32* dataOut);

    int stopPump(u16, u32, u32*, u32);
    int loadFileEventArchive(u16 flag, u32 token, u32*, u32);
    int handleFileEventLoad(u16 isEvent, u32 token, u32* args, u32 count);
    int requestResourceLoad(u16 retries, u32 token, u32*, u32);
    int reloadMapSection(u16 mapId, u32 areaId, u32*, u32);
    int handleMapChangeEvent(u16 landmarkId, u32, u32*, u32);
    int cleanupMgrSlotTable2(u32 isEvent, u32 token);
    int cleanupMgrSlots();
    int dispatchSlotCleanup(u16 isEvent, u32 token, u32*, u32);
    int loadFileEventTable(u16 option, u32 token, u32*, u32);
    int loadMapTables(u16 mapId, u32 areaId, u32* args, u32 count);
    void refreshMapAreaEvents();

    // Command pump and the remaining handlers.
    int pumpCommands(u32* outFlag);
    int waitEventScript(u16 option, u32 data, u32* args, u32 count);
    int waitNearPop(u16 option, u32 data, u32* args, u32 count);
    int enablePcCtrl(u16 option, u32 data, u32* args, u32 count);
    int partyRebuild(u16 option, u32 data, u32* args, u32 count);
    int createObject(u16, u32 data, u32* args, u32);
    int partyMove(u16 a, u32 b, u32* c, u32 d);
    int setFieldLeader(u16, u32, u32*, u32);
    int emptyCommand13(u16, u32, u32*, u32);
    int emptyCommand7(u16, u32, u32*, u32);
    int waitFrames(u16 option, u32 data, u32* args, u32 count);
    int refreshUI(u16 a, u32 b, u32*, u32);
    int releaseBattleUi(u16 option, u32 data, u32* args, u32 count);
    int spawnLandmarks(u16, u32, u32*, u32);
    int fadeColor(u16 option, u32 color, u32*, u32);
    int stopSounds(u16 b, u32, u32*, u32);
    int emptyCommand17(u16, u32, u32*, u32);
    int restartBgm(u16, u32, u32*, u32);
    int endEvent(u16 option, u32 data, u32* args, u32 count);
    int endEventStarting(u16 option, u32 data, u32* args, u32 count);
    int waitVoice(u16 option, u32 data, u32* args, u32 count);
    int startLeaderAct(u16 option, u32, u32*, u32);
    int waitFade(u16 option, u32 data, u32* args, u32 count);
    int fadeInMap(u16, u32, u32*, u32);
    int finishGimmickJump(u16 framesLeft, u32 data, u32* args, u32 count);
    int waitNand(u16 option, u32 data, u32* args, u32 count);
    int clearGimmickJump(u16, u32, u32*, u32);
    int flushUI(u16, u32, u32*, u32);
    int openMiniMap(u16, u32, u32*, u32);
    int waitResource(u16 option, u32 data, u32* args, u32 count);
    int fadeInAndEnableCtrl(u16, u32, u32*, u32);
    int loadMapBdat(u16 option, u32 token, u32*, u32);
    int waitMapBdat(u16 option, u32 data, u32* args, u32 count);

    u32 buffer[0x100]; // ring
    u32 mReadIndex;    // ring read index
    int mCount;    // remaining word count
    cf::CfGameManager* mManager; // 0x408
};

namespace cf {
// 8-byte entry of the map area-event table walked by
// CfResBuffer::refreshMapAreaEvents: scene id plus area id/sub-id pair.
struct CfResPcAreaEntry {
    /* 0x00 */ u32 mSceneId;
    /* 0x04 */ u16 mAreaId;
    /* 0x06 */ u16 mSubId;
};
} // namespace cf
