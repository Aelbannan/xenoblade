#pragma once

#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "monolib/util/fixed_array.hpp"
#include "kyoshin/cf/CBattleManagerApi.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene / gmGameFlags (defined in this module)
#include "monolib/mpfsys/MpfMapPart.hpp"

template <typename T> class reslist;
struct CPad;
struct CfSpawnRecord;
struct CItemData;
struct CItemRec;
class CScn;
struct EffectRoot;
class CScnNw4r;
class CView;
struct VoiceSource;
class CfCamEventManager;
struct CfResBuffer;
class CtrlWork;
class CSysWinBuff;
struct ResInfoEntry;
struct BdatHeader;
namespace ml { struct CVec3; struct CCol4; }

extern u8 gNandInWater; // CfNandManager.cpp

namespace cf {
class CHelpManager;
class CfMapEffectManager;
class CfTFile;
class CfMapObjList;
class CfObject;
class CfObjectColl;
class CfObjectEff;
class CfObjectImpl;
class CfObjectMap;
// Party block returned by CtrlObjectParamWork::getSlots (ids {arr1[3], arr2[6], arr3} @ +4);
// layout defined in src/kyoshin/cf/CtrlObjectParam.hpp - only pointers are
// passed around here.
struct CtrlObjectParamSlots;
}



// Typed C-linkage declaration lives in the monolib coli owner header.
#include "monolib/coli/ColiShape.hpp"

// (The old UnkContainerIntf3E9C / UnkObj3E9C container view was deleted:
// setClock now addresses the +0x3E9C CfObjectMove subobject directly
// ((u8*)rawObj + 0x3E9C, same idiom as CfObjectActor.cpp) and dispatches its
// real slots 0x10/0x20 (CObjectState::clearObjFlags/clearObjState).)

/* TODO: it's possible this file contains multiple separate classes, either just all being put in here,
or due to being in separate files, but compiled together in one file (unity compilation). For now,
to make things simpler, everything exists in a single class. */
namespace cf{
    struct CfPadData;
    class CfObject;
    class CfCam;
    class CfObjectMove;
    // Unofficial name. The member names are guesses too (name-guess), after the script command that
    // calls a function, or what its body does.
    class CfGameManager{
    public:
        CfGameManager();

        static CfGameManager* getInstance();
        // Fills the game manager and creates its processes at boot. hasLeader (name-guess)
        // is stored as the id of the leader: 1 is Shulk, 0 nobody.
        static CfGameManager* init(CScnNw4r* scene, CView* view, bool hasLeader);
        // The game's main view.
        static CView* getMainView() { return gmCurrentView; }
        // Presentation/event flag probe on gmGameFlags. Retail callers evaluate
        // getInstance() first, then pass only the mask.
        static bool isGlobalCamFlagSet(int mask) { return (gmGameFlags.mBits & mask) != 0; }
        // gmGameFlags probes (defined in CfRes.cpp); like isGlobalCamFlagSet,
        // retail callers often evaluate getInstance() first.
        static int isEventBusy(); // name-guess: an event is loading (0x8000) or running (0x40000)
        static u32 isEventRunning(); // see setEventRunning
        static int isEventStarted(); // name-guess: 0x40000, set by startEvent
        static int isInTown() { return (gmGameFlags >> 6) & 1; } // see setInTown
        // name-guess: any event, menu or script that keeps the player from acting.
        static bool isInPresentation() { return (gmGameFlags & GAME_MASK_BUSY) != 0; }
        static int isPaused() { return (gmPauseFlags >> 24) & 1; } // see setPauseMode
        // name-guess. Retail numbers it like a call result (CfObjectPc::applyDamageFloor).
        static CScn* getScene() { return gmScene; }

        static void setClock(int hour, int minute, int settle);
        static void enablePadFlags(u32 enableFlags, bool enable);
        static bool isManagerInitialized();
        static void teardown();
        static void enterMap(int mapId, int areaId, const char* name, int nameIndex, int restore);
    static void setPauseMode(bool enabled);
        static u32 getStoryProgress();
        static bool isSceneLoading();
        static u32 getCurrentPadChannel();
        static cf::CfObjectMap* getMap();
        static CfObjectMove* getPlayer(int playerIndex);
        static u32 getEnabledInputFlags();
        // Retail callers pass -1 in r3 at every call site; the body ignores it.
        static bool isClassicController(s16 selector);
        static void setCurrentPadPtr(CPad* pad, u32 channel);
        static CPad* getPad(int channel);
        static void setPad(u32 channel, CPad* pPad, u32 systemType);
        static CfPadData* getCfPadData();
        static CPad* getCurrentPad();

        static bool testGameFlagBit(int bit){
            return gmGameFlags & (1 << bit);
        }

        static void setGameFlagBit(int bit, bool state){
            if(state == true) gmGameFlags |= (1 << bit);
            else gmGameFlags &= ~(1 << bit);
        }

        // Per-player file streams (createSubsystems allocates three CfTFile;
        // teardown cancels and deletes them).
        CfTFile* mFiles[3];
        // Party warp target (startMapJump stores it; CfResBuffer::partyRebuild
        // hands it to spawnParty with mWarpYaw).
        ml::CVec3 mWarpPos;    // 0x0C
        // Player 0 displacement over the last frame (updateField).
        ml::CVec3 mPlayerMove; // 0x18
        f32 mWarpYaw;          // 0x24
        // Script/event name: CfScriptManager::makeName writes it, enterMap formats it.
        ml::FixStr<64> mScriptName;
        // Map name, "%02d%02d"-style (requestMap).
        ml::FixStr<16> mMapName;
        u32 mOpenTboxId; // 0x80: id of the treasure box being opened; holds the field BGM
        u8 unk84[2];
        u16 mAreaScriptPeriod; // 1 day, 2 night (startAreaScript)
        // Signed halfwords: quitScene reads them with lha (reset-to -1
        // sentinel), startEvent writes them through u16 casts.
        s16 mEventId;
        s16 mEventArg; // name-guess: second argument of startEvent; never read
        s32 mBattleUiFrames; // frames the battle screen has been idle (restoreBattleUi)
        cf::CfObjectMap* mMap;
        //between CObjectParam - CfObjectMove
        //likely player character object array, seems to always store pointers
        //to CfObjectPc objects except pointing at the 4th vtable
        mtl::fixed_array<CfObjectMove*, 3> mPlayers;
        CfMapEffectManager* mMapEffects; // map-effect manager (releaseHandle on map change)
        CfMapObjList* mMapObjList;
        CtrlWork* mCtrlWork;
        CfResBuffer* mResBuffer;
        CfCam* mCamera;
        CfCamEventManager* mCamEvents;

        // sUnkFlags / spScene are exported globals gmGameFlags / gmScene
        // (declared in CfGameManagerData.hpp, defined in CfGameManager.cpp).
public:
    static void clearBgmEntries();
    // r3 is a mode flag (cmpwi r3,0), not `this`: callers pass 0/1.
    static void resetGameFlags(int mode);
    static void enableGameFlag(u32 flags);
    static void setBgmEntry(u32 slot, u32 dayBgm, u32 nightBgm, float fadeTime, u8 fadeOld);
    static void setFieldBgm(u32 dayBgm, u32 nightBgm, u8 fadeOld, float fadeTime);
    static void setNextFieldBgm(u32 dayBgm, u32 nightBgm, f32 fadeTime);
    static void setTownBgm(u32 dayBgm, u32 nightBgm, f32 fadeTime, u8 fadeOld);
    static const char* getTownBgmName(); // name-guess
    ~CfGameManager();
    void resetManagerState();
    void createSubsystems(CScn* scene);
    int runFrame();
    static bool isGameFlagEnabled();
    // Retail callers evaluate getInstance() first, then pass only the mask.
    static bool isGameFlagMaskSet(u32 mask);
    static void checkPauseButton();
    void updateCameraState();
    static void updateWeather();
    void updateFieldBgm();
    static void disableGameFlag(u32 flags);
    void updateBattleBgm();
    static void restartFieldBgm();
    void syncMapObjects();
    void leaveScene();
    static EffectRoot* getResetDataPtr();
    bool createMap(u32 mapId, u32 areaId);
    static void initDefaultEquipment();
    static u32 getCharSlotRes(u32 charId, u32 slot);
    static bool loadCharResources(s32 charId, s32* current, u32 priority);
    static u32 requestCharResources(u32 charId, bool onlyIfInParty);
    static void requestPartyResources(bool reserveOnly);
    static void fadeOutGameEffects();
    static void loadMapTables(u32 mapId, u32 areaId);
    static bool isActiveMember(u32 charId);
    static void clearGameFlagMask(u32 mask);
    static u32 getSlotItemKind(u32 slot);
    static bool transferMemberEquipment(u16 charId, u32 joining);
    static void checkCharItems(u16 dataId);
    static void checkAllItems();
    static void setParty(const s16* list, s32 mode);
    static void copyCharParam(u32 charId, u32 itemId);
    u16 getItemId();
    void linkItemNode();
    void checkFlagEquality();
    static bool isInBattle();
    static void togglePauseFlag(u32 mask, bool enable);
    static u16 getLastLandmarkId();
    static void setLastLandmarkId(u16 value);
    // Whether the leader is inside a building (the sounds have a column in_out for it). name-guess
    static bool isLeaderInside();
    static void updateField();
    void trackPlayerMove();
    static void refreshCameraIfCurrentView();
    static void resetCameraIfCurrentView();
    static u32 pushSceneCommand(u8 command, u32 arg, u32 data, u32* args, int count);
    static bool cancelSceneCommand(u32 command);
    static bool hasSceneCommand(u32 command);
    static void stubEmptyC(int flag);
    // Retail callers pass (0x1000, 0/1); the body is empty.
    static void stubEmptyD(int flag, int enable);
    static void stubEmptyE(u32 mask);
    // Always 0. The callers pass a mask (8, 0x800) and print debug text when it is set. name-guess
    static u32 testDebugFlag(u32 mask);
    static void suspendNpcs();
    static void resumeNpcs();
    static CfObjectMove* spawnParty(u16 leaderId, const ml::CVec3* pos, u32 exactPos, float yaw);
    static void getFollowPos(CfObject* obj, s32 index, ml::CVec3* out);
    static CfObjectMove* spawnPartyActor(const ml::CVec3* pos, float yaw);
    // Retail callers pass (id & 0xFFFF, flag) in r3/r4.
    static CfObjectMove* changeLeader(u16 id, u32 reset);
    // Whether the leader stood in water when the loaded game was saved; both words are set together. name-guess
    static u32 isSavedInWater();
    static u8 isNandInWater() { return gNandInWater; }
    static CfObject* createObjectByName(const char* name, u32 row);
    static CfObject* createObjectFromRes(u32 modelRes, u32 motionRes, CfObjectImpl* impl);
    // Release a spawned object (tail call into gmRemoveObject).
    static void releaseObject(CfObject* obj);
    // Fill a pc spawn record for character `charId` (mode: equip slots vs
    // base part rows; flag: weapon id column).
    static void fillPcSpawnRecord(u16 charId, CfSpawnRecord* rec, u32 mode, u32 flag);
    static u32 packThreeFieldIds(u32 first, u32 second, u32 third) {
        return 0x38000000 | (first << 20) | (second << 10) | third;
    }
    static CfObject* createPc(const char* name, u16 charId, u32 npc, u32 unused);
    static CfObject* createObjByName(const char* name, u16 row); // name-guess
    static CfObject* createObjByKey(u32 modelKey, u32 motionKey);
    CfTFile* getObjectFile() { return mFiles[2]; }
    // Creates the area's work/effect object for a gimmick or effect id (r3);
    // the second argument is always 0 at the call sites.
    static CfObject* createMapEffect(u32 effectId, u32 unused);
    // Retail passes the effect index in r3 and uses the r3 result.
    static CfObject* createCommonEffect(u32 effectId);
    static CfObjectEff* createEffectFromRes(u32 effectRes, ResInfoEntry* info, u32 fileRes);
    static CfObject* createNpcByName(const char* name, u16 row);
    static CfObjectMove* createPartyMember(u16 charId);
    static CfObject* createEnemyByName(const char* name, u32 index, u16 group, u32 slot);
    static CfObjectColl* createCollisionArea();
    static CfObject* createPointByName(const char* name, u16 index);
    static CfObject* createObjectFromTokens(const char* modelName, const char* motionName, CfObjectImpl* impl);
    static void assignCameraTarget(CfObject* target);
    static void setPlayerCamera(bool special, int blend);
    static void createFollowCamera(u32 blend, u32 keepOffset, u32 blendFrames);
    static void createCamera(u32 type, CfObjectMove* target);
    static void createPlayerCamera(u32 type, u32 blend);
    static void beginCameraKeys(u32 type, u32 spline, u32 blendFrames, u32 fourth, CfObject* target);
    static void endCameraKeys();
    static void addCameraKey(u16 frame, ml::CVec3* pos, ml::CVec3* target, f32 fov, int kind);
    static bool isCameraKeyMoving();
    static void setCameraMode(u32 mode);
    static CfCam* getCamera();
    static CfCam* getActiveCameraObject();
    static void addPopId(int popId);
    static void setPopSheet(const char* name);
    static void setMapPopSheet(u32 mapId, u32 areaId);
    static void setStoryProgress(u32 value, bool makeCurrent);
    static u32 getQuestProgress(u32 questId);
    static bool isCharJoined(u32 charId);
    static bool setCharJoined(u32 charId, bool joined);
    static s32 getAffinityIndex(s32 charA, s32 charB);
    static s32 getAffinity(s32 charA, s32 charB);
    static void clampValueToRange(s32 minimum, s32* value, s32 maximum);
    static void addAffinity(s32 charA, s32 charB, s32 amount);
    static u32 isAwardEarned(u32 awardId);
    static void setAwardEarned(u32 awardId, bool earned);
    static bool isAllEventsDone();
    static u32 getAwardCount(u32 awardId);
    static void setAwardCount(u32 awardId, u32 count);
    static void queueAward(u32 awardId);
    static void flushAwardQueue();
    static void copyAwardQueue(u16* values);
    static CfMapEffectManager* getMapEffectManager();
    static u32 isMapReady();
    void setMapRow(u32 mapId, u32 areaId);
    static void resetCameraTarget();
    static void swapLeader(CfObjectMove* player);
    static void reorderPlayers();
    static void setFieldLeader(cf::CfObjectMove* player);
    static CfObjectMove* getLeader();
    static u32 playerHasSkillId(int playerIndex, u32 id);
    static s32 sumPlayerSkillValues(int playerIndex, int id);
    static bool isPlayerReadyForEvent(int playerIndex, bool requireFlag);
    static bool isLeaderFree(int);
    static bool isPlayerFree(int playerIndex);
    u32 isStateFlag20Set();
    s32 getStateTimer532();
    static void getMapAndArea(u16* mapId, u16* areaId);
    static void tick();
    void requestMap(u32 mapId, u32 areaId);
    static u32 getPrevMapRow();
    static u32 getMapRow();
    static void setKeepMapItems(u32 value);
    static void preloadMap(u32 mapId, u32 areaId, bool force);
    // name-guess: the next functions, bits 0x10 to 0x40 of gmGameFlags.
    static bool isEventPreloaded() { return (gmGameFlags.mBits & GAME_FLAG_EVENT_PRELOADED) != 0; }
    static bool isMapPreloaded() { return (gmGameFlags.mBits & GAME_FLAG_MAP_PRELOADED) != 0; }
    static void setMapPreloaded() { gmGameFlags.mBits |= GAME_FLAG_MAP_PRELOADED; }
    static void preloadEvent(u32 mapId, u32 areaId, u32 eventId);
    static void setEventPreloaded() { gmGameFlags.mBits |= GAME_FLAG_EVENT_PRELOADED; }
    static void preloadPartyModels();
    static u32 packTwoFieldIds(u32 first, u32 second) {
        u32 result = first << 20;
        result |= 0x58000000;
        return (second << 10) | result;
    }
    static void startAreaScript(const char* dayName, const char* nightName, u32 scriptId);
    static void setInTown() { gmGameFlags.mBits |= GAME_FLAG_IN_TOWN; }
    static void loadCfEvent(const char* name);
    static void startMapJump(u32 mode, u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, float yaw);
    static void clearEventPreloaded() { gmGameFlags.mBits &= ~GAME_FLAG_EVENT_PRELOADED; }
    static void jumpMap(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, float yaw);
    static void jumpMapFromField(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, float yaw);
    static void jumpMapWithEffect(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, u32 effectOut, u32 soundOut, u32 effectIn, u32 soundIn, float yaw);
    static void clearGimmickJump();
    static void playJumpOutEffects(u32 effectId, u32 soundId, float speed);
    static void playJumpInEffects(u32 effectId, u32 soundId, float speed);
    static void warpToLandmark(u16 landmarkId, u32 restart);
    static void beginGameOver(u32 faint);
    static void cancelGameOver();
    static void commitArtsStatus(u32 mask);
    static bool isEventResReady();
    static bool isFieldBlockedByFlag();
    static int isEventActive();
    static void stopAreaScript();
    static void requestEventFile(u32 mapId, u32 areaId, u32 eventId, bool isEvent);
    static void resetBattlePresentation();
    static void setPresentationFlag(bool enable);

    void clearPartyMaskFlag();
    static void waitFrames(u32 frames);
    static void quitScene();
    static void startFade(u32 frames, const ml::CCol4& color, u32 cover);
    static u32 isFadeIdle();
    static int isSceneReadyForInput();
    static bool isSceneActive();
    static void cleanupMapEffects();
    static void setPartyPointsEnabled(u32 enable);
    static void setEventRunning(int running);
    static void startEvent(u32 eventId, u32 second);
    static void endEvent(int mode);
    static void startRealtimeEvent();
    static void playRealtimeEvent(const char* name);
    static void endRealtimeEvent();
    static bool isRealtimeEventActive();
    static void beginEventSequence();
    static void endEventSequence();
    void spawnLandmarkColliders();
    // Tail-call thunks onto the object-manager list getters (getListB28__Fv /
    // getEneObjList / B88 / BE8): static, returning the list pointer in r3.
    static reslist<CfObject*>* getPcList();
    static reslist<CfObject*>* getEnemyList();
    static reslist<CfObject*>* getNpcList();
    static reslist<CfObject*>* getObjList();
    static reslist<CfObject*>* getEffectList();
    static int isObjectAlive(CfObjectMove* obj);
    static u32 getMapId();
    static BdatHeader* getPopSheet();
    static BdatHeader* getFldMapList();
    static BdatHeader* getCurRouteList();
    static BdatHeader* getWeaponList();
    static int getCurRouteCount();
    static float getPlayRate();
    static void setClockHour(u16 hour);
    static void setClockMinute(u16 minute);
    static void getClockTime(u16* hour, u16* minute);
    static bool isDaytime();
    static u32 getClockHour();
    static u32 getClockMinute();
    static int getClockSecond();
    static void setTimeSpeed(int speed);
    static u32 getTimeSpeed();
    static u32 getEventFrameCount();
    static u32 getTimeOfDay();
    static void disableButtons(float time);
    static bool isLeavingMap();
    static bool isNewGamePlus();
    void restoreBattleUi();
    }; //size = 0xB8
} // namespace cf

// Object-list walkers over the manager's B48 / B68 lists (defined in
// CfGameManager.cpp; the list heads live in kyoshin/cf/CfObjectManager).
cf::CfObject* getFirstEne();
cf::CfObject* getFirstNpc();
cf::CfObject* getNextEne(cf::CfObject* obj);
cf::CfObject* getNextNpc(cf::CfObject* obj);

