// The header declares the 2-arg (delete-flag) form of the UnkClass_8018EF3C
#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/code_8025FB10.hpp"
// ctor for teardownGameManager; init() calls the 1-arg placement form. Rename the
// 2-arg copy away while including the header, then declare the 1-arg form.
#define __ct__Q22cf17UnkClass_8018EF3CFv ct_UnkClass_8018EF3C_2arg
#include "kyoshin/cf/CBattleManager.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/CTutorial.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

#include "monolib/scn/CScn.hpp"
#undef __ct__Q22cf17UnkClass_8018EF3CFv
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/cf/CfPadTask.hpp"
#include "kyoshin/cf/CfTaskMain.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
// CfObjectMove.hpp declares createEffectForPlayer__Q22cf13CfGameManagerFv as void* and
// getPlayer__Q22cf13CfGameManagerFi as void*(int) to avoid pulling the
// unity-helpers header; CfGameManagerUnityHelpers.hpp (included later) declares
// them with proper return types (Unk8187CData* / CfObjectMove*(s32)). extern
// "C" redeclaration with a different return type is illegal, so rename
// CfObjectMove.hpp's copies away.
#define createEffectForPlayer__Q22cf13CfGameManagerFv cfObjectMoveFunc_80081900
#define getPlayer__Q22cf13CfGameManagerFi cfObjectMoveGetPlayer
#include "kyoshin/cf/object/CfObjectMove.hpp"
#undef createEffectForPlayer__Q22cf13CfGameManagerFv
#undef getPlayer__Q22cf13CfGameManagerFi
// CfObjectMap.hpp's import block declares Tok_FormatStr as int(char*,...)
// clashing with the proper extern "C"
// versions already in scope from CfObjectMove.hpp / IResInfo.hpp
// (MWCC forbids overloading an extern "C"
// function). Rename CfObjectMap.hpp's copies out of the way; this TU uses the
// properly-typed declarations from those headers. (Scn_GetFrameDelta now has a
// single unified decl.)
#define Tok_FormatStr cfObjectMapFunc_800AA33C
#include "kyoshin/cf/object/CfObjectMap.hpp"
#undef Tok_FormatStr
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
// slot-0x40 virtual CtrlPlayerSub3ED4::vf14, int(int), same 0x400-probe
// idiom as CtrlPc.cpp's mask-3 resets). Include-only: owned elsewhere.
#define cfCam_setClear04 ctrlPcFunc_8006BBF4
#define appendObjectById ctrlPcFunc_800F6D50

#define GetZealResult ctrlPcFunc_8017FD4C
#define getArtsParamRC2 ctrlPcGetArtsParamRC2
#include "kyoshin/cf/CtrlPc.hpp"
#undef cfCam_setClear04
#undef appendObjectById

#undef GetZealResult
#undef getArtsParamRC2
// Full battle-manager class for resetBattlePresentation's real slot-0x1C call
// (setPartyMaskFlag) and +0x94/+0x194 member access. Include-only: the class
// and its TU are owned elsewhere; nothing here is redeclared.
#define CItem_getNameIdFromFam cbattleFunc_80158018

#define CtrlObjectParam_FindSlotTypeIndex cbattleFunc_8009E344
#define __dt__Q22cf16CfObjectImplMoveFv
#define getPlayer__Q22cf13CfGameManagerFi cbattleGetPlayer
#define lookupWorkAtAddr cbattleFunc_800B8920
#define syncBattleState__Q22cf13CfGameManagerFv cbattleSyncBattleState
#define getReslistBE8 cbattleFunc_800B6C34
#define addTableValueWithClamp__Q22cf13CfGameManagerFv cbattleAddTableValueWithClamp
#define createBattleActor__Q22cf13CfGameManagerFv cbattleCreateBattleActor
#include "kyoshin/cf/CBattleManager.hpp"
#undef createBattleActor__Q22cf13CfGameManagerFv
#undef CtrlObjectParam_FindSlotTypeIndex
#undef __dt__Q22cf16CfObjectImplMoveFv
#undef getPlayer__Q22cf13CfGameManagerFi
#undef lookupWorkAtAddr
#undef syncBattleState__Q22cf13CfGameManagerFv
#undef getReslistBE8
#undef addTableValueWithClamp__Q22cf13CfGameManagerFv

#undef CItem_getNameIdFromFam
#include "kyoshin/menu/CMenuZeal.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/FixStr.hpp"
#include <string.h>
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfNandManager.hpp"  // gCfNandRestoredEventFlag (owner)
#include "kyoshin/code_800AA008.hpp"  // Tok_ParseFile (owner)
#include "kyoshin/cf/CTaskEnvironment.hpp"  // Scn_SetPalFixFlag (owner)
#include "monolib/work/CProcess.hpp"
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/menu/CMenuPause.hpp"

extern "C" u32 getEffectFlagFromMgr(void* mgr);
extern "C" void setGimmick(void* obj, bool enable);
extern "C" void refreshGimmickObject(void* obj);
extern "C" void setVoiceActionActive(void* act, bool enable);

// Local complete type for Scn_QueryUnk80State's result (canonical name per
// CfGameManager.hpp's fwd-decl; layout matches CTaskGame.hpp's view;
// local def avoids pulling CTaskGame.hpp into this TU).
struct CTaskGameCamView {
    float field_0;
    float field_4;
    float field_8;
    float field_C;
};

// No owner header yet for these unmangled helpers.
extern void clearReloadGlobals();
extern "C" s32 MiniMapHasGlobalData();
extern "C" void gmFileObject(void* object);
extern "C" void MenuSnd_RestartBGM_88D34(const char* name, u8 flag, float f1, float f2);
extern "C" void Scn_SetPalFixFlag(u8* scene, unsigned char value);


// TU-local decl: loadBdatGroupData is a tail-call thunk (addi r3,r3,0x1c; b CtrlObjectParam_ResolveEquipItem)
// that passes r4 through, so the 1-arg form is intentional here. The retail
// 2-arg form (data + index) is declared in pluginCfs.cpp.
extern "C" void CtrlObjectParam_ResolveEquipItem(CfGameManagerData1C* data);
extern "C" void CtrlObjectParam_WriteEquipSlotValue(void* self, unsigned long index, void* value);

// --- imports for the func_8007xxxx / func_8008xxxx target bodies ---
// (retail C-linkage names; signature params are informational, the emitted
// reloc symbol is the unmangled name)
extern "C" void* __ct__80075298(void* self);
extern "C" void* __ct__80186578(void* self);
extern "C" void* __ct__801BF76C(void* self);
extern "C" void MenuSnd_ClearSlot_88584(void* self);
extern "C" void BattleWork_InitStateWork(void* self);

extern "C" void cfCam_seedFollowD();
float getReloadDelay();
extern "C" void CfT_PlayClockAccumulate(u32 first, u32 second, u32 third);
extern "C" void CfScript_UpdateMgr();
extern "C" void CfScript_ClearReq0();
extern "C" void CfScript_ClearReq1();
extern "C" void CfScript_ClearReq2();
void CfScript_InitMgr();
void CfScript_InitPath(int);
void CmText_DispatchCallbacks();
extern "C" void clrAnimGate();
void CamEvtCheckAimAngles(CfCamEventManager* manager);
void MenuSnd_CanPlayGate_9450();
extern "C" void MenuSnd_SilenceByName_8986C(int value, float first);
extern "C" void UIWin_SweepQueue(u32 value);
extern "C" void CfScript_SleepReq2();
extern "C" void evtUpdateSequenceKick();

extern "C" void* __ct__Q22cf17UnkClass_8018EF3CFv(void* self);

// --- imports for func_80086B5C ---
extern "C" void* MapFx_ResolveOwner(void* source);
// Circular gimmick list
// CfGimmick.hpp's CfGimmickList; kept TU-local to avoid pulling the header).
struct Func800B6BECNode {
    Func800B6BECNode* next;  // 0x00
    u8 gap04[4];
    void* object;            // 0x08
};
struct Func800B6BECList {
    void* field_0x0;
    Func800B6BECNode* head;  // 0x04 sentinel
};
Func800B6BECList* getReslistB68();

// Real cf::CfObjectColl tree for func_80085978's copyCollPosition (+0xB8 Fv)
// call: Coll's no-arg override of that slot, shared with the main object tree.
// Include-only: CfObjectColl.cpp / .hpp owned elsewhere; nothing redefined.
#include "kyoshin/cf/object/CfObjectColl.hpp"

// --- imports for func_80080F48 / func_80085FB8 / func_800838F4 ---
class UnkClass_8009EC9C;
extern "C" u32 bdatPcPartsRes(u32 param1, s16 param2, u32 param3, u32 param4);
u16 CItem_getNameIdFromFam(u16 value);
extern "C" u32 bdatMountValue(u32 value, u32 mode);
extern "C" u32 CfRes_extractBits20_7(void* field);
extern "C" u32 CfRes_packFourFields(u32 first, u32 second, u32 third, u32 fourth);
u32 CfObjectMove_lookupBdatCol7(u32 id, u32 flag);
u32 CfObjectMove_lookupBdatCol11(u32 id, u32 flag);
extern "C" void CamEvtClearSlotBytes(void* manager);
extern "C" void func_801AAD08();
extern u8 gSoundSystemInitFlag;
extern "C" void cfCam_setClear04(void* manager, u32 mask, s32 flag);
void loadLayoutScales();
extern "C" void setTrackedTarget(float value, u32 a, u32 b);
extern "C" void cfCam_copyBlock16(void* dst, void* src);
extern "C" void cfCam_syncFollowD();
extern "C" void CfScript_MakeName(char* dest, const char* src1, const char* src2,
                              const char* src3);

// data globals referenced by the target bodies (defined in other TUs)
extern u16 gmGlobalFlag46;
extern u8 gmEventFlag35;
extern u16 gEventWindowFlags;
extern u8 gmLastDirection;
extern float gmNandFloat54;
extern u16 gmCounter36;
extern u16 gmCounter38;

namespace {

struct BdatTextEntry {
    char text[0x20];
    u32 textLength;
    char secondaryText[0x20];
    u32 secondaryTextLength;
    float value;
    u8 enabled;
    u8 padding[3];
};

struct Unk87588Data {
    u8 field_0x0;
    u8 field_0x1[0x1F];
    u32 field_0x20;
    u8 field_0x24;
    u8 field_0x25[0x1F];
    u32 field_0x44;
    float field_0x48;
};

struct UnkEEE0Data {
    u16 field_0x0;
    u16 entries_0x2[1];
};

struct UnkF044Data {
    u8 field_0x0[0x888];
    u32 field_0x888[1];
};

struct UnkF8C0Node {
    u32 field_0x0;
};

struct UnkF8C0Source {
    u32 field_0x0;
    UnkF8C0Node* field_0x4;
};

struct Unk81CA0Data {
    u8 field_0x0[0x6D0];
    u16 field_0x6D0;
};

struct UnkF0ACData {
    u8 field_0x0[4];
    u16 field_0x4_bits : 15;
    u16 flag_0x4 : 1;
};

struct Unk82FCCData {
    u8 field_0x0[0x68];
    u32 flags_0x68;
};

} // namespace

extern "C" {
u32 gmActivePadChannel = 0xFFFFFFFF;
cf::CfPadData gmPadData;
s8 gmInitFlag;
cf::CfGameManager gmInstance;
u8 gmStaticRegistration[0x10];
CPad* gmCurrentPad;
CPad gmPadTable[8];
CScn* gmScene;
CView* gmCurrentView;
u32 gmSubManager60;
u32 gmSubManager64;
u32 gmGameFlags;
u32 gmPauseFlags;
u32 gmEnabledPadFlags;
s16 gmTimerCounter;
u8 gmGameStateFlag5C;
float gmTimeScale;
float gmFloat68;
s16 gmTransitionIndex = -1;
BdatTextEntry gmBdatTextEntries[2];
BdatTextEntry gmBdatNameEntry;

// symbols.txt: Fv, but callers leave the index in r4 (see getPlayer).
cf::CfObjectMove** getPlayerSlotPtr__Q22cf13CfGameManagerFv(cf::CfObjectMove** slots, int index);

void __ct__Q22cf13CfGameManagerFv(cf::CfGameManager* self);

void* __register_global_object(void* object, void* destructor, void* registration);
}

// Inlined body of CfGameManager::getInstance(): constructs the singleton on
// first use (direct ctor call: placement new adds a null check retail lacks).
inline cf::CfGameManager* gmInstanceInline() {
    if (!gmInitFlag) {
        __ct__Q22cf13CfGameManagerFv(&gmInstance);
        __register_global_object(&gmInstance, __dt__Q22cf13CfGameManagerFv,
                                 gmStaticRegistration);
        gmInitFlag = 1;
    }
    return &gmInstance;
}

#include "kyoshin/cf/CtrlRemoteApi.hpp"
extern void setMasterVolume(float value, float fadeTime);
extern const float lbl_eu_80666548;

// func_80085978 imports.
// MiniMapResetLayoutAnims: declared (s32()) by CfGameManager.hpp - local void form conflicts (10505)
// bindPadSubobjects: declared (s32) by CfGameManager.hpp - local u32 form conflicts (10197)
void UIBattleMarkFlags82();
void UIBattleRemoveAll(u32);
// Retail C-linkage imports (signatures verbatim from the defining TUs /
// CfGameManager.ctx.c; kept file-local so no shared header is pulled in).
extern "C" void MenuSnd_RampMasterVol_889D0(u32 object);
void updateHelpManager(cf::CHelpManager* object);
void CCharVoiceMan_Tick();
void refreshNpcRowFlags();
extern "C" void CfT_PlayClockUpdate();
extern "C" void CfT_PlayClockAdvanceInt();
extern "C" void bdatTotalRows();
extern "C" void bdatSetResRow(void*, void*);
// CtrlObjectParam helpers: retail calls them by flat name (cf. CfObjectPc.cpp
// calling RefreshCharEntry the same way); signatures match the defining TU.
extern "C" void CtrlObjectParam_RefreshCharEntry(void* self, u32 arg2);
extern "C" int CtrlObjectParam_ValidateSlotRange();
extern "C" int CtrlObjectParam_InsertSlotEntry(void* self, int value, int type, int index);
void CtrlObjectParam_CompactSlotArrays(u8* self);
void CtrlObjectParam_RampEntryArtsLevel(void* self, u16 val);
extern "C" void CtrlObjectParam_ApplyArtsRankUp(void* self, u32 value, u32 a, u32 b);
void CtrlObjectParam_WriteArtsCounter(void* self, u16 arg2);
extern "C" void CollObjSetupVecsState4(void* self, const void* pA, const void* pB, float f);
void mineResetAll();
void resetHelpManager(cf::CHelpManager* object);
extern float lbl_eu_806669C8;

// The queueSceneEventA wrapper body is visible in UnityHelpers and -inline auto
// would inline it at call sites, but retail calls it as a real function
// (bl queueSceneEventA__Q22cf13CfGameManagerFv in resetBattlePresentation/
// func_80085FB8), so rename the visible definition away and import the
// retail symbol directly (declared in CfGameManager.hpp).
// (func_8008064C's CfCamPosSource traffic goes through the unity-helpers
// header's own forward decl + vtable-slot dispatch; no TU-local view needed.)

// .sdata2 float constants used by func_8008064C in the unity-helpers header.
extern const float lbl_eu_80666540;
extern const float lbl_eu_80666544;

#include "kyoshin/CPcKizunagram.hpp"
// ---- former CfGameManagerUnityHelpers.hpp ----
// Typed helpers recovered from the original CfGameManager unity translation unit.
// Self-contained includes: the file has no other includes and is parsed
// standalone by the label-centralization gate.
#include "kyoshin/cf/object/CfObjectMoveHelpers.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include <monolib/util/FixStr.hpp>  // ml::FixStr<64>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
void* getFP(const char* pName);
namespace ml {
template <>
inline FixStr<64>::FixStr() {
    clear();
}
template <>
inline FixStr<16>::FixStr() {
    clear();
}
}

extern "C" void updateReloadP1(const ml::CVec3* pos);
bool isGameFlagMaskSet(u32 mask);


union UnkWordFloat {
    u32 bits;
    float value;
};

struct UnkFlags8Data {
    u8 field_0x0[8];
    u32 flags_0x8;
};

struct UnkFlags84Data {
    u8 field_0x0[0x84];
    u32 flags_0x84;
};

struct UnkLinkedNode {
    UnkLinkedNode* next;
};

struct ItemContainerPrefix {
    u8 field_0x0[0x3E9C];
};

struct ItemListSubobject {
    u32 field_0x0;
};

struct ItemListObject : public ItemContainerPrefix, public ItemListSubobject {
    u8 field_0x3EA0[0x88];
    u16 itemId_0x3F28;
};

struct ItemListEntryView {
    u8 field_0x0[0x8C];
    u16 itemId_0x8C;
};

struct ItemListNode {
    ItemListNode* next;
    u32 field_0x4;
    ItemListSubobject* object;
};

struct ItemListManager {
    u32 field_0x0;
    ItemListNode* sentinel;
};

struct UnkCharEffect304 {
    void* vtable_0x0;
    u8 field_0x4[0x2FC];
    u32 field_0x300;
};

struct UnkCharEffect300 {
    void* vtable_0x0;
    u8 field_0x4[0x2FC];
};

struct Unk815A4Object {
    void* vtable_0x0;
    u32 field_0x4;
    u32 field_0x8;
    void* vtable_0xC;
    void* vtable_0x10;
    u32 field_0x14;
    u32 field_0x18;
    u32 field_0x1C;
    u8 field_0x20[8];
    cf::CCharVoice voice_0x28;
    UnkCharEffect300 effect_0x68;
    u8 parts_0x368[0x30];
};

struct Unk80338Object {
    void* vtable_0x0;
    u32 field_0x4;
    u32 field_0x8;
    void* vtable_0xC;
    void* vtable_0x10;
    u32 field_0x14;
    u32 field_0x18;
    u32 field_0x1C;
    u8 field_0x20[8];
    cf::CCharVoice voice_0x28;
    UnkCharEffect304 effect_0x68;
    u32 field_0x36C;
    u32 field_0x370;
    u32 field_0x374;
    u32 field_0x378;
    u32 field_0x37C;
};

struct Unk814BCObject {
    void* vtable_0x0;
    u32 field_0x4;
    u32 field_0x8;
    void* vtable_0xC;
    void* vtable_0x10;
    u32 field_0x14;
    u32 field_0x18;
    u32 field_0x1C;
    u8 field_0x20[8];
    cf::CCharVoice voice_0x28;
    UnkCharEffect304 effect_0x68;
};

struct Unk81B80Object {
    void* vtable_0x0;
    u32 field_0x4;
    u32 field_0x8;
    void* vtable_0xC;
    void* vtable_0x10;
    u32 field_0x14;
    u32 field_0x18;
    u32 field_0x1C;
    u8 field_0x20[8];
    cf::CCharVoice voice_0x28;
    void* vtable_0x68;
    u8 effect_0x6C[0x300];
    u32 field_0x36C;
};

struct PlayerStateCDA8 {
    u8 field_0x0[0x4EC];
    u32 flags_0x4EC;
};

struct PlayerCDA8View {
    u8 field_0x0[0xC4];
    PlayerStateCDA8* state_0xC4;
};

struct SceneStateCDA8 {
    u32 flags_0x0;
};

struct SceneCDA8View {
    u8 field_0x0[0x7C];
    SceneStateCDA8* state_0x7C;
};

extern "C" s32 gmCommandCounter;
extern "C" u8 gmGlobalFlag34;
extern "C" bool isPlayerReadyForEvent__Q22cf13CfGameManagerFv(
    s32 playerIndex, bool requireFlag);
extern "C" void BattleWork_TickDriver(UnkClass_8007E864* object);

#include "kyoshin/code_801A929C.hpp"
extern "C" void CfResPcFileHost_clear(UnkClass_80085334* object);
void gmResetSubMgrs();
extern "C" void __dt__800FDEF8();

// Canonical decl: ml::CVec3 (defined in CActParamAnimGame.cpp, declared in
// CfObjectModel.hpp). Do NOT re-type this symbol here  -  divergent extern "C"
// types trip MWCC 10563 when both headers land in one TU.
extern ml::CVec3 zero__Q22ml5CVec3;
// Fixed ring of queued scene-event ids (gmEventQueue): 32 halfword slots, the
// ring pointer, front index, element count and capacity.
struct CfEventQueue {
    u16 mBuffer[32];
    u16* mArrayPtr;
    s32 mFront;
    s32 mSize;
    s32 mCapacity;

    s32 getCount() const;
    u16 pop();
    void push(const u16& value);
    void clear() {
        mSize = 0;
        mFront = 0;
    }
};
extern "C" CfEventQueue gmEventQueue;

struct UnkReset28Data {
    u8 field_0x0[0x28];
};

// Dispatch-only shim for the item/effect record returned by gmSpawnMask8000 /
// loadMapObjectByName. Vtable slots used here: initEffect +0x48 (index 16),
// attachEffect +0x70 (index 26), setEffectMode +0x10C (index 65).
struct Unk80EE4Data {
    virtual void vf_00() = 0;
    virtual void vf_01() = 0;
    virtual void vf_02() = 0;
    virtual void vf_03() = 0;
    virtual void vf_04() = 0;
    virtual void vf_05() = 0;
    virtual void vf_06() = 0;
    virtual void vf_07() = 0;
    virtual void vf_08() = 0;
    virtual void vf_09() = 0;
    virtual void vf_0A() = 0;
    virtual void vf_0B() = 0;
    virtual void vf_0C() = 0;
    virtual void vf_0D() = 0;
    virtual void vf_0E() = 0;
    virtual void vf_0F() = 0;
    virtual void initEffect() = 0; // +0x48
    virtual void vf_11() = 0;
    virtual void vf_12() = 0;
    virtual void vf_13() = 0;
    virtual void vf_14() = 0;
    virtual void vf_15() = 0;
    virtual void vf_16() = 0;
    virtual void vf_17() = 0;
    virtual void vf_18() = 0;
    virtual void vf_19() = 0;
    virtual void attachEffect(void* object) = 0; // +0x70
    virtual void vf_1B() = 0;
    virtual void vf_1C() = 0;
    virtual void vf_1D() = 0;
    virtual void vf_1E() = 0;
    virtual void vf_1F() = 0;
    virtual void vf_20() = 0;
    virtual void vf_21() = 0;
    virtual void vf_22() = 0;
    virtual void vf_23() = 0;
    virtual void vf_24() = 0;
    virtual void vf_25() = 0;
    virtual void vf_26() = 0;
    virtual void vf_27() = 0;
    virtual void vf_28() = 0;
    virtual void vf_29() = 0;
    virtual void vf_2A() = 0;
    virtual void vf_2B() = 0;
    virtual void vf_2C() = 0;
    virtual void vf_2D() = 0;
    virtual void vf_2E() = 0;
    virtual void vf_2F() = 0;
    virtual void vf_30() = 0;
    virtual void vf_31() = 0;
    virtual void vf_32() = 0;
    virtual void vf_33() = 0;
    virtual void vf_34() = 0;
    virtual void vf_35() = 0;
    virtual void vf_36() = 0;
    virtual void vf_37() = 0;
    virtual void vf_38() = 0;
    virtual void vf_39() = 0;
    virtual void vf_3A() = 0;
    virtual void vf_3B() = 0;
    virtual void vf_3C() = 0;
    virtual void vf_3D() = 0;
    virtual void vf_3E() = 0;
    virtual void vf_3F() = 0;
    virtual void vf_40() = 0;
    virtual void setEffectMode(u32 mode) = 0; // +0x10C

    u8 field_0x4[0x74];
    char text_0x78[0x10];
    u32 textLength_0x88;
    u16 value_0x8C;
    void initGimmick(bool enable) { (void)enable; }
    void refreshGimmick() {}
};


extern "C" cf::CfObjectMove* getPlayerContainerForCam__Q22cf13CfGameManagerFv();

extern "C" bool CfObject_isMoveActiveNow__Q22cf12CfObjectMoveFv(
    cf::CfObjectMove* player);
extern "C" u32 cfCam_loadUnkC4(cf::CfObjectMove* player);
extern "C" bool isField4ECFlag16__Q22cf13CfGameManagerFv(u32 state);
extern "C" bool isField4ECFlag07__Q22cf13CfGameManagerFv(u32 state);
extern "C" bool testAnimMoveBit(u32 state);
// Canonical signature from CfCam.hpp; the +0xC4 word is an object pointer.
extern "C" unsigned int cfCam_getBit1_4EC(const void* self);
extern "C" u32 isStateFlag20Set__Q22cf13CfGameManagerFv(const u8* state);
extern "C" s32 getStateTimer532__Q22cf13CfGameManagerFv(const u8* state);

extern "C" ItemListManager* getListB28__Fv();
void loadLayoutScales();
void CfRes_callFunc_67FE0();
extern "C" void* getCfObjectPc__FPQ22cf12CfObjectMove(
    void* object);
// The 3-player walk is inline-declared so each retail expansion site keeps its
// own copy: updatePlayerContainers__Q22cf13CfGameManagerFv compiles it out of
// line, and loadFieldPartyState__Q22cf13CfGameManagerFv has it expanded in place
// (retail carries both copies).
static inline void updatePlayerContainersWalk(u32 value) {
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    for (s32 i = 0; i < 3; ++i) {
        cf::CfObjectMove* player = manager->unk94[i];
        if (player != nullptr && (player->unk64 & 2) != 0) {
            static_cast<cf::CfObjectActor*>(player)->setPointEnabled(value);
        }
    }
}

struct Unk866A0Data {
    u32 field_0x0;
    u32 field_0x4;
    u32 field_0x8;
    u8 field_0xC[0x14];
    u32 field_0x20;
    u32 field_0x24;
    u32 field_0x28;
    Unk866A0Data* field_0x2C;
};

// Dispatch-only shim for the voice-action object returned by MapFx_ResolveOwner;
// setVoiceActive is virtual at vtable +0xA8 (index 40).
struct VoiceAction {
    virtual void vf_00() = 0;
    virtual void vf_01() = 0;
    virtual void vf_02() = 0;
    virtual void vf_03() = 0;
    virtual void vf_04() = 0;
    virtual void vf_05() = 0;
    virtual void vf_06() = 0;
    virtual void vf_07() = 0;
    virtual void vf_08() = 0;
    virtual void vf_09() = 0;
    virtual void vf_0A() = 0;
    virtual void vf_0B() = 0;
    virtual void vf_0C() = 0;
    virtual void vf_0D() = 0;
    virtual void vf_0E() = 0;
    virtual void vf_0F() = 0;
    virtual void vf_10() = 0;
    virtual void vf_11() = 0;
    virtual void vf_12() = 0;
    virtual void vf_13() = 0;
    virtual void vf_14() = 0;
    virtual void vf_15() = 0;
    virtual void vf_16() = 0;
    virtual void vf_17() = 0;
    virtual void vf_18() = 0;
    virtual void vf_19() = 0;
    virtual void vf_1A() = 0;
    virtual void vf_1B() = 0;
    virtual void vf_1C() = 0;
    virtual void vf_1D() = 0;
    virtual void vf_1E() = 0;
    virtual void vf_1F() = 0;
    virtual void vf_20() = 0;
    virtual void vf_21() = 0;
    virtual void vf_22() = 0;
    virtual void vf_23() = 0;
    virtual void vf_24() = 0;
    virtual void vf_25() = 0;
    virtual void vf_26() = 0;
    virtual void vf_27() = 0;
    virtual void setVoiceActive(bool enable) = 0; // +0xA8
};

struct VoiceSource {
    u8 field_0x0[0x64];
    u32 flags_0x64;
};

struct VoiceListNode {
    VoiceListNode* next;
    VoiceListNode* previous;
    VoiceSource* value;
};

struct VoiceList {
    VoiceListNode* field_0x0;
    VoiceListNode* end;
};

// Screen-tint color uses real ml::CCol4 (replaced former UnkFloat4 view).
#include "monolib/math/CCol4.hpp"




struct UnkDestructible {
    u8 field_0x0;
};

struct Unk87588TypedData {
    u8 field_0x0;
    u8 field_0x1[0x1F];
    u32 field_0x20;
    u8 field_0x24;
    u8 field_0x25[0x1F];
    u32 field_0x44;
    UnkWordFloat field_0x48;
};

class UnkClass_8009EC9C {
public:
    u8 field_0x0[0x18];
    u16 textId_0x18;
    u8 field_0x1A[0x3534 - 0x1A];
    UnkF044Data itemCounts_0x3534;
};
class UnkClass_800AA714;
class UnkClass_8009ECB0 {
public:
    u32 field_0x0;
    union {
        s32 entries_0x4[7];
        struct {
            u8 field_0x4[0x14];
            u16 textId_0x18;
            u8 field_0x1A[6];
        };
    };
};
// Dispatch-only shim for the camera data block (getCameraDataBlock result).
// setCameraMode is virtual at vtable +0x40 (index 14).
struct UnkClass_800821F8 {
    virtual void vf_08() = 0;
    virtual void vf_0C() = 0;
    virtual void vf_10() = 0;
    virtual void vf_14() = 0;
    virtual void vf_18() = 0;
    virtual void vf_1C() = 0;
    virtual void vf_20() = 0;
    virtual void vf_24() = 0;
    virtual void vf_28() = 0;
    virtual void vf_2C() = 0;
    virtual void vf_30() = 0;
    virtual void vf_34() = 0;
    virtual void vf_38() = 0;
    virtual void vf_3C() = 0;
    virtual void setCameraMode(u32 mode) = 0; // +0x40
};

// Item-impl virtual interface returned by CItem_initItemImplInstances (owner).
#include "kyoshin/cf/CItemImpl.hpp"

extern "C" void CObjectState_clearStateFlags8__Q22cf12CObjectStateFi(UnkFlags8Data* data,
                                                                     u32 mask) {
    data->flags_0x8 &= ~mask;
}

extern "C" void func_8007C198__Q22cf13CfGameManagerFv(u32 mode, u32 first, u32 second,
                                                        float value, u8 enabled);

extern const float lbl_eu_80666538;
extern "C" void CfObjectMove_setMoveSpeedGated(cf::CfObjectMove* player, float value);
class UnkClass_800817BC {
public:
    u8 field_0x0[0x64];
    u32 flags_0x64;
    u8 field_0x68[0xA8 - 0x68];
    u32 field_0xA8;
};
typedef UnkClass_800817BC Unk8187CData;
extern "C" UnkClass_800817BC* createBattleActor__Q22cf13CfGameManagerFv(u32 value,
                                                                      u32 index);

extern "C" void CfObjectMove_setMoveSpeed(cf::CfObjectMove* player, float value);
extern const float lbl_eu_80666564;
extern "C" void setChildScl__(UnkClass_800817BC* object, float first, float second);
extern "C" void CfObjectMove_resetMoveSpeed(cf::CfObjectMove* player);

extern "C" void func_800838F4__Q22cf13CfGameManagerFv(u32 mode, u32 first, u32 second,
                                                        u32 third, u32 fourth, float value);
extern "C" void CUICfManager_setFlagState(int value);
extern "C" void enableGameFlag__Q22cf13CfGameManagerFv(u32 mask);
extern "C" float lbl_eu_8066653C;
extern "C" u16 gmFlagPairs48[2];
extern "C" u16 gmFlagPairs4C[2];

extern "C" void* CtrlObjectParam_GetCharEntry(u32 index);
extern "C" u32 func_8009E120(UnkClass_8009EC9C* object, u16 value);

extern "C" u16 gmGlobalFlag42;
extern "C" u16 gmGlobalFlag44;

extern "C" char lbl_eu_804FB824[];
extern "C" u32 CfRes_packFourFields(u32 first, u32 second, u32 third, u32 fourth);
extern "C" Unk8187CData* lookupResourceByKeys__Q22cf13CfGameManagerFv(u32 first, u32 second,
                                                                 u32 third);
extern "C" void setObjectFlags64__Q22cf13CfGameManagerFv(Unk8187CData* data, u32 flags);
class Unk817A8Object;
struct ResourceLookup81694 {
    u32 value;
};
extern "C" Unk817A8Object* getManagerObjectA8__Q22cf13CfGameManagerFv();
extern "C" bool isManagerFlag82C__Q22cf13CfGameManagerFv();

extern "C" void* allocate__Q23mtl10MemManagerFUlUl(u32 size, u32 heap);
extern "C" Unk815A4Object* __ct__800815A4(Unk815A4Object* self);

u32 CfRes_packThreeFields(u32 first, u32 second, u32 third);

struct CfResStackObject {
    u8 field_0x0[0x30];
};
struct CfResStackObject81358 {
    u8 field_0x0[0x20];
};
extern "C" void func_80080F48__Q22cf13CfGameManagerFv(
    u32 value, CfResStackObject* resource, u32 first, u32 second);
extern "C" Unk80EE4Data* createEffectForResource__Q22cf13CfGameManagerFv(
    void* object, u32 value);
u32 CfRes_getHeapHandle();
extern "C" void* allocate__Q23mtl10MemManagerFUlUl(u32 size, u32 heap);
extern "C" Unk814BCObject* __ct__800814BC(Unk814BCObject* self);
extern "C" Unk80338Object* __ct__80080338(Unk80338Object* self);
extern "C" void attachObjectText__Q22cf13CfGameManagerFv(
    Unk80EE4Data* data, const char* text, u32 value);
extern "C" void clearTempTextBuffer__Q22cf13CfGameManagerFv(Unk87588Data* data);
extern "C" Unk80EE4Data* loadMapObjectByName__Q22cf13CfGameManagerFv(
    const char* name, u32 index);
extern "C" u32 Bdat_GetMaxRow_B1EC(void* file);
u32 Bdat_GetRowBase_B41C(void* file);
u32 CfRes_getAllocHandle();
extern "C" void setObjectItemId__Q22cf13CfGameManagerFv(u8* data, u16 value);
extern "C" Unk81B80Object* __ct__80081B80(Unk81B80Object* self);
struct FixStr32Storage {
    u8 data[0x24];
};

extern "C" float lbl_eu_8066654C;
extern "C" u16 gmInitArg;
extern "C" cf::CfObjectMove* func_8007FF6C__Q22cf13CfGameManagerFv(
    u16 objectId, u32 value, u32 unused, float amount);
const char* bdatGetItemName(u16 index);
extern "C" CfGameManagerData1C* loadBdatGroupData__Q22cf13CfGameManagerFv(
    UnkClass_8009EC9C* data, u32 index);
extern "C" bool isItemEnabled__Q22cf13CfGameManagerFv(const UnkF0ACData* data);

extern "C" u32 getBdatIndexMapping__Q22cf13CfGameManagerFv(u32 value);
extern "C" bool CItemBlock_testKindFlag(u16 dataId, u32 mappedIndex);
extern "C" u32 getPackedResourceBits__Q22cf13CfGameManagerFv(
    cf::CfGameManager* packed);

union ResourceDestination {
    u32 id;
    const void* pointer;
};
#include "kyoshin/cf/CtrlRemoteApi.hpp"
extern "C" void CtrlRemote_SetSharedBit(u32 destination, u32 value);
#include "kyoshin/cf/ResourceIndexTable.hpp"
extern "C" const ResourceIndexTable lbl_eu_804FB7B0;
extern "C" s32 getTableValueByPair__Q22cf13CfGameManagerFv(s32 first, s32 second);
extern "C" void* UIWin_CreateMenuUpdate(int first, u32 second, s32 third, s32 fourth);

#define DEFINE_POD_DTOR(name) \
extern "C" UnkDestructible* name(UnkDestructible* object, s32 deleteFlag) { \
    UnkDestructible* result = object; \
    if (object != nullptr && deleteFlag > 0) operator delete(object); \
    return result; \
}
DEFINE_POD_DTOR(__dt__80080400)
DEFINE_POD_DTOR(__dt__80080440)
DEFINE_POD_DTOR(__dt__80080480)
DEFINE_POD_DTOR(__dt__Q22cf11IObjectInfoFv)
DEFINE_POD_DTOR(__dt__Q22cf10CCharVoiceFv)
DEFINE_POD_DTOR(__dt__Q22cf16CfObjectImplMoveFv)
DEFINE_POD_DTOR(__dt__Q22cf11CCharEffectFv)
DEFINE_POD_DTOR(__dt__Q22cf13CCharEffectPcFv)
DEFINE_POD_DTOR(__dt__Q22cf14CfObjectImplPcFv)
DEFINE_POD_DTOR(__dt__Q22cf14CCharEffectNpcFv)
DEFINE_POD_DTOR(__dt__Q22cf14CCharEffectObjFv)
DEFINE_POD_DTOR(__dt__14CScheduleChildFv)  // weak ~CScheduleChild, kept from __ct__80081B80 (+0x68 base)
DEFINE_POD_DTOR(__dt__Q22cf14CCharEffectEneFv)
#undef DEFINE_POD_DTOR
extern "C" bool isAllEventsDone__Q22cf13CfGameManagerFv();

extern "C" u32 isEventFlagActive__Q22cf13CfGameManagerFv(u32 value);

extern "C" void cfCam_zeroVec3(void* self);
extern "C" f32 cosAnimFIdx(f32 angle);
extern "C" f32 sinAnimFIdx(f32 angle);
extern "C" void* writeVec3f(void* out, f32 x, f32 y, f32 z);
extern "C" void* copyVec3Words(void* out, const void* src);
extern "C" void addVec3f(void* a, const void* b);

namespace cf {
class CfCamPosSource;   // full decl in CfCam.hpp (virtual slots 0xAC / 0xCC)
// Slot-owner note: 0xAC/0xCC are owned by cf::CfObject (getPosVector /
// getMoveHeadAngle - CfCam.hpp:10); the source object arrives as CfObjectMove
// (code_8018F8D8 passes unk94[0]), same vtable prefix. Both dispatches below
// go through reinterpret_cast<cf::CfObject*> with inline casts (no new local)
// to preserve MWCC's register coloring in this function.
}

Unk80EE4Data* gmSpawnMask8000();


extern "C" Unk80EE4Data* spawnFromRecord(UnkClass_800AA714* first,
                                          UnkClass_800AA714* second, u32 value);

class BdatFilePointer;
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)
extern "C" void* Bdat_GetTable_AA34();
extern "C" u32 Bdat_GetMaxRow_B1EC(void* file);
u32 Bdat_GetRowBase_B41C(void* file);

extern "C" u8 lbl_eu_8052AC98[];
extern "C" u8 lbl_eu_8052ADC0[];
extern "C" cf::CCharVoice* __ct__CCharVoice(cf::CCharVoice* self);
extern "C" void __ct__cf_CCharEffectEne(void* effect);

extern "C" void copyItemSourceNode__Q22cf13CfGameManagerFv(
    UnkF8C0Node* destination, const UnkF8C0Source* source);
extern "C" ItemListSubobject** getObjectNodePtr__Q22cf13CfGameManagerFv(
    UnkF8C0Node* iterator);
extern "C" u16 getItemId__Q22cf13CfGameManagerFv(ItemListSubobject* object);
extern "C" u16 gmInitArg;
extern "C" int* CtrlObjectParam_GetSlotTableBase();
extern "C" s32* getField04Ptr__Q22cf13CfGameManagerFv(
    UnkClass_8009ECB0* data);

void* CfRes_getInstanceField();
extern "C" s32 CfRes_lookupLocalIndex(u32 handle);
extern "C" int CfRes_tryDelegateLoad1(int a, int b);
extern "C" void* CfRes_getField18(CfResStackObject* resource);
extern "C" u32 CfRes_extractBits20_7(void* field);
extern "C" u32 CfRes_extractBits10_10(void* field);
void CfRes_setE28Mask(u32 mask);
extern "C" ItemListManager* getListB28__Fv();
namespace cf { class CfObjectPc; }
void CfObjectPc_applyArtsEntry(cf::CfObjectPc* self, void* destination, s32 itemId);
void CtrlObjectParam_CopyCharRow(u32 rowA, u32 rowB);
extern "C" u8 lbl_eu_8052A558[];
extern "C" u8 lbl_eu_8052A7E8[];
extern "C" u8 lbl_eu_8052FE68[];
extern "C" void __ct__CCharEffect(void* effect);

extern "C" u8 lbl_eu_8052A8E8[];
extern "C" u8 lbl_eu_8052FE38[];
extern "C" void __ct__cf_CPartsChange(void* parts);
static inline Unk815A4Object* initUnk815A4Base(Unk815A4Object* self) {
    self->field_0x4 = 0;
    self->field_0x8 = 0;
    self->vtable_0x0 = lbl_eu_8052AC98;
    self->vtable_0xC = &lbl_eu_8052AC98[0xB4];
    self->vtable_0x10 = &lbl_eu_8052AC98[0xC4];
    self->field_0x14 = 0;
    self->field_0x18 = 0;
    self->field_0x1C = 0;
    __ct__CCharVoice(&self->voice_0x28);
    return self;
}

extern "C" u8 lbl_eu_8052AA28[];
extern "C" u8 lbl_eu_8052FE08[];
extern "C" void __ct__CCharEffect(void* effect);
static inline Unk814BCObject* initializeUnk814Base(Unk814BCObject* base) {
    base->field_0x4 = 0;
    base->field_0x8 = 0;
    base->vtable_0x0 = lbl_eu_8052AC98;
    base->vtable_0xC = &lbl_eu_8052AC98[0xB4];
    base->vtable_0x10 = &lbl_eu_8052AC98[0xC4];
    base->field_0x14 = 0;
    base->field_0x18 = 0;
    base->field_0x1C = 0;
    __ct__CCharVoice(&base->voice_0x28);
    return base;
}

u32 CfRes_getHeapHandle();
extern "C" void* allocate__Q23mtl10MemManagerFUlUl(u32 size, u32 heap);

extern "C" void CamEvtPushCamEntry(CfCamEventManager* manager, int add, ml::CVec3* pos,
                                   ml::CVec3* aim, int mode, int extra, float value);

extern "C" UnkClass_800821F8* CamEvtCreateSlotObj(u32 first, cf::CfObjectMove* second,
                                             u32 third, u32 fourth, u32 fifth,
                                             u32 sixth, u32 seventh);
extern "C" void maybeCreateCameraMember__Q22cf13CfGameManagerFv(bool special, u32 value);

extern "C" void loadMapBdatFileDataPointers__Q22cf6CfBdatFii(u32 first, u32 second);
cf::CfGameManager* CfRes_stub_63ACC(ml::FixStr<64>* text);
extern "C" void BattleWork_FillStateWork(void* param);

extern "C" int* CtrlObjectParam_GetSlotTableBase();
int CfRes_acquireSlot(int id, int incRef, int incCount);
int CfRes_tryResolveByBits(s32 destination, u32 source, u32 size);
extern "C" u32 resolveWpnTok__Q22cf6CfBdatFUl(u32 textId);
void cfResNopValueSink(u32 value);
// syncFieldData must bl the retail symbol syncBdatDataCache, not the
// anti-inline wrap alias used while this header is #included.
extern "C" bool syncBdatDataCache__Q22cf13CfGameManagerFv(s32 value, s32* current, u32 size);
extern "C" bool CtrlObjectParam_FindSlotTypeIndex(int* object, u32 value, int* firstOut,
                                int* secondOut);

extern "C" s32 gmDeferredFileEventId;
extern "C" int isManagerInitialized__Q22cf13CfGameManagerFv();

extern "C" void enableGameFlag__Q22cf13CfGameManagerFv(u32 mask);
void Scn_SetTimeScale(CScn* scene, float value);

extern "C" BdatTextEntry gmBdatNameText;
extern "C" bool isFlag010000Set__Q22cf13CfGameManagerFv();
class UnkClass_80113E1C;
UnkClass_80113E1C* getFadeMenu();
extern "C" void triggerFadeMenu(UnkClass_80113E1C* object);
extern "C" void evtStartSeqFromPath(ml::FixStr<64>* text, u32 second, u32 third);
void gmWalkByName(const char* name);
void storeScaleSquare(float amount);
extern "C" cf::CfObjectMove* getPlayer__Q22cf13CfGameManagerFi(s32 index);
extern "C" void gmDispatchPair(cf::CfObjectMove* player, u32 value);
void CfRes_callFunc_68110(u32 value);
extern "C" float lbl_eu_8066656C;
extern "C" u32 CfRes_pushRec(u32 object, u32 mode, u32 value,
                                u32 fourth, u32 fifth, u32 sixth);

extern "C" float lbl_eu_8066653C;
extern "C" void ArtsSelect_NotifyAll(void* object);

extern "C" bool CfScript_LoadSlot2(const char* text);
extern "C" void CfScript_FlagSlot2();

extern "C" UnkRes866A0* CfRes_getInstPtrBC();
extern "C" void CfRes_cancelPendingRead(void* child, void* parent);
extern "C" void KyoshinHeap_AllocNode(u32 value, bool enable);

extern "C" void CfRes_rolloverResFields();
// Defined in CfObjectMove.cpp; no owner header carries this spelling yet.
extern "C" void CfObjectMove_relaySubB0Slot40(cf::CfObject* object, bool enabled);

extern "C" bool CfRes_markKey(UnkClass_80085334* object, u32 mode);
extern "C" bool CfRes_findKey(UnkClass_80085334* object, u32 mode);

VoiceList* getGameMgr();
extern "C" void* MapFx_ResolveOwner(void* source);

extern "C" u32 gmQueuedEventCount;
bool CfRes_getE24Bit18();
bool CfRes_checkFlags_2000400();
extern "C" bool isFlag20Set__Q22cf13CfGameManagerFv();
extern "C" bool isFlag10Set__Q22cf13CfGameManagerFv();
extern "C" void enableFlag10__Q22cf13CfGameManagerFv();
extern "C" void func_80084CA4__Q22cf13CfGameManagerFv(u32 first, u32 second,
                                                        u32 third, bool enable);
u32 CfRes_packThreeFields(u32 first, u32 second, u32 third);
extern "C" int CfRes_callFunc_67E78();
void CfRes_callFunc_67FE0();
extern "C" void enableFlag20__Q22cf13CfGameManagerFv();

// Padding between CActorParam and the CfObjectMove subobject so Move sits at
// retail +0x3E9C (sizeof(CActorParam)=0x3380 → ExtraData = 0x3E9C-0x3380 =
// 0xB1C). When CActorParam measured 0x33B4 the 0xAE8 pad was correct; after
// it shrank by 0x34 the cast emitted subi -0x3E68, so the pad grew by 0x34.
struct CfPlayerExtraData {
    u8 field_0x0[0xB1C];
};

class CfPlayerComposite : public cf::CActorParam,
                          public CfPlayerExtraData,
                          public cf::CfObjectMove {};

extern "C" u32 cleanupPlayerEffectList__Q22cf13CfGameManagerFv(
    cf::UnkClass_CActorParam15E0* data, u32 value);

extern "C" u32 cfCam_loadUnkC4(cf::CfObjectMove* player);

// Dispatch-only shim for the active camera object at this call site: slot
// +0x5C (index 21) receives the player-container argument. The CfObject Fv
// alias is the no-arg cross-TU spelling of the same slot.
struct CfObjectSyncShim {
    virtual void vf_08() = 0;  virtual void vf_0C() = 0;  virtual void vf_10() = 0;
    virtual void vf_14() = 0;  virtual void vf_18() = 0;  virtual void vf_1C() = 0;
    virtual void vf_20() = 0;  virtual void vf_24() = 0;  virtual void vf_28() = 0;
    virtual void vf_2C() = 0;  virtual void vf_30() = 0;  virtual void vf_34() = 0;
    virtual void vf_38() = 0;  virtual void vf_3C() = 0;  virtual void vf_40() = 0;
    virtual void vf_44() = 0;  virtual void vf_48() = 0;  virtual void vf_4C() = 0;
    virtual void vf_50() = 0;  virtual void vf_54() = 0;  virtual void vf_58() = 0;
    virtual void syncEnableState(void* data) = 0; // +0x5C
};

extern "C" CfCamEventManager* cfCam_getEventMgr();
extern "C" cf::CfObjectMove* getPlayerContainerForCam__Q22cf13CfGameManagerFv();

class UnkClass_800B07E8;
extern "C" void CfScript_ClearReq1();
extern "C" void* getInstance__Fv();
void walkReslistByMask(void* object, u32 mask);

bool BpsStateSingletonToInt();
int UIBattleHasPendingLoads();
void UIBattleReleaseAll();

extern "C" bool evtIsBusyBitSet();
int CTaskGame_hasLoadScreen();
extern "C" u8 isFadeActive(void* object);
void* Scn_GetUnk80Handle(CScn* scene);
extern "C" void* Scn_FindCamItem(void* scene, int index);

extern "C" void gmFileObject(void* object);
UnkClass_80083298* gmSpawnAfterAA2(u32 first, u32 second);

extern "C" s16 gmTransitionCounter;
extern "C" u32 gEventSequenceFlags;

extern "C" u32 gmGlobalFlag50;
extern "C" u32 gmCommandBufferState;
extern u32 gCachedFldMapRow;
extern u32 lbl_eu_80664184;
extern u8 gFixedMapItemFlag;




extern "C" float gmBaseTimeScale;
extern "C" CPad gmPadTable[8];

// === NOT_STARTED function implementations ===

extern "C" u32 gmGlobalFlag50;
// Owner: src/kyoshin/cf/CfCam.cpp (`int cfCam_getE24Bit6()`), no parameters; retail's
// call site leaves r3 from the preceding call, so pass nothing.
extern "C" int cfCam_getE24Bit6();
// Owner: src/kyoshin/cf/CfScript.cpp (`CfScript_LoadSlot1(const char* name)`).
extern "C" void CfScript_LoadSlot1(const char* name);
extern "C" void CfScript_FlagSlot1();
extern "C" bool isControllerReady__Q22cf13CfGameManagerFv();
extern "C" void enableFlag40__Q22cf13CfGameManagerFv();
// name-guess: retail keeps the branchy `li 2 / beq / li 1` select for
// field_0x86 (MWCC only does that for enum-typed operands; plain literals are
// if-converted to neg/or/srawi/addi).
enum CfPadSyncState {
    CF_PAD_SYNC_READY = 1,    // name-guess
    CF_PAD_SYNC_NOT_READY = 2 // name-guess
};

bool KyoshinHeap_GetField58();
void KyoshinHeap_Reset78Stage();
void CfRes_delegateCleanup(void* object);
extern "C" void CfRes_initStruct_64994(void* object);

void KyoshinHeap_Reset58Stage();
void CfRes_clearE28Mask(u32 mask);
extern "C" void linkEffectObjects__Q22cf13CfGameManagerFv(
    void* object, void* first, void* second);
struct Unk82C48Table {
    u8 pad_0x0[0x600];
    void (*slot600)(void* object);
    void (*slot604)(void* object);
};
struct Unk82C48Object {
    void (**tbl)(void* object);
};
void* CfRes_getE14();
extern "C" void* CtrlObjectParam_MoveValueToHead(void* object, u16 value);
extern const float lbl_eu_80666558;

extern "C" u8 gmResetWorkArea[];
extern "C" u32 gmPresentationFlag2C;
struct SinitSingleton87470 {
    u8 pad_0x0[0x40];
    SinitSingleton87470* self_0x40;
    u32 field_0x44;
    u32 field_0x48;
    u32 field_0x4C;
};
void clearTextBufferExtra(Unk87588Data* object);
extern "C" void __construct_array(void* array, void* ctor, void* dtor,
                                    u32 size, u32 count);

// ---- end ----
#include "libs/monolib/src/scn/CScn_8049603C.hpp"
extern "C" void Scn_ReleaseUnk80(void*, u32, const void*);
namespace cf {

CfGameManager::CfGameManager() {
    unk8C = 0;
    unkA0 = 0;
    field_0xA4 = 0;
    unkA8 = 0;
    unkAC = 0;
    unkB0 = 0;
    unkB4 = 0;
    gmScene = 0;
    gmSubManager60 = 0;
    gmSubManager64 = 0;
    gmGameFlags = 0;
    gmPauseFlags = 0;
    unk0 = 0;
    field_0x4 = 0;
    mObjectFlags = 0;
}
}
 // namespace cf

struct VoiceSource;
extern u16 gNandTeardownFlag;

// Retail .text:0x80142524, unmangled global (the CfBdat static of the same name
// is a different, mangled symbol). Called with `this` in r3 at both retail call
// sites; no definition exists in this tree yet, so it stays a link-frontier item.
extern "C" void* bdatFetchCache(void* self);

// cf::CfGameManager::func_8007C8C8 - per-frame scene/presentation tick and
// the scene-load / object-queue dump. Returns the CfCmd_PumpRingBuf result.
// Flag bits use the local convention (value bit = 31 - PPC bit): E24 0x80,
// 0x1000, 0x400000, 0x40000|0x8000, 0x2000000|0x400; E28 0x1000000, 0x200,
// 0x8000000.
int CfCmd_PumpRingBuf(void* buf, u32* outFlag);
void NpcMove_ClearRowBmp();
extern "C" void gmNotifyCA0(void* object);
void KyoshinHeap_Init();
void gmCallInit1120();
void CmText_InitCallbackTable();
void CmText_RegisterCallback(void (*fn)(), int);
// (memberized: KizunagramSetActiveSlot -> CPcKizunagramBig::SetActiveSlot; declaration moved into class CPcKizunagramBig)
void MiniMapResetLayoutAnims();

extern u32 gObjectMoveRateScale;
// lwz getters - return global vars
extern u32 gCachedFldMapRow;
extern u32 lbl_eu_80664184;
extern u32 lbl_eu_8066409C;
extern u8 gmGlobalFlag34;
extern u8 gmVoiceFlag5D;
extern u8 gNandTeardownByte;

// cf::CfGameManager::func_8007D84C - battle-exit / scene reset. Tears down
// the mode subsystems, wipes the manager's per-mode state block, clears the
// presentation globals and the E24/E28 flag masks.
void gmCallInit1954();
extern "C" void CfRes_updateEntry(u32 a, u32 b, u32 c, u32 d);
void CfRes_getInstPtr170();
extern "C" void EffSys_Init4F9C(void* object);
extern "C" float lbl_eu_80667700;

void* mapKindToSpawn(void* object, u32 arg);

typedef int (*CounterTestBitNoArg)(void*);
void* getReslistB48();

void* getReslistB48();

extern u16 gmEventCounterA;

struct Unk812Data {
    u32 field_0x0;
    u32 field_0x4;
    u32 field_0x8;
    u16 field_0xC;
    u16 field_0xE;
    u32 field_0x10;
    u32 field_0x14;
    u32 field_0x18;
    u16 field_0x1C;
    u16 field_0x1E;
    u16 field_0x20;
    u16 field_0x22;
    u16 field_0x24;
};

extern u8 gFixedMapItemFlag;


extern void __fill_mem(void*, int, int);

extern u32 gmPauseFlags;

// Heap object allocated for the manager's unkAC slot; the manager back-
// pointer lives at +0x408.
struct UnkClass_8018EF3CObj {
    u8 field_0x0[0x408];
    cf::CfGameManager* field_0x408;
};
extern "C" void func_8007C6C0__Q22cf13CfGameManagerFv(cf::CfGameManager* self,
                                                      void* scene);
// Battle BGM priority table: a running track whose 3-character stem ranks
// higher is not interrupted by a lower-ranked battle theme.
struct BattleBgmRank {
    const char* name;
    s32 rank;
};

// Field battle theme per area group (0: maps <= 14 and 21, 1: maps 15-20
// and 23, 2: map 22), chosen by the gmTransitionIndex field-entry flag.
u16 gmFieldBattleBgmTableA[4] = {1, 3, 12};
u16 gmFieldBattleBgmTableB[4] = {10, 11, 12};

const char* MenuSnd_GetNameBufB_9C34();
s32 MenuSnd_IsSlotFree_9BF4(s32 slot);
extern "C" s32 MenuSnd_SetBGM_89034(const char* name, s32 flag, float f1, float f2);
bool MapSelectSCIsCreated();
int ItemEx_HasInstance();

// cf::CfGameManager::func_8007F1FC - party roster refresh. Mirrors the 9
// party-slot ids into a local u16 list, clears the three live object slots,
// then reconciles the passed list against the roster (drop dead rows, insert
// new rows into the slot object). Afterwards averages the per-row item counts
// (rows 1..8, skipping 3) into a "leader" seed, then re-creates / re-slots
// each input row through the item-instance factory.
// Arts points granted to a party member when they join, indexed by character
// id (func_8007F1FC).
u32 gmJoinArtsPointTable[14] = {
    0, 0, 0, 0, 0x1F40, 0x7D0, 0x2710, 0x2710, 0x9C40, 0, 0, 0, 0, 0
};

// Forward declarations of free functions defined below in retail order.
extern "C" u32 getItemSlotCount__Q22cf13CfGameManagerFv(const UnkF044Data* data, u32 index);
extern "C" void setPackedSlotId__Q22cf13CfGameManagerFv(Unk81CA0Data* data, u16 index, u32 offset);
extern "C" bool isObjectFlagMaskSet__Q22cf13CfGameManagerFv(const cf::CfObject* data, u32 mask);
extern "C" u32 packThreeFieldIds__Q22cf13CfGameManagerFv(u32 first, u32 second, u32 third);
extern "C" u32 packTwoFieldIds__Q22cf13CfGameManagerFv(u32 first, u32 second);
extern "C" void clearResourceStack__Q22cf13CfGameManagerFv(UnkReset28Data* data);
extern "C" void resetPlayerEffectsB__Q22cf13CfGameManagerFv(u32 objectValue, u32 triggerFirstPlayer, float value);
extern "C" BdatTextEntry* copyBdatTextEntryFull__Q22cf13CfGameManagerFv( BdatTextEntry* destination, const BdatTextEntry* source);
extern "C" bool compareFloatVectors__Q22cf13CfGameManagerFv(const ml::CCol4* first, const ml::CCol4* second);
extern "C" void setObjectFieldA8__Q22cf13CfGameManagerFv(Unk8187CData* data, u32 value);
extern "C" void assignCameraTarget__Q22cf13CfGameManagerFv(u32 value);
extern "C" UnkF0ACData* getItemSlotData__Q22cf13CfGameManagerFv(u32 first, u32 second);
extern "C" void resetItemSlotA__Q22cf13CfGameManagerFv(u32 first, u32 second);
extern "C" Unk87588TypedData* __dt__8008753C(Unk87588TypedData* object, s32 deleteFlag);
extern "C" Unk80EE4Data* isObjectFlagSet__Q22cf13CfGameManagerFv( u32 first, u32 second, u32 value);
extern "C" void isFieldDataReady__Q22cf13CfGameManagerFv(u32 first, u32 second);
extern "C" void clearFieldFlagsA__Q22cf13CfGameManagerFv();
extern "C" u32 getGlobalWord64188__Q22cf13CfGameManagerFv();
extern "C" u32 getGlobalWord64184__Q22cf13CfGameManagerFv();
extern "C" void setGlobalByte64298__Q22cf13CfGameManagerFv(u32 value);
extern "C" void func_8007CBEC__Q22cf13CfGameManagerFv();
extern "C" void setResourceField04__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value);
extern "C" void setResourceField08__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value);
extern "C" void setResourceField10__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value);
extern "C" void setResourceField0C__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value);
extern "C" void setResourceField14__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value);
extern "C" u16 getResourceField0E__Q22cf13CfGameManagerFv(Unk812Data* data);
extern "C" u16 getResourceWord10__Q22cf13CfGameManagerFv(const u8* data);
extern "C" u16 getResourceWord12__Q22cf13CfGameManagerFv(const u8* data);
extern "C" u16 getResourceWord14__Q22cf13CfGameManagerFv(const u8* data);
extern "C" u16 getResourceWord16__Q22cf13CfGameManagerFv(const u8* data);
extern "C" u16 getResourceField0C_2__Q22cf13CfGameManagerFv(Unk812Data* data);
extern "C" void setResourceField24__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value);
extern "C" void setResourceField00__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value);
extern "C" void setResourceField18__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value);
extern "C" void setResourceField20__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value);
extern "C" void setResourceField22__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value);
extern "C" void setResourceField1C__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value);
extern "C" void setResourceField1E__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value);
extern "C" void* getDataArray219C__Q22cf13CfGameManagerFv(u8* data);

namespace cf {

void CfGameManager::clearBdatTextEntries() {
    gmBdatTextEntries[0].text[0] = 0;
    gmBdatTextEntries[0].textLength = 0;
    gmBdatTextEntries[0].secondaryText[0] = 0;
    gmBdatTextEntries[0].secondaryTextLength = 0;
    gmBdatTextEntries[1].text[0] = 0;
    gmBdatTextEntries[1].textLength = 0;
    gmBdatTextEntries[1].secondaryText[0] = 0;
    gmBdatTextEntries[1].secondaryTextLength = 0;
    gmBdatNameEntry.text[0] = 0;
    gmBdatNameEntry.textLength = 0;
    gmBdatNameEntry.secondaryText[0] = 0;
    gmBdatNameEntry.secondaryTextLength = 0;
}
} // namespace cf

namespace cf {


void CfGameManager::resetGameFlags(int mode) {
    if (mode == 0) {
        gmGameFlags |= 8;
    }

    gmPauseFlags &= ~8;
    gmTimerCounter = 0;
    gmFloat68 = 0.0f;
    gmGameStateFlag5C = 0;
    gmTimeScale = 0.0f;
    gmTransitionIndex = -1;
    MenuSnd_StopSlot1_9424(1.0f);
}
} // namespace cf


extern "C" void enableGameFlag__Q22cf13CfGameManagerFv(u32 flags) {
    gmGameFlags |= flags;
}


extern "C" void func_8007C198__Q22cf13CfGameManagerFv(u32 mode, u32 first, u32 second,
                                                        float value, u8 enabled) {
    BdatTextEntry* base = &gmBdatTextEntries[mode];
    base->value = value;
    base->enabled = enabled;
    if (first == 0) {
        if (base->textLength != 0) {
            base->text[0] = 0;
            base->textLength = 0;
            base->secondaryText[0] = 0;
            base->secondaryTextLength = 0;
            gmGameFlags |= 8;
        }
        return;
    }
    BdatFilePointer* file = (BdatFilePointer*)getFP(lbl_eu_804FB824);
    const char* val_a = (const char*)getBdatStringColumnValue(file, lbl_eu_804FB824 + 8, first);
    const char* val_b = (const char*)getBdatStringColumnValue(file, lbl_eu_804FB824 + 8, second);
    if (mode == 0) {
        if (strcmp(base->text, val_a) != 0 || strcmp(base->secondaryText, val_b) != 0) {
            gmGameFlags |= 8;
        }
    }
    base->textLength = strlen(val_a);
    strcpy(base->text, val_a);
    if (val_b != 0) {
        base->secondaryTextLength = strlen(val_b);
        strcpy(base->secondaryText, val_b);
    } else {
        base->secondaryText[0] = 0;
        base->secondaryTextLength = 0;
    }
}


extern "C" BdatTextEntry* writeBdatTextEntry__Q22cf13CfGameManagerFv(BdatTextEntry* entry,
                                                                  const char* text) {
    entry->textLength = strlen(text);
    strcpy(entry->text, text);
    return entry;
}

extern "C" void queueBdatTextA__Q22cf13CfGameManagerFv(u32 first, u32 second, u8 enabled,
                                                        float value) {
    func_8007C198__Q22cf13CfGameManagerFv(0, first, second, value, enabled);
}

void cf::CfGameManager::queueBdatTextB(u32 first, u32 second, f32 value) {
    func_8007C198__Q22cf13CfGameManagerFv(1, first, second, value, 1);
}




void cf::CfGameManager::func_8007C374(u32 first, u32 second, f32 value, u8 enabled) {
    BdatTextEntry* base = &gmBdatNameEntry;
    base->value = value;
    base->enabled = enabled;
    if (first == 0) {
        if (base->textLength != 0) {
            base->text[0] = 0;
            base->textLength = 0;
            base->secondaryText[0] = 0;
            base->secondaryTextLength = 0;
            gmGameFlags |= 8;
        }
        return;
    }
    BdatFilePointer* file = (BdatFilePointer*)getFP(lbl_eu_804FB824);
    const char* val_a = (const char*)getBdatStringColumnValue(file, lbl_eu_804FB824 + 8, first);
    const char* val_b = (const char*)getBdatStringColumnValue(file, lbl_eu_804FB824 + 8, second);
    if (strcmp(base->text, val_a) != 0 || strcmp(base->secondaryText, val_b) != 0) {
        gmGameFlags |= 8;
    }
    base->textLength = strlen(val_a);
    strcpy(base->text, val_a);
    if (val_b != 0) {
        base->secondaryTextLength = strlen(val_b);
        strcpy(base->secondaryText, val_b);
    } else {
        base->secondaryText[0] = 0;
        base->secondaryTextLength = 0;
    }
}


void* cf::CfGameManager::getSelf() { return this; }


cf::CfGameManager::~CfGameManager() {
    gmFileObject(unk90);
    unk90 = nullptr;
    if (unkA8 != nullptr) {
        BattleWork_InitCtrlWork((CtrlWork*)unkA8);
    }
    if (unkA0 != 0) {
        unkA0->releaseHandle();
    }
    if (field_0xA4 != nullptr) {
        ArtsSelect_FreeSlots(field_0xA4);
    }
    if (unkB4 != nullptr) {
        CamEvtReleaseAllSlots(unkB4);
    }
    unkB0 = nullptr;
    gmScene = nullptr;
}

extern "C" void resetManagerState__Q22cf13CfGameManagerFv(
    cf::CfGameManager* manager) {
    gmGameFlags &= 0x10000;
    gmPauseFlags &= 0x200000;
    gmEventQueue.clear();
    manager->unk90 = nullptr;
    if (manager->unkA0 != 0) {
        manager->unkA0->releaseHandle();
    }
    if (manager->field_0xA4 != nullptr) {
        ArtsSelect_FreeSlots(manager->field_0xA4);
    }
    if (manager->unkA8 != nullptr) {
        BattleWork_InitCtrlWork((CtrlWork*)manager->unkA8);
    }
    if (gmSubManager60 != 0) {
        MenuSnd_StopAllSlots_8774((SoundSlot*)gmSubManager60);
    }
    manager->unkB0 = nullptr;
    manager->unkB4 = nullptr;
    manager->unk8C = 0;
    memset(manager->unk94, 0, sizeof(manager->unk94));
    UnkClass_80085334* object = manager->unkAC;
    *reinterpret_cast<ml::CVec3*>(&manager->field_0x18) = ml::CVec3::zero;
    CfResPcFileHost_clear(object);
    gmResetSubMgrs();
    Selector_GetInstance();
    __dt__800FDEF8();
    gmEnabledPadFlags |= 0xFFFFFFFF;
}


extern "C" cf::CfObjectMove** getPlayerSlotPtr__Q22cf13CfGameManagerFv(cf::CfObjectMove** slots,
                                                                              int index) {
    return &slots[index];
}




void cf::CfGameManager::func_8007C6C0() {}


// cf::CfGameManager::func_8007C6C0 - full init/reset of the singleton state:
// stores the scene pointer, wipes the flag words / Bdat text entries / pad
// slot, then allocates the per-player file streams, camera manager, map-
// effect manager and the remaining subsystems. Declared extern "C" because
// the retail signature carries a hidden r4 scene argument under an Fv name.
extern "C" void func_8007C6C0__Q22cf13CfGameManagerFv(cf::CfGameManager* self, void* scene) {
    gmScene = static_cast<CScn*>(scene);
    self->resetManagerState();

    // rlwinm-mask flag clears (retail: two separate rlwinms with the E24
    // oris interleaved; mixed =/&= forms keep the two ANDs distinct)
    gmPauseFlags = gmPauseFlags & ~0x200000;
    gmGameFlags |= 0x10000;
    gmPauseFlags &= ~0x8000;
    float zero = 0.0f;
    gmBaseTimeScale = zero;
    gmCurrentPad = nullptr;
    self->mMapName.clear();
    gmBdatNameText.text[0] = 0;
    gmBdatNameText.textLength = 0;
    gmEventQueue.clear();
    gmInitArg = 0;
    gmQueuedEventCount = 0;
    gmGlobalFlag50 = 0;
    gmEventCounterA = 0;
    gmTimerCounter = 0;
    gmTransitionCounter = 0;
    gmGlobalFlag46 = 0;
    gmFlagPairs48[0] = 0;
    gmFlagPairs48[1] = 0;
    gmFlagPairs4C[0] = 0;
    gmFlagPairs4C[1] = 0;
    self->unk80 = 0;
    gmCommandCounter = 0;
    gmGlobalFlag34 = 0;
    gmEventFlag35 = 0;
    gmTransitionIndex = -1;
    gmGameStateFlag5C = 0;
    gmTimeScale = zero;
    cf::CfBdat::loadBdatFileTable();

    for (s32 i = 0; i < 3; ++i) {
        u32 heap = CfRes_getAllocHandle();
        void* memory = allocate__Q23mtl10MemManagerFUlUl(0xE5C, heap);
        void* object = memory;
        if (memory != nullptr) {
            object = new (memory) CfTFile();
        }
        self->unk94[i] = static_cast<cf::CfObjectMove*>(object);
    }

    u32 heap = CfRes_getAllocHandle();
    void* memory = allocate__Q23mtl10MemManagerFUlUl(0x4E4, heap);
    void* object = memory;
    if (memory != nullptr) {
        object = __ct__80075298(memory);
    }
    self->unkB4 = static_cast<CfCamEventManager*>(object);

    heap = CfRes_getAllocHandle();
    memory = allocate__Q23mtl10MemManagerFUlUl(0x13C, heap);
    self->unkA0 = new (memory) cf::CfMapEffectManager;

    heap = CfRes_getAllocHandle();
    memory = allocate__Q23mtl10MemManagerFUlUl(0x180, heap);
    object = memory;
    if (memory != nullptr) {
        object = __ct__80186578(memory);
    }
    self->field_0xA4 = static_cast<u8*>(object);

    heap = CfRes_getAllocHandle();
    memory = allocate__Q23mtl10MemManagerFUlUl(0x2944, heap);
    object = memory;
    if (memory != nullptr) {
        object = __ct__801BF76C(memory);
    }
    gmSubManager64 = reinterpret_cast<u32>(object);

    heap = CfRes_getAllocHandle();
    memory = allocate__Q23mtl10MemManagerFUlUl(0x39C, heap);
    object = memory;
    if (memory != nullptr) {
        MenuSnd_ClearSlot_88584(memory);
    }
    gmSubManager60 = reinterpret_cast<u32>(object);

    heap = CfRes_getAllocHandle();
    memory = allocate__Q23mtl10MemManagerFUlUl(0x1C20, heap);
    object = memory;
    if (memory != nullptr) {
        BattleWork_InitStateWork(memory);
    }
    self->unkA8 = static_cast<UnkClass_8007E864*>(object);

    if (sEneColiProbe != nullptr) {
        reinterpret_cast<Unk65958Object*>(sEneColiProbe)->field_0x7C =
            CfRes_getAllocHandle();
    }
    func_80069EA8(CfT_IsTvPal());
    clearReloadGlobals();
    cfCam_seedFollowD();
}


void* cf::CfGameManager::func_8007C8C8() {
    void* ret = (void*)CfCmd_PumpRingBuf(this->unkAC, &gmCommandBufferState);
    if (gmSubManager60 != 0) {
        MenuSnd_RampMasterVol_889D0(gmSubManager60);
    }
    // updateBattleManager takes cf::CBattleManager* (decl on CBattleManager.hpp);
    // explicit cast - the singleton getter returns void* and MWCC rejects
    // the implicit void* conversion.
    updateBattleManager((cf::CBattleManager*)cf::CBattleManager::getInstance());
    if (gmGameFlags & 0x80) {
        updateHelpManager(cf::CHelpManager::sInstance);
    }
    CCharVoiceMan_Tick();
    if (gmScene != nullptr &&
        Scn_GetFrameDelta(gmScene) > 0.0f) {
        ++gCfTEventFrameCounter;
    }
    if (!(gmPauseFlags & 0x1000000)) {
        CfT_AdvanceFrameTimer();
    }
    if (cf::CfGameManager::getEffectFlagState() != 0) {
        ++gmFrameCounter;
        if (!(gmFrameCounter & 1)) {
            if (gmGameFlags & 0x1000) {
                ArtsSelect_SyncRows(this->field_0xA4);
            }
        } else if ((gmFrameCounter & 1) == 1 && (gmGameFlags & 0x1000)) {
            this->unkA0->forwardReload();
        }
        if ((gmGameFlags & 0x1000) && !(gmPauseFlags & 0x1000000)) {
            this->unkA0->updateSceneFx();
        }
        this->updateCameraState();
    }
    if ((gmGameFlags & 0xAFA40000) == 0 ||
        (gmPauseFlags & 0x1000000) == 0) {
        Selector_GetInstance();
        Selector_FrameUpdate();
        if (cf::CfGameManager::getEffectFlagState() != 0) {
            if (gmGameFlags & 0x1000) {
                refreshNpcRowFlags();
            }
            // Retail loads E24 once and tests bit 26 (rlwinm 6,6) OR'd
            // with bit 21 (rlwimi 21,21).
            u32 e24bits = gmGameFlags;
            if ((((e24bits & 0x04000000) | (e24bits & 0x400)) != 0) &&
                (gmPauseFlags & 0x1000000) == 0) {
                goto done;
            }
            gmInstanceInline();
            cf::CfGameManager* gmn = &gmInstance;
            if (gmn != nullptr) {
                if (!gmInitFlag) {
                    __ct__Q22cf13CfGameManagerFv(gmn);
                    __register_global_object(gmn, __dt__Q22cf13CfGameManagerFv,
                                             gmStaticRegistration);
                    gmInitFlag = 1;
                }
                if (isGameFlagMaskSet(0x1000)) {
                    cf::CfObjectMove* player = getPlayer(0);
                    if (player != nullptr) {
                        updateReloadP1(player->CfObject_getPosVector());
                    }
                }
            }
            CfT_PlayClockUpdate();
            if (isSceneLoading() == 0 &&
                cf::CfPadTask::isInputDisabled() == 0) {
                int sceneReady = gmScene == nullptr
                                     ? 1
                                     : Scn_IsDefaultScale(gmScene);
                if (sceneReady != 0 &&
                    (gmGameFlags & 0x400000) == 0 &&
                    (gmGameFlags & 0xAFA40000) == 0 &&
                    ((gmGameFlags & 0x04000000) |
                     (gmGameFlags & 0x400)) == 0 &&
                    (gmGameFlags & (0x40000 | 0x8000)) == 0 &&
                    (gmPauseFlags & 0x200) == 0 &&
                    BpsStateSingletonToInt() &&
                    (gmPauseFlags & 0x8000000) == 0 &&
                    (gmGameFlags & 0x80) != 0) {
                    cf::CfGameManager::flushEventQueue();
                }
            }
        }
    }
done:
    u32 v1 = CfT_FrameCountC();
    u32 v2 = CfT_FrameCountB();
    u32 v3 = CfT_FrameCountA();
    CTaskLOD::dispatchLODArgs((u16)v3, (u16)v2, (u16)v1);
    func_8007CBEC__Q22cf13CfGameManagerFv();
    return ret;
}


bool cf::CfGameManager::isGameFlagEnabled() {
    return (gmGameFlags & 0x80) != 0;
}


bool isGameFlagMaskSet(u32 mask) {
    return (gmGameFlags & mask) != 0;
}

extern "C" void func_8007CBEC__Q22cf13CfGameManagerFv() {
    if (cf::CfGameManager::isSceneLoading()) {
        return;
    }

    u32 resourceFlagsA = gmPauseFlags;
    u32 resourceFlagsB = gmPauseFlags;
    if ((resourceFlagsA & 0x02000000) == 0 &&
        (resourceFlagsB & 0x00040000) != 0) {
        return;
    }
    if ((resourceFlagsB & 0x00100000) != 0) {
        return;
    }
    if ((gmGameFlags & 0x02040000) == 0) {
        return;
    }

    int ready = 1;
    UnkClass_80113E1C* fade = getFadeMenu();
    if (fade != nullptr && isFadeActive(fade) != 0) {
        ready = 0;
    }

    CScn* scene = gmScene;
    int sceneReady = scene == nullptr ? 1 : Scn_IsDefaultScale(scene);
    if (sceneReady == 0) {
        ready = 0;
    }
    if (CTaskGame_hasLoadScreen() != 0) {
        ready = 0;
    }

    u32 flags = gmGameFlags;
    if ((flags & 0x00040000) != 0) {
        int resourceReady;
        if ((flags & 0x00008000) != 0) {
            resourceReady = CfScript_TestMask(0x20);
            if (resourceReady != 0) {
                resourceReady = probeReadyLists();
            }
        } else {
            resourceReady = probeReadyLists();
        }
        if (resourceReady == 0) {
            ready = 0;
        }
    }
    if ((flags & 0x00000040) != 0 && evtIsBusyBitSet() == 0) {
        ready = 0;
    }

    if (gmBaseTimeScale > 0.0f) {
        ready = 0;
        gmBaseTimeScale -= 1.0f;
        if (gmBaseTimeScale < 0.0f) {
            gmBaseTimeScale = 0.0f;
        }
    }
    if (ready == 0) {
        return;
    }

    u32 channel = gmActivePadChannel;
    CPad* pad = gmCurrentPad;
    if (channel == 0xFFFFFFFF) {
        if (pad == nullptr) {
            pad = &gmPadTable[0];
        }
    } else if (pad == nullptr) {
        pad = &gmPadTable[channel & 7];
    }
    if (pad == nullptr) {
        return;
    }
    if ((pad->mPressedButtonFlags & 0x200) == 0) {
        return;
    }
    if (code80135FDC_getByte_64059() != 0) {
        return;
    }
    CUICfManager_queuePauseMenu();
    gmBaseTimeScale = 30.0f;
}

extern "C" void updateCameraState__Q22cf13CfGameManagerFv(
    cf::CfGameManager* manager) {
    if ((gmGameFlags & 0x1000) == 0) {
        return;
    }
    if (!isPlayerReadyForEvent__Q22cf13CfGameManagerFv(0, false)) {
        return;
    }
    if (cf::CfGameManager::isSceneLoading() &&
        CMainMenu::isAnyMenuOpen()) {
        gmCommandCounter = 15;
        return;
    }
    if (gmCommandCounter > 0) {
        --gmCommandCounter;
    } else {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        PlayerStateCDA8* state =
            reinterpret_cast<PlayerCDA8View*>(player)->state_0xC4;
        if (state != nullptr) {
            if ((gmGameFlags & 0x40000) != 0 || CamEvtGetFl46()) {
                SceneStateCDA8* sceneState =
                    reinterpret_cast<SceneCDA8View*>(gmScene)
                        ->state_0x7C;
                if (sceneState != nullptr) {
                    gmGlobalFlag34 = (sceneState->flags_0x0 >> 2) & 1;
                    goto stateUpdated;
                }
            }
            gmGlobalFlag34 = (state->flags_0x4EC >> 23) & 1;
stateUpdated:
            ;
        }
    }
    BattleWork_TickDriver(manager->unkA8);
}

extern "C" void updatePresentationTick__Q22cf13CfGameManagerFv() {
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    if (manager != nullptr) {
        if (!gmInitFlag) {
            __ct__Q22cf13CfGameManagerFv(manager);
            __register_global_object(manager, __dt__Q22cf13CfGameManagerFv,
                                     gmStaticRegistration);
            gmInitFlag = 1;
        }
        if (isGameFlagMaskSet(0x1000)) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != nullptr) {
                updateReloadP1(player->CfObject_getPosVector());
            }
        }
    }
}

// cf::CfGameManager::func_8007CF64 - per-frame text-display tick: when the
// counted player side changes, releases (mid fade) or restarts the sound of the
// pending text area of the active entry - gmBdatNameEntry while the 0x40 game
// flag is up, else gmBdatTextEntries[0] - and finally clears the 0x8 flag.
void cf::CfGameManager::func_8007CF64() {
    if ((gmGameFlags & 0x4) != 0 || cf::CfGameManager::isSceneLoading()) {
        return;
    }
    if ((gmGameFlags & 0x80) == 0) {
        return;
    }

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr || player->CfObject_isMoveActiveNow() == 0) {
        return;
    }
    if ((gEventWindowFlags & 1) != 0) {
        gmFloat68 = 0.0f;
        return;
    }
    if ((gmPauseFlags & 0x800000) != 0) {
        return;
    }

    // side indicator: (E24 bit 3) forced on when the counted players change
    // to/from 4; the direction byte is sign-compressed through the
    // 2 | ~(X-1) arithmetic (retail bit-twiddle, kept verbatim).
    s32 flag3 = (gmGameFlags >> 3) & 1;
    u32 count = CfT_DispatchFrameCounts();
    s32 t = count - 1;
    u32 z = (2 | ~t) - ((u32)(2 - t) >> 1);
    s32 direction = z >> 31;
    s32 updated = 0;

    if ((u32)direction != (u32)gmLastDirection || flag3 != 0) {
        float value = gmFloat68 - CfT_PlayRateGet();
        gmFloat68 = value;
        if (value <= 0.0f) {
            gmFloat68 = 0.0f;
            gmLastDirection = static_cast<u8>(direction);
            float fade = getReloadDelay();
            if ((gmGameFlags & 0x40) != 0) {
                BdatTextEntry* entry = &gmBdatNameEntry;
                if (entry->textLength != 0) {
                    updated = 1;
                    if (gmTransitionCounter > 0) {
                        if (direction != 0) {
                            MenuSnd_StopSlot0Store_9390(entry->text);
                        } else {
                            MenuSnd_StopSlot0Store_9390(entry->secondaryText);
                        }
                    } else if (direction != 0) {
                        MenuSnd_RestartBGM_88D34(entry->text, entry->enabled,
                                                 entry->value, fade);
                    } else {
                        MenuSnd_RestartBGM_88D34(entry->secondaryText,
                                                 entry->enabled, entry->value,
                                                 fade);
                    }
                    gmFloat68 = 60.0f;
                }
            } else {
                BdatTextEntry* entry = &gmBdatTextEntries[0];
                if (entry->textLength != 0) {
                    updated = 1;
                    if (gmTransitionCounter > 0) {
                        if (direction != 0) {
                            MenuSnd_StopSlot0Store_9390(entry->text);
                        } else {
                            MenuSnd_StopSlot0Store_9390(entry->secondaryText);
                        }
                    } else if (direction != 0) {
                        MenuSnd_RestartBGM_88D34(entry->text, entry->enabled,
                                                 entry->value, fade);
                    } else {
                        MenuSnd_RestartBGM_88D34(entry->secondaryText,
                                                 entry->enabled, entry->value,
                                                 fade);
                    }
                    gmFloat68 = 60.0f;
                }
            }
        }
    }
    if (updated != 0) {
        gmGameFlags &= ~8;
    }
}


extern "C" void disableGameFlag__Q22cf13CfGameManagerFv(u32 flags) {
    gmGameFlags &= ~flags;
}

BattleBgmRank gmBattleBgmRankTable[] = {
    {"b01", 0}, {"b02", 0}, {"b03", 0}, {"b04", 0}, {"b05", 0}, {"b06", 1},
    {"b07", 2}, {"b08", 0}, {"b08", 0}, {"b09", 0}, {"b10", 0}, {"b11", 0},
    {"b12", 0}, {"b13", 0}, {"b14", 0}, {"b15", 2}, {"b16", 0}, {"b17", 0},
    {"b18", 0}, {"b19", 0}, {"b20", 0},
};

// cf::CfGameManager::func_8007D1A0 - per-frame battle BGM selection: picks
// the battle theme for the strongest enemy class in the fight (unique
// monsters get their "e" event themes), falls back to the per-area field
// battle theme, and switches tracks unless a higher-ranked one is playing.
// After the fight it holds the battle theme for 45 frames, then restores
// the field BGM.
void cf::CfGameManager::func_8007D1A0() {
    if ((gmGameFlags & 0x4) != 0) {
        return;
    }
    if ((gmGameFlags & 0xAFA40000) != 0) {
        return;
    }
    if ((gmGameFlags & 0x80) == 0) {
        return;
    }
    bool held = gmInstanceInline()->unk80 != 0;
    int menuOpen = CMainMenu::isAnyMenuOpen();
    int mapSelect = MapSelectSCIsCreated();
    int itemEx = ItemEx_HasInstance();
    bool busy = (held || menuOpen || mapSelect) || itemEx;
    if (isSceneLoading() && !busy) {
        return;
    }

    cf::CBattleManager* battle = cf::CBattleManager::getInstance();
    if (battle == nullptr) {
        return;
    }
    if ((gEventWindowFlags & 1) != 0) {
        return;
    }

    s32 actorCount = battle->mActorList1.size();
    s32 enemyCount = battle->mActorList3.size();
    if (enemyCount > 0) {
        gmGameStateFlag5C = 0;
        s32 bgm = 1;
        cf::CfObjectActor* lead = (cf::CfObjectActor*)CBattleMan_NextListItem(battle);
        if (lead != nullptr && (lead->unk64 & 4) != 0) {
            bgm = 0;
        }
        if (gmTransitionIndex == -1) {
            gmTransitionIndex = bgm;
        }

        s32 hasEnemy = 1;
        if (CBattleMan_FindActorByKind(battle, 2) == 0 &&
            CBattleMan_FindActorByKind(battle, 3) == 0) {
            hasEnemy = 0;
        }
        s32 kind4 = CBattleMan_FindActorByKind(battle, 4);
        s32 kind5 = CBattleMan_FindActorByKind(battle, 5);
        s32 kind6 = CBattleMan_FindActorByKind(battle, 6);
        s32 kind9 = CBattleMan_FindActorByKind(battle, 9);
        s32 kind10 = CBattleMan_FindActorByKind(battle, 10);
        s32 kind11 = CBattleMan_FindActorByKind(battle, 11);
        s32 kind12 = CBattleMan_FindActorByKind(battle, 12);
        s32 kind13 = CBattleMan_FindActorByKind(battle, 13);

        u16 map = gmGlobalFlag42;
        s32 area = 0;
        if (map <= 14 || map == 21) {
            area = 0;
        } else if (map <= 20 || map == 23) {
            area = 1;
        } else if (map == 22) {
            area = 2;
        }

        s32 unique = 0;
        s32 checkParty = 1;
        if (kind9 != 0) {
            bgm = 15;
            checkParty = 0;
        } else if (kind10 != 0) {
            bgm = 1;
            checkParty = 1;
        } else if (kind11 != 0) {
            bgm = 20;
            checkParty = 1;
            unique = 1;
        } else if (kind12 != 0) {
            bgm = 34;
            checkParty = 1;
            unique = 1;
        } else if (kind13 != 0) {
            bgm = 2;
            checkParty = 1;
        } else if (kind6 != 0) {
            bgm = 7;
            checkParty = 0;
        } else if (kind5 != 0) {
            bgm = 6;
            checkParty = 0;
        } else if (kind4 != 0) {
            bgm = 5;
        } else if (hasEnemy != 0) {
            bgm = 2;
        } else if (gmTransitionIndex != 0) {
            bgm = gmFieldBattleBgmTableA[area];
        } else {
            bgm = gmFieldBattleBgmTableB[area];
        }

        if (checkParty != 0) {
            for (s32 i = 0; i < 3; i++) {
                void* member = MapFx_ResolveOwner(getPlayer(i));
                if (member != nullptr &&
                    ((cf::CActorParam*)member)->CActorParam_getStatusCount() == 0) {
                    bgm = 8;
                    unique = 0;
                }
            }
            if ((gmPauseFlags & 0x8) != 0) {
                bgm = 9;
                unique = 0;
            }
        }

        ml::FixStr<32> name(true);
        if (unique != 0) {
            name.format("e%02d_loop", bgm);
        } else {
            name.format("b%02d_loop", bgm);
        }

        const char* wanted = name.c_str();
        const char* playing = MenuSnd_GetNameBufB_9C34();
        s32 wantedRank = 0;
        for (u32 i = 0; i < 21; i++) {
            if (strncmp(gmBattleBgmRankTable[i].name, wanted, 3) == 0) {
                wantedRank = gmBattleBgmRankTable[i].rank;
                break;
            }
        }
        s32 play = 0;
        if (MenuSnd_IsSlotFree_9BF4(1) == 0) {
            s32 playingRank = 0;
            if (playing != nullptr) {
                for (u32 i = 0; i < 21; i++) {
                    if (strncmp(gmBattleBgmRankTable[i].name, playing, 3) == 0) {
                        playingRank = gmBattleBgmRankTable[i].rank;
                        break;
                    }
                }
            }
            if (wantedRank >= playingRank && strcmp(playing, wanted) != 0) {
                play = 1;
            }
        } else {
            play = 1;
        }
        if (play != 0) {
            MenuSnd_SetBGM_89034(wanted, 1, 0.0f, 1.0f);
        }
    } else if (enemyCount == 0 && gmTransitionCounter != 0) {
        gmGameStateFlag5C = 1;
        gmFloat68 = 45.0f;
        gmTransitionIndex = -1;
        gEventSequenceFlags |= 0x20;
        gmPauseFlags &= ~0x8;
    }

    if (gmGameStateFlag5C) {
        if (isSceneLoading && busy) {
            gmFloat68 -= 1.0f;
        } else {
            gmFloat68 -= CfT_PlayRateGet();
        }
        if (gmFloat68 <= 0.0) {
            gmFloat68 = 0.0f;
            MenuSnd_RestartBGM_88D34(nullptr, 1, 2.5f, 1.0f);
            gmGameStateFlag5C = 0;
        }
    }
    gmTimerCounter = actorCount;
    gmTransitionCounter = enemyCount;
}


extern "C" void clearTempTextBuffer__Q22cf13CfGameManagerFv(Unk87588Data* data) {
    data->field_0x0 = 0;
    data->field_0x20 = 0;
}


extern "C" void prepareTextBuffer__Q22cf13CfGameManagerFv() {
    MenuSnd_RestartBGM_88D34((const char*)0, 1, 2.5f, 1.0f);
    if (gmTransitionCounter != 0) {
        u32 flagsEE0 = gEventSequenceFlags;
        s16 resetValue = -1;
        u32 flagsE28 = gmPauseFlags;
        flagsEE0 &= ~0x20;
        gmTransitionIndex = resetValue;
        flagsE28 &= ~8;
        gEventSequenceFlags = flagsEE0;
        gmPauseFlags = flagsE28;
    }
    gmTimerCounter = 0;
    gmTransitionCounter = 0;
    gmFloat68 = 0.0f;
}


bool cf::CfObjectMap::isObjectMapReady() {
    return field_0x8E >= 2;
}


void cf::CfGameManager::notifyObjectMapChange() {
    if (gmGameFlags & 0x1000) {
        ArtsSelect_SyncRows(field_0xA4);
    }
}

void cf::CfGameManager::func_8007D84C() {
    extern u16 gmEventCounterA;
    func_801AAD08();
    gSoundSystemInitFlag = 0;
    ArtsSelect_Clear(ArtsSelect_GetContainer());
    CfSoundMan_StopAllModes(1);
    CfSoundMan_ClearFxEffect(0, 0);
    CfSoundMan_ClearFxEffect(1, 0);
    UIBattleRemoveAll(0);
    CUICfManager_setFlagState(0);
    if ((gEventSequenceFlags & 0x40) != 0) {
        gEventSequenceFlags &= ~0x40;
    }
    memset(unk94, 0, sizeof(unk94));
    unk90 = nullptr;
    float zeroF = 0.0f;
    gmGlobalFlag50 = 0;
    field_0x86 = 0;
    gmEventCounterA = 0;
    gmTimerCounter = 0;
    gmTransitionCounter = 0;
    *reinterpret_cast<u32*>(reinterpret_cast<u8*>(this) + 0x80) = 0;
    gmGlobalFlag34 = 0;
    gmEventFlag35 = 0;
    gmFloat68 = zeroF;
    gmCommandCounter = 0;
    gmBaseTimeScale = zeroF;
    if (unkA8 != nullptr) {
        BattleWork_InitCtrlWork((CtrlWork*)unkA8);
    }
    if (unkA0 != 0) {
        unkA0->releaseHandle();
    }
    if (field_0xA4 != nullptr) {
        ArtsSelect_FreeSlots(field_0xA4);
    }
    CfCamEventManager* camManager = unkB4;
    {
        ml::CVec3* zeroVec = &zero__Q22ml5CVec3;
        *reinterpret_cast<u32*>(reinterpret_cast<u8*>(this) + 0x18) = zeroVec->x;
        *reinterpret_cast<u32*>(reinterpret_cast<u8*>(this) + 0x1C) = zeroVec->y;
        *reinterpret_cast<u32*>(reinterpret_cast<u8*>(this) + 0x20) = zeroVec->z;
    }
    if (camManager != nullptr) {
        CamEvtReleaseAllSlots(camManager);
    }
    unkB0 = nullptr;
    CfResPcFileHost_clear(unkAC);
    gmResetSubMgrs();
    gmCallInit1954();
    void* resetObject = lbl_eu_8065FC18;
    if (resetObject != 0) {
        EffSys_Init4F9C(resetObject);
    }
    CfRes_getInstPtr170();
    CfRes_updateEntry(0, 0, 0, 0);
    Selector_GetInstance();
    __dt__800FDEF8();
    cf::CBattleManager::getInstance()->resetBattleState();
    CfScript_ClearReq0();
    CfScript_ClearReq1();
    CfScript_ClearReq2();
    gmGameFlags = gmGameFlags & 0x505B0208;
    gmPauseFlags = gmPauseFlags & 0xFBFFF430;
    NpcMove_ClearRowBmp();
    cf::CfMapEffectManager::setGlobalFloat(lbl_eu_80667700);
}

void* cf::CfGameManager::getResetDataPtr() { return lbl_eu_8065FC18; }

extern "C" bool loadBdatTableCache__Q22cf13CfGameManagerFv(cf::CfGameManager* manager,
                                                       u32 first, u32 second) {
    gmFileObject(manager->unk90);
    manager->unk90 = nullptr;
    manager->unk90 = gmSpawnAfterAA2(first, second);
    return manager->unk90 != nullptr;
}

void cf::CfObject::CfObject_createMoveTarget(int) {}

namespace cf {

CfGameManager* CfGameManager::getInstance() {
    if (!gmInitFlag) {
        // Call mangled ctor directly: placement new inserts a null check retail lacks.
        __ct__Q22cf13CfGameManagerFv(&gmInstance);
        __register_global_object(&gmInstance, __dt__Q22cf13CfGameManagerFv, gmStaticRegistration);
        gmInitFlag = 1;
    }
    return &gmInstance;
}
} // namespace cf


// UnkClass_8007DAE0::init - boot-time construction of the CfGameManager
// singleton and its process/subsystem graph. The lazy-ctor blocks are manual
// expansions of getInstance() (retail inlines all occurrences).
cf::CfGameManager* UnkClass_8007DAE0::init(CScnNw4r* scene, CView* view,
                                           u16 arg) {
    gmInstanceInline();
    gmScene = reinterpret_cast<CScn*>(scene);
    cf::CfGameManager* mgr = &gmInstance;
    gmCurrentView = view;
    __ct__8009D604();
    __dt__801570F0();
    gmCommandBufferState = 0;
    if (mgr->unkAC == nullptr) {
        void* memory = allocate__Q23mtl10MemManagerFUlUl(0x40C, CfRes_getAllocHandle());
        void* object = memory;
        if (memory != nullptr) {
            object = __ct__Q22cf17UnkClass_8018EF3CFv(memory);
        }
        mgr->unkAC = static_cast<UnkClass_80085334*>(object);
        static_cast<UnkClass_8018EF3CObj*>(object)->field_0x408 = mgr;
    } else {
        CfResPcFileHost_clear(mgr->unkAC);
    }
    gmInstanceInline();
    if (!(gmGameFlags & 0x10000)) {
        // First-boot path: tear down the battle manager, build the help manager
        // and the layered CProcess graph, then run the full subsystem reset.
        cf::CBattleManager::getBattleStateA();
    __ct__Q22cf12CHelpManagerFv(nullptr);
    CCharVoiceMan_CreateSingleton();
    CProcess* rtRoot = CTaskManager::GetRootProcRealTime();
    gmPadTask = create__Q22cf9CfPadTaskFP8CProcess(rtRoot, scene);
    CProcess* gameRoot = CTaskManager::GetRootProcGame();
    gmResManager = __ct__Q22cf5CfResFv(gameRoot, scene);
    gameRoot = CTaskManager::GetRootProcGame();
    gmTaskMain = cf::CfTaskMain::create(gameRoot, reinterpret_cast<CScn*>(scene));
    KyoshinHeap_Init();
    NpcMove_ClearRowBmp();
    gmCallInit1120();
    CfScript_InitMgr();
    func_8007C6C0__Q22cf13CfGameManagerFv(mgr, scene);
    CmText_InitCallbackTable();
    CmText_RegisterCallback(&cf::CfGameManager::tickGameManager, 0);
    gmInitArg = arg;
    // Bare Fv-name call: retail leaves r3 untouched here.
    cf::CfGameManager::func_8007DCB8();
    CtrlObjectParam_MoveValueToHead(CtrlObjectParam_GetSlotTableBase(), gmInitArg);
    s32 fallback = -1;
    syncBdatDataCache__Q22cf13CfGameManagerFv(gmInitArg, &fallback, 4);
    CfRes_tryRefreshSlot220(0x70100000, 4);
        CfRes_tryRefreshByBits(0x90100000, 5);
        CfScript_InitPath(1);
    }
    return mgr;
}


unsigned int packResourceId(unsigned int first, unsigned int second) {
    return (first << 27) | (second << 20);
}

void cf::CfGameManager::func_8007DCB8() {
    if (!gmBdatTableReady) {
        gmBdatTablePtr = ::cf::CfBdat::spBtlPcListFileData;
        gmBdatTableReady = 1;
    }
    void* table = gmBdatTablePtr;
    char* base = lbl_eu_804FB824;
    for (s32 dataId = 1; dataId <= 13; ++dataId) {
        UnkClass_8009EC9C* data = static_cast<UnkClass_8009EC9C*>(CtrlObjectParam_GetCharEntry(static_cast<u16>(dataId)));
        reinterpret_cast<u16*>(data->field_0x0)[0] = static_cast<u16>(dataId);
        for (s32 col = 0; col <= 5; ++col) {
            u16 value = 0;
            if (col == 0) {
                value = static_cast<u16>(getBdatStringColumnValue(table, base + 0x28, dataId));
            } else if (col == 1) {
                value = static_cast<u16>(getBdatStringColumnValue(table, base + 0x31, dataId));
            } else if (col == 2) {
                value = static_cast<u16>(getBdatStringColumnValue(table, base + 0x3A, dataId));
            } else if (col == 3) {
                value = static_cast<u16>(getBdatStringColumnValue(table, base + 0x42, dataId));
            } else if (col == 4) {
                value = static_cast<u16>(getBdatStringColumnValue(table, base + 0x4C, dataId));
            } else if (col == 5) {
                value = static_cast<u16>(getBdatStringColumnValue(table, base + 0x55, dataId));
            }
            s16 result;
            s16 extra;
            s32 active = 0;
            if (value != 0 && gmInitArg != 0 && dataId <= 7) {
                CItem_findOrCreateRec(value, &result, 1, &extra);
                CtrlObjectParam_WriteU16RowEntry((cf::CtrlObjectParamU16RowTable*)data, col, value);
                CtrlObjectParam_WriteEquipSlotValue(data, col, reinterpret_cast<void*>(static_cast<s32>(result)));
                active = 1;
            }
            if (active == 0) {
                CtrlObjectParam_WriteEquipSlotValue(data, col, reinterpret_cast<void*>(-1));
                CtrlObjectParam_WriteU16RowEntry((cf::CtrlObjectParamU16RowTable*)data, col, value);
            }
        }
        CtrlObjectParam_RefreshCharEntry(data, 0);
    }
}

u32 cf::CfGameManager::getBdatEntryColumn(u32 index, u32 value) {
    return func_8009E120((UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(static_cast<u16>(index)), value);
}


// Retail-named definitions for the four unity-helpers wrappers above (whose
// bodies compile under wrap names so -inline auto cannot pull them into
// other unity-helper callers). Bodies match the wrappers exactly.
extern "C" bool syncBdatDataCache__Q22cf13CfGameManagerFv(s32 value, s32* current,
                                                        u32 size) {
    bool changed = false;
    if (value > 0) {
        UnkClass_8009EC9C* data = (UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(static_cast<u16>(value));
        s32 destination = CfRes_acquireSlot(value, 0, 0);
        if (destination >= 0 && destination != *current) {
            func_8009E120((UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(static_cast<u16>(value)), 0);
            CfRes_tryResolveByBits(destination,
                          func_8009E120((UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(static_cast<u16>(value)), 0),
                          size);
            CfRes_tryResolveByBits(destination,
                          func_8009E120((UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(static_cast<u16>(value)), 1),
                          size);
            CfRes_tryResolveByBits(destination,
                          func_8009E120((UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(static_cast<u16>(value)), 2),
                          size);
            CfRes_tryResolveByBits(destination,
                          func_8009E120((UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(static_cast<u16>(value)), 3),
                          size);
            CfRes_tryResolveByBits(destination,
                          func_8009E120((UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(static_cast<u16>(value)), 4),
                          size);
            CfRes_tryResolveByBits(destination,
                          resolveWpnTok__Q22cf6CfBdatFUl(data->textId_0x18), size);
            *current = destination;
            changed = true;
        } else if (destination >= 0 && destination == *current) {
            cfResNopValueSink(0);
        }
    }
    return changed;
}


u16 cf::CfGameManager::getField18Value() {
    return field_0x18;
}

u32 cf::CfGameManager::syncFieldData(u32 value, bool searchEntries) {
    if (searchEntries) {
        UnkClass_8009ECB0* data = (UnkClass_8009ECB0*)CtrlObjectParam_GetSlotTableBase();
        s32* entry = &data->entries_0x4[0];
        for (u32 i = 0; i < 7; ++i, ++entry) {
            if (*entry == static_cast<s32>(value)) {
                s32 fallback = -1;
                return syncBdatDataCache__Q22cf13CfGameManagerFv(
                    value, &fallback, sizeof(fallback));
            }
        }
    } else {
        s32 fallback = -1;
        return syncBdatDataCache__Q22cf13CfGameManagerFv(value, &fallback,
                                                     sizeof(fallback));
    }
    return 0;
}


cf::CfObject** cf::CfGameManager::getField04Ptr() {
    return &field_0x4;
}


extern "C" void recoverFieldState__Q22cf13CfGameManagerFv(bool alternate) {
    UnkClass_8009ECB0* data = (UnkClass_8009ECB0*)CtrlObjectParam_GetSlotTableBase();
    s32* entry = &data->entries_0x4[0];
    s32 start = 0;
    u32 size = 4;
    if (alternate || (gmGameFlags & 0x400000) != 0) {
        start = 3;
        size = 6;
    }
    gmPauseFlags &= ~0x8000;
    s32 fallback = -1;
    u32 count = cf::CfGameManager::getQueuedFileEventCount();
    entry += start;
    for (s32 i = start; i < 7; ++entry, ++i) {
        s32 value = *entry;
        if (0 >= value) {
            continue;
        }
        if (13 < value) {
            continue;
        }
        if (value == 3 && count >= 42) {
            continue;
        }
        if (value == 8 && count < 42) {
            continue;
        }
        syncBdatDataCache__Q22cf13CfGameManagerFv(value, &fallback, size);
    }
}


bool cf::CfGameManager::isManagerInitialized() {
    gmInstanceInline();
    return (gmGameFlags & 0x10000) != 0;
}

// cf::CfGameManager::teardownGameManager - full teardown of the CfGameManager
// singleton: mirrors the destructor's subsystem detach/delete sequence, then
// resets the global state and removes the layered CProcess hooks. The
// vtable+0x08 dispatch with delete flag 1 is MWCC's delete-on-cast-dtor
// shape (the if + delete-expansion null guards produce the paired beq; see
// CfGameManager.hpp CfDtor08).
void cf::CfGameManager::teardownGameManager() {
    gmPauseFlags |= 0x200000;
    UIBattleRemoveAll(0);
    CUICfManager_setFlagState(0);
    CCharVoiceMan_DestroySingleton();
    cf::CBattleManager::getBattleStateB();
    destroyHelpManager();
    CItemBlock_free();
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    gmFileObject(manager->unk90);
    manager->unk90 = nullptr;
    if (manager->unkA8 != nullptr) {
        BattleWork_InitCtrlWork((CtrlWork*)manager->unkA8);
    }
    if (manager->unkA0 != 0) {
        manager->unkA0->releaseHandle();
    }
    if (manager->field_0xA4 != nullptr) {
        ArtsSelect_FreeSlots(manager->field_0xA4);
    }
    if (manager->unkB4 != nullptr) {
        CamEvtReleaseAllSlots(manager->unkB4);
    }
    manager->unkB0 = nullptr;
    if (manager->unkA8 != nullptr) {
        __dt__801A9F78(manager->unkA8, 1);
        manager->unkA8 = nullptr;
    }
    if (manager->unkA0 != 0) {
        delete manager->unkA0;
        manager->unkA0 = 0;
    }
    if (manager->field_0xA4 != nullptr) {
        __dt__801865C4(manager->field_0xA4, 1);
        manager->field_0xA4 = nullptr;
    }
    if (manager->unkB4 != nullptr) {
        __dt__8007540C(manager->unkB4, 1);
        manager->unkB4 = nullptr;
    }
    gmTeardown();
    if (gmSubManager60 != 0) {
        __dt__801886EC(reinterpret_cast<void*>(gmSubManager60), 1);
        gmSubManager60 = 0;
    }
    if (gmSubManager64 != 0) {
        __dt__801BF874(reinterpret_cast<void*>(gmSubManager64), 1);
        gmSubManager64 = 0;
    }
    gmScene = nullptr;
    gmGameFlags &= ~0x30000;
    CfScript_ResetMgr();
    Selector_GetInstance();
    __dt__800FDEF8();
    resetManagerState__Q22cf13CfGameManagerFv(manager);
    CtrlRemote_InitSharedBufVoid();
    // Player-file slots at the top of the manager (offset 0x00): cancel the
    // in-flight file read, then release the object through its vtable+0x08
    // destructor and null the slot (retail's reload + paired null tests come
    // from the library call potentially clearing the slot).
    CfGameManagerSlotArray* slots = reinterpret_cast<CfGameManagerSlotArray*>(manager);
    for (u32 i = 0; i < 3; ++i) {
        if (slots->slots[i] != nullptr) {
            CfTFile_CancelResetFull((CfTFile*)slots->slots[i]);
            if (slots->slots[i] != nullptr) {
                delete reinterpret_cast<CfDtor08*>(slots->slots[i]);
                slots->slots[i] = nullptr;
            }
        }
    }
    if (manager->unkAC != nullptr) {
        __dt__Q22cf17UnkClass_8018EF3CFv(manager->unkAC, 1);
        manager->unkAC = nullptr;
    }
    gmCommandBufferState = 0;
    stopSoundMan__Fv();
    CfRes_callFunc_67E78();
    CfRes_callFunc_67FE0();
    KyoshinHeap_Shutdown();
    if (gmTaskMain != nullptr) {
        gmTaskMain->Remove();
        gmTaskMain = nullptr;
    }
    if (gmResManager != nullptr) {
        gmResManager->Remove();
        gmResManager = nullptr;
    }
    CBdat::getEntry(1);
    if (gmPadTask != nullptr) {
        gmPadTask->Remove();
        gmPadTask = nullptr;
    }
}


extern "C" void clearGameFlagMask__Q22cf13CfGameManagerFv(u32 mask) {
    gmGameFlags &= ~mask;
}


void cf::CfGameManager::fadeOutGameEffects() {
    setMasterVolume(0.65f, 1.0f);
    MenuSnd_SetMasterAndPush_9510(0.7f);
    MenuSnd_SetSeVolPush_95F4(1.0f);
}

// Field (re)entry: clear script requests and per-field state, name the field
// script ("<name>_<index>" or "<map><sub>f"), then either restore a saved
// battle presentation or sync the clock and respawn the party.
void cf::CfGameManager::func_8007E514(int mapId, int mapSub, const char* name, int nameIndex,
                                      int restore) {
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    CfScript_ClearReq0();
    CfScript_ClearReq1();
    CfScript_ClearReq2();
    gmEnabledPadFlags |= 0xFFFFFFFF;
    gmFloat68 = 0.0f;
    gmBdatTextEntries[0].text[0] = 0;
    gmBdatTextEntries[0].textLength = 0;
    gmBdatTextEntries[0].secondaryText[0] = 0;
    gmBdatTextEntries[0].secondaryTextLength = 0;
    gmBdatTextEntries[1].text[0] = 0;
    gmBdatTextEntries[1].textLength = 0;
    gmBdatTextEntries[1].secondaryText[0] = 0;
    gmBdatTextEntries[1].secondaryTextLength = 0;
    gmBdatNameEntry.text[0] = 0;
    gmBdatNameEntry.textLength = 0;
    gmBdatNameEntry.secondaryText[0] = 0;
    gmBdatNameEntry.secondaryTextLength = 0;
    gmQueuedEventCount = 0;
    CfRes_callFunc_67E78();
    CfRes_callFunc_67FE0();
    gmGlobalFlag42 = mapId;
    gmGlobalFlag44 = mapSub;
    gmGameFlags &= ~0x1800;
    gmPauseFlags &= ~0x100000;
    BattleWork_InitCtrlWork((CtrlWork*)manager->unkA8);
    manager->unkA0->releaseHandle();
    ArtsSelect_FreeSlots(manager->field_0xA4);
    manager->field_0x86 = 0;
    gmFieldCountdown = 0.0f;
    CfGameManagerSlotArray* slots = reinterpret_cast<CfGameManagerSlotArray*>(manager);
    for (u32 i = 0; i < 3; ++i) {
        if (slots->slots[i] != nullptr) {
            CfTFile_CancelResetFull((CfTFile*)slots->slots[i]);
        }
    }
    if (name != nullptr) {
        manager->mScriptName.format("%s_%02d", name, nameIndex);
    } else {
        manager->mScriptName.format("%02d%02df", mapId, mapSub);
    }
    CtrlRemote_InitSharedBufVoid();
    ArtsSelect_Clear(ArtsSelect_GetContainer());
    CCharVoiceMan_ClearFieldFlag();
    if (gmDeferredFileEventId >= 0) {
        clearQueuedEvents(gmDeferredFileEventId, false);
        gmDeferredFileEventId = -1;
    }
    bool reentered = (gmGameFlags & 0x20000) != 0;
    if (reentered) {
        gmGameFlags &= ~0xFFFF;
        manager->func_8007D84C();
        gmInstanceInline();
        if (gmInstance.unkAC != nullptr) {
            CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 6, 2, 0, 0, 0);
        }
    }
    gmGameFlags |= 0x20000;
    fadeOutGameEffects();
    if (restore) {
        resetBattlePresentation();
        return;
    }
    if (!reentered && mapId != 0 && mapSub != 0) {
        CTutorial::Tutorial_ResetSharedFlags(true);
    }
    manager->syncGameTime(mapId, mapSub);
    CfCmd_PumpRingBuf(manager->unkAC, &gmCommandBufferState);
    ml::CVec3 pos(0.0f, 1.5f, 1.0f);
    spawnPartyActor(&pos, 0.0f);
    gmInstanceInline();
    if (gmInstance.unkAC != nullptr) {
        CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 0xF, 0, 0, 0, 0);
    }
    resetHelpManager(cf::CHelpManager::sInstance);
}

extern "C" void loadPlayerResources__Q22cf13CfGameManagerFv(u32 first, u32 second) {
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    loadMapBdatFileDataPointers__Q22cf6CfBdatFii(first, second);
    isFieldDataReady__Q22cf13CfGameManagerFv(first, second);
    if (manager->unkA8 != nullptr) {
        BattleWork_FillStateWork(manager->unkA8);
    }
}

bool cf::CfGameManager::initParticleSystem(u32 value) {
    s32 firstOut;
    s32 secondOut;
    UnkClass_8009ECB0* object = (UnkClass_8009ECB0*)CtrlObjectParam_GetSlotTableBase();
    bool found = CtrlObjectParam_FindSlotTypeIndex(reinterpret_cast<int*>(object), value, (int*)&firstOut, (int*)&secondOut);
    bool result = false;
    if (found && firstOut == 1) result = true;
    return result;
}


extern "C" u32 getBdatIndexMapping__Q22cf13CfGameManagerFv(u32 value) {
    u32 result = 0;
    switch (value) {
    case 0: result = 4; break;
    case 1: result = 5; break;
    case 2: result = 6; break;
    case 3: result = 7; break;
    case 4: result = 8; break;
    case 5: result = 2; break;
    }
    return result;
}

// Retail symbol is Fv but callers pass (row id, mode) in r3/r4 - declared
// extern "C" with a matching body so the Fv name is preserved while the
// hidden args stay ABI-visible.
extern "C" void func_8007E9CC__Q22cf13CfGameManagerFv(u16 value, u32 mode) {}


extern "C" u32 getBdatEntryIndex__Q22cf13CfGameManagerFv(const UnkEEE0Data* data, u16 index) {
    return data->entries_0x2[index];
}


void cf::CfGameManager::loadBdatGroupData() {
    CtrlObjectParam_ResolveEquipItem(&field_0x1C);
}


u32 cf::CfGameManager::getPackedResourceBits() {
    const u32* packed = reinterpret_cast<const u32*>(this);
    return *packed >> 20;
}


// Canonical CItem_initItemImplInstances(CItemData*) comes from CfGameManager.hpp.
extern "C" u16 getItemCountForGroup__Q22cf13CfGameManagerFv(u32 value) {
    return CItem_initItemImplInstances((CItemData*)value)->vf30((CItemData*)value);
}

void cf::CfGameManager::stubEmptyA() {}


void cf::CfGameManager::stubEmptyB() {}

extern "C" void resetItemGroupState__Q22cf13CfGameManagerFv(u16 dataId) {
    UnkClass_8009EC9C* data = (UnkClass_8009EC9C*)CtrlObjectParam_GetCharEntry(dataId);
    u32 total = 0;
    for (s32 i = 0; i < 5; ++i) {
        total += getItemSlotCount__Q22cf13CfGameManagerFv(&data->itemCounts_0x3534, i);
    }
    for (s32 i = 0; i <= 5; ++i) {
        u32 value = getBdatEntryIndex__Q22cf13CfGameManagerFv(
            reinterpret_cast<const UnkEEE0Data*>(data), static_cast<u16>(i));
        if (value == 0) {
            continue;
        }
        bdatGetItemName(value);
        CfGameManagerData1C* group =
            loadBdatGroupData__Q22cf13CfGameManagerFv(data, i);
        if (group == nullptr) {
            continue;
        }
        for (s32 j = 0; j < getItemCountForGroup__Q22cf13CfGameManagerFv(
                                    reinterpret_cast<u32>(group));
             ++j) {
            UnkF0ACData* item = getItemSlotData__Q22cf13CfGameManagerFv(
                reinterpret_cast<u32>(group), j);
            if (item != nullptr && !isItemEnabled__Q22cf13CfGameManagerFv(item)) {
                resetItemSlotA__Q22cf13CfGameManagerFv(
                    reinterpret_cast<u32>(group), j);
            }
        }
    }
}


extern "C" u32 getItemSlotCount__Q22cf13CfGameManagerFv(const UnkF044Data* data, u32 index) {
    return data->field_0x888[index];
}

extern "C" UnkF0ACData* getItemSlotData__Q22cf13CfGameManagerFv(u32 first, u32 second) {
    return (UnkF0ACData*)CItem_initItemImplInstances((CItemData*)first)->vf2C((CItemData*)first, second);
}

void* cf::CfGameManager::getNullPtrA() { return nullptr; }


extern "C" bool isItemEnabled__Q22cf13CfGameManagerFv(const UnkF0ACData* data) {
    return data->flag_0x4 != 0;
}

extern "C" void resetItemSlotA__Q22cf13CfGameManagerFv(u32 first, u32 second) {
    CItem_initItemImplInstances((CItemData*)first)->vf40((CItemData*)first, second);
}

void* cf::CfGameManager::getNullPtrB() { return nullptr; }

extern "C" void syncItemGroups__Q22cf13CfGameManagerFv() {
    for (u16 dataId = 1; dataId <= 13; ++dataId) {
        resetItemGroupState__Q22cf13CfGameManagerFv(dataId);
    }
    for (u16 dataId = 1; dataId <= 11; ++dataId) {
        CtrlObjectParam_GetCharEntry(dataId);
        for (s32 index = 0; index <= 5; ++index) {
            if (CItemBlock_testKindFlag(
                    dataId, getBdatIndexMapping__Q22cf13CfGameManagerFv(index))) {
                cf::CfGameManager* packed = static_cast<cf::CfGameManager*>(CItemBlock_getKindSlot(
                    getBdatIndexMapping__Q22cf13CfGameManagerFv(index), dataId, 0));
                bdatGetItemName(static_cast<u16>(
                    getPackedResourceBits__Q22cf13CfGameManagerFv(packed)));
            }
        }
        for (s32 slot = 0; slot < 8; ++slot) {
            if (*reinterpret_cast<s8*>(CItemBlock_getSlotU16(dataId, slot)) > 0) {
                CItemBlock_getKindSlot(3, dataId, slot);
            }
        }
    }
}


void cf::CfGameManager::func_8007F1FC(void* inList, s32 mode) {
    cf::CtrlObjectParamSlots* party =
        reinterpret_cast<cf::CtrlObjectParamSlots*>(CtrlObjectParam_GetSlotTableBase());
    CtrlObjectParam_ValidateSlotRange();
    u16 match[9];
    const u32* slotWords = reinterpret_cast<const u32*>(party);
    for (int i = 0; i < 9; ++i) {
        match[i] = static_cast<u16>(slotWords[i + 1]);
    }

    const s16* list = static_cast<const s16*>(inList);

    // Camera-manager dispatch (getter invoked twice: null test + use).
    // Slot 0x5C is CfObject::syncEnableState (slot owner: cf::CfObject;
    // enable-state propagation hook; base impl + hand vtables spell the Fv
    // name in CfObjectEff/CfObjectModel/CfCollSphereImpl, so the virtual
    // keeps its Unk spelling and this calls the inline alias).
    // Retail passes r4 (resetBattleGauge forwards its data arg, here 0) -
    // the no-arg decl is a known cross-TU residual.
    // NOTE (W58): the alias does NOT inline here - the unit compiles with
    // -inline noauto, which also blocks ALL inlining INTO the caller
    // (repo-proven: MWCC_CASES ResTev::GXSetTevOrder). Decomp emits a `bl`
    // to the alias where retail has the virtual `bctrl`; recorded as a
    // non-pad matching residual (function is 2%-matched for 340 unrelated
    // structural reasons). A future virtual-rename wave (symbols
    // rename-all incl. the hand vtables) collapses it to `bctrl`.
    if (cf::CfGameManager::getInstance()->getActiveCameraObject()) {
        cf::CfGameManager::getInstance()->getActiveCameraObject()->CfObject_syncEnableState();
    }

    gmInstanceInline();
    for (int i = 0; i < 3; ++i) {
        if (gmInstance.unk94[i] != 0) {
            // clearPlayerEffect is an Fv-hidden-arg helper whose `this` is the
            // player object (calls gmFileObject(this)) - dispatch via cast.
            reinterpret_cast<cf::CfGameManager*>(gmInstance.unk94[i])
                ->clearPlayerEffect();
            gmInstance.unk94[i] = 0;
        }
    }

    // Drop rows no longer present in the input list.
    for (int i = 0; i < 9; ++i) {
        s16 x = match[i];
        if (x != 0) {
            bool listed = false;
            if (x > 0) {
                for (int c = 0; c < 9; ++c) {
                    if (x == list[c]) {
                        listed = true;
                        break;
                    }
                }
            }
            if (!listed) {
                func_8007E9CC__Q22cf13CfGameManagerFv(static_cast<u16>(x), 0);
                CtrlObjectParam_ClearSlotValue(party, x);
            }
        }
    }

    // Insert rows in the input list that are not yet in the roster.
    for (int i = 0; i < 9; ++i) {
        s16 x = list[i];
        if (x != 0) {
            bool listed = false;
            if (x > 0) {
                for (int c = 0; c < 9; ++c) {
                    if (x == match[c]) {
                        listed = true;
                        break;
                    }
                }
            }
            if (!listed) {
                CItem_famFlag(x, 1);
                func_8007E9CC__Q22cf13CfGameManagerFv(static_cast<u16>(x), 1);
                if (mode) {
                    if (!CtrlObjectParam_InsertSlotValue(party, x, 1)) {
                        CtrlObjectParam_InsertSlotValue(party, x, 2);
                    }
                } else if (i < 3) {
                    CtrlObjectParam_InsertSlotEntry(party, x, 1, i);
                } else {
                    CtrlObjectParam_InsertSlotEntry(party, x, 2, i - 3);
                }
            }
        }
    }

    // Average the item counts of rows 1..8 (skip 3); leader = rounded avg + K.
    float total = 0.0f;
    int count = 0;
    for (int i = 1; i <= 8; ++i) {
        if (i != 3 && cf::CfGameManager::isResourceFlagSet(i)) {
            u16 c = static_cast<u16>(
                CtrlObjectParam_GetArtsDataWord(CtrlObjectParam_GetCharEntry(static_cast<u16>(i))));
            ++count;
            total += c;
        }
    }
    int leader = 0;
    if (count != 0) {
        float countF = count;
        float avg = total / countF;
        double k =
            (avg > 0.0f) ? 0.5 : -0.5;
        leader = static_cast<int>(static_cast<double>(
            total / count) + k);
    }

    u32 itembase = CtrlRemote_TouchBitByArg(0x10a);
    s32 seed = static_cast<s32>(countCollepedia());

    for (int i = 0; i < 9; ++i) {
        s16 x = list[i];
        if (x != 0 &&
            cf::CfGameManager::setResourceFlag(static_cast<u16>(x), 1)) {
            UnkClass_8009EC9C* obj =
                reinterpret_cast<UnkClass_8009EC9C*>(
                    CtrlObjectParam_GetCharEntry(static_cast<u16>(x)));
            if (leader != 0 && x != 0x0b && CtrlRemote_TouchBitByArg(0x3508) == 0) {
                CtrlObjectParam_RampEntryArtsLevel(obj, static_cast<u16>(leader));
                CtrlObjectParam_RefreshCharEntry(obj, 0);
                CtrlObjectParam_ApplyArtsRankUp(obj, 0, gmJoinArtsPointTable[static_cast<u16>(x)], 0);
                if (x >= 3 && x <= 8) {
                    u16 c = static_cast<u16>(CtrlObjectParam_GetArtsDataWord(obj));
                    CtrlObjectParam_WriteArtsCounter(obj,
                                  static_cast<u16>(c + seed + itembase - 1));
                }
            } else {
                u16 c = static_cast<u16>(CtrlObjectParam_GetArtsDataWord(obj));
                if (x == 3) {
                    UnkClass_8009EC9C* obj8 =
                        reinterpret_cast<UnkClass_8009EC9C*>(CtrlObjectParam_GetCharEntry(8));
                    u16 c8 = static_cast<u16>(CtrlObjectParam_GetArtsDataWord(obj8));
                    if (c < c8) {
                        c = c8;
                    }
                }
                if (x >= 3 && x <= 8) {
                    CtrlObjectParam_WriteArtsCounter(obj,
                                  static_cast<u16>(itembase + seed + c - 1));
                }
            }
            if (x == 8) {
                UnkClass_8009EC9C* obj3 =
                    reinterpret_cast<UnkClass_8009EC9C*>(CtrlObjectParam_GetCharEntry(3));
                reinterpret_cast<CPcKizunagramBig*>(&obj->itemCounts_0x3534)->SetActiveSlot(*reinterpret_cast<u32*>( reinterpret_cast<u8*>(obj3) + 0x3DD0));
                // Slot owner: CActorParam is embedded at +0x17C (vtable) -
                // CtrlObjectParam.hpp; 0x200 is getSecondCurrency (() -> u32),
                // 0x1F8 is setSecondCurrency (u32). Both called via the
                // inline behavior aliases (same arity; MWCC inlines them
                // into the identical virtual dispatch when auto-inlining is
                // enabled - cf. resetBattleGauge's inlined syncEnableState).
                // NOTE (W58): same no-auto-inline caveat as the 0x5C site
                // above - `bl` to the aliases where retail has `bctrl`;
                // recorded non-pad residual, collapses on virtual-rename.
                cf::CActorParam* sub3 = reinterpret_cast<cf::CActorParam*>(
                    reinterpret_cast<u8*>(obj3) + 0x17C);
                u32 r = sub3->CActorParam_getSecondCurrency();
                cf::CActorParam* sub2 = reinterpret_cast<cf::CActorParam*>(
                    reinterpret_cast<u8*>(obj) + 0x17C);
                sub2->CActorParam_setSecondCurrency(r);
            }
        }
    }
    if (mode) {
        CtrlObjectParam_CompactSlotArrays(reinterpret_cast<u8*>(party));
    }
}


// Slot +0x1F8/+0x200 base impls: store/load +0x1608.
void cf::CActorParam::CActorParam_setSecondCurrency(u32 value) {
    *reinterpret_cast<u32*>(reinterpret_cast<u8*>(this) + 0x1608) = value;
}


u32 cf::CActorParam::CActorParam_getSecondCurrency() {
    return *reinterpret_cast<const u32*>(reinterpret_cast<const u8*>(this) + 0x1608);
}

  // CtrlObjectParam.cpp
extern "C" void setupBattleCamera__Q22cf13CfGameManagerFv(void* destination,
                                                        u16 itemId) {
    ItemListManager* manager = getListB28__Fv();
    ItemListNode* sentinel = manager->sentinel;
    ItemListNode* node = sentinel->next;
    while (node != sentinel) {
        ItemListObject* object = static_cast<ItemListObject*>(node->object);
        if (itemId == object->itemId_0x3F28) {
            CfObjectPc_applyArtsEntry(reinterpret_cast<cf::CfObjectPc*>(object), destination, itemId);
            return;
        }
        node = node->next;
    }
    CtrlObjectParam_CopyCharRow((u32)destination, itemId);
}


u16 cf::CfGameManager::getItemId() {
    ItemListEntryView* object = reinterpret_cast<ItemListEntryView*>(this);
    return object->itemId_0x8C;
}


extern "C" void copyItemSourceNode__Q22cf13CfGameManagerFv(UnkF8C0Node* destination,
                                                        const UnkF8C0Source* source) {
    destination->field_0x0 = source->field_0x4->field_0x0;
}


void** cf::CfGameManager::getObjectNodePtr() {
    UnkF8C0Node* iterator = reinterpret_cast<UnkF8C0Node*>(this);
    ItemListNode* node = reinterpret_cast<ItemListNode*>(iterator->field_0x0);
    return reinterpret_cast<void**>(&node->object);
}


extern "C" void linkItemNode__Q22cf13CfGameManagerFv(
    UnkF8C0Node* destination, UnkF8C0Node* source, u32 unused) {
    destination->field_0x0 = source->field_0x0;
    ItemListNode* node = reinterpret_cast<ItemListNode*>(source->field_0x0);
    source->field_0x0 = reinterpret_cast<u32>(node->next);
}

extern "C" void checkFlagEquality__Q22cf13CfGameManagerFv(
    UnkF8C0Node* destination, const ItemListManager* source) {
    destination->field_0x0 = reinterpret_cast<u32>(source->sentinel);
}


extern "C" bool compareFlagValues__Q22cf13CfGameManagerFv(const u32* first, const u32* second) {
    return *first != *second;
}


bool cf::CfGameManager::isTimerActive() {
    return gmTimerCounter > 0;
}


extern "C" void setPauseMode__Q22cf13CfGameManagerFv(bool enabled) {
    if (enabled) {
        gmGameFlags |= 0x20000;
    } else {
        gmGameFlags &= ~0x20000;
    }

    if (enabled) {
        gmPauseFlags |= 0x1000000;
    } else {
        gmPauseFlags &= ~0x1000000;
    }

    if (enabled) {
        gmEnabledPadFlags = 0;
        gmEnabledPadFlags |= 0x200000;
        gmEnabledPadFlags |= 0x310;
    } else {
        gmEnabledPadFlags |= 0xFFFFFFFF;
    }
}


extern "C" void togglePauseFlag__Q22cf13CfGameManagerFv(u32 mask, bool enable) {
    if (enable) {
        gmPauseFlags |= mask;
    } else {
        gmPauseFlags &= ~mask;
    }
}

u16 cf::CfGameManager::getEventCounterA() { return gmEventCounterA; }


extern "C" void setEventCounterA__Q22cf13CfGameManagerFv(u16 value) {
    gmEventCounterA = value;
}

u8 cf::CfGameManager::getGlobalFlag34() { return gmGlobalFlag34; }

void cf::CfGameManager::func_8007F9C4() {}

void cf::CfGameManager::refreshCameraIfCurrentView() {
    if (CView::getCurrentView() == gmCurrentView) {
        gmCallNopA();
    }
}


void cf::CfGameManager::resetCameraIfCurrentView() {
    if (CView::getCurrentView() == gmCurrentView) {
        gmCallNopB();
    }
}


u32 cf::CfGameManager::queueCameraRequest(u32 first, u32 second, u32 third, u32 fourth,
                                          u32 fifth) {
    gmInstanceInline();
    u32 result;
    if (gmInstance.unkAC == nullptr) {
        result = 0;
    } else {
        result = CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), first, second, third,
                              fourth, fifth);
    }
    return result;
}

bool cf::CfGameManager::checkAvailableValue(u32 mode) {
    gmInstanceInline();
    return gmInstance.unkAC != nullptr
               ? CfRes_markKey(gmInstance.unkAC, mode)
               : false;
}


bool cf::CfGameManager::processBattleQueue(u32 mode) {
    gmInstanceInline();
    return gmInstance.unkAC != nullptr
               ? CfRes_findKey(gmInstance.unkAC, mode)
               : false;
}

void cf::CfGameManager::stubEmptyC(int flag) {}

void cf::CfGameManager::stubEmptyD(int flag, int enable) {}

void cf::CfGameManager::stubEmptyE() {}

void* cf::CfGameManager::getNullPtrC(u32 mask) { return nullptr; }


extern "C" void processEffectList__Q22cf13CfGameManagerFv() {
    gmInstanceInline();
    gmPauseFlags |= 4;
    VoiceSource* source = (VoiceSource*)firstReslistB68();
    while (source != nullptr) {
        if ((source->flags_0x64 & 0x80000000) != 0) {
            CfObjectMove_relaySubB0Slot40((cf::CfObject*)source, true);
        }
        source = (VoiceSource*)insertReslistB68((cf::CfObject*)source);
    }
}


extern "C" void processEventList__Q22cf13CfGameManagerFv() {
    gmInstanceInline();
    gmPauseFlags &= ~4;
    VoiceSource* source = (VoiceSource*)firstReslistB68();
    while (source != nullptr) {
        if ((source->flags_0x64 & 0x80000000) != 0) {
            CfObjectMove_relaySubB0Slot40((cf::CfObject*)source, false);
        }
        source = (VoiceSource*)insertReslistB68((cf::CfObject*)source);
    }
}


void cf::CfObject::CfObject_applyMoveYaw(float amount) {
    CfObject_syncMoveHead(amount);
}


extern "C" void CfObject_syncMoveHead__Q22cf8CfObjectFf(cf::CfObject* object,
                                                             float value) {
    object->mField4C = value * ml::deg2rad;
}

extern "C" Unk80338Object* __ct__80080254(Unk80338Object* self) {
    Unk80338Object* result = self;
    u32 zero = 0;
    self->field_0x4 = zero;
    self->field_0x8 = zero;
    self->vtable_0x0 = lbl_eu_8052AC98;
    self->vtable_0xC = &lbl_eu_8052AC98[0xB4];
    self->vtable_0x10 = &lbl_eu_8052AC98[0xC4];
    self->field_0x14 = zero;
    self->field_0x18 = zero;
    self->field_0x1C = zero;
    __ct__CCharVoice(&self->voice_0x28);
    result->vtable_0x0 = lbl_eu_8052A7E8;
    result->vtable_0xC = &lbl_eu_8052A7E8[0xB4];
    result->vtable_0x10 = &lbl_eu_8052A7E8[0xC4];
    UnkCharEffect304* effect = &result->effect_0x68;
    __ct__CCharEffect(effect);
    result->field_0x36C = zero;
    effect->vtable_0x0 = lbl_eu_8052FE68;
    result->field_0x370 = zero;
    result->field_0x374 = zero;
    *reinterpret_cast<u32*>(reinterpret_cast<u8*>(result) + 0x368) = zero;
    result->field_0x378 = zero;
    result->field_0x37C = zero;
    result->vtable_0x0 = lbl_eu_8052A558;
    result->vtable_0xC = &lbl_eu_8052A558[0xB4];
    result->vtable_0x10 = &lbl_eu_8052A558[0xC4];
    return result;
}


extern "C" Unk80338Object* __ct__80080338(Unk80338Object* self) {
    Unk80338Object* result = self;
    u32 zero = 0;
    self->field_0x4 = zero;
    self->field_0x8 = zero;
    self->vtable_0x0 = lbl_eu_8052AC98;
    self->vtable_0xC = &lbl_eu_8052AC98[0xB4];
    self->vtable_0x10 = &lbl_eu_8052AC98[0xC4];
    self->field_0x14 = zero;
    self->field_0x18 = zero;
    self->field_0x1C = zero;
    __ct__CCharVoice(&self->voice_0x28);
    result->vtable_0x0 = lbl_eu_8052A7E8;
    result->vtable_0xC = &lbl_eu_8052A7E8[0xB4];
    result->vtable_0x10 = &lbl_eu_8052A7E8[0xC4];
    UnkCharEffect304* effect = &result->effect_0x68;
    __ct__CCharEffect(effect);
    effect->vtable_0x0 = lbl_eu_8052FE68;
    result->field_0x36C = zero;
    result->field_0x370 = zero;
    result->field_0x374 = zero;
    *reinterpret_cast<u32*>(reinterpret_cast<u8*>(result) + 0x368) = zero;
    result->field_0x378 = zero;
    result->field_0x37C = zero;
    return result;
}


void cf::CObjectParam::CObjectParam_UnkVirtualFunc4() {
    // Slot +0x48 base: clear +0x34.
    *reinterpret_cast<u32*>(reinterpret_cast<u8*>(this) + 0x34) = 0;
}


// cam offset-vector: mode 1/2 build a radius-2 circle offset at
// scale +/- 3pi/4, mode 0 writes the constant 1.0 into out+4; every
// path then stores the aim vector via addVec3f.
extern "C" void func_8008064C__Q22cf13CfGameManagerFv(
    cf::CfCamPosSource* self, s32 mode, void* out) {
    if (self != nullptr) {
        // Slot owner: cf::CfObject owns 0xCC (getMoveHeadAngle) / 0xAC
        // (getPosVector) - CfCam.hpp:10; the source object arrives as
        // CfObjectMove (code_8018F8D8 passes unk94[0]), same vtable prefix.
        // Inline casts (no new local) to preserve MWCC's register coloring.
    f32 scale = reinterpret_cast<cf::CfObject*>(self)->CfObject_getMoveHeadAngle();
    if (mode == 0) {
        cfCam_zeroVec3(out);
        *(f32*)((u8*)out + 4) = 1.0f;
    } else {
        f32 theta;
        f32 vx;
        f32 vz;
        if (mode == 1) {
            theta = scale + ((lbl_eu_80666540 * ml::pi) * lbl_eu_80666544);
            vz = lbl_eu_80666548 * cosAnimFIdx(theta);
            vx = lbl_eu_80666548 * sinAnimFIdx(theta);
        } else {
            theta = scale - ((lbl_eu_80666540 * ml::pi) * lbl_eu_80666544);
            vx = lbl_eu_80666548 * sinAnimFIdx(theta);
            vz = lbl_eu_80666548 * cosAnimFIdx(theta);
        }
        ml::CVec3 tmp;
        writeVec3f(&tmp, vx, 0.0f, vz);
        copyVec3Words(out, &tmp);
    }
        addVec3f(out,
                      reinterpret_cast<cf::CfObject*>(self)->CfObject_getPosVector());
    } else {
        cfCam_zeroVec3(out);
    }
}

cf::CfObjectMove* cf::CfGameManager::spawnPartyActor(const ml::CVec3* pos, float yaw) {
    cf::CfGameManager::getInstance();
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != nullptr) {
        static_cast<cf::CfObject*>(player)->CfObject_applyMoveOffset(
            pos, lbl_eu_8066654C);
        player->CfObject_applyMoveYaw(yaw);
        return player;
    }
    cf::CfObjectMove* object = func_8007FF6C__Q22cf13CfGameManagerFv(
        gmInitArg, reinterpret_cast<u32>(pos), 0, yaw);
    assignCameraTarget__Q22cf13CfGameManagerFv(reinterpret_cast<u32>(object));
    cf::CfGameManager::queueCameraRequest(4, 0, 0, 0, 0);
    return object;
}

void cf::CfGameManager::func_80080888(u32 id, u32 flag) {}

u8 cf::CfGameManager::getVoiceFlag5D() { return gmVoiceFlag5D; }

u8 cf::CfGameManager::getVoiceFlag6D() { return gNandTeardownByte; }


extern "C" void clearObjectMask__Q22cf13CfGameManagerFv(cf::CfObject* data, u32 mask) {
    data->mFlags68 &= ~(mask & ~0x40000000);
}

extern "C" Unk80EE4Data* loadMapObjectByName__Q22cf13CfGameManagerFv(
    const char* name, u32 index) {
    Bdat_GetTable_AA34();
    const char* value;
    BdatFilePointer* file = (BdatFilePointer*)getFP(name);
    value = (const char*)getBdatStringColumnValue(file, &lbl_eu_804FB824[0x84], index);
    Bdat_GetMaxRow_B1EC(file);
    Bdat_GetRowBase_B41C(file);
    Unk80EE4Data* data = isObjectFlagSet__Q22cf13CfGameManagerFv(
        reinterpret_cast<u32>(value), 0, 0);
    attachObjectText__Q22cf13CfGameManagerFv(data, name, index);
    return data;
}

extern "C" void attachObjectText__Q22cf13CfGameManagerFv(Unk80EE4Data* data,
                                                        const char* text, u32 value) {
    data->textLength_0x88 = strlen(text);
    strcpy(data->text_0x78, text);
    data->value_0x8C = value;
}


extern "C" Unk8187CData* lookupResourceByKeys__Q22cf13CfGameManagerFv(u32 first, u32 second, u32 third) {
    return reinterpret_cast<Unk8187CData*>(spawnFromRecord(reinterpret_cast<UnkClass_800AA714*>(first), reinterpret_cast<UnkClass_800AA714*>(second), third));
}


void cf::CfGameManager::clearPlayerEffect() { gmFileObject(this); }


// func_80080F48 - resource-slot query. Fills the caller's CfResStackObject
// (Unk812Data layout) either directly from the bdat row getters (mode != 0)
// or through the per-index level lookup table, then resolves the slot ids.
extern "C" void func_80080F48__Q22cf13CfGameManagerFv(
    u32 value, CfResStackObject* resource, u32 mode, u32 flag) {
    UnkClass_8009EC9C* table =
        reinterpret_cast<UnkClass_8009EC9C*>(CtrlObjectParam_GetCharEntry(value));
    Unk812Data* data = reinterpret_cast<Unk812Data*>(resource);
    clearResourceStack__Q22cf13CfGameManagerFv(reinterpret_cast<UnkReset28Data*>(table));
    if (mode != 0) {
        setResourceField04__Q22cf13CfGameManagerFv(data, func_8009E120(table, 0));
        setResourceField08__Q22cf13CfGameManagerFv(data, func_8009E120(table, 1));
        setResourceField10__Q22cf13CfGameManagerFv(data, func_8009E120(table, 2));
        setResourceField0C__Q22cf13CfGameManagerFv(data, func_8009E120(table, 3));
        setResourceField14__Q22cf13CfGameManagerFv(data, func_8009E120(table, 4));
    } else {
        setResourceField04__Q22cf13CfGameManagerFv(
            data, bdatPcPartsRes(value, (s16)getResourceField0E__Q22cf13CfGameManagerFv(
                                       reinterpret_cast<Unk812Data*>(table)),
                                 1, 0));
        setResourceField08__Q22cf13CfGameManagerFv(
            data,
            bdatPcPartsRes(value, (s16)getResourceWord10__Q22cf13CfGameManagerFv(reinterpret_cast<const u8*>(table)),
                          2, 0));
        setResourceField10__Q22cf13CfGameManagerFv(
            data,
            bdatPcPartsRes(value, (s16)getResourceWord12__Q22cf13CfGameManagerFv(reinterpret_cast<const u8*>(table)),
                          3, 0));
        setResourceField0C__Q22cf13CfGameManagerFv(
            data,
            bdatPcPartsRes(value, (s16)getResourceWord14__Q22cf13CfGameManagerFv(reinterpret_cast<const u8*>(table)),
                          4, 0));
        setResourceField14__Q22cf13CfGameManagerFv(
            data,
            bdatPcPartsRes(value, (s16)getResourceWord16__Q22cf13CfGameManagerFv(reinterpret_cast<const u8*>(table)),
                          5, 0));
    }

    void* handle = (void*)(uintptr_t)func_8009E120(table, 5);
    u32 aFull = CItem_getNameIdFromFam(getResourceField0C_2__Q22cf13CfGameManagerFv(data));
    u32 kind = (u32)(u16)bdatMountValue((u32)(u16)aFull, 1);
    u32 b = 0;
    if (kind == 3) {
        b = aFull;
    } else if (kind == 1) {
        b = aFull;
        aFull = 0;
    }

    u32 cur = CfRes_extractBits20_7(handle);
    if (mode != 0) {
        setResourceField24__Q22cf13CfGameManagerFv(data, 1);
        setResourceField00__Q22cf13CfGameManagerFv(data, CfRes_packFourFields(8, value, 0, 0));
    } else {
        // `value` doubles as the row id here; the +1-0xC wrap test covers
        // rows 11..12.
        if ((value == 4 || (u16)(value + 1 - 0xc) <= 1) && cur == 0x2b) {
            setResourceField00__Q22cf13CfGameManagerFv(data, packThreeFieldIds__Q22cf13CfGameManagerFv(value, cur, 0x14));
        } else {
            setResourceField00__Q22cf13CfGameManagerFv(data, packThreeFieldIds__Q22cf13CfGameManagerFv(value, 0, 0x14));
        }
    }
    setResourceField18__Q22cf13CfGameManagerFv(data, (u32)handle);
    setResourceField20__Q22cf13CfGameManagerFv(data, (u16)aFull);
    setResourceField22__Q22cf13CfGameManagerFv(data, (u16)b);
    if (flag != 0) {
        setResourceField1C__Q22cf13CfGameManagerFv(data, (u16)CfObjectMove_lookupBdatCol7((u16)aFull, 0));
        setResourceField1E__Q22cf13CfGameManagerFv(data, (u16)CfObjectMove_lookupBdatCol7((u16)b, 1));
    } else {
        setResourceField1C__Q22cf13CfGameManagerFv(data, (u16)CfObjectMove_lookupBdatCol11((u16)aFull, 0));
        setResourceField1E__Q22cf13CfGameManagerFv(data, (u16)CfObjectMove_lookupBdatCol11((u16)b, 1));
    }
}


extern "C" void clearResourceStack__Q22cf13CfGameManagerFv(UnkReset28Data* data) {
    memset(data, 0, sizeof(*data));
}


extern "C" void setResourceField04__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value) { data->field_0x4 = value; }

extern "C" void getBdatTextId0__Q22cf13CfGameManagerFv(UnkClass_8009EC9C* data) { func_8009E120(data, 0); }

extern "C" void setResourceField08__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value) { data->field_0x8 = value; }

extern "C" void getBdatTextId1__Q22cf13CfGameManagerFv(UnkClass_8009EC9C* data) { func_8009E120(data, 1); }

extern "C" void setResourceField10__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value) { data->field_0x10 = value; }

extern "C" void getBdatTextId2__Q22cf13CfGameManagerFv(UnkClass_8009EC9C* data) { func_8009E120(data, 2); }

extern "C" void setResourceField0C__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value) { *reinterpret_cast<u32*>(reinterpret_cast<u8*>(data) + 0xC) = value; }

extern "C" void getBdatTextId3__Q22cf13CfGameManagerFv(UnkClass_8009EC9C* data) { func_8009E120(data, 3); }

extern "C" void setResourceField14__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value) { data->field_0x14 = value; }

extern "C" void getBdatTextId4__Q22cf13CfGameManagerFv(UnkClass_8009EC9C* data) { func_8009E120(data, 4); }

extern "C" u16 getResourceField0E__Q22cf13CfGameManagerFv(Unk812Data* data) { return data->field_0xE; }

extern "C" u16 getResourceWord10__Q22cf13CfGameManagerFv(const u8* data) { return *reinterpret_cast<const u16*>(data + 0x10); }

extern "C" u16 getResourceWord12__Q22cf13CfGameManagerFv(const u8* data) { return *reinterpret_cast<const u16*>(data + 0x12); }

extern "C" u16 getResourceWord14__Q22cf13CfGameManagerFv(const u8* data) { return *reinterpret_cast<const u16*>(data + 0x14); }

extern "C" u16 getResourceWord16__Q22cf13CfGameManagerFv(const u8* data) { return *reinterpret_cast<const u16*>(data + 0x16); }

extern "C" void getBdatTextId5__Q22cf13CfGameManagerFv(UnkClass_8009EC9C* data) { func_8009E120(data, 5); }

extern "C" u16 getResourceField0C_2__Q22cf13CfGameManagerFv(Unk812Data* data) { return data->field_0xC; }

extern "C" void setResourceField24__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value) { data->field_0x24 = value; }

extern "C" void setResourceField00__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value) { data->field_0x0 = value; }


extern "C" u32 packThreeFieldIds__Q22cf13CfGameManagerFv(u32 first, u32 second, u32 third) {
    return 0x38000000 | (first << 20) | (second << 10) | third;
}

extern "C" void setResourceField18__Q22cf13CfGameManagerFv(Unk812Data* data, u32 value) { data->field_0x18 = value; }

extern "C" void setResourceField20__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value) { data->field_0x20 = value; }

extern "C" void setResourceField22__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value) { data->field_0x22 = value; }

extern "C" void setResourceField1C__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value) { data->field_0x1C = value; }

extern "C" void setResourceField1E__Q22cf13CfGameManagerFv(Unk812Data* data, u16 value) { data->field_0x1E = value; }

extern "C" Unk80EE4Data* createMapObjectInstance__Q22cf13CfGameManagerFv(
    const char* name, u32 value, u32 third, u32 fourth) {
    cf::CfGameManager::getInstance();
    if (static_cast<u16>(value + 0xFFFF) > 12) {
        return nullptr;
    }
    CfResStackObject81358 resource;
    func_80080F48__Q22cf13CfGameManagerFv(
        value, reinterpret_cast<CfResStackObject*>(&resource), third, true);
    Unk80EE4Data* result =
        createEffectForResource__Q22cf13CfGameManagerFv(&resource, 0);
    if (result != nullptr) {
        attachObjectText__Q22cf13CfGameManagerFv(
            result, name, value);
        void* object;
        if (third != 0) {
            u32 heap = CfRes_getHeapHandle();
            void* memory = allocate__Q23mtl10MemManagerFUlUl(0x36C, heap);
            object = memory;
            if (memory != nullptr) {
                object = __ct__800814BC(
                    static_cast<Unk814BCObject*>(memory));
            }
            result->attachEffect(object);
            result->setEffectMode(9);
        } else {
            u32 heap = CfRes_getHeapHandle();
            void* memory = allocate__Q23mtl10MemManagerFUlUl(0x384, heap);
            object = memory;
            if (memory != nullptr) {
                object = __ct__80080338(
                    static_cast<Unk80338Object*>(memory));
            }
            result->attachEffect(object);
            result->setEffectMode(10);
        }
        result->initEffect();
    }
    return result;
}

extern "C" Unk814BCObject* __ct__800814BC(Unk814BCObject* self) {
    Unk814BCObject* result = self;
    Unk814BCObject* base = result;
    base->field_0x4 = 0;
    base->field_0x8 = 0;
    base->vtable_0x0 = lbl_eu_8052AC98;
    base->vtable_0xC = &lbl_eu_8052AC98[0xB4];
    base->vtable_0x10 = &lbl_eu_8052AC98[0xC4];
    base->field_0x14 = 0;
    base->field_0x18 = 0;
    base->field_0x1C = 0;
    __ct__CCharVoice(&base->voice_0x28);
    result->vtable_0x0 = lbl_eu_8052AA28;
    result->vtable_0xC = &lbl_eu_8052AA28[0xB4];
    result->vtable_0x10 = &lbl_eu_8052AA28[0xC4];
    UnkCharEffect304* effect = &base->effect_0x68;
    __ct__CCharEffect(effect);
    effect->vtable_0x0 = lbl_eu_8052FE08;
    return result;
}

extern "C" Unk815A4Object* __ct__800815A4(Unk815A4Object* self) {
    Unk815A4Object* result = self;
    Unk815A4Object* base = result;
    base->field_0x4 = 0;
    base->field_0x8 = 0;
    base->vtable_0x0 = lbl_eu_8052AC98;
    base->vtable_0xC = &lbl_eu_8052AC98[0xB4];
    base->vtable_0x10 = &lbl_eu_8052AC98[0xC4];
    base->field_0x14 = 0;
    base->field_0x18 = 0;
    base->field_0x1C = 0;
    __ct__CCharVoice(&base->voice_0x28);
    result->vtable_0x0 = lbl_eu_8052A8E8;
    UnkCharEffect300* effect = &result->effect_0x68;
    result->vtable_0xC = &lbl_eu_8052A8E8[0xB4];
    result->vtable_0x10 = &lbl_eu_8052A8E8[0xC4];
    __ct__CCharEffect(effect);
    effect->vtable_0x0 = lbl_eu_8052FE38;
    __ct__cf_CPartsChange(reinterpret_cast<void*>(&result->parts_0x368));
    return result;
}

// -inline noauto: this unit flag is what keeps the ctor calls inside this
// helper out-of-line (see MWCC_CASES CScnFilterMan note); with auto-inlining
// MWCC folds the CCharVoice-style ctor bodies in.
extern "C" Unk80EE4Data* createPlayerEffectInstance__Q22cf13CfGameManagerFv(
    u32 firstKey, u32 secondKey) {
    cf::CfGameManager::getInstance();
    Unk817A8Object* object = getManagerObjectA8__Q22cf13CfGameManagerFv();
    Unk80EE4Data* result = nullptr;
    ResourceLookup81694* first;
    ResourceLookup81694* second;
    if (isManagerFlag82C__Q22cf13CfGameManagerFv()) {
        goto done;
    }
    first = (ResourceLookup81694*)CfTFile_FindEntryByKey((CfTFile*)object, (int)firstKey);
    second = (ResourceLookup81694*)CfTFile_FindEntryByKey((CfTFile*)object, (int)secondKey);
    if (first == nullptr || first->value == 0) {
        goto done;
    }
    {
        u32 secondValue = second != nullptr ? second->value : 0;
        result = reinterpret_cast<Unk80EE4Data*>(
            lookupResourceByKeys__Q22cf13CfGameManagerFv(
                first->value, secondValue, 0));
        if (result != nullptr) {
            u32 heap = CfRes_getHeapHandle();
            void* memory = allocate__Q23mtl10MemManagerFUlUl(0x398, heap);
            void* attached = memory;
            if (memory != nullptr) {
                attached = __ct__800815A4(
                    static_cast<Unk815A4Object*>(memory));
            }
            result->attachEffect(attached);
        }
    }
    if (result != nullptr) {
        result->initEffect();
    }
done:
    return result;
}


Unk817A8Object* cf::CfGameManager::getManagerObjectA8() {
    return (Unk817A8Object*)this->mObjectFlags;
}


bool cf::CfGameManager::isManagerFlag82C() {
    return (*reinterpret_cast<const u32*>(reinterpret_cast<const u8*>(this) + 0x82C) >> 2) & 1;
}

extern "C" UnkClass_800817BC* createBattleActor__Q22cf13CfGameManagerFv(
    u32 value, u32 unused) {
    cf::CfGameManager::getInstance();
    Unk817A8Object* object = getManagerObjectA8__Q22cf13CfGameManagerFv();
    UnkClass_800817BC* result = nullptr;
    if (!isManagerFlag82C__Q22cf13CfGameManagerFv() &&
        CfTFile_FirstEntry3((CfTFile*)object) != nullptr) {
        u32 packed = CfRes_packThreeFields(12, gmGlobalFlag42,
                                           gmGlobalFlag44);
        u32 resource = CfRes_packFourFields(12, gmGlobalFlag42,
                                        gmGlobalFlag44, value);
        result = lookupResourceByKeys__Q22cf13CfGameManagerFv(packed, resource, 0);
        if (result != nullptr) {
            setObjectFlags64__Q22cf13CfGameManagerFv(result, 0x100020);
        }
    }
    return result;
}


extern "C" void setObjectFlags64__Q22cf13CfGameManagerFv(Unk8187CData* data, u32 value) { data->flags_0x64 = value; }


void* cf::CfGameManager::createNpcActor(u32 value) {
    cf::CfGameManager::getInstance();
    u32 packedId = packResourceId(14, 1);
    u32 resource = CfRes_packFourFields(14, 1, 0, value);
    Unk8187CData* result =
        lookupResourceByKeys__Q22cf13CfGameManagerFv(packedId, resource, 0);
    if (result != nullptr) {
        setObjectFlags64__Q22cf13CfGameManagerFv(result, 0x400020);
    }
    return result;
}


extern "C" Unk8187CData* createEffectForPlayer__Q22cf13CfGameManagerFv(u32 first,
                                                                 u32 value,
                                                                 u32 resource) {
    Unk8187CData* result = nullptr;
    if (resource != 0 && value != 0) {
        cf::CfGameManager::getInstance();
        result = lookupResourceByKeys__Q22cf13CfGameManagerFv(resource, first, 0);
        if (result != nullptr) {
            setObjectFieldA8__Q22cf13CfGameManagerFv(result, value);
        }
    }
    return result;
}


extern "C" void setObjectFieldA8__Q22cf13CfGameManagerFv(Unk8187CData* data, u32 value) {
    data->field_0xA8 = value;
}

extern "C" Unk80EE4Data* createItemObjectWrapper__Q22cf13CfGameManagerFv(
    const char* name, u16 index) {
    Unk80EE4Data* data = loadMapObjectByName__Q22cf13CfGameManagerFv(name, index);
    u32 heap = CfRes_getHeapHandle();
    void* memory = allocate__Q23mtl10MemManagerFUlUl(0x36C, heap);
    void* object = memory;
    if (memory != nullptr) {
        object = __ct__800814BC(static_cast<Unk814BCObject*>(memory));
    }
    data->attachEffect(object);
    data->setEffectMode(9);
    data->initEffect();
    return data;
}

extern "C" void createItemFromBdatId__Q22cf13CfGameManagerFv(u32 value) {
    createMapObjectInstance__Q22cf13CfGameManagerFv(&lbl_eu_804FB824[0x6F], value, 0, 0);
}

extern "C" Unk80EE4Data* func_80081A40__Q22cf13CfGameManagerFv(
    const char* name, u32 value, u16 third, u32 fourth) {
    Unk80EE4Data* result =
        loadMapObjectByName__Q22cf13CfGameManagerFv(name, value);
    if (result != nullptr) {
        FixStr32Storage text;
        clearTempTextBuffer__Q22cf13CfGameManagerFv(
            reinterpret_cast<Unk87588Data*>(&text));
        reinterpret_cast<ml::FixStr<32>*>(&text)->format(
            &lbl_eu_804FB824[0x8D], name,
            gmGlobalFlag42, gmGlobalFlag44);
        void* textPointer =
            reinterpret_cast<cf::CfGameManager*>(&text)->getSelf();
        attachObjectText__Q22cf13CfGameManagerFv(
            result, static_cast<const char*>(textPointer), value);
        u32 heap = CfRes_getAllocHandle();
        void* memory = allocate__Q23mtl10MemManagerFUlUl(0x370, heap);
        void* object = memory;
        if (memory != nullptr) {
            object = __ct__80081B80(static_cast<Unk81B80Object*>(memory));
        }
        result->attachEffect(object);
        result->setEffectMode(8);
        setPackedSlotId__Q22cf13CfGameManagerFv(
            reinterpret_cast<Unk81CA0Data*>(result), third, fourth);
        textPointer =
            reinterpret_cast<cf::CfGameManager*>(&text)->getSelf();
        void* file = getFP(static_cast<const char*>(textPointer));
        s32 first = Bdat_GetRowBase_B41C(file);
        s32 count = Bdat_GetMaxRow_B1EC(file);
        s32 end = first + count;
        if (static_cast<s32>(value) < first ||
            static_cast<s32>(value) >= end) {
            setObjectItemId__Q22cf13CfGameManagerFv(
                reinterpret_cast<u8*>(result), 1);
        }
        result->initEffect();
    }
    return result;
}

extern "C" Unk81B80Object* __ct__80081B80(Unk81B80Object* self) {
    self->field_0x4 = 0;
    self->field_0x8 = 0;
    self->vtable_0x0 = lbl_eu_8052AC98;
    self->vtable_0xC = &lbl_eu_8052AC98[0xB4];
    self->vtable_0x10 = &lbl_eu_8052AC98[0xC4];
    self->field_0x14 = 0;
    self->field_0x18 = 0;
    self->field_0x1C = 0;
    __ct__CCharVoice(&self->voice_0x28);
    self->vtable_0x0 = lbl_eu_8052ADC0;
    self->vtable_0xC = &lbl_eu_8052ADC0[0xB4];
    self->vtable_0x10 = &lbl_eu_8052ADC0[0xC4];
    self->vtable_0x68 = &lbl_eu_8052ADC0[0xF0];
    __ct__cf_CCharEffectEne(&self->effect_0x6C);
    self->field_0x36C = 0;
    return self;
}


extern "C" void setPackedSlotId__Q22cf13CfGameManagerFv(Unk81CA0Data* data, u16 index,
                                                        u32 offset) {
    u32 value = index * 16;
    value += offset;
    data->field_0x6D0 = value;
}


extern "C" void setObjectItemId__Q22cf13CfGameManagerFv(u8* data, u16 value) { *reinterpret_cast<u16*>(data + 0x8C) = value; }


// Static member (same mangled Fv symbol as retail): the body is a bare
// tail-call to gmSpawnMask8000, so the returned object rides in r3.
// Retail calls this out-of-line from func_80086778 - keep it a real function.
void* cf::CfGameManager::createBdatCollisionObj() { return gmSpawnMask8000(); }

extern "C" Unk80EE4Data* getOrCreateBdatObj__Q22cf13CfGameManagerFv(const char* text,
                                                                 u16 value) {
    Unk80EE4Data* data = gmSpawnMask8000();
    if (data != nullptr) {
        attachObjectText__Q22cf13CfGameManagerFv(data, text, value);
        data->initEffect();
    }
    return data;
}

extern "C" Unk80EE4Data* isObjectFlagSet__Q22cf13CfGameManagerFv(
    u32 first, u32 second, u32 value) {
    UnkClass_800AA714* firstObject = (UnkClass_800AA714*)Tok_ParseFile((const char*)first);
    UnkClass_800AA714* secondObject = (UnkClass_800AA714*)Tok_ParseFile((const char*)second);
    return spawnFromRecord(firstObject, secondObject, value);
}

extern "C" Unk80EE4Data* createEffectForResource__Q22cf13CfGameManagerFv(
    void* object, u32 value) {
    return static_cast<Unk80EE4Data*>(mapKindToSpawn(object, value));
}


extern "C" void assignCameraTarget__Q22cf13CfGameManagerFv(u32 value) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    manager->unkB0 = (UnkClass_800821F8*)CamEvtReleaseThenFire(manager->unkB4, 0, value);
}


extern "C" void maybeCreateCameraMember__Q22cf13CfGameManagerFv(bool special,
                                                        u32 value) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    if (special) {
        manager->unkB0 = CamEvtCreateSlotObj(
            8, *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0),
            0, 0, 0, 0, 0);
    } else {
        cf::CfObjectMove* player =
            *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0);
        manager->unkB0 = CamEvtCreateSlotObj(0, player, value, 0, 0, 0, 0);
        CamEvtReleaseMappedSlot(manager->unkB4, 8);
    }
}


void cf::CfGameManager::lookupEffectForResource(u32 third, u32 fourth,
                                                       u32 seventh) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove** slot =
        getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0);
    cf::CfObjectMove* player = *slot;
    manager->unkB0 = CamEvtCreateSlotObj(0, player, third, fourth, 0, 0, seventh);
    CamEvtReleaseMappedSlot(manager->unkB4, 8);
    CamEvtReleaseMappedSlot(manager->unkB4, 16);
}


extern "C" void createBattleEffect__Q22cf13CfGameManagerFv(u32 first,
                                                       cf::CfObjectMove* second) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    manager->unkB0 = CamEvtCreateSlotObj(first, second, 0, 0, 0, 0, 0);
}


extern "C" void updateBattleEffectState__Q22cf13CfGameManagerFv(u32 first, u32 third) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove** slot =
        getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0);
    cf::CfObjectMove* player = *slot;
    manager->unkB0 = CamEvtCreateSlotObj(first, player, third, 0, 0, 0, 0);
}

u32 cf::CfGameManager::notifyBattleSystem(u32 first, u32 second, u32 third,
                                          u32 fourth, u32 fifth) {
    return CamEvtResetManager(cf::CfGameManager::getInstance()->unkB4,
                              first, second, third, fourth, fifth);
}


void cf::CfGameManager::notifyCameraManager() {
    CamEvtStepShk(getInstance()->unkB4);
}


void cf::CfGameManager::isEffectReady(int first, ml::CVec3* second, ml::CVec3* third,
                                      int fourth, f32 value) {
    CamEvtPushCamEntry(cf::CfGameManager::getInstance()->unkB4, first, second, third,
                         fourth, 0, value);
}


bool cf::CfGameManager::isCameraReady() {
    return CamEvtShkActv(getInstance()->unkB4);
}

void cf::CfGameManager::getCamManagerData(u32 mode) {
    if (mode >= 16 && mode <= 43) {
        goto direct;
    }
    if (mode >= 8 && mode <= 10) {
        goto enabled;
    }
    if (mode == 0) {
        goto disabled;
    }
    if (mode == 11) {
        goto enabledSingle;
    }
    goto done;

enabled:
    maybeCreateCameraMember__Q22cf13CfGameManagerFv(true, 0);
    cf::CfGameManager::getCameraDataBlock()->setCameraMode(mode);
    goto done;

enabledSingle:
    maybeCreateCameraMember__Q22cf13CfGameManagerFv(true, 0);
    cf::CfGameManager::getCameraDataBlock()->setCameraMode(mode);
    goto done;

direct:
    cf::CfGameManager::getCameraDataBlock()->setCameraMode(mode);
    goto done;

disabled:
    maybeCreateCameraMember__Q22cf13CfGameManagerFv(false, 0);

done:
    return;
}


UnkClass_800821F8* cf::CfGameManager::getCameraDataBlock() {
    return getInstance()->unkB0;
}


cf::CfObject* cf::CfGameManager::getActiveCameraObject() {
    CfCamEventManager* manager = getInstance()->unkB4;
    return manager != nullptr ? cfCam_getActiveObj(manager) : nullptr;
}


void cf::CfGameManager::resetFieldState() { gmNotifyCA0(this); }


void cf::CfGameManager::syncFieldAndBattle() {
    bdatFetchCache(this);
    setMgrFixStrName((const char*)this);
}

extern "C" void isFieldDataReady__Q22cf13CfGameManagerFv(u32 first, u32 second) {
    ml::FixStr<64> text;
    text.format(&lbl_eu_804FB824[0x98], first, second);
    cf::CfGameManager* manager = CfRes_stub_63ACC(&text);
    manager->syncFieldAndBattle();
}


u32 cf::CfGameManager::getQueuedFileEventCount() { return CtrlRemote_TouchBitByArg(0x20); }

void cf::CfGameManager::clearQueuedEvents(u32 value, bool makeCurrent) {
    CtrlRemote_SetSharedBit(0x20, value);
    if (!isManagerInitialized__Q22cf13CfGameManagerFv() || makeCurrent) gmDeferredFileEventId = value;
}

extern "C" u32 getResourceFromTable__Q22cf13CfGameManagerFv(u32 resourceId) {
    return CtrlRemote_TouchBitByArg(resourceId + 0x220);
}


bool cf::CfGameManager::isResourceFlagSet(u32 bit) {
    return (CtrlRemote_TouchBitByArg(0x108) & (1U << bit)) != 0;
}

bool cf::CfGameManager::setResourceFlag(u32 bit, bool enable) {
    u32 flags = CtrlRemote_TouchBitByArg(0x108);
    u32 mask = 1U << bit;
    bool changed = false;
    if (enable) {
        changed = (flags & mask) == 0;
        flags |= mask;
    } else {
        flags &= ~mask;
    }
    CtrlRemote_SetSharedBit(0x108, flags);
    return changed;
}

extern "C" s32 getTableIndexForPair__Q22cf13CfGameManagerFv(s32 first, s32 second) {
    ResourceIndexTable table = lbl_eu_804FB7B0;
    if (1 > first || 8 < first) {
        return -1;
    }
    if (1 > second || 8 < second) {
        return -1;
    }
    return *(s8*)((char*)table.values + (first - 1) * 8 + (second - 1));
}


extern "C" s32 getTableValueByPair__Q22cf13CfGameManagerFv(s32 first, s32 second) {
    s32 index = getTableIndexForPair__Q22cf13CfGameManagerFv(first, second);
    if (index == -1) {
        return -1;
    }
    if (index >= 22) {
        return -1;
    }
    return CtrlRemote_TouchBitByArg(index + 40);
}


extern "C" void clampValueToRange__Q22cf13CfGameManagerFv(s32 minimum, s32* value,
                                                        s32 maximum) {
    if (*value < minimum) {
        *value = minimum;
    } else if (*value > maximum) {
        *value = maximum;
    }
}

extern "C" void addTableValueWithClamp__Q22cf13CfGameManagerFv(
    s32 first, s32 second, s32 increment) {
    s32 value = getTableValueByPair__Q22cf13CfGameManagerFv(first, second);
    if (value == -1) {
        return;
    }
    s32 index = getTableIndexForPair__Q22cf13CfGameManagerFv(first, second);
    if (index == -1) {
        return;
    }
    if (index >= 22) {
        return;
    }
    value += increment;
    clampValueToRange__Q22cf13CfGameManagerFv(0, &value, 5000);
    CtrlRemote_SetSharedBit(index + 0x28, value);
    UIWin_CreateMenuUpdate(5, 0, index, increment);
}


extern "C" u32 isEventFlagActive__Q22cf13CfGameManagerFv(u32 data) { return CtrlRemote_TouchBitByArg(data + 0x312C); }

extern "C" void setEventFlag__Q22cf13CfGameManagerFv(u32 value, bool enable) {
    if (cf::CfGameManager::getQueuedFileEventCount() > 3 ||
        cf::CfGameManager::isVisionPackLoaded()) {
        if (!isAllEventsDone__Q22cf13CfGameManagerFv()) {
            CtrlRemote_SetSharedBit(value + 0x312C, enable);
        }
    }
}


bool cf::CfGameManager::isAllEventsDone() {
    return gNandTeardownFlag != 0;
}

u32 cf::CfGameManager::getEventValue40(u32 id) { return CtrlRemote_TouchBitByArg(id + 0x40); }


void cf::CfGameManager::setEventManagerValue(u32 id, u32 value) {
    if (value <= 0xFFFF && !isAllEventsDone__Q22cf13CfGameManagerFv()) {
        CtrlRemote_SetSharedBit(id + 0x40, value);
    }
}

void cf::CfGameManager::queueEventId(u32 value) {
    if (!isEventFlagActive__Q22cf13CfGameManagerFv(value)) {
        if (static_cast<u32>(gmEventQueue.getCount()) >= 32) {
            u16 removed = gmEventQueue.pop();
            setEventFlag__Q22cf13CfGameManagerFv(removed, true);
        }
        u16 queued = static_cast<u16>(value);
        gmEventQueue.push(queued);
    }
}


s32 CfEventQueue::getCount() const {
    return mSize;
}


u16 CfEventQueue::pop() {
    s32 oldIndex = mFront;
    mFront++;
    mFront %= mCapacity;
    mSize--;
    return mArrayPtr[oldIndex];
}


void CfEventQueue::push(const u16& value) {
    s32 index = (mFront + mSize) % mCapacity;
    mArrayPtr[index] = value;
    mSize++;
}


void cf::CfGameManager::flushEventQueue() {
    while (gmEventQueue.getCount() != 0) {
        u16 value = gmEventQueue.pop();
        setEventFlag__Q22cf13CfGameManagerFv(value, true);
    }
}


extern "C" void drainEventQueue__Q22cf13CfGameManagerFv(u16* values) {
    u16* output = values;
    s32 count = 0;
    while (gmEventQueue.getCount() != 0) {
        *output = gmEventQueue.pop();
        ++output;
        ++count;
    }
    values[count] = 0;
    for (s32 i = 0; i < count; ++values, ++i) {
        gmEventQueue.push(*values);
    }
}


cf::CfMapEffectManager* cf::CfGameManager::getMapEffectManager() {
    return getInstance()->unkA0;
}


u32 cf::CfGameManager::getEffectFlagState() {
    UnkClass_80083298* object = getGameSubManager();
    return object != nullptr ? object->getEffectFlags() : 0;
}


extern "C" void linkEffectObjects__Q22cf13CfGameManagerFv(void*, void* first, void* second) { bdatSetResRow(first, second); }


extern "C" void setPresentationFlag__Q22cf13CfGameManagerFv(bool enable) {
    cf::CfGameManager::getInstance();
    if (enable) {
        enableGameFlag__Q22cf13CfGameManagerFv(0x40000000);
        Scn_SetTimeScale(gmScene, 0.0f);
    } else {
        clearGameFlagMask__Q22cf13CfGameManagerFv(0x40000000);
        Scn_SetTimeScale(gmScene, 1.0f);
    }
    CfSoundMan_PauseAllRecords(enable, 10);
}


bool cf::CfGameManager::isSceneLoading() {
    if (testResInfoFlag(0x04000000)) {
        return false;
    }

    getInstance();
    return Scn_GetFrameDelta(gmScene) <= ml::epsilon;
}

extern "C" void resetBattleGauge__Q22cf13CfGameManagerFv() {
    CfCamEventManager* cameraManager = cfCam_getEventMgr();
    if (cameraManager != nullptr) {
        cf::CfObjectMove* data = getPlayerContainerForCam__Q22cf13CfGameManagerFv();
        if (data != nullptr) {
            CfObjectSyncShim* object = (CfObjectSyncShim*)cfCam_getActiveObj(cameraManager);
            if (object != nullptr) {
                object->syncEnableState(data);
            }
        }
    }
}


extern "C" void syncBattleState__Q22cf13CfGameManagerFv(void* object) {
    cf::CfObjectMove* moveObject = (cf::CfObjectMove*)object;
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove* oldFirst =
        *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0);
    if (*getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0) != moveObject) {
        *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0) = moveObject;
        for (s32 i = 1; i < 3; ++i) {
            if (moveObject ==
                *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, i)) {
                *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, i) = oldFirst;
                break;
            }
        }
    }
}

extern "C" void processFieldEffects__Q22cf13CfGameManagerFv() {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0);
    cf::CfObjectMove* oldPlayers[3];
    oldPlayers[0] = *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0);
    oldPlayers[1] = *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 1);
    oldPlayers[2] = *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 2);
    UnkClass_8009ECB0* data = (UnkClass_8009ECB0*)CtrlObjectParam_GetSlotTableBase();
    s32* requestedIds = getField04Ptr__Q22cf13CfGameManagerFv(data);
    for (s32 destination = 0; destination < 3; ++destination) {
        if (requestedIds[destination] != 0) {
            for (s32 source = 0; source < 3; ++source) {
                cf::CfObjectMove* player = oldPlayers[source];
                if (player != nullptr && requestedIds[destination] ==
                                             getItemId__Q22cf13CfGameManagerFv(
                                                 reinterpret_cast<ItemListSubobject*>(player))) {
                    *getPlayerSlotPtr__Q22cf13CfGameManagerFv(
                        manager->unk94, destination) = oldPlayers[source];
                    goto nextDestination;
                }
            }
        } else {
            *getPlayerSlotPtr__Q22cf13CfGameManagerFv(
                manager->unk94, destination) = nullptr;
        }
nextDestination:
        ;
    }
}

extern "C" void func_80082C48__Q22cf13CfGameManagerFv(
    cf::CfObjectMove* player) {
    cf::CfGameManager* manager = cf::CfGameManager::getInstance();
    cf::CfObjectMove* previous = *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0);
    *getPlayerSlotPtr__Q22cf13CfGameManagerFv(manager->unk94, 0) = player;

    Unk82C48Object* object = static_cast<Unk82C48Object*>(
        getCfObjectPc__FPQ22cf12CfObjectMove(player));
    void* resource = CfRes_getE14();
    void* system = Selector_GetInstance();
    Selector_ReinitState((cf::CfObjectSelectorData*)system, (u32)object, (u32)resource);
    if (object != nullptr) {
        gmInitArg = getItemId__Q22cf13CfGameManagerFv(
            reinterpret_cast<ItemListSubobject*>(player));
        CfObjectMove_setModelListLock((cf::CfObjectMove*)(reinterpret_cast<u8*>(object) + 0x3E9C), 1);
        Selector_GetInstance();
        Selector_GetInstance()->setFloatPair(lbl_eu_80666558);
        void* data = CtrlObjectParam_GetSlotTableBase();
        u16 value = getItemId__Q22cf13CfGameManagerFv(
            reinterpret_cast<ItemListSubobject*>(
                reinterpret_cast<u8*>(object) + 0x3E9C));
        CtrlObjectParam_MoveValueToHead(data, value);
        object->tbl[0x600 / 4](object);
        if (previous != nullptr) {
            Unk82C48Object* previousObject =
                reinterpret_cast<Unk82C48Object*>(previous);
            if (previousObject != nullptr) {
                previousObject = reinterpret_cast<Unk82C48Object*>(
                    reinterpret_cast<u8*>(previousObject) - 0x3E9C);
            }
            previousObject->tbl[0x604 / 4](previousObject);
        }
    }
}

namespace cf {

CfObjectMove* CfGameManager::getPlayer(int playerIndex) {
    return *getPlayerSlotPtr__Q22cf13CfGameManagerFv(getInstance()->unk94, playerIndex);
}
} // namespace cf


extern "C" cf::CfObjectMove* getPlayerContainerForCam__Q22cf13CfGameManagerFv() {
    cf::CfGameManager* gameManager = cf::CfGameManager::getInstance();
    ItemListManager* itemManager = getListB28__Fv();
    UnkF8C0Node iterator;
    copyItemSourceNode__Q22cf13CfGameManagerFv(
        &iterator, reinterpret_cast<const UnkF8C0Source*>(itemManager));
    UnkF8C0Node previous;
    UnkF8C0Node end;
    while ((checkFlagEquality__Q22cf13CfGameManagerFv(&end, itemManager),
            compareFlagValues__Q22cf13CfGameManagerFv(
                &iterator.field_0x0, &end.field_0x0))) {
        ItemListSubobject* object =
            *getObjectNodePtr__Q22cf13CfGameManagerFv(&iterator);
        if (gmInitArg ==
            getItemId__Q22cf13CfGameManagerFv(object)) {
            return reinterpret_cast<cf::CfObjectMove*>(object);
        }
        linkItemNode__Q22cf13CfGameManagerFv(&previous, &iterator, 0);
    }
    return *getPlayerSlotPtr__Q22cf13CfGameManagerFv(gameManager->unk94, 0);
}

extern "C" u32 updatePlayerCameraLink__Q22cf13CfGameManagerFv(s32 playerIndex, u32 value) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(playerIndex);
    CfPlayerComposite* composite = static_cast<CfPlayerComposite*>(player);
    if (composite != nullptr) {
        cf::UnkClass_CActorParam15E0* data =
            composite->CActorParam_getStatusTable();
        if (data != nullptr) {
            return cleanupPlayerEffectList__Q22cf13CfGameManagerFv(data, value);
        }
    }
    return 0;
}


cf::CActorParamStatusTable* cf::CActorParam::CActorParam_getStatusTable() {
    return *reinterpret_cast<cf::CActorParamStatusTable**>(reinterpret_cast<u8*>(this) + 0x15E0);
}

  // DEBT(callcast): retail passes only r3 to Counter_TestBit; canonical arity differs (LOSTFIX proof)
void cf::CfGameManager::cleanupPlayerEffectList() { ((CounterTestBitNoArg)Counter_TestBit)(this); }


extern "C" u32 isEffectListEmpty__Q22cf13CfGameManagerFv(s32 playerIndex, u32 value) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(playerIndex);
    CfPlayerComposite* composite = static_cast<CfPlayerComposite*>(player);
    if (composite != nullptr) {
        cf::UnkClass_CActorParam15E0* data =
            composite->CActorParam_getStatusTable();
        if (data != nullptr) {
            return IdTable_SumValues((CUnkObj8025FB10*)data, (int)value);
        }
    }
    return 0;
}

extern "C" bool isPlayerReadyForEvent__Q22cf13CfGameManagerFv(s32 playerIndex,
                                                        bool requireFlag) {
    bool result = false;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(playerIndex);
    if (player != nullptr && player->CfObject_isMoveActiveNow()) {
        if (requireFlag &&
            !isObjectFlagMaskSet__Q22cf13CfGameManagerFv(player, 0x100000)) {
            return false;
        }
        if (cfCam_loadUnkC4(player)) {
            result = true;
        }
    }
    return result;
}


extern "C" bool isObjectFlagMaskSet__Q22cf13CfGameManagerFv(const cf::CfObject* data, u32 mask) {
    return (data->mFlags68 & mask) != 0;
}

extern "C" bool isPlayerInEventRange__Q22cf13CfGameManagerFv() {
    bool result = false;
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(
        getPlayerContainerForCam__Q22cf13CfGameManagerFv());
    if (cf::CfGameManager::isGlobalCamFlagSet(0x4000000)) {
        return false;
    }
    if (actor != nullptr &&
        CfObject_isMoveActiveNow__Q22cf12CfObjectMoveFv(&static_cast<cf::CfObjectMove&>(*actor)) &&
        isObjectFlagMaskSet__Q22cf13CfGameManagerFv(&static_cast<cf::CfObjectMove&>(*actor), 0x100000)) {
        u32 state = cfCam_loadUnkC4(&static_cast<cf::CfObjectMove&>(*actor));
        if (state != 0) {
            if (isField4ECFlag16__Q22cf13CfGameManagerFv(state)) {
                result = false;
            } else if (actor->CActorParam_getHp() <= 0.0f) {
                result = false;
            } else if (testAnimMoveBit(state) ||
                       cfCam_getBit1_4EC(reinterpret_cast<const void*>(state))) {
                if (!isField4ECFlag07__Q22cf13CfGameManagerFv(state)) {
                    result = true;
                }
            }
        }
    }
    return result;
}


u32 cf::CfGameManager::isField4ECFlag16() {
    return (field_0x4EC >> 16) & 1;
}


u32 cf::CfGameManager::isField4ECFlag07() {
    return (field_0x4EC >> 7) & 1;
}

extern "C" bool func_80083118__Q22cf13CfGameManagerFv(int playerIndex) {
    bool result = false;
    cf::CfObjectActor* actor =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(playerIndex));
    if (actor != nullptr &&
        CfObject_isMoveActiveNow__Q22cf12CfObjectMoveFv(&static_cast<cf::CfObjectMove&>(*actor)) &&
        isObjectFlagMaskSet__Q22cf13CfGameManagerFv(&static_cast<cf::CfObjectMove&>(*actor), 0x100000)) {
        u32 state = cfCam_loadUnkC4(&static_cast<cf::CfObjectMove&>(*actor));
        if (state != 0) {
            if (isField4ECFlag16__Q22cf13CfGameManagerFv(state) ||
                isStateFlag20Set__Q22cf13CfGameManagerFv(reinterpret_cast<const u8*>(state))) {
                float duration = actor->CActorParam_getDamageScale() *
                                 static_cast<float>(getStateTimer532__Q22cf13CfGameManagerFv(
                                     reinterpret_cast<const u8*>(state))) /
                                 100.0f;
                if (actor->CActorParam_getHp() - duration <= 0.0f) {
                    return false;
                }
            } else if (actor->CActorParam_getHp() <= 0.0f) {
                result = false;
            } else {
                result = !isField4ECFlag07__Q22cf13CfGameManagerFv(state);
            }
        }
    }
    return result;
}


extern "C" u32 isStateFlag20Set__Q22cf13CfGameManagerFv(const u8* data) {
    return (*reinterpret_cast<const u32*>(data + 0x4EC) >> 20) & 1;
}



extern "C" s32 getStateTimer532__Q22cf13CfGameManagerFv(const u8* data) {
    return *reinterpret_cast<const s16*>(data + 0x532);
}


UnkClass_80083298* cf::CfGameManager::getGameSubManager() {
    return getInstance()->unk90;
}

void cf::CfGameManager::getEventHalfwordPair(u16* first, u16* second) {
    cf::CfGameManager::getInstance();
    *first = gmGlobalFlag42;
    *second = gmGlobalFlag44;
}


void cf::CfGameManager::tickGameManager() {
    getInstance()->func_8007C8C8();
}


void cf::CfGameManager::syncGameTime(u32 first, u32 second) {
    bool active = KyoshinHeap_GetField58();
    if (active) {
        CfRes_callFunc_67E78();
        CfRes_callFunc_67FE0();
        KyoshinHeap_Reset78Stage();
        UnkRes866A0* data = CfRes_getInstPtrBC();
        CfRes_delegateCleanup(data);
        CfRes_initStruct_64994(data);
    }
    u32 packed = Tok_Pack08(first, second);
    KyoshinHeap_Reset58Stage();
    func_80084CA4__Q22cf13CfGameManagerFv(first, second, 1, false);
    CfRes_clearE28Mask(0x2000);
    cf::CfGameManager::queueCameraRequest(0x27, 0, packed, 0, 0);
    cf::CfGameManager::queueCameraRequest(1, 0, packed, 0, 0);
    cf::CfGameManager::queueCameraRequest(0x28, first, second, 0, 0);
    cf::CfGameManager::queueCameraRequest(2, first, second, 0, 0);
    mMapName.format(&lbl_eu_804FB824[0xA8], first, second);
    s32 lower = static_cast<s32>(getGlobalWord64188__Q22cf13CfGameManagerFv());
    s32 upper = static_cast<s32>(getGlobalWord64184__Q22cf13CfGameManagerFv());
    linkEffectObjects__Q22cf13CfGameManagerFv(
        this, reinterpret_cast<void*>(first), reinterpret_cast<void*>(second));
    s32 value = static_cast<s32>(getGlobalWord64184__Q22cf13CfGameManagerFv());
    setGlobalByte64298__Q22cf13CfGameManagerFv(
        value == lower || value == upper);
    cf::CfGameManager::queueCameraRequest(10, 0, packed, 0, 0);
}

extern "C" u32 getGlobalWord64188__Q22cf13CfGameManagerFv() {
    return gCachedFldMapRow;
}

u32 cf::CfGameManager::getGlobalWord64188() { return gCachedFldMapRow; }


extern "C" u32 getGlobalWord64184__Q22cf13CfGameManagerFv() {
    return lbl_eu_80664184;
}

u32 cf::CfGameManager::getGlobalWord64184() { return lbl_eu_80664184; }


extern "C" void setGlobalByte64298__Q22cf13CfGameManagerFv(u32 value) {
    gFixedMapItemFlag = value;
}

void cf::CfGameManager::setGlobalByte64298(u32 value) { gFixedMapItemFlag = value; }

extern "C" void clearGlobalState__Q22cf13CfGameManagerFv(u32 first, u32 second,
                                                        bool special) {
    cf::CfGameManager::getInstance();
    if (CfRes_getE24Bit18() || CfRes_checkFlags_2000400() ||
        isFlag20Set__Q22cf13CfGameManagerFv()) {
        return;
    }
    if (special && gmGlobalFlag42 == 24 && gmGlobalFlag44 == 1) {
        return;
    }
    bool active = isFlag10Set__Q22cf13CfGameManagerFv();
    if (!active || special) {
        CfRes_callFunc_67E78();
        func_80084CA4__Q22cf13CfGameManagerFv(first, second, 1, false);
        togglePauseFlag__Q22cf13CfGameManagerFv(0x10000, special);
    }
    enableFlag10__Q22cf13CfGameManagerFv();
}


bool cf::CfGameManager::isFlag20Set() {
    return (gmGameFlags & 0x20) != 0;
}


bool cf::CfGameManager::isFlag10Set() {
    return (gmGameFlags & 0x10) != 0;
}


void cf::CfGameManager::enableFlag10() {
    gmGameFlags |= 0x10;
}


extern "C" void toggleFlag10__Q22cf13CfGameManagerFv(u32 first, u32 second,
                                                        u32 third) {
    cf::CfGameManager::getInstance();
    if (!isFlag20Set__Q22cf13CfGameManagerFv()) {
        func_80084CA4__Q22cf13CfGameManagerFv(first, second, third, true);
    }
    u32 packed = CfRes_packThreeFields(first, second, third);
    if (gmQueuedEventCount != 0 && gmQueuedEventCount != packed) {
        CfRes_callFunc_67E78();
        CfRes_callFunc_67FE0();
    }
    gmQueuedEventCount = packed;
    enableFlag20__Q22cf13CfGameManagerFv();
}


void cf::CfGameManager::enableFlag20() {
    gmGameFlags |= 0x20;
}

extern "C" void func_8008360C__Q22cf13CfGameManagerFv() {
    cf::CfGameManager::getInstance();
    if (!testResInfoFlag(0x400)) {
        s32 byteOffset;
        UnkClass_8009ECB0* data = (UnkClass_8009ECB0*)CtrlObjectParam_GetSlotTableBase();
        s32* values = getField04Ptr__Q22cf13CfGameManagerFv(data);
        CfRes_getInstanceField();
        byteOffset = 0;
        for (s32 i = 0; i < 13; ++i, byteOffset += 4) {
            s32 value = values[byteOffset >> 2];
            if (0 >= value) {
                continue;
            }
            if (8 < value) {
                continue;
            }
            {
                CfResStackObject resource;
                    func_80080F48__Q22cf13CfGameManagerFv(
                        static_cast<u16>(value), &resource, true, true);
                    u32 handle = CfRes_packFourFields(8, value, 0, 0);
                    if (CfRes_lookupLocalIndex(handle) == -1) {
                        CfRes_tryDelegateLoad1(handle, 6);
                    }
                    void* field = CfRes_getField18(&resource);
                    if (field != nullptr) {
                        u32 first = CfRes_extractBits20_7(field);
                        CfRes_extractBits10_10(field);
                        u32 packed =
                            packTwoFieldIds__Q22cf13CfGameManagerFv(first, 1);
                        if (CfRes_lookupLocalIndex(packed) == -1) {
                            CfRes_tryDelegateLoad1(packed, 6);
                        }
            }
        }
    }
    }
    CfRes_setE28Mask(0x400);
}


extern "C" u32 packTwoFieldIds__Q22cf13CfGameManagerFv(u32 first, u32 second) {
    u32 result = first << 20;
    result |= 0x58000000;
    return (second << 10) | result;
}


extern "C" void func_8008372C__Q22cf13CfGameManagerFv(
    void* first, void* second, u32 value) {
    // OR-combined guard: reproduces retail's beq-over-b on the second disjunct
    // (MWCC_CASES CTutorialList/rfc-port pattern; goto-gate form folds to bne).
    if (CfRes_checkFlags_2000400() || CfRes_getE24Bit18()) {
        return;
    }
    {
        if (first == nullptr) {
            return;
        }
        if (second == nullptr) {
            return;
        }

        cf::CfGameManager* manager = cf::CfGameManager::getInstance();
        if (isControllerReady__Q22cf13CfGameManagerFv() &&
            manager->field_0x86 != 1) {
            clearFieldFlagsA__Q22cf13CfGameManagerFv();
            manager->field_0x86 = 1;
        } else if (!isControllerReady__Q22cf13CfGameManagerFv() &&
                   manager->field_0x86 != 2) {
            clearFieldFlagsA__Q22cf13CfGameManagerFv();
            manager->field_0x86 = 2;
            first = second;
        } else if (value != gmGlobalFlag50) {
            clearFieldFlagsA__Q22cf13CfGameManagerFv();
            first = isControllerReady__Q22cf13CfGameManagerFv() ? first : second;
            manager->field_0x86 = isControllerReady__Q22cf13CfGameManagerFv()
                                      ? CF_PAD_SYNC_READY
                                      : CF_PAD_SYNC_NOT_READY;
        } else {
            first = isControllerReady__Q22cf13CfGameManagerFv() ? first : second;
        }

        if (cfCam_getE24Bit6() == 0) {
            gmGlobalFlag50 = value;
            CfScript_LoadSlot1(reinterpret_cast<const char*>(first));
            CfScript_FlagSlot1();
            enableGameFlag__Q22cf13CfGameManagerFv(8);
        }
        enableFlag40__Q22cf13CfGameManagerFv();
    }
}


void cf::CfGameManager::enableFlag40() {
    gmGameFlags |= 0x40;
}

extern "C" void notifyFieldChange__Q22cf13CfGameManagerFv(const char* text) {
    writeBdatTextEntry__Q22cf13CfGameManagerFv(&gmBdatNameText, text);
    if (!isFlag010000Set__Q22cf13CfGameManagerFv() && text != nullptr && CfScript_LoadSlot2(text)) {
        CfScript_FlagSlot2();
        enableGameFlag__Q22cf13CfGameManagerFv(0x8000);
    }
}


// func_800838F4 - battle-start presentation driver. mode selects which screen
// region gets the tint/color refresh (0 = none, 1/2 = the two sub-screens);
// `value` is the fade factor stored back into the manager.
extern "C" void func_800838F4__Q22cf13CfGameManagerFv(u32 mode, u32 first,
                                                        u32 second, u32 third,
                                                        u32 fourth, float value) {
    cf::CfGameManager* mgr = cf::CfGameManager::getInstance();
    if (mgr->isGlobalCamFlagSet(4)) {
        return;
    }
    func_80084CA4__Q22cf13CfGameManagerFv(first, second, 1, false);
    if (cf::CBattleManager::getInstance() != nullptr) {
        if (((cf::CBattleManager*)nullptr)->CBattleMan_FetchVisionObj() != nullptr) {
            // battle+0x219C is CBattleManager::mVision (CBattleManager.hpp).
            cf::CVision* sub = reinterpret_cast<cf::CVision*>(
                getDataArray219C__Q22cf13CfGameManagerFv(
                    reinterpret_cast<u8*>(cf::CBattleManager::getInstance())));
            sub->teardownVisionFx(1);
            CfRes_getE14();
            Scn_SetTimeScale(reinterpret_cast<CScn*>(CfRes_getE14()), 1.0f);
        }
    }
    cf::CfGameManager::enablePadFlags(0x1FE01EFF, false);

    if (mode == 0) {
        ml::CCol4 bufA;
        CfRes_getE14();
        cfCam_copyBlock16(&bufA, Scn_QueryUnk80State(reinterpret_cast<CScn*>(CfRes_getE14())));
        ml::CCol4 cand(1.0f, 1.0f, 1.0f, 1.0f);
        if (compareFloatVectors__Q22cf13CfGameManagerFv(&bufA, &cand)) {
            ml::CCol4 hit(1.0f, 1.0f, 1.0f, 1.0f);
            cf::CfGameManager::func_8008566C(0x1e, &hit, 1);
        } else {
            ml::CCol4 miss(0.0f, 0.0f, 0.0f, 1.0f);
            cf::CfGameManager::func_8008566C(0, &miss, 1);
        }
        CfSoundMan_StopAllModes(0);
    } else if (mode == 1) {
        ml::CCol4 bufA;
        CfRes_getE14();
        cfCam_copyBlock16(&bufA, Scn_QueryUnk80State(reinterpret_cast<CScn*>(CfRes_getE14())));
        ml::CCol4 cand(1.0f, 1.0f, 1.0f, 1.0f);
        if (compareFloatVectors__Q22cf13CfGameManagerFv(&bufA, &cand)) {
            ml::CCol4 hit(1.0f, 1.0f, 1.0f, 1.0f);
            cf::CfGameManager::func_8008566C(0x1e, &hit, 1);
        } else {
            ml::CCol4 miss(0.0f, 0.0f, 0.0f, 1.0f);
            cf::CfGameManager::func_8008566C(0x1e, &miss, 1);
        }
        CfSoundMan_StopAllModes(0x1c);
        cf::CfGameManager::queueCameraRequest(0x18, 0, 0, 0, 0);
    } else if (mode == 2) {
        cf::CfGameManager::queueCameraRequest(6, 0x23, 0, 0, 0);
        cf::CfGameManager::queueCameraRequest(0x21, 0x1c, 0, 0, 0);
        ml::CCol4 tint(0.0f, 0.0f, 0.0f, 1.0f);
        cf::CfGameManager::func_8008566C(0x1e, &tint, 0);
        cf::CfGameManager::queueCameraRequest(0x18, 0, 0, 0, 0);
    }

    cf::CfGameManager::disableFlag20();
    gmQueuedEventCount = 0;
    CfRes_callFunc_67E78();
    CfRes_callFunc_67FE0();
    enableGameFlag__Q22cf13CfGameManagerFv(4);
    disableGameFlag__Q22cf13CfGameManagerFv(0x80);
    cf::CfGameManager::queueCameraRequest(0xb, first, second, 0, 0);
    copyVec3Words(reinterpret_cast<ml::CVec3*>(&mgr->field_0xC),
                  reinterpret_cast<const ml::CVec3*>(first));

    // Fade-factor bookkeeping: zero the halfword mirrors, compare the incoming
    // factor against the shared threshold and stash it in the manager.
    float threshold = 360.0f;
    gmFlagPairs48[0] = 0;
    gmFlagPairs4C[0] = 0;
    struct Mgr24View {
        u8 pad[8];
        float value24;
    };
    bool hitSlot = false;
    if (threshold == value) {
        cf::CfObjectMove** slot = getPlayerSlotPtr__Q22cf13CfGameManagerFv(mgr->unk94, 0);
        if (*slot != nullptr) {
            hitSlot = true;
        }
    }
    float out = value;
    if (hitSlot) {
        cf::CfObjectMove** slot = getPlayerSlotPtr__Q22cf13CfGameManagerFv(mgr->unk94, 0);
        // Slot owner: cf::CfObject owns 0xD8 (getScaledAngle, ()->float).
        out = static_cast<cf::CfObject*>(*slot)->CfObject_getScaledAngle();
    }
    reinterpret_cast<Mgr24View*>(&mgr->field_0x1C)->value24 = out;

    CfScript_MakeName(mgr->mScriptName.mString,
                  reinterpret_cast<const char*>(first),
                  reinterpret_cast<const char*>(second),
                  reinterpret_cast<const char*>(fourth));
    copyBdatTextEntryFull__Q22cf13CfGameManagerFv(&gmBdatTextEntries[0],
                                           &gmBdatTextEntries[1]);
    cfCam_syncFollowD();
}


extern "C" void* getDataArray219C__Q22cf13CfGameManagerFv(u8* data) { return data + 0x219C; }


extern "C" bool compareFloatVectors__Q22cf13CfGameManagerFv(const ml::CCol4* first,
                                                        const ml::CCol4* second) {
    bool equal = false;
    if (first->r == second->r && first->g == second->g &&
        first->b == second->b && first->a == second->a) {
        equal = true;
    }
    return equal;
}


void cf::CfGameManager::disableFlag20() {
    gmGameFlags &= ~0x20;
}


extern "C" BdatTextEntry* copyBdatTextEntryFull__Q22cf13CfGameManagerFv(
    BdatTextEntry* destination, const BdatTextEntry* source) {
    destination->textLength = strlen(source->text);
    strcpy(destination->text, source->text);
    destination->secondaryTextLength = strlen(source->secondaryText);
    strcpy(destination->secondaryText, source->secondaryText);
    volatile float* destinationValue = &destination->value;
    const volatile u8* sourceEnabled = &source->enabled;
    *destinationValue = source->value;
    destination->enabled = *sourceEnabled;
    return destination;
}


extern "C" void queueSceneEventA__Q22cf13CfGameManagerFv(
    u32 first, u32 second, u32 third, u32 fourth, float value) {
    func_800838F4__Q22cf13CfGameManagerFv(0, first, second, third, fourth, value);
}

extern "C" void queueSceneEventB__Q22cf13CfGameManagerFv(u32 first, u32 second,
                                                        u32 third, u32 fourth,
                                                        float value) {
    CUICfManager_setFlagState(0);
    func_800838F4__Q22cf13CfGameManagerFv(1, first, second, third, fourth, value);
}

extern "C" void queueSceneEventC__Q22cf13CfGameManagerFv(
    u32 first, u32 second, u32 third, u32 fourth, u32 fifth, u32 sixth,
    u32 seventh, u32 eighth, float value) {
    CUICfManager_setFlagState(0);
    cf::CfGameManager::getInstance();
    gmFlagPairs48[1] = seventh;
    gmFlagPairs48[0] = fifth;
    gmFlagPairs4C[0] = sixth;
    gmFlagPairs4C[1] = eighth;
    func_800838F4__Q22cf13CfGameManagerFv(2, first, second, third, fourth, value);
    enableGameFlag__Q22cf13CfGameManagerFv(0x80000);
    resetPlayerEffectsB__Q22cf13CfGameManagerFv(fifth, sixth, lbl_eu_8066653C);
}


extern "C" void resetPlayerEffectsA__Q22cf13CfGameManagerFv() {
    for (s32 i = 0; i < 3; ++i) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            clearObjectMask__Q22cf13CfGameManagerFv(player, 0x10000000);
            player->CfObject_syncModelRate(1.0f);
            CfObjectMove_setMoveSpeedGated(player, lbl_eu_80666538);
        }
    }
    cf::CfGameManager::checkAvailableValue(28);
}


extern "C" void resetPlayerEffectsB__Q22cf13CfGameManagerFv(u32 objectValue,
                                                        u32 triggerFirstPlayer,
                                                        float value) {
    for (s32 i = 0; i < 3; ++i) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            if (objectValue != 0) {
                UnkClass_800817BC* object =
                    createBattleActor__Q22cf13CfGameManagerFv(objectValue, 0);
                if (object != nullptr) {
                    bindPartnerO_((cf::CfObjectEff*)object, (u8*)player, (u8*)0);
                }
            }
            if (triggerFirstPlayer && i == 0) {
                const ml::CVec3* playerValue = player->CfObject_getPosVector();
                CfSoundMan_PlayLinkedParam(1, triggerFirstPlayer, (u32)playerValue,
                              1.0f, 30.0f);
            }
            player->CfObject_syncModelRate(0.0f);
            CfObjectMove_setMoveSpeed(player, value);
        }
    }
}

extern "C" void triggerPlayerEffects__Q22cf13CfGameManagerFv(u32 objectValue,
                                                        bool triggerFirstPlayer,
                                                        float value) {
    for (s32 i = 0; i < 3; ++i) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != nullptr) {
            if (objectValue != 0) {
                UnkClass_800817BC* object =
                    createBattleActor__Q22cf13CfGameManagerFv(objectValue, 0);
                if (object != nullptr) {
                    setChildScl__(object, lbl_eu_80666564, 1.0f);
                    bindPartnerO_((cf::CfObjectEff*)object, (u8*)player, (u8*)0);
                }
            }
            if (triggerFirstPlayer && i == 0) {
                const ml::CVec3* playerValue = player->CfObject_getPosVector();
                CfSoundMan_PlayLinkedParam(1, triggerFirstPlayer, (u32)playerValue,
                              1.0f, 30.0f);
            }
            CfObjectMove_resetMoveSpeed(player);
            player->CfObject_syncModelRate(1.0f);
            CfObjectMove_setMoveSpeedGated(player, value);
        }
    }
}

void cf::CfGameManager::func_8008413C(u16, u32) {}

void cf::CfGameManager::func_80084654() {}


extern "C" void handleFieldTransition__Q22cf13CfGameManagerFv() {
    gmInstanceInline();
    bool active = gmInstance.unkAC != nullptr
                      ? CfRes_markKey(gmInstance.unkAC, 21)
                      : false;
    if (active) {
        ml::CCol4 value;
        value.r = 0.0f;
        value.g = 0.0f;
        value.b = 0.0f;
        value.a = 0.0f;
        cf::CfGameManager::func_8008566C(15, &value, 0);
    }
    gmGameFlags &= ~0x200;
    gmPauseFlags &= ~0x800;
    gmEnabledPadFlags |= 0xFFFFFFFF;
}

void cf::CfGameManager::processMapChange(u32 mask) {
    VoiceList* list = getGameMgr();
    VoiceListNode* node = list->end->next;
    while (node != list->end) {
        VoiceSource* source = node->value;
        u32 flags = source->flags_0x64;
        if ((flags & 0x18E) != 0 && (mask & flags) != 0) {
            VoiceAction* action = (VoiceAction*)MapFx_ResolveOwner(source);
            if (action != nullptr) {
                action->setVoiceActive(true);
            }
        }
        node = node->next;
    }
}


bool cf::CfGameManager::isFieldTransitionReady() {
    if ((gmGameFlags & 0x8000) != 0 && !CfScript_TestMask(0x20)) {
        return false;
    }
    return probeReadyLists();
}


bool cf::CfGameManager::isFieldBlockedByFlag() {
    if ((gmGameFlags & 0x48000) != 0) {
        if (CfScript_TestMask(0x20)) {
            return true;
        }
    }
    return false;
}


int cf::CfGameManager::isAnyFieldFlagSet() {
    return (gmGameFlags & 0x48000) != 0;
}

extern "C" void clearFieldFlagsA__Q22cf13CfGameManagerFv() {
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    u32 checkFlags = gmGameFlags;
    if (checkFlags & 0x40) {
        CfScript_ClearReq1();
        walkReslistByMask((UnkClass_800B07E8*)getInstance__Fv(), 0x10000000);
        u32 flags = gmGameFlags;
        manager->field_0x86 = 0;
        gmGameFlags = flags & ~0x40;
    }
}

// cf::CfGameManager::resetBattlePresentation - in-battle presentation reset: on the
// E24 bit-16 "title/battle setup" flag, resets the battle manager
// (party-gauge + 0x94 payload), clears the presentation masks, reloads the
// bdat event table, then either kicks the event-video UI or re-populates the
// file-event table through CtrlObjectParam_GetSlotTableBase / CtrlRemote_GetFileEventIds.
void cf::CfGameManager::resetBattlePresentation() {
    gmInstanceInline();
    if ((gmGameFlags & 0x10000) == 0) {
        return;
    }
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    // Only the last getInstance result is kept in a saved register (live
    // across the memset); the first two are consumed in scratch.
    if (cf::CBattleManager::getInstance() != nullptr) {
        cf::PartyGaugeSetClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>((u8*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194), 0);
        cf::CBattleManager* battle = (cf::CBattleManager*)cf::CBattleManager::getInstance();
        memset(&battle->unk94, 0, 0x100);
        battle->setPartyMaskFlag(2, 0);
    }
    MenuStateInitFlags();
    manager->func_8007D84C();
    gmGameFlags &= ~0x400000;
    gmPauseFlags &= ~0x100000;
    gmEventQueue.clear();
    gmFieldCountdown = 0.0f;
    lbl_eu_80663EDC = 0.0f;
    mineResetAll();
    evtTeardownActive();
    resetHelpManager(cf::CHelpManager::sInstance);
    CCharVoiceMan_ClearFieldFlag();
    if (NandQueueBusy() != 0) {
        gmInstanceInline();
        if (gmInstance.unkAC != nullptr) {
            CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 0x1E, 0, 0, 0, 0);
        }
    } else {
        for (s32 i = 1; i <= 13; ++i) {
            CtrlObjectParam_ActivateCharRow(CtrlObjectParam_GetCharEntry(static_cast<u16>(i)));
        }
        __dt__8023E448();
        CItem_rerankAllKinds();
        if (gCfNandRestoredEventFlag != 0) {
            // Retail materializes the resource-loaded test as a bool
            // (neg/or/rlwinm booleanize) before the short-circuit &&, so the
            // != result is captured in a local first.
            bool hasVisionPack = CtrlRemote_TouchBitByArg(0x3508) != 0;
            if (hasVisionPack && cf::CfGameManager::getQueuedFileEventCount() == 0) {
                u16 buffer[9];
                memset(buffer, 0, sizeof(buffer));
                buffer[0] = 4;
                buffer[1] = 9;
                buffer[2] = 10;
                cf::CfGameManager::func_8007F1FC(buffer, 1);
            }
        }
        UnkC1B4Data* video = reinterpret_cast<UnkC1B4Data*>(NandPartySnap());
        gmInitArg = (u16)CtrlObjectParam_GetSlotTableBase()[1];
        CtrlObjectParam_MoveValueToHead(CtrlObjectParam_GetSlotTableBase(), gmInitArg);
        CfFileEventIdsView* ids = CtrlRemote_GetFileEventIds();
        queueSceneEventA__Q22cf13CfGameManagerFv(
            ids->field_0x2, ids->field_0x0, reinterpret_cast<u32>(video),
            reinterpret_cast<u32>(ids->field_0x4), video->value_0xC);
        u16 eventDone = gCfNandRestoredEventFlag;
        gmPauseFlags =
            (eventDone != 0) ? (gmPauseFlags | 0x8000)
                             : (gmPauseFlags & ~0x8000);
        gCfNandRestoredEventFlag = 0;
    }
    gmGameFlags |= 0x100000;
    gmPauseFlags |= 0x20;
}


extern "C" void setPartyMaskFlag__Q22cf13CfGameManagerFv(UnkFlags84Data* data, u32 mask,
                                                        bool enable) {
    if (enable) data->flags_0x84 |= mask;
    else data->flags_0x84 &= ~mask;
}


extern "C" void clearPartyMaskFlag__Q22cf13CfGameManagerFv() {
    gmInstanceInline();
    if (gmInstance.unkAC != nullptr) {
        CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 12, 0, 0, 0, 0);
    }
    gmInstanceInline();
    if (gmInstance.unkAC != nullptr) {
        CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 4, 0, 0, 0, 0);
    }
}


void cf::CfGameManager::loadPartyResources(u32 value) {
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    if (manager->unkAC != nullptr) {
        CfRes_pushRec(reinterpret_cast<u32>(manager->unkAC), 6, static_cast<u16>(value), 0, 0, 0);
    }
}

// cf::CfGameManager::func_800853C8 - title/menu-reset hook: on the
// 0x40000 flag it resets volume/fade state and the bdat text area, then
// walks the item-list refreshing every object; the 0x40000-clear path
// just re-runs the list walk after an explicit event-tear-down.
void cf::CfGameManager::func_800853C8() {
    UnkArea70CE0* area = reinterpret_cast<UnkArea70CE0*>(gmResetWorkArea);
    if ((gmGameFlags & 0x40000) != 0) {
        gmInstanceInline();
        MenuSnd_SilenceByName_8986C(0, 0.0f);
        MenuSnd_StopSlot0Clear_9318(1, 0.0f);
        MenuSnd_StopSlot1_9424(0.0f);
        CfSoundMan_StopMaskedSlots(0x20, 0xf);
        UIWin_SweepQueue(0);
        CfScript_SleepReq2();
        if (gmInstance.field_0x88 != -1) {
            ml::CCol4 value;
            value.r = 0.0f;
            value.g = 0.0f;
            value.b = 0.0f;
            value.a = 1.0f;
            cf::CfGameManager::func_8008566C(0xf, &value, 1);
            gmGameFlags |= 0x100;
        }
        gmInstanceInline();
        if (gmInstance.unkAC != nullptr) {
            CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 6, 2, 0, 0, 0);
        }
        gmInstanceInline();
        if (gmInstance.unkAC != nullptr) {
            CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 0x12, 0, 0, 0, 0);
        }
        Scn_SetPalFixFlag((u8*)gmScene, 0);
    } else if ((gmGameFlags & 0x2000000) != 0 ||
               (gmGameFlags & 0x400) != 0) {
        evtUpdateSequenceKick();
    }

    gmPauseFlags |= 0x100000;
    gEventWindowFlags &= ~0x8000;
    area->entryA.field_0x0[0] = 0;
    area->entryA.field_0x20 = 0;
    area->entryA.field_0x24[0] = 0;
    area->entryA.field_0x44 = 0;
    area->entryA.field_0x50 = 0;
    area->entryA.field_0x70 = 0;
    area->entryA.field_0x74 = 0;
    area->entryA.field_0x94 = 0;
    area->entryB.field_0x0[0] = 0;
    area->entryB.field_0x20 = 0;
    area->entryB.field_0x24[0] = 0;
    area->entryB.field_0x44 = 0;
    MenuSnd_SetBalancePush_96A8(1, 1.0f, 0.0f);
    ItemListManager* list = getListB28__Fv();
    ItemListNode* node = list->sentinel->next;
    while (node != list->sentinel) {
        Unk80EE4Data* object = static_cast<Unk80EE4Data*>(
            getCfObjectPc__FPQ22cf12CfObjectMove(node->object));
        if (object != nullptr) {
            setGimmick(object, true);
            refreshGimmickObject(object);
        }
        node = node->next;
    }
    gmPauseFlags &= ~8;
}


// cf::CfGameManager::func_8008566C - screen-tint color update carrying hidden
// (first, vector, mode) arguments under the retail Fv name.
void cf::CfGameManager::func_8008566C(u32 first, const ml::CCol4* vec, u32 mode) {
    if ((gmPauseFlags & 0x1000000) != 0) {
        return;
    }
    if (mode != 0 && Scn_GetUnk80Handle(gmScene) != false && first != 0) {
        CTaskGameCamView* res =
            (CTaskGameCamView*)Scn_QueryUnk80State(gmScene); // cast: CfObjectMove.hpp's void* form is also in scope
        if (res->field_C <= ml::epsilon) {
            float temp[4];
            temp[0] = vec->r;
            temp[1] = vec->g;
            temp[2] = vec->b;
            temp[3] = vec->a;
            temp[3] = 0.0f;
            Scn_ReleaseUnk80(gmScene, 0, temp);
        }
    }
    if (first == 0 || mode != 0) {
        Scn_ReleaseUnk80(gmScene, first,
                      const_cast<float*>(&vec->r));
        return;
    }
    // Scale path: truncate the scaled RGBA floats to bytes and push them to
    // the tint block on unkAC.
    float scale = 255.0f;
    u8 rgba[4];
    rgba[0] = (u8)(s32)(scale * vec->r);
    rgba[1] = (u8)(s32)(scale * vec->g);
    rgba[2] = (u8)(s32)(scale * vec->b);
    rgba[3] = (u8)(s32)(scale * vec->a);
    gmInstanceInline();
    cf::CfGameManager* mgr = &gmInstance;
    if (mgr->unkAC != nullptr) {
        CfRes_pushRec(reinterpret_cast<u32>(mgr->unkAC), 0x10, first,
                      *reinterpret_cast<const u32*>(rgba), 0, 0);
    }
}


void* cf::CfGameManager::resetCameraManager() { return Scn_GetUnk80Handle(gmScene); }

int cf::CfGameManager::isSceneReadyForInput() {
    if (gmScene == nullptr) {
        return true;
    }
    return Scn_IsDefaultScale(gmScene);
}


bool cf::CfGameManager::isSceneActive() {
    if (gmScene == nullptr) {
        return false;
    }
    return Scn_IsScaleAtLeastOne(gmScene);
}


void cf::CfGameManager::cleanupMapEffects() {
    if (getGameSubManager() != nullptr && &getGameSubManager()->field_0xF0 != nullptr) {
        flushMpfBuffer__17UnkClass_8047BB54Fv(&getGameSubManager()->field_0xF0);
    }
}


extern "C" void updatePlayerContainers__Q22cf13CfGameManagerFv(u32 value) {
    updatePlayerContainersWalk(value);
}

// cf::CfGameManager::func_80085978 - mode-dependent global reset. With the
// argument set it runs the "enter" path: pad/camera/event teardown, per-slot
// resource resets, item-list virtual sweep and presentation reload; with it
// clear it runs the lighter reset path (pad-task fade, pad flag clears,
// conditional manager notifications). Both paths share the singleton guard
// blocks and end in the field_0x80000-conditional manager notification.
// Retail Fv symbol taking the mode flag directly in r3 (retail asm does
// `mr r31, r3` then tests it; script plugin calls it with a single bool).
extern "C" void func_80085978__Q22cf13CfGameManagerFv(int param) {
    // Retail reads E24 here for the gate bit only (not kept live across the
    // guard); the update below re-reads it.
    bool gateFunc10 = (gmGameFlags & 0x400000) != 0;
    gmInstanceInline();
    // Second E24 read feeds the update; masked form computed unconditionally,
    // overridden on the set path.
    u32 e24Now = gmGameFlags;
    u32 e24Next = e24Now & ~0x00400000;
    if (param != 0) {
        e24Next = e24Now | 0x00400000;
    }
    gmGameFlags = e24Next;
    if (param != 0) {
        // Enter path.
        if (gateFunc10) {
            CfRes_callFunc_67F10(0);
        }
        cf::CfPadTask::setInputDisableTime(2.0f);
        CPad* pad = gmCurrentPad;
        float zero = 0.0f;
        if (pad != nullptr) {
            *(u8*)(reinterpret_cast<u8*>(pad) + 0x58) = 0;
            *(float*)(reinterpret_cast<u8*>(pad) + 0x60) = zero;
            *(u8*)(reinterpret_cast<u8*>(pad) + 0x59) = 0;
            *(float*)(reinterpret_cast<u8*>(pad) + 0x64) = zero;
            *(float*)(reinterpret_cast<u8*>(pad) + 0x68) = zero;
            *(float*)(reinterpret_cast<u8*>(pad) + 0x6c) = zero;
        }
        UIBattleMarkFlags82();
        if (MiniMapHasGlobalData() == 0) {
            gmInstanceInline();
            if (gmInstance.unkAC != nullptr) {
                CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 6, 4,
                              0, 0, 0);
            }
            gmInstanceInline();
            if (gmInstance.unkAC != nullptr) {
                CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 0x20,
                              0, 0, 0, 0);
            }
        }
        bindPadSubobjects(1);
        if ((gmPauseFlags & 0x08000000) != 0) {
            gmInstanceInline();
            if (gmInstance.unkAC != nullptr) {
                CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 0x1f,
                              0, 0, 0, 0);
            }
            gmPauseFlags &= ~0x08000000;
        }
    } else {
        // Reset path.
        if (MiniMapHasGlobalData() != 0) {
            MiniMapResetLayoutAnims();
        }
        UIBattleRemoveAll(0);
        gmBaseTimeScale = 0.0f;
        if (gateFunc10) {
            CfRes_callFunc_67F10(0);
        }
        bindPadSubobjects(0);
        gmInstanceInline();
        if (gmInstance.unkAC != nullptr) {
            CfRes_markKey(reinterpret_cast<UnkClass_80085334*>(
                              gmInstance.unkAC),
                          0x20);
        }
        gmInstanceInline();
        if (gmInstance.unkAC != nullptr) {
            CfRes_markKey(reinterpret_cast<UnkClass_80085334*>(
                              gmInstance.unkAC),
                          0x15);
        }
        if ((gmGameFlags & 0x200) != 0) {
            gmGameFlags &= ~0x200;
        }
        if ((gmPauseFlags & 0x800) != 0) {
            gmPauseFlags &= ~0x800;
        }
        for (s32 i = 1; i <= 13; ++i) {
            CtrlObjectParam_ActivateCharRow(CtrlObjectParam_GetCharEntry(static_cast<u16>(i)));
        }

        // Item-list sweep through getEffOwner's flag view. Retail table
        // lbl_eu_80528600 (cf::CfObjectColl) has copyCollPosition at +0xB8;
        // call through the Coll tree (macro-included above) so MWCC emits a
        // no-arg bctrl (main-tree applyMoveOffset(vec,float) would load r4/f1).
        Func800B6BECList* list = (Func800B6BECList*)getReslistB48();
        Func800B6BECNode* node = list->head->next;
        while (node != list->head) {
            cf::CfObjectColl* obj =
                static_cast<cf::CfObjectColl*>(getEffOwner(node->object));
            if (obj != nullptr) {
                obj->copyCollPosition();
            }
            node = node->next;
        }
        gmFieldCountdown = lbl_eu_806669C8;
        CfSoundMan_StopSlotByMode(0, 0x1bb, 0xf);
    }

    // Shared tail: on E24 bit 0x80000 notify the manager, with different
    // call shapes depending on the mode argument.
    if ((gmGameFlags & 0x80000) != 0) {
        gmInstanceInline();
        if (param != 0) {
            if (gmInstance.unkAC != nullptr) {
                CfRes_markKey(reinterpret_cast<UnkClass_80085334*>(
                                  gmInstance.unkAC),
                              0x1c);
            }
        } else {
            if (gmInstance.unkAC != nullptr) {
                CfRes_pushRec(reinterpret_cast<u32>(gmInstance.unkAC), 0x1c,
                              0x28, 0, 0, 0);
            }
        }
    }
}

extern "C" void loadFieldPartyState__Q22cf13CfGameManagerFv(u32 first, u32 second) {
    gmWalkByName(0);
    gmEnabledPadFlags |= 0x600230;
    gmGameFlags |= 0x40000;
    gmPauseFlags |= 1;
    storeScaleSquare(lbl_eu_8066653C);
    cf::CfObjectMove* player = getPlayer__Q22cf13CfGameManagerFi(0);
    gmDispatchPair(player, 0);
    CfRes_callFunc_68110(0);
    gmInstanceInline();
    gmInstance.field_0x88 = static_cast<u16>(first);
    gmInstance.field_0x8A = static_cast<u16>(second);
    // Retail expands the helper here (static-init guard + the 3-player walk).
    updatePlayerContainersWalk(0);
    ArtsSelect_NotifyAll(nullptr);
}

// cf::CfGameManager::func_80085FB8 - battle/scene reset hook. Masks the
// enabled-input flags into every pad flagset, resets the camera/event
// managers, refreshes the party slot objects' 0x3E9C containers, then walks
// the item list refreshing each object before clearing the presentation bits.
void cf::CfGameManager::func_80085FB8() {
    gmInstanceInline();
    cf::CfGameManager* mgr = &gmInstance;

    // 0xFFA00000 - 0x231: keep-everything-except mask applied to all pads.
    u32 mask = gmEnabledPadFlags & 0xFF9FFDCF;
    gmEnabledPadFlags = mask;
    CPad* pad = gmCurrentPad;
    if (pad != nullptr) {
        pad->mPressedButtonFlags &= mask;
        pad->mTurboPressButtonFlags &= mask;
        pad->mReleasedButtonFlags &= mask;
        pad->mHeldButtonFlags &= mask;
        pad->mLongHoldButtonFlags &= mask;
        pad->mShortPressButtonFlags &= mask;
        gmPadData.mPressedButtonFlags &= mask;
        gmPadData.mTurboPressButtonFlags &= mask;
    }
    CfRes_callFunc_67FE0();
    CamEvtClearSlotBytes(mgr->unkB4);
    CamEvtSearchStateVal(0);
    func_801AAD08();
    gSoundSystemInitFlag = 0;
    getInstance__Fv();
    walkReslistByMask(nullptr, 0x10000);
    gmInstanceInline();
    gmGameFlags &= 0xFFFB7FFF;

    // Retail dispatches vtable slot 0x158 (CfObjectMove::setPointEnabled,
    // u32 arg) on each party slot object whose +0x64 word has bit 1 set.
    for (int i = 0; i < 3; ++i) {
        cf::CfObjectMove* slotObj = mgr->unk94[i];
        if (slotObj == nullptr || (slotObj->unk64 & 2) == 0) {
            continue;
        }
        slotObj->setPointEnabled(1);
    }

    getInstance__Fv();
    setTrackedTarget(0.0f, 0, 0);
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (!lookupWorkAtAddr(this)) {
        player = nullptr;
    }
    if ((gmPauseFlags & 0x20000000) == 0) {
        assignCameraTarget__Q22cf13CfGameManagerFv(reinterpret_cast<u32>(player));
    }
    CfObject* cam = this->getActiveCameraObject();
    if (cam != nullptr && player != nullptr) {
        // Slot-0x40 probe on the object at player+0x38 (mSubObj38): the
        // field player's sub-object answers the 0x400 flag query through
        // the same slot (CtrlPlayerSub3ED4::vf14, int(int)) that CtrlPc.cpp
        // uses for its mask-3 camera resets; on failure reset the
        // camera-event manager mode.
        CtrlPlayerSub3ED4* sub =
            reinterpret_cast<CtrlPlayerSub3ED4*>(*reinterpret_cast<void**>(reinterpret_cast<u8*>(player) + 0x38));
        if (sub->vf14(0x400) == 0) {
            cfCam_setClear04(cam, 3, 1);
        }
    }

    UnkClass_80083298* unk90 = cf::CfGameManager::getGameSubManager();
    if (unk90 != nullptr) {
        if (cf::CfGameManager::getGameSubManager() != nullptr) {
            flushMpfBuffer__17UnkClass_8047BB54Fv(
                &cf::CfGameManager::getGameSubManager()->field_0xF0);
        }
    }
    loadLayoutScales();
    ArtsSelect_NotifyAll(reinterpret_cast<void*>(1));
    if ((gmPauseFlags & 0x20000000) == 0) {
        ItemListManager* list = getListB28__Fv();
        ItemListNode* node = list->sentinel->next;
        while (node != list->sentinel) {
            Unk80EE4Data* object = static_cast<Unk80EE4Data*>(
                getCfObjectPc__FPQ22cf12CfObjectMove(node->object));
            if (object != nullptr) {
                setGimmick(object, true);
                refreshGimmickObject(object);
            }
            node = node->next;
        }
        // rlwinm mb=29,me=27 wrap mask: everything except bit 28.
        gmPauseFlags &= ~0x10000000;
    }
    // rlwinm mb=3,me=1 wrap mask: everything except bit 2.
    gmPauseFlags &= ~0x20000000;
}

extern "C" void processFieldLoad__Q22cf13CfGameManagerFv() {
    gmWalkByName(0);
    gmEnabledPadFlags |= 0x600230;
    storeScaleSquare(lbl_eu_8066656C);
    cf::CfObjectMove* player = getPlayer__Q22cf13CfGameManagerFi(0);
    gmDispatchPair(player, 0);
    CfRes_callFunc_68110(0);
    gmGameFlags |= 0x2000000;
    gmPauseFlags |= 1;
    gmInstanceInline();
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    if (manager->unkAC != nullptr) {
        CfRes_pushRec(reinterpret_cast<u32>(manager->unkAC), 0x13, 2, 0, 0, 0);
    }
    if (getUnk80664658() != 0) {
        GimDeactivateLocks(getUnk80664658());
    }
}


extern "C" void handleAreaChange__Q22cf13CfGameManagerFv(const char* name) {
    gmBdatNameText.textLength = std::strlen(name);
    std::strcpy(gmBdatNameText.text, name);
    if ((gmPauseFlags & 0x100000) == 0) {
        if (getFadeMenu() != nullptr) {
            triggerFadeMenu(getFadeMenu());
        }
        ml::FixStr<64> text(false);
        text.clear();
        text.format(&lbl_eu_804FB824[0xE9], name);
        evtStartSeqFromPath(&text, 0, 0);
    }
}


extern "C" void clearBattleFlagsAndQueue__Q22cf13CfGameManagerFv() {
    gmGameFlags &= ~0x2000000;
    loadLayoutScales();
    gmEnabledPadFlags &= ~0x600230;
    u32 enabledFlags = gmEnabledPadFlags;
    if (gmCurrentPad != nullptr) {
        gmCurrentPad->mPressedButtonFlags &= enabledFlags;
        gmCurrentPad->mTurboPressButtonFlags &= enabledFlags;
        gmCurrentPad->mReleasedButtonFlags &= enabledFlags;
        gmCurrentPad->mHeldButtonFlags &= enabledFlags;
        gmCurrentPad->mLongHoldButtonFlags &= enabledFlags;
        gmCurrentPad->mShortPressButtonFlags &= enabledFlags;
        gmPadData.mPressedButtonFlags &= enabledFlags;
        gmPadData.mTurboPressButtonFlags &= enabledFlags;
    }
    CfRes_callFunc_67FE0();
    cf::CfMapEffectManager::setPointEnabled(true);
    ItemListManager* manager = getListB28__Fv();
    Unk80EE4Data* object;
    ItemListNode* node = manager->sentinel->next;
    while (node != manager->sentinel) {
        object = (Unk80EE4Data*)getCfObjectPc__FPQ22cf12CfObjectMove(node->object);
        if (object != nullptr) {
            object->initGimmick(true);
            object->refreshGimmick();
        }
        node = node->next;
    }
    gmPauseFlags &= ~8;
}

extern "C" bool processEventQueueB__Q22cf13CfGameManagerFv() {
    bool result = evtIsBusyBitSet();
    gmInstanceInline();
    cf::CfGameManager* manager = &gmInstance;
    CScn* scene = gmScene;
    if (result && manager->unkB4 != nullptr) {
        void* object = Scn_FindCamItem(scene, -1);
        CamEvtCopyBlk(manager->unkB4, (CfCamEventCopySrc*)object);
    }
    if (Scn_GetUnk80Handle(gmScene) == nullptr) {
        result = true;
    }
    return result;
}

void cf::CfGameManager::handleBattleEnd() {
    gmGameFlags |= 0x400;
    UnkRes866A0* data = CfRes_getInstPtrBC();
    CfRes_cancelPendingRead(data->field_0x2C, data);
    data->field_0x4 = 0;
    data->field_0x8 = 0;
    data->field_0x28 = 0;
    data->field_0x0 = 0;
    data->field_0x24 = 0;
    data->field_0x20 = 0;
    KyoshinHeap_AllocNode(0x10, true);
}


void cf::CfGameManager::finalizeGameState() {
    gmInstanceInline();
    gmGameFlags &= ~0x400;
    CfRes_rolloverResFields();
}

// cf::CfGameManager::func_80086778 - one-time bdat table scan (guarded by the
// E35 flag). Loads the current bdat table (::cf::CfBdat::spLandmarkListFileData), walks a row range,
// tallies rows by the FD column byte, and for rows whose B3-column byte matches
// lbl_eu_80664184 spawns collision objects via createBdatCollisionObj and positions them
// with the func_800AC1xx collision helpers.
void cf::CfGameManager::func_80086778() {
    if (gmEventFlag35 != 0) {
        return;
    }
    Bdat_GetTable_AA34();
    void* bdat = ::cf::CfBdat::spLandmarkListFileData;
    int rowStart = (int)Bdat_GetRowBase_B41C(bdat);
    int rowCount = (int)Bdat_GetMaxRow_B1EC(bdat);
    gmEventFlag35 = 1;
    gmCounter36 = 0;
    gmCounter38 = 0;
    const char* base = lbl_eu_804FB824;
    u16 targetCode = (u16)lbl_eu_80664184;
    const float threshold = ml::epsilon;
    const float scale = ml::deg2rad;

    for (int i = 0; i < rowCount; ++i) {
        int row = rowStart + i;
        // Each bdat string-column result rides through a u32 local so MWCC
        // spills it to its own stack slot and re-extracts the byte/halfword
        // afterwards, matching retail's 0x8..0x2c spill pattern.
        u32 rawB3 = getBdatStringColumnValue(bdat, base + 0xb3, row);
        u32 rawFD = getBdatStringColumnValue(bdat, base + 0xfd, row);
        u8 code = (u8)rawB3;
        u8 v = (u8)rawFD;
        if (v == 0) {
            ++gmCounter36;
        } else if (v == 1) {
            ++gmCounter38;
        }
        if (code != targetCode) {
            continue;
        }
        ml::CVec3 v48;
        u32 raw106 = getBdatStringColumnValue(bdat, base + 0x106, row);
        v48.x = (s16)raw106;
        u32 raw10b = getBdatStringColumnValue(bdat, base + 0x10b, row);
        v48.y = (s16)raw10b;
        u32 raw110 = getBdatStringColumnValue(bdat, base + 0x110, row);
        v48.z = (s16)raw110;
        u32 raw115 = getBdatStringColumnValue(bdat, base + 0x115, row);
        float fD = (u16)raw115;
        u32 raw11b = getBdatStringColumnValue(bdat, base + 0x11b, row);
        float fE = (u16)raw11b;

        // Static member call: no this pointer is materialized, so r3 still holds
        // the previous getBdatStringColumnValue result when the bl issues -
        // the register inheritance retail relies on. The tail-call inside
        // createBdatCollisionObj leaks the bdat object back through r3.
        // gmSpawnMask8000's object is a collision object (CollObjSetupVecsState4/AC1BC
        // take cf::CfObjectColl*): dispatch the real slot-0x158 virtual
        // (CfObject::setPointEnabled) through the CfObject base, clear bit 16
        // of the +0x64 word (CfObject::unk64), and set the +0x158 flag
        // halfword (CfObjectColl::field_0x158) per the row kind.
        cf::CfObject* obj = reinterpret_cast<cf::CfObject*>(cf::CfGameManager::createBdatCollisionObj());
        if (obj == nullptr) {
            continue;
        }
        if (fD > threshold) {
            ml::CVec3 v3c(v48.x, v48.y + fE, v48.z);
            CollObjSetupVecsState4(obj, &v48, &v3c, fD);
        } else {
            u32 raw121 = getBdatStringColumnValue(bdat, base + 0x121, row);
            float fD2 = (u16)raw121;
            u32 raw127 = getBdatStringColumnValue(bdat, base + 0x127, row);
            float fE2 = (u16)raw127;
            u32 raw12d = getBdatStringColumnValue(bdat, base + 0x12d, row);
            ml::CVec3 v30(fD, fE, fE2);
            float radius = (u16)raw12d * scale;
            CollObjSetupRotBoxState4Timed((cf::CfObjectColl*)obj, &v48, &v30, radius);
        }
        ::CollObjPackResIdWords((cf::CfObjectColl*)obj, (u32)row, code);
        obj->setPointEnabled(0);
        obj->unk64 &= ~0x10000;
        u16& pointFlag = *reinterpret_cast<u16*>(reinterpret_cast<u8*>(obj) + 0x158);
        if (v == 0) {
            pointFlag |= 0x100;
        } else if (v == 1) {
            pointFlag |= 0x200;
        }
    }
}

void triggerVoiceDown(){ firstReslistB48(); }


void getVoiceSourcePtr()
{
    firstReslistB68();
}


void resetVoiceSystem(void){
    typedef cf::CfObject* (*NextReslistB48NoArg)();  // DEBT(callcast): retail calls nextReslistB48 with no r3 setup but owner decl takes an arg (LOSTFIX proof)
    ((NextReslistB48NoArg)nextReslistB48)();
}


VoiceSource* getVoiceSourceForSystem(VoiceSource* source)
{
    return (VoiceSource*)insertReslistB68((cf::CfObject*)source);
}


void* cf::CfGameManager::getGimmickListHead() { return getListB28__Fv(); }

void* cf::CfGameManager::getGimmickList() { return getReslistB48(); }

void cf::CfGameManager::getFirstGimmick() { getReslistB68(); }

void* cf::CfGameManager::spawnGimmickEntity() { return getReslistB88(); }


void* cf::CfGameManager::clearGimmickFlags() { return getReslistBE8(); }


int cf::CfGameManager::isGimmickActive(CfObjectMove* obj) { return lookupWorkAtAddr(obj); }

u32 cf::CfGameManager::getGlobalWord64184Dup() { return lbl_eu_80664184; }

u32 cf::CfGameManager::getGlobalPtr6409C() { return lbl_eu_8066409C; }

u32 cf::CfGameManager::getGlobalPtr640A8() { return (u32)::cf::CfBdat::spFldMapListFileData; }

u32 cf::CfGameManager::getGlobalWord640A4() { return (u32)::cf::CfBdat::spCurRouteListFileData; }

u32 cf::CfGameManager::getGlobalWord640F4() { return (u32)::cf::CfBdat::spItmWpnListFileData; }


int cf::CfGameManager::initPadSubSystem() { bdatTotalRows(); }


float cf::CfGameManager::updatePadState() { return CfT_PlayRateGet(); }

// cf::CfGameManager::func_80086B5C - battle-start pad/object reset. Refreshes
// the party-slot pair, optionally (flag != 0) rotates the slot index into the
// 0..0x17 ring and refreshes every gimmick object's 0x3E9C container, then
// pumps the pad manager a fixed number of frames (5, or 8/16 depending on
// arg1 % 3) before clearing the bit-26 presentation flag.
void cf::CfGameManager::func_80086B5C(int arg1, int arg2, int flag) {
    CfT_DispatchFrameCounts();
    u16 outA;
    u16 outB;
    CfT_PlayClockSnapshot(&outA, &outB);
    CfT_PlayClockAccumulate(arg1, arg2, 0);
    if (flag != 0) {
        gmPauseFlags |= 0x04000100;
        // Wrap arg1-3 into the 0..0x17 slot ring.
        int slot = arg1 - 3;
        if (slot < 0) {
            slot += 0x18;
        }
        if (slot >= 0x18) {
            slot -= 0x18;
        }
        CfT_PlayClockAccumulate((u16)slot, arg2, 0);
        // Refresh every gimmick object's 0x3E9C container.
        Func800B6BECList* list = getReslistB68();
        for (Func800B6BECNode* node = list->head->next; node != list->head;
             node = node->next) {
            void* rawObj = MapFx_ResolveOwner(node->object);
            if (rawObj == nullptr) {
                continue;
            }
            // +0x3E9C CfObjectMove subobject (CfObjectActor.cpp spells the
            // same (u8*)self + 16028): refresh it directly, then dispatch
            // its real slots 0x10 (CObjectState::setStateBitFlag) and 0x20
            // (CObjectState::clearStateFlags8).
            cf::CfObjectMove* container = reinterpret_cast<cf::CfObjectMove*>(
                reinterpret_cast<u8*>(rawObj) + 0x3E9C);
            CfObjectMove_setAnimModeArgs(reinterpret_cast<u8*>(container), 1, 0, -1, 1);
            container->setStateBitFlag(4);
            container->clearStateFlags8(0x1000);
        }
    }
    for (int i = 0; i < 5; ++i) {
        CfScript_UpdateMgr();
        gmDispatchPair(cf::CfGameManager::getPlayer(0), 1);
    }
    CfT_PlayClockAccumulate(arg1, arg2, 0);
    Func800B6BECList* list = getReslistB68();
    for (Func800B6BECNode* node = list->head->next; node != list->head;
         node = node->next) {
        void* rawObj = MapFx_ResolveOwner(node->object);
        if (rawObj == nullptr) {
            continue;
        }
        // Same +0x3E9C CfObjectMove subobject refresh as above.
        cf::CfObjectMove* container = reinterpret_cast<cf::CfObjectMove*>(
            reinterpret_cast<u8*>(rawObj) + 0x3E9C);
        CfObjectMove_setAnimModeArgs(reinterpret_cast<u8*>(container), 1, 0, -1, 1);
        container->setStateBitFlag(4);
        container->clearStateFlags8(0x1000);
    }
    gmPauseFlags &= ~0x00800000;
    // 8 pump frames when arg1 divides evenly by 3, else 16.
    int count = (arg1 % 3 == 0) ? 8 : 16;
    for (int i = 0; i < count; ++i) {
        CfScript_UpdateMgr();
        gmDispatchPair(cf::CfGameManager::getPlayer(0), 1);
    }
    gmPauseFlags &= ~0x04000000;
    setPresentationFlag__Q22cf13CfGameManagerFv(false);
}


void cf::CfGameManager::loadControllerConfigA() { CfT_PlayClockAdvanceFrame((u32)this); }


void cf::CfGameManager::loadControllerConfigB() { CfT_PlayClockAdvanceInt(); }


void cf::CfGameManager::getControllerValues(u16* first, u16* second) { CfT_PlayClockSnapshot(first, second); }


bool cf::CfGameManager::isControllerReady() { return CfT_FrameInWindow(); }


u32 cf::CfGameManager::getControllerWordA33C() { return CfT_FrameCountA(); }


u32 cf::CfGameManager::getControllerWordA37C() { return CfT_FrameCountB(); }


void cf::CfGameManager::getControllerWordA3BC() { CfT_FrameCountC(); }


void cf::CfGameManager::resetControllerState() { CfT_FrameCounterStore(); }


void cf::CfGameManager::clearControllerState() { CfT_FrameCounterLoad(); }


u32 cf::CfGameManager::getFieldD90Value() { return gCfTEventFrameCounter; }


u32 cf::CfGameManager::getCurrentSlotIndex() { return CfT_DispatchFrameCounts(); }

void cf::CfGameManager::enablePadFlags(u32 inputFlags, bool enable) {
    u32 enabledFlags = gmEnabledPadFlags & ~inputFlags;
    if (enable) {
        enabledFlags = gmEnabledPadFlags | inputFlags;
    }
    gmEnabledPadFlags = enabledFlags;

    if (gmCurrentPad == nullptr) {
        return;
    }
    if (enable) {
        return;
    }

    gmCurrentPad->mPressedButtonFlags &= enabledFlags;
    gmCurrentPad->mTurboPressButtonFlags &= enabledFlags;
    gmCurrentPad->mReleasedButtonFlags &= enabledFlags;
    gmCurrentPad->mHeldButtonFlags &= enabledFlags;
    gmCurrentPad->mLongHoldButtonFlags &= enabledFlags;
    gmCurrentPad->mShortPressButtonFlags &= enabledFlags;
    gmPadData.mPressedButtonFlags &= enabledFlags;
    gmPadData.mTurboPressButtonFlags &= enabledFlags;
}


extern "C" void setInputMaskByAmount__Q22cf13CfGameManagerFv(float amount) {
    cf::CfPadTask::setButtonDisableTime(amount);
    if (gmCurrentPad != nullptr && amount > 0.0f) {
        u32 enabledFlags = gmEnabledPadFlags;
        enabledFlags &= ~0x6006F0;
        gmCurrentPad->mPressedButtonFlags &= enabledFlags;
        gmCurrentPad->mTurboPressButtonFlags &= enabledFlags;
        gmCurrentPad->mReleasedButtonFlags &= enabledFlags;
        gmCurrentPad->mHeldButtonFlags &= enabledFlags;
        gmCurrentPad->mLongHoldButtonFlags &= enabledFlags;
        gmCurrentPad->mShortPressButtonFlags &= enabledFlags;
        gmPadData.mPressedButtonFlags &= enabledFlags;
        gmPadData.mTurboPressButtonFlags &= enabledFlags;
    }
}

u32 cf::CfGameManager::getEnabledInputFlags() {
    if (isSceneLoading()) {
        if (CMainMenu::isAnyMenuOpen() || getInstance__11CSysWinBuffFv() != nullptr ||
            CMenuPause::isInitialized()) {
            return 0xFFFFFFFF;
        }
    }
    return gmEnabledPadFlags;
}

bool cf::CfGameManager::isClassicController(s16 selector) {
    return CfPadTask::getDetectedPadType() == PAD_TYPE_CLASSIC;
}

CPad* cf::CfGameManager::getPad(int channel) {
    return &gmPadTable[channel & 7];
}

extern "C" void setPad__Q22cf13CfGameManagerFv(u32 channel, CPad* pad, u32 arg3) {
    gmPadTable[channel & 7] = *pad;
    if (gmActivePadChannel == 0xFFFFFFFF && channel <= 3 && arg3 != 0) {
        gmActivePadChannel = channel;
    }
}

namespace cf {

CPad* CfGameManager::getCurrentPad() {
    u32 channel = gmActivePadChannel;
    if (channel == 0xFFFFFFFF) {
        CPad* pad = gmCurrentPad;
        if (pad != 0) {
            return pad;
        }
        return gmPadTable;
    }
    CPad* pad = gmCurrentPad;
    if (pad != 0) {
        return pad;
    }
    return &gmPadTable[channel & 7];
}
} // namespace cf

namespace cf {

u32 CfGameManager::getCurrentPadChannel() {
    return gmActivePadChannel;
}
} // namespace cf

void cf::CfGameManager::setCurrentPadPtr(const CPad* pad, u32 channel) {
    if (pad != nullptr && gmActivePadChannel != 0xFFFFFFFF && gmActivePadChannel != channel) {
        return;
    }

    gmCurrentPad = const_cast<CPad*>(pad);
}

namespace cf {

CfPadData* CfGameManager::getCfPadData() {
    return &gmPadData;
}
} // namespace cf

bool cf::CfGameManager::isFlag010000Set() {
    return (gmPauseFlags & 0x100000) != 0;
}


bool cf::CfGameManager::isVisionPackLoaded() {
    return CtrlRemote_TouchBitByArg(0x3508) != 0;
}

extern "C" void updateVisionState__Q22cf13CfGameManagerFv(cf::CfGameManager* manager) {
    if (!BpsStateSingletonToInt() && !UIBattleHasPendingLoads() &&
        (gmPauseFlags & 0x01000000) == 0) {
        u32 flags = gmGameFlags;
        if ((flags & 0x31880) == 0x31880 && (flags & 0xAFA40704) == 0) {
            ++manager->unk8C;
            if (manager->unk8C >= 60) {
                UIBattleReleaseAll();
                manager->unk8C = 0;
            }
        } else {
            manager->unk8C = 0;
        }
    } else {
        manager->unk8C = 0;
    }
}

void cf::CfGameManager::dispatchObjectFunc52() {}


// Retail Fv symbol: callers leave r4 = name for slot 0x120; forced-name form
// keeps the Fv linker name while forwarding the live argument onto the real
// CfObject slot (findNodeMatrix alias, same arity, returns void* for the
// tail-call). CfObjectImplPc's vtable serves this entry at +0x68.
extern "C" void* dispatchObjectFunc52b__Q22cf13CfGameManagerFv(
    cf::CfGameManager* self, const char* name) {
    return self->field_0x4->CfObject_findNodeMatrix(name);
}


void cf::CfGameManager::dispatchObjectFunc53(u32 idx) {
    field_0x4->CfObject_getIndexedNodeMatrix(idx);
}

// Slot +0x124 base: retail returns nullptr from the real virtual member.
void* cf::CfObject::CfObject_getIndexedNodeMatrix(u32) const {
    return nullptr;
}


void cf::CfGameManager::dispatchObjectFunc48() {
    field_0x4->CfObject_getCurrentTarget();
}


// Retail Fv symbol: callers leave r4 = arg for slot 0x108; forced-name form
// keeps the Fv linker name while forwarding the live argument onto the real
// CfObject::setMoveTargetPtr slot. CfObjectImplPc's vtable serves this entry
// at +0x60.
extern "C" void dispatchObjectFunc46__Q22cf13CfGameManagerFv(
    cf::CfGameManager* self, void* arg) {
    self->field_0x4->CfObject_setMoveTargetPtr(arg);
}

void cf::CfObject::CfObject_setMoveTargetPtr(void*) {}


void cf::CfGameManager::dispatchObjectFunc56() {
    field_0x4->CfObject_getHeightDiff();
}


// Slot +0x130 base: retail returns the shared float const.
float cf::CfObject::CfObject_getHeightDiff() const {
    return 0.0f;
}


void cf::CfGameManager::dispatchObjectFunc58() {
    field_0x4->CfObject_getMoveRateScale();
}

u32* cf::CfObject::CfObject_getMoveRateScale() {
    return &gObjectMoveRateScale;
}


cf::CfObjectSub54* cf::CfGameManager::getObjectSub54Ptr() {
    return &field_0x4->mSubObj54;
}


void cf::CfGameManager::dispatchObjectFunc31() {
    field_0x4->CfObject_getMoveHeadAngle();
}


// Retail Fv symbol: callers leave f1 = value for slot 0xC4; forced-name form
// keeps the Fv linker name while forwarding the live argument onto the real
// CfObject::setMoveHeadAngle slot. CfObjectImplPc's vtable serves this entry
// at +0x4C.
extern "C" void dispatchObjectFuncC4__Q22cf13CfGameManagerFv(
    cf::CfGameManager* self, float value) {
    self->field_0x4->CfObject_setMoveHeadAngle(value);
}


void cf::CfGameManager::dispatchObjectFunc23() {
    field_0x4->CfObject_getPosVector();
}


// Retail Fv symbol: callers leave r4 = vec for UVF19; forced-name form keeps
// the Fv linker name while forwarding the live argument.
extern "C" void dispatchObjectFunc19__Q22cf13CfGameManagerFv(
    cf::CfGameManager* self, const ml::CVec3* vec) {
    self->field_0x4->CfObject_setMoveTargetVec(vec);
}


u32 cf::CfGameManager::getObjectFlags() {
    return mObjectFlags;
}


extern "C" void clearObjectMask8__Q22cf13CfGameManagerFv(UnkFlags8Data* data, u32 mask) {
    data->flags_0x8 &= ~mask;
}


void cf::CfGameManager::clearObjectFlagsAll() {
    mObjectFlags = 0;
}


extern "C" void toggleObjectMask8__Q22cf13CfGameManagerFv(UnkFlags8Data* data, u32 mask,
                                                        bool enable) {
    if (enable) data->flags_0x8 |= mask;
    else data->flags_0x8 &= ~mask;
}

extern "C" void sinit_80087470() {
    u8* base = gmResetWorkArea;
    SinitSingleton87470* object =
        reinterpret_cast<SinitSingleton87470*>(base + 0x10);
    gmEnabledPadFlags = 0xFFFFFFFF;
    object->field_0x4C = 0x20;
    object->self_0x40 = object;
    object->field_0x48 = 0;
    object->field_0x44 = 0;
    __register_global_object(object, reinterpret_cast<void*>(__dt__8008753C), base);

    gmGameFlags = 0;
    gmPauseFlags = 0;
    gmPresentationFlag2C = 0;

    *(volatile u8*)(base + 0x948) = 0;
    *(volatile u32*)(base + 0x968) = 0;

    *(volatile float*)(base + 0x96C) = 0.0f;
    *(volatile float*)(base + 0x970) = 0.0f;
    *(volatile float*)(base + 0x974) = 0.0f;

    __construct_array(reinterpret_cast<BdatTextEntry*>(base + 0x978),
                      reinterpret_cast<void*>(clearTextBufferExtra),
                      nullptr, sizeof(BdatTextEntry), 2);

    *(volatile u8*)(base + 0xA18) = 0;
    *(volatile u32*)(base + 0xA38) = 0;
    *(volatile u8*)(base + 0xA3C) = 0;
    *(volatile u32*)(base + 0xA5C) = 0;
    *(volatile float*)(base + 0xA60) = lbl_eu_80666548;
}


extern "C" Unk87588TypedData* __dt__8008753C(Unk87588TypedData* object, s32 deleteFlag) {
    Unk87588TypedData* result = object;
    if (object != nullptr) {
        object->field_0x48.bits = 0;
        object->field_0x44 = 0;
        if (deleteFlag > 0) operator delete(object);
    }
    return result;
}

void clearTextBufferExtra(Unk87588Data* data) {
    data->field_0x0 = 0;
    data->field_0x20 = 0;
    data->field_0x24 = 0;
    data->field_0x44 = 0;
    data->field_0x48 = lbl_eu_80666548;
}

