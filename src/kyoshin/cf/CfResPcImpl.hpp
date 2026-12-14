#pragma once
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"

#include <types.h>
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfResImpl.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

namespace cf { class IResInfo; }

namespace cf {
class CfGameManager;
class CfObjectMove;
class CfObjectImpl;  // kyoshin/cfsys/CfObjectImpl.hpp
class CfObjectModel;


// Resource object behind the lookup entry's +0x2C slot (the "child" passed
// to CfRes_cancelPendingRead by CfResPcImpl_teardownLookupEntry).
struct CfResPcEntryObj {
    u8 field_00[4];
};

// 0x3C-byte resource-table entry returned by CfRes_getPcGridEntry: an array base
// whose entries [1..5] are walked by CfResPcImpl_advance (each has its resource
// object at +0x2C; entry[1]'s +0x2C is also reachable as base+0x68).
struct CfResPcTableEntry {
    /* 0x00 */ u32 field_00;
    /* 0x04 */ u8* field_04;
    u8 field_08[0x2C - 0x08];
    /* 0x2C */ cf::IResInfo* field_2C;
    u8 field_30[0x3C - 0x30];
};

// Sub-object at parent +0xC4: the flag word at +0x4EC is folded by
// CfResPcImpl_advance when the player-positioning block ran.
struct CfResPcC4Obj {
    u8 field_00[0x4EC];
    /* 0x4EC */ u32 field_4EC;
};






// Model objects at parent+0x6F8/+0x6FC are CScnItemModel (created by
// scnImN4BuildByIdx in monolib/src/scn/CScnItemModel.cpp). Use CScnItemModel
// virtuals directly: vfunc48(float) at +0x48, vfunc9C(u32,u32) at +0x9C.
// ResModel pads deleted (both variants).

// Object stored at parent+0x700: the first word is a handle pointer
// (null-checked after the entry-build dispatch by CfResPcImpl_open).
struct CfResPc700Obj {
    /* 0x00 */ u8* field_00;
};



// Stack view of the CMcaFile object constructed by __ct__CMcaFile in
// CfResPcImpl_open: vptr at +0x00, payload pointers at +0x08 / +0x0C (the
// +0x0C word is the data-adjacent pointer passed to Scn_InitGlobalA).
struct CfResPcMca {
    u8 field_00[0x8];
    /* 0x08 */ void* field_08;
    /* 0x0C */ void* field_0C;
};

// Entry returned by findResEntry in CfResPcImpl_reload: the +0x0C word is
// cleared on a successful install.
struct CfResPcFindEntry {
    u8 field_00[0x0C];
    /* 0x0C */ u32 field_0C;
};


// 8-byte float pair of the position table copied from cfResPcPosTableData by
// CfResPcImpl_open (indexed by the slot id).
struct CfResPcPosTableEntry {
    /* 0x00 */ f32 field_00;
    /* 0x04 */ f32 field_04;
};

// 0x50-byte block copied from cfResPcPosTableData into table[1..10] by
// CfResPcImpl_open (struct copy so MWCC emits the inline lwzu/stwu loop).
struct CfResPcPosTable {
    /* 0x00 */ CfResPcPosTableEntry entries[10];
};










// Byte view of the object returned by CtrlObjectParam_GetCharEntry: +0x18 holds the text
// id (u16) read by CfResPcImpl_lookupPackedToken.

// cf::CfResPcImpl - player-character resource impl (retail __vt__ at .data
// 0x80532774: RTTI + 0 + 25 slots; base list names cf::CfResImpl).
class CfResPcImpl : public CfResImpl {
public:
    CfResPcImpl(CfObjectMove* parent);
    int requestResourceByBits(u32 arg2, u32 arg3);
    void loadPcState(int arg2);
    void reload();
    void advance();
    void open();
    void reloadStateMachine();
    virtual ~CfResPcImpl();                                                     // 0x08
    virtual void ResObj_DispatchState_CCE0();                                   // 0x0C reload-handler dispatch
    virtual void CfResObj_noop10();                                             // 0x10 cleanup state counters
    virtual int ResObj_IsInUse_C860();                                          // 0x14 handler active
    virtual int ResObj_DefaultParam_C880();                                     // 0x20 handler limit
    virtual void CfResObj_noop24();                                             // 0x24 detach resources
    virtual void CfResObj_noop28();                                             // 0x28 teardown
    virtual void CfResObj_noop2C();                                             // 0x2C EU re-register on flag
    virtual void ResObj_SetWork_CD68(int index, u32 value);                     // 0x30 slot table set
    virtual u32 ResObj_GetWork_CCBC(int index);                                 // 0x34 slot table get
    virtual int CfResObj_false38();                                             // 0x38 packed-token lookup
    virtual int CfResObj_unk3C(u32 id, u32 flag);                               // 0x3C bdat resource request
    virtual void CfResObj_noop40(int arg);                                      // 0x40 set resource open
    virtual void CfResObj_noop44();                                             // 0x44 teardown lookup entry
    virtual int CfResObj_unk48(u32 arg);                                        // 0x48 masked resource request
    virtual int CfResObj_unk4C(int arg);                                        // 0x4C probe + dispatch 0
    virtual int ResObj_ZeroStubB_CD5C(int arg);                                 // 0x50 probe + cap handler
    virtual void ResObj_NotifySound_C888(int arg2, int arg3, int arg4, f32 f1, f32 f2); // 0x54
    virtual void CfResObj_noop58(int arg2, int arg3);                           // 0x58 reload notify
    virtual void CfResObj_unk5C(int arg2, int arg3, int arg4);                  // 0x5C reload event notify
    virtual int ResObj_PollActive_C950();                                       // 0x60 live state id

    /* 0x14 */ u32 field_14[8]; // 8-slot table (ResObj_GetWork_CCBC / ResObj_SetWork_CD68)
    /* 0x34 */ u32 field_34;
    /* 0x38 */ s16 field_38; // state (-1 = invalid; lha by CfResObj_noop2C)
    /* 0x3A */ s16 field_3A;
    /* 0x3C */ s16 field_3C;
    /* 0x3E */ s16 field_3E;
    /* 0x40 */ u16 field_40;
};







} // namespace cf


#include <nw4r/snd/snd_BasicSound.h>
// Forward decl so the cast-only parent vtable view can return/accept VEC3
// (the real definition comes from <nw4r/math/math_types.h> in the .cpp).
namespace nw4r { namespace math { struct VEC3; } }

namespace cf {

// Slot entry returned by CfSoundMan_TouchSlotById (CfSoundMan slot lookup); +0x00 holds
// the active sound object, which CfResPcImpl_notifySound calls SetPlayerPriority on.
struct CfResPcSoundSlotEntry {
    /* 0x00 */ nw4r::snd::detail::BasicSound* field_00;
};

// Entry returned by CfRes_getEntryPtrCol0 in CfResPcImpl_cleanupStateCounters: +0x04 resource id
// (compared against the secondary vtable slot +0x34 result) and s16 counters
// at +0x38/+0x3A (incremented on a hit).
struct CfResPcEntry38 {
    u8 field_00[0x04];
    /* 0x04 */ u32 field_04;
    u8 field_08[0x38 - 0x08];
    /* 0x38 */ s16 field_38;
    /* 0x3A */ s16 field_3A;
};





} // namespace cf

// Forward decl so the C-ABI import below can name the type.



// C-ABI import previously pulled in via cf/CfBdat.hpp (not included here;
// see the note in CfResPcImpl.cpp).
extern "C" int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);

// C-ABI imports (defined in CfRes.cpp / IResInfo.cpp / CfScript.cpp /
// CtrlObjectParam.cpp / code_8018F8D8.cpp / CfGameManagerUnityHelpers.hpp).
// extern "C" keeps the call-site relocs at the plain retail names (same
// convention as CfResReloadImpl.hpp / the existing CfTFile_LoadEventArchive below).
struct CfResCleanupEntry; void CfRes_cancelPendingRead(CfResCleanupEntry* child, CfResCleanupEntry* parent);  // kyoshin/cf/CfRes.hpp
extern "C" void CfRes_releaseCachedBase(cf::CfResPcLookupEntry* entry, bool cleanup);
extern "C" void func_8009EB2C(int a, int b, const char* name);
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
int CfRes_tryResolveByBits(s32 destination, u32 source, u32 size);
int CfRes_tryResolveType0(int a, int b, int c);
extern "C" int CfSoundMan_CloseRecord(int index);
int CfRes_tryRefreshSlot16C(int a, int b);
extern "C" void CfModel_ReattachTrg(cf::CfObjectModel* self);
char* CfRes_getEntryPtrCol0(int arg);
extern "C" int CfSoundMan_PlayActorParam(int a, int b, u8* c, float f1, float f2);

// C-ABI imports used by CfResPcImpl_cleanupMgrSlotTable2 (slot reset) and CfResPcImpl_setResourceOpen /
// CfResPcImpl_detachResources (resource lookup / notify helpers, defined in CfRes.cpp).
extern "C" int CfRes_tryDelegateLoad1(int a, int b);
void* CfRes_getArrayElem12Idx(int arg);
void* CfRes_getArrayElem22Idx(int arg);
void* CfRes_getArrayElem21Idx(int arg);
extern "C" void* CfRes_getArrayElem18Idx(int arg);
void* CfRes_getArrayElem19Idx(int arg);
void* CfRes_getArrayElem20Idx(int arg);
void CfRes_decTblRefByIdx(int idx);
extern "C" void CfRes_setTblHandle(int a, int b);
extern "C" cf::CfResPcSoundSlotEntry* CfSoundMan_TouchSlotById(u16 handle);
extern "C" void CfModel_ReleaseAll(cf::CfObjectModel* self);
char* CfRes_getInstPtr170();

// C-ABI imports used by CfResPcImpl_euReregisterOnFlag / CfResPcImpl_notifyReloadSimple / CfResPcImpl::requestResourceLoad /
// CfResPcImpl_loadPlayerOrEvent2 (defined in CfRes.cpp / CfSoundMan.cpp /
// CfGameManagerUnityHelpers.hpp). extern "C" keeps the call-site relocs at
// the plain retail names.
u8* CfRes_getInstanceField();
void CfRes_tryReregisterSlot(int index, u8* ptr);
int CfRes_resolveSelfPacked(void* self, int arg2);

// Game-manager flag words read/written by CfResPcImpl_handleMapChangeEvent / CfResPcImpl_loadFileEventTable /
// CfResPcImpl::requestResourceLoad / CfResPcImpl_reloadMapSection.
extern u32 gmPauseFlags;
extern u16 gmGlobalFlag42;  // current area id (written by CfResPcImpl_reloadMapSection)
extern u16 gmGlobalFlag44;  // current area sub-id (written by CfResPcImpl_reloadMapSection)

// C-ABI import (defined in CfTFile.cpp, retail C name CfTFile_LoadEventArchive): loads
// the file-event archive for a packed token. extern "C" keeps the call-site
// reloc at the plain retail name (CfTFile.hpp does not declare it).

// C-ABI imports used by CfResPcImpl_handleFileEventLoad / CfResPcImpl_refreshMapAreaEvents (defined in
// CfTFile.cpp / CfRes.cpp / CfScript.cpp / CfCamEvent_1.cpp / the model
// layer). extern "C" keeps the call-site relocs at the plain retail names.
void CfRes_runUpdatePipeline();
int CfRes_tryRefreshByBits(int a, int b);
#include "kyoshin/cf/CtrlRemoteApi.hpp"


// C-ABI imports used by CfResPcImpl_open / CfResPcImpl_reload (defined in IResInfo.cpp /
// CfGameManager.cpp / the model layer). extern "C" keeps the call-site relocs
// at the plain retail names.
extern "C" u32 scnImN4SetShadowNd(void* obj, u32 bdat, u32 arg);
extern "C" void scnImN4StampShadNd(void* obj, u32 bdat, f32 f1, f32 f2);
int CfRes_tryDelegateLoad0(int a, int b);
extern "C" cf::CfResPcFindEntry* findResEntry(u8* self, u32 id, u32* outIndex, u32* outValue);
void* CfRes_findMidEntry(u8* self, u32 id, u32* outIdx);
extern "C" u32 bdatPcPartsRes(u32 param1, s16 param2, u32 param3, u32 param4);
class CScn;
CScn* CfRes_getScene();
class CMcaFile;
extern "C" void __ct__CMcaFile(CMcaFile* self, void* data);


// Position table copied by CfResPcImpl_open (.data, 0x50 bytes).
extern const cf::CfResPcPosTable cfResPcPosTableData;

// Model-layer global passed as the first scnImN4BuildByIdx argument (.sbss).

// C-ABI imports used by CfResPcImpl_advance (defined in CfRes.cpp / IResInfo.cpp /
// the model layer / monolib scn). extern "C" keeps the call-site relocs at
// the plain retail names.
extern "C" cf::CfResPcTableEntry* CfRes_getPcGridEntry(int id, int a);
namespace cf { class CfObjectModel; } class CScnItemModelNw4r; void CfModel_InstallSub(cf::CfObjectModel* self, CScnItemModelNw4r* arg);  // kyoshin/cf/object/CfObjectModel.hpp
#include "kyoshin/cf/CMcaFile.hpp"
extern "C" void simResetAnimAtC(void* obj, const char* name);
extern "C" char* Tok_FormatRes(void* handle);

extern const float lbl_eu_80666B08;
extern f32 lbl_eu_8066AF20; // f32 form: must match CtrlMoveBase.hpp (10197/10505 on mixed spellings)

