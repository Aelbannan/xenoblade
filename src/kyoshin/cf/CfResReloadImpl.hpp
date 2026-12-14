#pragma once

#include "monolib/coli/CColiNode804B09C8.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfResImpl.hpp"

#include <nw4r/snd/snd_BasicSound.h>

// Defined in CfResReloadImpl.cpp; canonical declaration for all callers.
u16 getReloadParam0();

namespace cf { class IResInfo; }
class CScnItemAnim;
class CScnItemModel; // fwd; real owner of parent+0x98 model (vfunc64/vfunc88)
namespace cf { class CfObjectModel; }  // CfModel_ReattachTrg operand

namespace cf {

// Forward decl (needed by the vtable struct below).
struct CfResReloadImpl;
struct CfResLookupEntry;

// Sub-object at parent +0xC4 (CfObject-derived); the flag words at +0x0C and
// +0x4EC are read by tickReloadState.
struct CfResReloadParentSub {
    u8 field_00[0x0C];
    /* 0x0C */ u32 field_0C;    // flags (bits 1 / 6 / 16 tested)
    u8 field_10[0x4DC];         // 0x10..0x4EB
    /* 0x4EC */ u32 field_4EC;  // flags (bit 1 tested)
};

// Minimal CfGameManager view note: the shared CfGameManager.hpp is already
// pulled in transitively (harness_catalog.hpp -> CTaskGameEff.hpp), so the
// cf::CfGameManager methods used by this unit come from there. CfT_PlayRateGet
// is declared void by that header but really returns float - call it through
// a cast at the use site.
// Parent object referenced at +0x00 of CfResReloadImpl; the flag words at
// +0x68/+0x6C and the resource pointer at +0x70 are read/written here.
struct CfResReloadParent {
    u8 field_00[0x64];
    /* 0x64 */ u32 field_64;  // flags (bit 16 = 0x10000 tested by tryResolveReloadSlot30)
    /* 0x68 */ u32 field_68;  // flags (bit 26 = 0x04000000 tested by tryResolveReloadSlot10)
    /* 0x6C */ u32 field_6C;  // flags (bit 2 tested by resetReloadIfFlagged)
    /* 0x70 */ u8* field_70;  // resource pointer passed to CfRes_tryReregisterSlot
    /* 0x74 */ u8* field_74;  // sound-related pointer passed to CfSoundMan_PlayActorParam
    u8 field_78[0x18];        // 0x78..0x8F
    /* 0x90 */ u8* field_90;  // slot +0x18 result (cleared by runReloadDrive)
    /* 0x94 */ u8* field_94;  // slot +0x1C result (cleared by runReloadDrive)
    /* 0x98 */ ::CScnItemModel* field_98;  // model object (vtable slots 0x64/0x88 -> CScnItemModel::vfunc64/vfunc88)
    /* 0x9C */ CScnItemAnim* field_9C; // anim item (initMcaFile result)
    u8 field_A0[0x24];        // 0xA0..0xC3
    /* 0xC4 */ CfResReloadParentSub* field_C4;  // sub-object (flag words at +0x0C/+0x4EC)
    u8 field_C8[0x544];       // 0xC8..0x60B
    /* 0x60C */ CColiNode804B09C8 field_60C;  // collision node (ColiNodeSetWord0Rebuild)
    /* 0x6C0 */ u32 field_6C0;
    /* 0x6C4 */ u32 field_6C4;
    u8 field_6C8[0x14];       // 0x6C8..0x6DB
    /* 0x6DC */ CfResLookupEntry* field_6DC;
    /* 0x6E0 */ u32 field_6E0;
    /* 0x6E4 */ u8 field_6E4[0x20];   // tail padding (struct ends at 0x704)
};

// CfResParent deleted: use cf::CfObject / CfObjectModel real virtuals
// slot98 -> CfObject_checkTargetState (0x98, int)
// slot168 -> CfObject_syncModelRate (0x168, float)
// slot178 -> CfObjectModel_releaseModelSub (0x178)
// slot17C -> CfObjectModel_releaseModelList (0x17C)

// Real class tree for cf::CfResReloadImpl (retail __vt__Q22cf15CfResReloadImpl
// at 0x80530FF0: 0x6C = RTTI + 0 + 25 slots; base list names cf::CfResImpl).
class CfResReloadImpl : public CfResImpl {
public:
    CfResReloadImpl(CfObjectMove* parent);

    virtual ~CfResReloadImpl();                                                     // 0x08
    virtual void ResObj_DispatchState_CCE0();                                       // 0x0C - PMTF dispatch
    virtual void CfResObj_noop10();                                                 // 0x10 - bumpReloadDeviceCounts
    virtual int ResObj_IsInUse_C860() const;                                        // 0x14 - isReloadTypeOk
    virtual int CfObjectMove_relaySubB0Slot14() const;                              // 0x18 - isReloadInUse
    virtual void ResObj_Noop_CD64();                                                // 0x1C - syncReloadObjectNameScale
    virtual int ResObj_DefaultParam_C880();                                         // 0x20 - type id (12)
    virtual void CfResObj_noop28();                                                 // 0x28 - resetReloadState
    virtual void CfResObj_noop2C();                                                 // 0x2C - reregisterAndResetReload
    virtual void ResObj_SetWork_CD68(int index, u32 value);                         // 0x30 - setWorkValue
    virtual u32 ResObj_GetWork_CCBC(int index);                                     // 0x34 - getWorkValue
    virtual int CfResObj_unk48(u32 arg);                                            // 0x48 - tryResolveReloadSlot30
    virtual int CfResObj_unk4C(int arg);                                            // 0x4C - tryResolveReloadSlot10
    virtual void ResObj_NotifySound_C888(int arg2, int arg3, int arg4, f32 f1, f32 f2); // 0x54 - playReloadSound
    virtual void CfResObj_noop58(int arg2, int arg3);                               // 0x58 - stopReloadSound
    virtual void CfResObj_unk5C(int arg2, bool arg3, int arg4);                     // 0x5C - pauseReloadSound
    virtual int ResObj_PollActive_C950() const;                                     // 0x60 - getReloadAttrId
    virtual int ResObj_ZeroStubA_CD54();                                            // 0x64 - sub-type id (1)
    virtual int CfResObj_true68();                                                  // 0x68 - getReloadByte

    // Non-virtual state handlers dispatched through the 4-entry PMTF table.
    void runReloadDrive();
    void advanceReload();
    void tickReloadState();
    void resetReloadIfFlagged();

    inline CfResReloadParent* parentView() const {
        return reinterpret_cast<CfResReloadParent*>(field_00);
    }

    /* 0x14 */ u32 field_14[2]; // work buffer (2 words)
    /* 0x1C */ s16 field_1C;    // reload count/state
    /* 0x1E */ u8 field_1E;     // flags
    /* 0x1F */ u8 field_1F;     // flags
};

// Entry returned by the CfRes table lookup CfRes_getEntryPtrCol0 (indexed by the
// state field); +0x00 (flags), +0x32 (attribute id), +0x04 (resource ptr) and
// +0x2C (resource object) are read by this unit.
struct CfResLookupEntry {
    /* 0x00 */ u32 field_00;  // flags (bit 0x800 = present, bit 0x1000 = sound)
    /* 0x04 */ u8* field_04;  // resource pointer (compared against parent +0x70)
    u8 field_08[0x24];        // 0x08..0x2B
    /* 0x2C */ cf::IResInfo* field_2C;  // resource object (virtual +0x40 in-use test)
    u8 field_30[0x2];         // 0x30..0x31
    /* 0x32 */ u8 field_32;   // attribute id
};


// Entry returned by CfRes_findIdInRange (device search); bumpReloadDeviceCounts increments
// the s16 counters at +0x38/+0x3A.
struct DeviceSearchEntry {
    u8 field_00[0x38];
    /* 0x38 */ s16 field_38;
    /* 0x3A */ s16 field_3A;
};

// 0x10-byte reload-info struct written by initReloadInfoStruct and read back
// by loadReloadInfo.
struct ReloadInfo {
    /* 0x00 */ f32 field_00;
    /* 0x04 */ u16 field_04;
    /* 0x06 */ u16 field_06;
    /* 0x08 */ u16 field_08;
    /* 0x0A */ u16 field_0A;
    /* 0x0C */ u16 field_0C;
    /* 0x0E */ u16 field_0E;
};

// Entry returned by findResEntry / CfRes_findLowEntryOrMark (reload-table search used by
// runReloadDrive); the +0x0C word is cleared on a successful reload.
typedef CfResFindEntry ResReloadFindEntry;

} // namespace cf

// PMTF dispatch table (4 x 12-byte member pointers) selected by field_08 in
// dispatchReloadState. Declared at global scope so MWCC keeps the retail name
// unmangled; the (this->*table[idx])() call lowers to `bl __ptmf_scall`.
typedef void (cf::CfResReloadImpl::*CfResReloadImplPMF)();

// Reload-spawn helpers (defined in code_8016F2E0.cpp). `pos` is the player
// position passed down from updateReloadP1.
u16 calcReloadPrm(u32 type, u32 arg2, int arg3, u16* out1, u16* out2);
int reloadInRange(const ml::CVec3* pos, u32 type, int shrink);
int isReloadReady(u32 type);
u16 getReloadCand(const ml::CVec3* pos, u16* out1, u16* counter, u16* out2, u16* out3);
int testReloadSub(u32 type, int sub);
void runReloadMain(const ml::CVec3* pos);


// Forward decl for the C-ABI player helpers declared above.
namespace cf { class CfObjectMove; }

// Free-function imports used by this unit (defined in CfRes.cpp /
// CfObjectModel.cpp). extern "C" keeps the call-site reloc at the plain
// retail name - a C++ declaration makes MWCC emit a mangled __F<params>
// name (same convention as CfObjectModel.hpp).
// C-ABI imports used by runReloadDrive (defined in CfRes.cpp / IResInfo.cpp /
// code_800B06A4.cpp / object/CfObjectModel.cpp).
extern "C" int CfRes_tryDelegateLoad1(int a, int b);
int CfRes_tryDelegateLoad0(int a, int b);
extern "C" cf::CfResFindEntry* findResEntry(u8* self, u32 id, u32* outIndex, u32* outValue);
extern "C" cf::CfResFindEntry* CfRes_findLowEntryOrMark(u8* self, u32 id, u32* outIndex, u32* outValue);
extern "C" int evtTypeSlot7E(cf::CfResReloadParent* parent);
extern "C" void maybeNullThenFlag(int arg);
extern "C" void CfModel_ReattachTrg(cf::CfObjectModel* self);
// Imports used by advanceReload (defined in CfTFile.cpp / CfRes.cpp /
// CfGameManager.cpp / object/CfObjectModel.cpp).

namespace cf { class CfObjectModel; } class CScnItemModelNw4r; void CfModel_InstallSub(cf::CfObjectModel* self, CScnItemModelNw4r* arg);  // kyoshin/cf/object/CfObjectModel.hpp
// Tok_FormatStr is declared in IResInfo.hpp (ml::FixStr version)
#include "kyoshin/cf/CMcaFile.hpp"
class CScn;
CScn* CfRes_getScene();
void CfRes_stub_63990();
// CfModel_SyncVisFlag/CfObjectMove_initAnimTarget are owned by kyoshin/cf/object/CfObjectMove.hpp
// (single extern "C" decl; overloading C-ABI functions is illegal).
void CfObjectMove_setRegionAttached(void* parent, int flag);
extern "C" void ColiNodeSetWord0Rebuild(CColiNode804B09C8* node, u8* handle);
// CfObjectMove_setAnimModeArgs is owned by kyoshin/cf/object/CfObjectMove.hpp.


char* CfRes_getEntryPtrCol0(int arg);
int CfRes_tryResolveType0(int a, int b, int c);
void CfRes_tryReregisterSlot(int index, u8* ptr);
extern "C" void CfModel_ReleaseAll(cf::CfObjectModel* self);
// More C-ABI imports (defined in CfSoundMan.cpp / CfRes.cpp /
// code_801A929C.cpp); same extern "C" convention as above.
extern "C" int CfRes_getResFileSize(int a);
#include "kyoshin/code_801A929C.hpp"
// More C-ABI imports used by this unit's functions.
cf::DeviceSearchEntry* CfRes_findIdInRange(u8* self, u32 id, int start, int end);
extern "C" int CfSoundMan_PlayActorParam(int a, int b, u8* c, float f1, float f2);
extern "C" cf::SoundSlotEntry* CfSoundMan_TouchSlotById(u16 handle);
u8* CfRes_getInstanceField();
// More C-ABI imports used by seedReloadTmr / tickReloadState / runReloadMain.
extern "C" float CfT_PlayTimeGet();

// Flag words defined in CUICfManager.cpp (.sbss); read by tryResolveReloadSlot30 /
// getReloadDelay.
extern u32 gmPauseFlags;

// BDAT table pointer and cached row index read by testReloadSub / updateReloadP1.
extern u32 gCurFldMapRow;     // cached BDAT row index (read as u16)

// Reload-state globals owned by this unit (.sbss / .sdata2). Global-scope
// declarations keep the retail symbol names unmangled.
extern u16 sReloadCount;
extern u16 sReloadAreaId;
extern u16 sReloadSubId;
extern u16 sReloadParam1;
extern u16 sReloadType;
extern float sReloadTimer;
extern volatile u16 sReloadLocationChanged;
extern float lbl_eu_806676C8;
