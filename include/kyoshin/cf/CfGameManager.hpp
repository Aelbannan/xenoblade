#pragma once

#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CBattleManagerApi.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene / gmGameFlags (defined in this module)
#include "monolib/mpfsys/code_8047BB54.hpp"

template <typename T> class reslist;
struct CPad;
struct CfSpawnRecord;
struct CItemData;
struct CItemRec;
class CScn;
class CScnNw4r;
class CView;
struct VoiceSource;
class UnkClass_80186D20;
class CfCamEventManager;
struct CfResBuffer;
class CtrlWork;
class CSysWinBuff;
struct Unk87588Data;
struct BdatTextEntry;
struct ResInfoEntry;
struct BdatHeader;
namespace ml { struct CVec3; struct CCol4; }

namespace cf {
class CHelpManager;
class CfMapEffectManager;
class CfTFile;
class CfMapObjList;
class CfObject;
class CfObjectEff;
class CfObjectImpl;
class CfObjectMap;
// Party block returned by CtrlObjectParam_GetSlotTableBase (ids {arr1[3], arr2[6], arr3} @ +4);
// layout defined in src/kyoshin/cf/CtrlObjectParam.hpp - only pointers are
// passed around here.
struct CtrlObjectParamSlots;
}



// Typed C-linkage declaration lives in the monolib coli owner header.
#include "monolib/coli/code_804B2FF0.hpp"

// (The old UnkContainerIntf3E9C / UnkObj3E9C container view was deleted:
// func_80086B5C now addresses the +0x3E9C CfObjectMove subobject directly
// ((u8*)rawObj + 0x3E9C, same idiom as CfObjectActor.cpp) and dispatches its
// real slots 0x10/0x20 (CObjectState::setStateBitFlag/clearStateFlags8).)

// Byte-offset view used by func_8007CF64: reads a text-area value/enabled
// pair at +0x48 / +0x4C from an entry base (or entry+0x24 secondary block).
struct UnkTextAreaView {
    u8 field_0x0[0x48];
    float value_0x48;
    u8 enabled_0x4C;
};

/* TODO: it's possible this file contains multiple separate classes, either just all being put in here,
or due to being in separate files, but compiled together in one file (unity compilation). For now,
to make things simpler, everything exists in a single class. */
namespace cf{
    class CfPadData;
    class CfObject;
    class CfCam;
    struct CfObjectSub54;
    class CfObjectMove;
    //unofficial name
    class CfGameManager{
    public:
        CfGameManager();

        static CfGameManager* getInstance();
        // The game's main view.
        static CView* getMainView() { return gmCurrentView; }
        // Presentation/event flag probe on gmGameFlags (defined in CfCam.cpp).
        // Retail callers evaluate getInstance() first, then pass only the mask.
        static bool isGlobalCamFlagSet(int mask);
        // gmGameFlags probes (defined in CfRes.cpp); like isGlobalCamFlagSet,
        // retail callers often evaluate getInstance() first.
        static int checkFlags_48000();
        static u32 getE24Bit22();
        static int getE24Bit18();
        static CfGameManager* init(CScnNw4r* spSene, CView* pView, bool arg3);

        static void func_80086B5C(int arg1, int arg2, int arg3);
        static void enablePadFlags(u32 enableFlags, bool enable);
        static bool isManagerInitialized();
        static void teardownGameManager();
        static void func_8007E514(int, int, char const*, int, int);
    static void setPauseMode(bool enabled);
        static u32 getQueuedFileEventCount();
        static bool isSceneLoading();
        static u32 getCurrentPadChannel();
        static cf::CfObjectMap* getGameSubManager();
        static CfObjectMove* getPlayer(int playerIndex);
        static u32 getEnabledInputFlags();
        // Retail callers pass -1 in r3 at every call site; the body ignores it.
        static bool isClassicController(s16 selector);
        static void setCurrentPadPtr(const CPad* pad, u32 channel);
        static CPad* getPad(int channel);
        static void setPad(u32 channel, CPad* pPad, u32 systemType);
        static CfPadData* getCfPadData();
        static CPad* getCurrentPad();

        static bool checkUnkFlag(int bit){
            return gmGameFlags & (1 << bit);
        }

        static void setUnkFlag(int bit, bool state){
            if(state == true) gmGameFlags |= (1 << bit);
            else gmGameFlags &= ~(1 << bit);
        }

        // Per-player file streams (func_8007C6C0 allocates three CfTFile;
        // teardownGameManager cancels and deletes them).
        CfTFile* mFiles[3];
        // Party warp target (func_800838F4 stores it; CfResBuffer::partyRebuild
        // hands it to func_8007FF6C with mWarpYaw).
        ml::CVec3 mWarpPos;    // 0x0C
        // Player 0 displacement over the last frame (func_8007F9C4).
        ml::CVec3 mPlayerMove; // 0x18
        f32 mWarpYaw;          // 0x24
        // Script/event name: CfScript_MakeName writes it, func_8007E514 formats it.
        ml::FixStr<64> mScriptName;
        // Map name, "%02d%02d"-style (syncGameTime).
        ml::FixStr<16> mMapName;
        u32 unk80;             // 0x80: nonzero holds the field BGM (func_8007D1A0)
        u8 unk84[2];
        u16 field_0x86;
        // Signed halfwords: func_800853C8 reads them with lha (reset-to -1
        // sentinel), loadFieldPartyState writes them through u16 casts.
        s16 field_0x88;
        s16 field_0x8A;
        s32 unk8C;
        cf::CfObjectMap* unk90;
        //between CObjectParam - CfObjectMove
        //likely player character object array, seems to always store pointers
        //to CfObjectPc objects except pointing at the 4th vtable
        CfObjectMove* unk94[3];
        CfMapEffectManager* unkA0; // map-effect manager (releaseHandle on map change)
        // opaque widget-list block torn down by func_80186664 (u8* ABI; the
        // func_80186D20 helper also takes void*), so keep the member as u8*.
        CfMapObjList* mMapObjList;
        CtrlWork* unkA8;
        CfResBuffer* unkAC;
        CfCam* unkB0;
        CfCamEventManager* unkB4;

        // sUnkFlags / spScene are exported globals gmGameFlags / gmScene
        // (declared in CfGameManagerData.hpp, defined in CfGameManager.cpp).
public:
    static void clearBdatTextEntries();
    // r3 is a mode flag (cmpwi r3,0), not `this`: callers pass 0/1.
    static void resetGameFlags(int mode);
    static void enableGameFlag(u32 flags);
    static void func_8007C198(u32 mode, u32 first, u32 second, float value, u8 enabled);
    static void queueBdatTextA(u32 first, u32 second, u8 enabled, float value);
    static void queueBdatTextB(u32 first, u32 second, f32 value);
    static void func_8007C374(u32 first, u32 second, f32 value, u8 enabled);
    void* getSelf();
    ~CfGameManager();
    void resetManagerState();
    void func_8007C6C0(CScn* scene);
    void* func_8007C8C8();
    static bool isGameFlagEnabled();
    static void func_8007CBEC();
    void updateCameraState();
    static void updatePresentationTick();
    void func_8007CF64();
    static void disableGameFlag(u32 flags);
    void func_8007D1A0();
    static void prepareTextBuffer();
    void notifyObjectMapChange();
    void func_8007D84C();
    static void* getResetDataPtr();
    bool loadBdatTableCache(u32 first, u32 second);
    static void func_8007DCB8();
    static u32 getBdatEntryColumn(u32 row, u32 column);
    static bool syncBdatDataCache(s32 value, s32* current, u32 size);
    u32 getField18Value();
    static u32 syncFieldData(u32 value, bool searchEntries);
    static void recoverFieldState(bool alternate);
    static void fadeOutGameEffects();
    static void loadPlayerResources(u32 first, u32 second);
    static bool initParticleSystem(u32 value);
    static void clearGameFlagMask(u32 mask);
    static u32 getBdatIndexMapping(u32 value);
    static bool transferMemberEquipment(u16 charId, u32 joining);
    // Gem-slot access through the item's ItemImpl (count / record / id).
    static u16 getGemSlotNum(CItemData* item);
    static void resetItemGroupState(u16 dataId);
    static CItemRec* getGemSlot(CItemData* item, u32 idx);
    static u32 getGemSlotId(CItemData* item, int idx);
    static void syncItemGroups();
    static void func_8007F1FC(void* inList, s32 mode);
    static void setupBattleCamera(u32 charId, u32 itemId);
    u16 getItemId();
    void** getObjectNodePtr();
    void linkItemNode();
    void checkFlagEquality();
    static bool isTimerActive();
    static void togglePauseFlag(u32 mask, bool enable);
    static u16 getEventCounterA();
    static void setEventCounterA(u16 value);
    static u8 getGlobalFlag34();
    static void func_8007F9C4();
    static void refreshCameraIfCurrentView();
    static void resetCameraIfCurrentView();
    static u32 queueCameraRequest(u8 first, u32 second, u32 third, u32* fourth, int fifth);
    static bool checkAvailableValue(u32 mode);
    static bool processBattleQueue(u32 mode);
    static void stubEmptyC(int flag);
    // Retail callers pass (0x1000, 0/1); the body is empty.
    static void stubEmptyD(int flag, int enable);
    static void stubEmptyE(u32 mask);
    // Debug-flag gate (retail returns 0); callers pass a flag mask (8, 0x800).
    static void* getNullPtrC(u32 mask);
    static void processEffectList();
    static void processEventList();
    static CfObjectMove* func_8007FF6C(u16 objectId, const ml::CVec3* pos, u32 selectId, float yaw);
    static void func_8008064C(cf::CfObject* gmObj, s32 mode, void* out);
    static CfObjectMove* spawnPartyActor(const ml::CVec3* pos, float yaw);
    // Retail callers pass (id & 0xFFFF, flag) in r3/r4.
    static CfObjectMove* func_80080888(u16 id, u32 reset);
    static u32 getVoiceFlag5D();
    static u8 getVoiceFlag6D();
    static CfObject* loadMapObjectByName(const char* name, u32 index);
    static CfObject* lookupResourceByKeys(u32 first, u32 second, CfObjectImpl* impl);
    // Release a spawned object (tail call into gmFileObject).
    static void releaseObject(CfObject* obj);
    // Fill a pc spawn record for character `charId` (mode: equip slots vs
    // base part rows; flag: weapon id column).
    static void fillPcSpawnRecord(u16 charId, CfSpawnRecord* rec, u32 mode, u32 flag);
    static u32 packThreeFieldIds(u32 first, u32 second, u32 third);
    static CfObject* createMapObjectInstance(const char* name, u16 value, u32 third, u32 fourth);
    static CfObject* createPlayerEffectInstance(u32 firstKey, u32 secondKey);
    CfTFile* getManagerObjectA8();
    // Creates the area's work/effect object for a gimmick or effect id (r3);
    // the second argument is always 0 at the call sites.
    static CfObject* createBattleActor(u32 id, u32 mode);
    // Retail passes the effect index in r3 and uses the r3 result.
    static CfObject* createNpcActor(u32 index);
    static CfObjectEff* createEffectForPlayer(u32 first, ResInfoEntry* source, u32 resource);
    static CfObject* createItemObjectWrapper(const char* name, u16 index);
    static CfObjectMove* createItemFromBdatId(u16 value);
    static CfObject* func_80081A40(const char* name, u32 value, u16 third, u32 fourth);
    static CfObject* createBdatCollisionObj();
    static CfObject* getOrCreateBdatObj(const char* text, u16 value);
    static CfObject* isObjectFlagSet(u32 first, u32 second, CfObjectImpl* impl);
    static void assignCameraTarget(CfObject* target);
    static void maybeCreateCameraMember(bool special, int value);
    static void lookupEffectForResource(u32 first, u32 second, u32 third);
    static void createBattleEffect(u32 first, cf::CfObjectMove* second);
    static void updateBattleEffectState(u32 first, u32 third);
    static void notifyBattleSystem(u32 mode, u32 second, u32 third, u32 fourth, CfObject* target);
    static void notifyCameraManager();
    static void isEffectReady(int add, ml::CVec3* pos, ml::CVec3* aim, int mode, f32 value);
    static bool isCameraReady();
    static void getCamManagerData(u32 mode);
    static CfCam* getCameraDataBlock();
    static CfCam* getActiveCameraObject();
    static void resetFieldState(int popId);
    static void syncFieldAndBattle(const char* name);
    static void isFieldDataReady(u32 first, u32 second);
    static void clearQueuedEvents(u32 value, bool makeCurrent);
    static u32 getResourceFromTable(u32 resourceId);
    static bool isResourceFlagSet(u32 bit);
    static bool setResourceFlag(u32 bit, bool enable);
    static s32 getTableIndexForPair(s32 first, s32 second);
    static s32 getTableValueByPair(s32 first, s32 second);
    static void clampValueToRange(s32 minimum, s32* value, s32 maximum);
    static void addTableValueWithClamp(s32 first, s32 second, s32 increment);
    static u32 isEventFlagActive(u32 data);
    static void setEventFlag(u32 value, bool enable);
    static bool isAllEventsDone();
    static u32 getEventValue40(u32 id);
    static void setEventManagerValue(u32 id, u32 value);
    static void queueEventId(u32 id);
    static void flushEventQueue();
    static void drainEventQueue(u16* values);
    static CfMapEffectManager* getMapEffectManager();
    static u32 getEffectFlagState();
    void linkEffectObjects(u32 first, u32 second);
    static void resetBattleGauge();
    static void syncBattleState(void* object);
    static void processFieldEffects();
    static void setFieldLeader(cf::CfObjectMove* player);
    static CfObjectMove* getPlayerContainerForCam();
    static u32 playerHasSkillId(int playerIndex, u32 id);
    static s32 sumPlayerSkillValues(int playerIndex, int id);
    static bool isPlayerReadyForEvent(int playerIndex, bool requireFlag);
    static bool isPlayerInEventRange(int);
    static bool func_80083118(int playerIndex);
    u32 isStateFlag20Set();
    s32 getStateTimer532();
    static void getEventHalfwordPair(u16* first, u16* second);
    static void tickGameManager();
    void syncGameTime(u32 mapId, u32 mapSub);
    static u32 getGlobalWord64188();
    static u32 getGlobalWord64184();
    static void setGlobalByte64298(u32 value);
    static void clearGlobalState(u32 first, u32 second, bool special);
    static bool isFlag20Set();
    static bool isFlag10Set();
    static void enableFlag10();
    static void toggleFlag10(u32 first, u32 second, u32 third);
    static void enableFlag20();
    static void func_8008360C();
    static u32 packTwoFieldIds(u32 first, u32 second);
    static void func_8008372C(const char* first, const char* second, u32 value);
    static void enableFlag40();
    static void notifyFieldChange(const char* text);
    static void func_800838F4(u32 mode, u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, float yaw);
    static bool compareFloatVectors(const ml::CCol4* first, const ml::CCol4* second);
    static void setPackedSlotId(CfObjectMove* obj, u16 index, u32 offset);
    static void disableFlag20();
    static BdatTextEntry* copyBdatTextEntryFull(BdatTextEntry* destination, const BdatTextEntry* source);
    static void queueSceneEventA(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, float yaw);
    static void queueSceneEventB(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, float yaw);
    static void queueSceneEventC(u32 mapId, u32 areaId, const ml::CVec3* pos, const char* name, u32 fifth, u32 sixth, u32 seventh, u32 eighth, float yaw);
    static void resetPlayerEffectsA();
    static void resetPlayerEffectsB(u32 objectValue, u32 triggerFirstPlayer, float value);
    static void triggerPlayerEffects(u32 objectValue, u32 triggerFirstPlayer, float value);
    static void warpToLandmark(u16 landmarkId, u32 restart);
    static void beginGameOver(u32 faint);
    static void handleFieldTransition();
    static void processMapChange(u32 mask);
    static bool isFieldTransitionReady();
    static bool isFieldBlockedByFlag();
    static int isAnyFieldFlagSet();
    static void clearFieldFlagsA();
    static void func_80084CA4(u32 first, u32 second, u32 third, bool alternate);
    static void resetBattlePresentation();
    static void setPresentationFlag(bool enable);

    void clearPartyMaskFlag();
    static void loadPartyResources(u32 value);
    static void func_800853C8();
    static void func_8008566C(u32 mode, const ml::CCol4* color, u32 third);
    static u32 isFadeIdle();
    static int isSceneReadyForInput();
    static bool isSceneActive();
    static void cleanupMapEffects();
    static void updatePlayerContainers(u32 value);
    static void setEventRunning(int running);
    static void loadFieldPartyState(u32 first, u32 second);
    static void func_80085FB8(int mode);
    static void processFieldLoad();
    static void handleAreaChange(const char* name);
    static void clearBattleFlagsAndQueue();
    static bool processEventQueueB();
    static void handleBattleEnd();
    static void finalizeGameState();
    void spawnLandmarkColliders();
    // Tail-call thunks onto the object-manager list getters (getListB28__Fv /
    // getReslistB48 / B88 / BE8): static, returning the list pointer in r3.
    static reslist<CfObject*>* getGimmickListHead();
    static reslist<CfObject*>* getGimmickList();
    static reslist<CfObject*>* getFirstGimmick();
    static reslist<CfObject*>* spawnGimmickEntity();
    static reslist<CfObject*>* clearGimmickFlags();
    static int isGimmickActive(CfObjectMove* obj);
    static u32 getGlobalWord64184Dup();
    static BdatHeader* getGlobalPtr6409C();
    static u32 getGlobalPtr640A8();
    static u32 getGlobalWord640A4();
    static u32 getGlobalWord640F4();
    static int initPadSubSystem();
    static float updatePadState();
    static void setClockHour(u16 hour);
    static void setClockMinute(u16 minute);
    static void getClockTime(u16* hour, u16* minute);
    static bool isControllerReady();
    static u32 getControllerWordA33C();
    static u32 getControllerWordA37C();
    static int getControllerWordA3BC();
    static void resetControllerState(int speed);
    static u16 clearControllerState();
    static u32 getFieldD90Value();
    static u32 getCurrentSlotIndex();
    static void setInputMaskByAmount(float amount);
    static bool isFlag010000Set();
    static bool isVisionPackLoaded();
    void updateVisionState();
    }; //size = 0xB8
} // namespace cf

// Boot-time initializer holding the CfGameManager singleton construction
// (retail symbol init__17UnkClass_8007DAE0FP8CScnNw4rP5CViewUs).
class UnkClass_8007DAE0 {
public:
    static cf::CfGameManager* init(CScnNw4r* scene, CView* view, u16 arg);
};

// Object-list walkers over the manager's B48 / B68 lists (defined in
// CfGameManager.cpp; the list heads live in kyoshin/code_800B06A4).
cf::CfObject* firstObjB48();
cf::CfObject* firstObjB68();
cf::CfObject* nextObjB48(cf::CfObject* obj);
cf::CfObject* nextObjB68(cf::CfObject* obj);

// Object setup helpers (defined in CfGameManager.cpp).
bool isGameFlagMaskSet(u32 mask);
void setObjectFlags64(cf::CfObject* obj, u32 flags);
void attachObjectText(cf::CfObject* obj, const char* text, u32 value);
void setObjectItemId(cf::CfObject* obj, u16 value);
void setObjectFieldA8(cf::CfObjectEff* eff, ResInfoEntry* source);

// CfRes manager factory under its retail pre-mangled name (defined in
// kyoshin/cf/CfRes.cpp, called from UnkClass_8007DAE0::init). Kept here, not
// in CfRes.hpp: CfRes.cpp sees it through this header, and moving the
// hand-mangled C declaration would only shift the mangled_c count between
// units. The real fix is a cf::CfRes construction path with the retail name.
class CProcess;
extern "C" CProcess* __ct__Q22cf5CfResFv(CProcess* parent, CScn* scene);
