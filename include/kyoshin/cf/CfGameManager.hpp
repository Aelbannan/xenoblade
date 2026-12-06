#pragma once

#include "kyoshin/cf/CItemBlockApi.hpp"
#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CBattleManagerApi.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene / gmGameFlags (defined in this module)

class CPad;
class CScn;
class CScnNw4r;
class CView;
struct VoiceSource;
class UnkClass_80186D20;
class CfCamEventManager;
class UnkClass_800821F8;
class UnkClass_80085334;
class UnkClass_8007E864;
class CSysWinBuff;
class Unk817A8Object;
class Unk80EE4Data;
namespace ml { class CVec3; class CCol4; }

namespace cf {
class CHelpManager;
class CfMapEffectManager;
// Party-slot list object returned by CtrlObjectParam_GetSlotTableBase (arr1[3] + arr2[6] @ +4);
// layout defined in src/kyoshin/cf/CtrlObjectParam.hpp - only pointers are
// passed around here.
struct CtrlObjectParamSlots;
}

struct CfGameManagerData1C {
    u8 field_0x0[0xC];
};

struct UnkClass_80083298SubF0 {
    u8 field_0x0;
};

class UnkClass_80083298 {
public:
    virtual u32 isReady();
    virtual void vf_0C();
    virtual void vf_10();
    virtual void vf_14();
    virtual void vf_18();
    virtual void vf_1C();
    virtual void vf_20();
    virtual void vf_24();
    virtual void vf_28();
    virtual void vf_2C();
    virtual void vf_30();
    virtual void vf_34();
    virtual void vf_38();
    virtual void vf_3C();
    virtual void vf_40();
    virtual void vf_44();
    virtual void vf_48();
    virtual void vf_4C();
    virtual void vf_50();
    virtual void vf_54();
    virtual void vf_58();
    virtual void vf_5C();
    virtual void vf_60();
    virtual void vf_64();
    virtual void vf_68();
    virtual void vf_6C();
    virtual void vf_70();
    virtual u32 getEffectFlags(); // vtable +0x74

    u8 field_0x4[0x70 - 0x4];
    u32 field_0x70; // packed map token (Tok_Unpack / Tok_FormatStr)
    u8 field_0x74[0xF0 - 0x74];
    UnkClass_80083298SubF0 field_0xF0;
    // Guest visibility/event flag word at +0x100 (bit 0x4 = guest visible,
    // bit 0x10 = event-idle; set/cleared by CREvtModelMap's setVisible path).
    // The object extends past +0x2F3C (pool at +0x2F2C, light ctrl at +0x2F3C).
    u8 _padF1[0x100 - 0xF1];
    u32 field_0x100;
};

struct Unk65958Object {
    u8 field_0x0[0x7C];
    u32 field_0x7C;
};

// Heap-id slot block on the shared list-head object behind sEneColiProbe:
// func_8007C6C0 stores the current heap id at +0x7C.

// Typed C-linkage declaration lives in the monolib coli owner header.
#include "monolib/coli/code_804B2FF0.hpp"

// (The old UnkContainerIntf3E9C / UnkObj3E9C container view was deleted:
// func_80086B5C now addresses the +0x3E9C CfObjectMove subobject directly
// ((u8*)rawObj + 0x3E9C, same idiom as CfObjectActor.cpp) and dispatches its
// real slots 0x10/0x20 (CObjectState::setStateBitFlag/clearStateFlags8).)

// Data-area blocks at 0x80570CE0 (offsets +0x978 and +0xA18) cleared by
// func_800853C8 (byte/word stores at 0x00, 0x20, 0x24, 0x44, 0x50, 0x70,
// 0x74, 0x94).
struct Unk70CE0Entry {
    u8 field_0x0[0x20];
    u32 field_0x20;
    u8 field_0x24[0x20];
    u32 field_0x44;
    u8 field_0x48[0x8];
    u8 field_0x50;
    u8 field_0x51[0x1F];
    u32 field_0x70;
    u8 field_0x74;
    u8 field_0x75[0x1F];
    u32 field_0x94;
};

struct UnkArea70CE0 {
    u8 field_0x0[0x978];
    Unk70CE0Entry entryA;      // 0x978
    u8 gap[0x8];               // 0xA10-0xA17
    Unk70CE0Entry entryB;      // 0xA18
};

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
    struct CfObjectSub54;
    class CfObjectMove;
    //unofficial name
    class CfGameManager{
    public:
        CfGameManager();

        static CfGameManager* getInstance();
        // Presentation/event flag probe on gmGameFlags (defined in CfCam.cpp).
        // Retail callers evaluate getInstance() first, then pass only the mask.
        static bool isGlobalCamFlagSet(int mask);
        static CfGameManager* init(CScnNw4r* spSene, CView* pView, bool arg3);

        static void func_80086B5C(int arg1, int arg2, int arg3);
        static void enablePadFlags(u32 enableFlags, bool enable);
        static bool isManagerInitialized();
        static void teardownGameManager();
        static void func_8007E514(int, int, char const*, int, int);
        static void setPauseMode(bool arg1);
        static u32 getQueuedFileEventCount();
        static bool isSceneLoading();
        static u32 getCurrentPadChannel();
        static UnkClass_80083298* getGameSubManager();
        static CfObjectMove* getPlayer(int playerIndex);
        static u32 getEnabledInputFlags();
        // Retail callers pass -1 in r3 at every call site; the body ignores it.
        static bool isClassicController(s16 selector);
        static void setCurrentPadPtr(const CPad* pad, u32 channel);
        static CPad* getPad(int channel);
        static void setPad(int r3, CPad* pPad, u32 r5);
        static CfPadData* getCfPadData();
        static CPad* getCurrentPad();

        static bool checkUnkFlag(int bit){
            return gmGameFlags & (1 << bit);
        }

        static void setUnkFlag(int bit, bool state){
            if(state == true) gmGameFlags |= (1 << bit);
            else gmGameFlags &= ~(1 << bit);
        }

        u32 unk0;
        CfObject* field_0x4;
        u32 mObjectFlags;
        u8 field_0xC[0xC];
        u16 field_0x18;
        u8 field_0x1A[2];
        CfGameManagerData1C field_0x1C;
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
        UnkClass_80083298* unk90;
        //between CObjectParam - CfObjectMove
        //likely player character object array, seems to always store pointers
        //to CfObjectPc objects except pointing at the 4th vtable
        CfObjectMove* unk94[3];
        CfMapEffectManager* unkA0; // map-effect manager (releaseHandle on map change)
        // opaque widget-list block torn down by func_80186664 (u8* ABI; the
        // func_80186D20 helper also takes void*), so keep the member as u8*.
        u8* field_0xA4;
        UnkClass_8007E864* unkA8;
        UnkClass_80085334* unkAC;
        UnkClass_800821F8* unkB0;
        CfCamEventManager* unkB4;
        u8 field_0xB8[0x4EC - 0xB8];
        u32 field_0x4EC;

        // sUnkFlags / spScene are exported globals gmGameFlags / gmScene
        // (declared in CfGameManagerData.hpp, defined in CfGameManager.cpp).
public:
    static void clearBdatTextEntries();
    // r3 is a mode flag (cmpwi r3,0), not `this`: callers pass 0/1.
    static void resetGameFlags(int mode);
    void enableGameFlag(unsigned long flags);
    void func_8007C198();
    void writeBdatTextEntry();
    void queueBdatTextA();
    static void queueBdatTextB(u32 first, u32 second, f32 value);
    static void func_8007C374(u32 first, u32 second, f32 value, u8 enabled);
    void* getSelf();
    ~CfGameManager();
    void resetManagerState();
    cf::CfObjectMove** getPlayerSlotPtr(cf::CfObjectMove** slots, int index);
    void func_8007C6C0();
    void* func_8007C8C8();
    bool isGameFlagEnabled();
    void func_8007CBEC();
    void updateCameraState();
    void updatePresentationTick();
    void func_8007CF64();
    void disableGameFlag(unsigned long flags);
    void func_8007D1A0();
    void clearTempTextBuffer();
    void prepareTextBuffer();
    void notifyObjectMapChange();
    void func_8007D84C();
    void* getResetDataPtr();
    void loadBdatTableCache();
    static void func_8007DCB8();
    static u32 getBdatEntryColumn(u32 row, u32 column);
    void syncBdatDataCache();
    u16 getField18Value();
    static u32 syncFieldData(u32 value, bool searchEntries);
    CfObject** getField04Ptr();
    void recoverFieldState();
    static void fadeOutGameEffects();
    void loadPlayerResources();
    static bool initParticleSystem(u32 value);
    void getBdatIndexMapping();
    void func_8007E9CC();
    void loadBdatGroupData();
    u32 getPackedResourceBits();
    void getItemCountForGroup();
    void stubEmptyA();
    void stubEmptyB();
    void resetItemGroupState();
    void getItemSlotData();
    static void* getNullPtrA();
    void resetItemSlotA();
    static void* getNullPtrB();
    void syncItemGroups();
    static void func_8007F1FC(void* inList, s32 mode);
    void setupBattleCamera();
    u16 getItemId();
    void** getObjectNodePtr();
    void linkItemNode();
    void checkFlagEquality();
    static bool isTimerActive();
    void togglePauseFlag();
    static u16 getEventCounterA();
    void setEventCounterA();
    static u8 getGlobalFlag34();
    static void func_8007F9C4();
    static void refreshCameraIfCurrentView();
    static void resetCameraIfCurrentView();
    static u32 queueCameraRequest(u32 first, u32 second, u32 third, u32 fourth, u32 fifth);
    static bool checkAvailableValue(u32 mode);
    static bool processBattleQueue(u32 mode);
    static void stubEmptyC(int flag);
    // Retail callers pass (0x1000, 0/1); the body is empty.
    static void stubEmptyD(int flag, int enable);
    void stubEmptyE();
    // Debug-flag gate (retail returns 0); callers pass a flag mask (8, 0x800).
    static void* getNullPtrC(u32 mask);
    void processEffectList();
    void processEventList();
    void func_8007FF6C();
    void func_8008064C();
    static CfObjectMove* spawnPartyActor(const ml::CVec3* pos, float yaw);
    // Retail callers pass (id & 0xFFFF, flag) in r3/r4.
    static void func_80080888(u32 id, u32 flag);
    u8 getVoiceFlag5D();
    u8 getVoiceFlag6D();
    void clearObjectMask();
    void loadMapObjectByName();
    void attachObjectText();
    void lookupResourceByKeys();
    void clearPlayerEffect();
    void func_80080F48();
    void clearResourceStack();
    void setResourceField04();
    void getBdatTextId0();
    void setResourceField08();
    void getBdatTextId1();
    void setResourceField10();
    void getBdatTextId2();
    void setResourceField0C();
    void getBdatTextId3();
    void setResourceField14();
    void getBdatTextId4();
    u16 getResourceField0E();
    u16 getResourceWord10();
    u16 getResourceWord12();
    u16 getResourceWord14();
    u16 getResourceWord16();
    void getBdatTextId5();
    u16 getResourceField0C_2();
    void setResourceField24();
    void setResourceField00();
    void packThreeFieldIds();
    void setResourceField18();
    void setResourceField20();
    void setResourceField22();
    void setResourceField1C();
    void setResourceField1E();
    void createMapObjectInstance();
    void createPlayerEffectInstance();
    Unk817A8Object* getManagerObjectA8();
    bool isManagerFlag82C();
    // Creates the area's work/effect object for a gimmick or effect id (r3);
    // the second argument is always 0 at the call sites.
    static void* createBattleActor(u32 id, u32 mode);
    void setObjectFlags64();
    // Retail passes the effect index in r3 and uses the r3 result.
    static void* createNpcActor(u32 index);
    void createEffectForPlayer();
    void setObjectFieldA8();
    void createItemObjectWrapper();
    void createItemFromBdatId();
    void func_80081A40();
    void setPackedSlotId();
    void setObjectItemId();
    static void* createBdatCollisionObj();
    void getOrCreateBdatObj();
    void isObjectFlagSet();
    void assignCameraTarget();
    void maybeCreateCameraMember();
    static void lookupEffectForResource(u32 first, u32 second, u32 third);
    void createBattleEffect();
    void updateBattleEffectState();
    static u32 notifyBattleSystem(u32 mode, u32 second, u32 third, u32 fourth, u32 fifth);
    static void notifyCameraManager();
    static void isEffectReady(int add, ml::CVec3* pos, ml::CVec3* aim, int mode, f32 value);
    static bool isCameraReady();
    static void getCamManagerData(u32 mode);
    static UnkClass_800821F8* getCameraDataBlock();
    CfObject* getActiveCameraObject();
    void resetFieldState();
    void syncFieldAndBattle();
    void isFieldDataReady();
    static void clearQueuedEvents(u32 value, bool makeCurrent);
    void getResourceFromTable();
    static bool isResourceFlagSet(u32 bit);
    static bool setResourceFlag(u32 bit, bool enable);
    void getTableIndexForPair();
    void getTableValueByPair();
    void clampValueToRange();
    void addTableValueWithClamp();
    void isEventFlagActive();
    void setEventFlag();
    bool isAllEventsDone();
    static u32 getEventValue40(u32 id);
    static void setEventManagerValue(u32 id, u32 value);
    static void queueEventId(u32 id);
    static void flushEventQueue();
    void drainEventQueue();
    CfMapEffectManager* getMapEffectManager();
    static u32 getEffectFlagState();
    void linkEffectObjects();
    void resetBattleGauge();
    void syncBattleState();
    void processFieldEffects();
    void func_80082C48();
    void getPlayerContainerForCam();
    void updatePlayerCameraLink();
    void cleanupPlayerEffectList();
    void isEffectListEmpty();
    void isPlayerReadyForEvent();
    void isPlayerInEventRange();
    u32 isField4ECFlag16();
    u32 isField4ECFlag07();
    void func_80083118();
    u32 isStateFlag20Set();
    s32 getStateTimer532();
    static void getEventHalfwordPair(u16* first, u16* second);
    static void tickGameManager();
    void syncGameTime(u32 mapId, u32 mapSub);
    u32 getGlobalWord64188();
    u32 getGlobalWord64184();
    void setGlobalByte64298(u32 value);
    void clearGlobalState();
    bool isFlag20Set();
    bool isFlag10Set();
    void enableFlag10();
    void toggleFlag10();
    void enableFlag20();
    void func_8008360C();
    void packTwoFieldIds();
    void func_8008372C();
    void enableFlag40();
    void notifyFieldChange();
    void func_800838F4();
    void* getDataArray219C();
    void compareFloatVectors();
    static void disableFlag20();
    void copyBdatTextEntryFull();
    void queueSceneEventA();
    void queueSceneEventB();
    void queueSceneEventC();
    void resetPlayerEffectsA();
    void resetPlayerEffectsB();
    void triggerPlayerEffects();
    static void func_8008413C(u16 first, u32 second);
    void func_80084654();
    void handleFieldTransition();
    static void processMapChange(u32 mask);
    static bool isFieldTransitionReady();
    bool isFieldBlockedByFlag();
    static int isAnyFieldFlagSet();
    void clearFieldFlagsA();
    void func_80084CA4();
    static void resetBattlePresentation();

    void clearPartyMaskFlag();
    static void loadPartyResources(u32 value);
    void func_800853C8();
    static void func_8008566C(u32 mode, const ml::CCol4* color, u32 third);
    static void* resetCameraManager();
    static int isSceneReadyForInput();
    static bool isSceneActive();
    static void cleanupMapEffects();
    void updatePlayerContainers();
    void func_80085978();  // body lives in the extern "C" Fv-symbol definition below
    void loadFieldPartyState();
    void func_80085FB8();
    static void processFieldLoad();
    void handleAreaChange();
    static void clearBattleFlagsAndQueue();
    static bool processEventQueueB();
    static void handleBattleEnd();
    static void finalizeGameState();
    void func_80086778();
    // Tail-call thunks onto the object-manager list getters (getListB28__Fv /
    // getReslistB48 / B88 / BE8): static, returning the list pointer in r3.
    static void* getGimmickListHead();
    static void* getGimmickList();
    void getFirstGimmick();
    static void* spawnGimmickEntity();
    static void* clearGimmickFlags();
    static int isGimmickActive(CfObjectMove* obj);
    static u32 getGlobalWord64184Dup();
    static u32 getGlobalPtr6409C();
    static u32 getGlobalPtr640A8();
    static u32 getGlobalWord640A4();
    static u32 getGlobalWord640F4();
    static int initPadSubSystem();
    static float updatePadState();
    void loadControllerConfigA();
    void loadControllerConfigB();
    static void getControllerValues(u16* first, u16* second);
    bool isControllerReady();
    static u32 getControllerWordA33C();
    static u32 getControllerWordA37C();
    void getControllerWordA3BC();
    void resetControllerState();
    void clearControllerState();
    static u32 getFieldD90Value();
    static u32 getCurrentSlotIndex();
    void setInputMaskByAmount();
    bool isFlag010000Set();
    static bool isVisionPackLoaded();
    void updateVisionState();
    void dispatchObjectFunc52();
    void dispatchObjectFunc52b();
    void dispatchObjectFunc53(u32 idx);
    void dispatchObjectFunc48();
    void dispatchObjectFunc46();
    void dispatchObjectFunc56();
    void dispatchObjectFunc58();
    CfObjectSub54* getObjectSub54Ptr();
    void dispatchObjectFunc31();
    void dispatchObjectFuncC4();
    void dispatchObjectFunc23();
    void dispatchObjectFunc19();
    u32 getObjectFlags();
    void clearObjectMask8();
    void clearObjectFlagsAll();
    void toggleObjectMask8();
    bool isItemEnabled();
    }; //size = 0xB8
} // namespace cf

// Boot-time initializer holding the CfGameManager singleton construction
// (retail symbol init__17UnkClass_8007DAE0FP8CScnNw4rP5CViewUs).
class UnkClass_8007DAE0 {
public:
    static cf::CfGameManager* init(CScnNw4r* scene, CView* view, u16 arg);
};

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

#include "kyoshin/code_801A929C.hpp"
extern "C" void CamEvtReleaseAllSlots(CfCamEventManager* object);
extern "C" void* __dt__Q22cf13CfGameManagerFv(
    cf::CfGameManager* self, s32 deleteFlag);
// CtrlObjectParam_ResolveEquipItem is declared TU-locally where it is called (CfGameManager.cpp
// thunk passes 1 arg + r4 passthrough; pluginCfs.cpp declares the full
// 2-arg retail signature). Kept out of this header to avoid conflicting
// C-linkage redeclarations across TUs.
void gmCallNopA();
void gmCallNopB();
extern "C" void CamEvtStepShk(CfCamEventManager* manager);
extern "C" bool CamEvtShkActv(CfCamEventManager* manager);
extern "C" cf::CfObject* cfCam_getActiveObj(CfCamEventManager* manager);
extern "C" bool CfScript_TestMask(u32 flag);
bool probeReadyLists();
extern "C" void func_80141B20(cf::CfGameManager* manager);
void setMgrFixStrName(const char* name);
bool probeReadyLists();
s32 bindPadSubobjects(s32 value);
void gmTeardown();
void gmResetSubMgrs();
void gmCallNopA();
void gmCallNopB();
void gmCallInit1120();
extern "C" void flushMpfBuffer__17UnkClass_8047BB54Fv(UnkClass_80083298SubF0* subobject);
extern "C" CSysWinBuff* getInstance__11CSysWinBuffFv();
bool Scn_IsDefaultScale(CScn* scene);
bool Scn_IsScaleAtLeastOne(CScn* scene);
extern "C" void MenuSnd_SetMasterAndPush_9510(float value);
extern "C" void MenuSnd_SetSeVolPush_95F4(float value);
void* firstReslistB48();
void* firstReslistB68();
extern "C" cf::CfObject* nextReslistB48(cf::CfObject* obj);
extern "C" cf::CfObject* insertReslistB68(cf::CfObject* obj);
extern "C" u32 lbl_eu_8065FC18[];
void* getReslistB88();
extern "C" void func_80141B54();
extern "C" void func_8006A12C();
extern "C" void func_8006A1A0();
extern "C" bool func_8006A2E0();
extern "C" void CfT_FrameCounterStore();

// func_8009DBF4 / CtrlObjectParam_WriteU16RowEntry are also declared (extern "C") in
// include/kyoshin/cf/CItem.hpp; the CfGameManager unity TU does not include
// that header, so they are re-declared here for the func_8007DCB8 bdat writer.
extern "C" void func_8009DBF4(void* a, unsigned long b, void* c);

extern "C" void func_8009EF9C(void* data, u32 value);
extern "C" void CItem_findOrCreateRec(u32 value, void* result, s32 mode, void* other);
// func_8007DCB8 bdat-table scratch globals (.sbss /.data).
extern s8 gmBdatTableReady;
extern void* gmBdatTablePtr;

// ---------------------------------------------------------------------------
// teardownGameManager / resetBattlePresentation / func_8007E514 teardown imports (retail
// C-linkage names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

// (The old CBattleManagerSlot1C m08..m1C vtable view and CBattleManagerView
// data view were deleted: resetBattlePresentation now calls the real
// cf::CBattleManager::setPartyMaskFlag slot 0x1C and the real unk94/unk194
// members via kyoshin/cf/CBattleManager.hpp, byte-identical.)

// Result of CtrlRemote_GetFileEventIds (file-event table query): the two u16 ids read by
// resetBattlePresentation (lhz +2 as first arg, lhz +0 as second arg).
struct CfFileEventIdsView {
    u16 field_0x0;
    u16 field_0x2;
    u8 field_0x4[0x8];
};

// NandPartySnap result view: caller loads the float at +0xC.
struct UnkC1B4Data {
    u8 field_0x0[0xC];
    float value_0xC;
};

// Cast-only dtor view used for delete-style release via vtable+0x08: retail
// `if (ptr) delete ptr` shows two identical null tests (the if plus the
// delete expansion's own guard), which a plain manual-cast virtual call
// cannot reproduce. Same shape as CItemBoxGrid.hpp CItemBox slot 08: MWCC
// prepends 2 RTTI header entries, so the first declared virtual (the dtor)
// lands at vtable+0x08 and delete dispatches there with the delete flag.
struct CfDtor08 {
    virtual ~CfDtor08();  // vtable+0x08
};

// The player-file slots live at the very start of CfGameManager (0x00, 0x04,
// 0x08): func_8007C6C0 allocates the three CfTFile streams there and
// teardownGameManager tears them down with a 3-element pointer loop. The class
// proper types unk0/field_0x4/mObjectFlags as scalars, so the loop goes
// through this offset view.
struct CfGameManagerSlotArray {
    cf::CfObjectMove* slots[3];  // 0x00-0x0B
};

class CProcess;
// CProcess hooks removed by teardownGameManager (defined in other TUs, .sbss).
extern CProcess* gmTaskMain;
extern CProcess* gmResManager;
extern CProcess* gmPadTask;

extern "C" void func_8012F87C(u32 value);
void CCharVoiceMan_DestroySingleton();
extern "C" void destroyHelpManager();
void CItemBlock_free();
extern "C" void* __dt__801A9F78(void* self, s32 deleteFlag);
extern "C" void* __dt__801865C4(void* self, int flags);
extern "C" void* __dt__8007540C(void* self, s32 deleteFlag);
extern "C" void* __dt__801886EC(void* self, s32 deleteFlag);
extern "C" void* __dt__801BF874(void* self, s32 deleteFlag);
extern "C" void* __dt__Q22cf17UnkClass_8018EF3CFv(void* self, s32 deleteFlag);
extern "C" void CfScript_ResetMgr();
extern "C" void CtrlRemote_InitSharedBufVoid();
extern "C" u32 stopSoundMan__Fv();
void KyoshinHeap_Shutdown();

// --- UnkClass_8007DAE0::init / func_8008566C imports (retail C-linkage names)
extern "C" void __ct__8009D604();
extern "C" void __dt__801570F0();
extern "C" void __ct__Q22cf12CHelpManagerFv(void*);
void CCharVoiceMan_CreateSingleton();
extern "C" CProcess* create__Q22cf9CfPadTaskFP8CProcess(CProcess* parent,
                                                          void* scene);
extern "C" CProcess* __ct__Q22cf5CfResFv(CProcess* parent, void* scene);
extern "C" void func_800A7CDC();
extern "C" void func_8019FB40();
extern "C" void func_80068A80();
typedef void (*UnkGameManagerCallback)();
extern "C" void func_800C1E40();
extern "C" void func_800C1E9C(UnkGameManagerCallback callback, s32 value);
extern "C" void func_800627FC(u32 value, u32 mode);
extern "C" void func_80062860(u32 value, u32 mode);
int CfRes_tryRefreshSlot220(int a, int b);
int CfRes_tryRefreshByBits(int a, int b);
extern "C" void func_80068A20(s32 value);
extern "C" bool syncBdatDataCache__Q22cf13CfGameManagerFv(s32 value, s32* current,
                                                        u32 size);
// Scene state query result: three words plus a float threshold at +0xC.
struct UnkScnResult {
    u32 field_0x0;
    u32 field_0x4;
    u32 field_0x8;
    float field_0xC;
};
// Forward decl: full definition lives in CTaskGame.hpp (identical-layout
// view). The FUNCTION must return this exact type - divergent return types
// trip MWCC 10505 when both headers land in one TU.
struct CTaskGameCamView;
// func_8049603C is declared once in libs/monolib/src/scn/CScn_8049603C.hpp
// (owner: monolib CScn); include that header where the symbol is used.


// --- resetBattlePresentation imports ---
extern "C" void MenuStateInitFlags();
extern "C" void func_802062BC();
extern "C" void evtTeardownActive();
void CCharVoiceMan_ClearFieldFlag();
int NandQueueBusy();
void* NandPartySnap();
void CtrlObjectParam_ActivateCharRow(void* object);
extern "C" int __dt__8023E448();
void CItem_rerankAllKinds();
void CItem_rerankAllKinds();
extern "C" CfFileEventIdsView* CtrlRemote_GetFileEventIds();
// getInstance__Q22cf14CBattleManagerFv comes from CBattleManager.hpp (void*);
// callers cast at the use site.
extern "C" void func_802959AC(cf::CHelpManager* object);
extern "C" void queueSceneEventA__Q22cf13CfGameManagerFv(u32 first, u32 second,
                                                         u32 third, u32 fourth,
                                                         float value);
// --- func_80086778 bdat-object collision imports (defined in CfObjectColl unit) ---
extern "C" void func_800AC110(void* self, const void* pA, const void* pB, float f);
extern "C" void func_800AC1BC(void* self, const void* pA, const void* pB, float f);
extern "C" void func_800AC450(void* self, unsigned long a, unsigned long b);
// CHelpManager singleton (func_802959AC argument; .sdata).
// Event-done halfword countdown flag (.sbss) cleared by resetBattlePresentation.
extern u16 gCfNandRestoredEventFlag;
// Fade/reset float pair written with the shared zero constant.
extern float gmFieldCountdown;
extern float lbl_eu_80663EDC;

// --- func_8007C8C8 imports ---
extern u32 gCfTEventFrameCounter;
extern u32 gmFrameCounter;
extern "C" void* func_80190840(void* object, u32* e04);
extern "C" void func_801889D0(u32 object);
// func_800D9354: single shared decl on kyoshin/cf/CBattleManager.hpp.
extern "C" void func_80295A88(cf::CHelpManager* object);
extern "C" void func_802A1610();
extern "C" void func_8006A75C();
extern "C" void func_8016F140(u32 object);
extern "C" void func_8016F144(u32 object);
extern "C" void Selector_FrameUpdate();
extern "C" void func_8019FD2C();
extern "C" void func_80069F2C();

// --- func_8007F1FC imports (CtrlObjectParam / cfsys CTaskParty units) ---
extern "C" void func_8009E3C0();
int CtrlObjectParam_ClearSlotValue(cf::CtrlObjectParamSlots* self, int value);
int CtrlObjectParam_InsertSlotValue(cf::CtrlObjectParamSlots* self, int value, int type);
extern "C" int func_8009E574(cf::CtrlObjectParamSlots* self, int value, int type, int index);
extern "C" void func_8009E838(u8* self);
s32 countCollepedia();
extern "C" void CItem_famFlag(s32 value, s32 mode);
extern "C" u32 CtrlObjectParam_GetArtsDataWord(void* data);
extern "C" void func_800A0860(void* data, u16 value);
extern "C" void func_800A21F8(void* data, u32 a, u32 b, u32 c);
extern "C" void func_800A2974(void* data, u16 value);
extern "C" void func_8025EE7C(void* block, u32 value);
extern "C" void func_8007E9CC__Q22cf13CfGameManagerFv(u16 value, u32 mode);
extern u32 gmJoinArtsPointTable[];

// Retail definition in CfGameManager.cpp keeps the Fv mangled name.
extern "C" void setPresentationFlag__Q22cf13CfGameManagerFv(bool enable);
// --- imports for func_80084654 / func_80085978 / func_8007E9CC / func_8008413C ---
namespace ml { class CVec3; }
// Mangled global C++ function (retail func_800AD860__FPv) - NOT extern "C";
// CfObjectMove.hpp declares the same prototype.
void* getEffOwner(void* object);
extern "C" void CtrlRemote_SetSharedBit(u32 first, u32 second);
// func_801412D0 is owned by kyoshin/CUIWindowManager.hpp.
extern "C" void func_8013F244();
void CItem_clearSharedBox();
int CCharVoiceMan_EnqueueFaintVoice(void);

extern "C" void func_8011C2FC();
void CfRes_callFunc_67F10(s32 value);
extern "C" bool func_80061D2C(UnkClass_80085334* object, u32 mode);
void* CItemBlock_setKindFlag(u32 kind, u32 slot, u32 mode);
extern "C" u16 CItem_getKindFromFamily(int param);
class CItemImplInstances;
struct CItemData;
namespace cf { class ItemImpl; }
typedef cf::ItemImpl CItemImpl;
// Canonical declaration from the definition in kyoshin/cf/CItem.cpp; this
// unity header reaches it without pulling in all of CItem.hpp.
CItemImpl* CItem_initItemImplInstances(CItemData* self);
extern "C" void func_8009DB28(void* data, u32 index);
extern "C" void func_8009D790_full(void* data, u32 index);
extern "C" void func_80141D48(void* dst, void* src, u8 value);
extern "C" void func_8027F148();
extern "C" void func_80068C7C();
extern "C" void func_80068D14();
extern "C" void CfScript_ClearReq2();
extern "C" void* func_8004B7C0(void* out, const ml::CVec3* src);
extern "C" void func_80199678(void* ctrl, int flag); // 2-arg form per CtrlMovePC.cpp definition - keep in sync with TU-local decls
// zero vector constant exported by the ml unit. Declared by
// CfGameManagerUnityHelpers.hpp (ResetVectorWords view) in this TU; a global
// extern here would clash with that declaration's type.
// Event-done halfword counters read by func_8008413C.
extern u16 gmGlobalFlag42;
extern u16 gmGlobalFlag44;
