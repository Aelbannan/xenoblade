#pragma once

#include "monolib/coli/CColiNode.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfResImpl.hpp"
#include "kyoshin/code_800B06A4Api.hpp"  // evtTypeSlot7E (owner)

#include <nw4r/snd/snd_BasicSound.h>

// Defined in CfResReloadImpl.cpp; canonical declaration for all callers.
u16 getReloadParam0();
// Reload-count selector (same TU as getReloadParam0).
extern "C" void seedReloadTmr(u32 type);

namespace cf { class IResInfo; }
class CScnItemAnim;
namespace cf { class CfObjectModel; }  // CfModel_ReattachTrg operand

namespace cf {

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
    // Attribute id (entry +0x32 + 5) of the current state index, or -1.
    inline int resolveReloadAttrId() const;


    /* 0x14 */ u32 field_14[2]; // work buffer (2 words)
    /* 0x1C */ s16 field_1C;    // reload count/state
    /* 0x1E */ u8 field_1E;     // flags
    /* 0x1F */ u8 field_1F;     // flags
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
int CfRes_tryDelegateLoad0(int a, int b);
// Imports used by advanceReload (defined in CfTFile.cpp / CfRes.cpp /
// CfGameManager.cpp / object/CfObjectModel.cpp).

namespace cf { class CfObjectModel; } class CScnItemModelNw4r;
// Tok_FormatStr is declared in IResInfo.hpp (ml::FixStr version)
#include "kyoshin/cf/CMcaFile.hpp"
class CScn;
CScn* CfRes_getScene();
void CfRes_stub_63990();
// CfModel_SyncVisFlag/CfObjectMove_initAnimTarget are owned by kyoshin/cf/object/CfObjectMove.hpp
// (single extern "C" decl; overloading C-ABI functions is illegal).
void CfObjectMove_setRegionAttached(void* parent, int flag);
// CfObjectMove_setAnimModeArgs is owned by kyoshin/cf/object/CfObjectMove.hpp.


int CfRes_tryResolveType0(int a, int b, int c);
void CfRes_tryReregisterSlot(int index, u8* ptr);
// More C-ABI imports (defined in CfSoundMan.cpp / CfRes.cpp /
// code_801A929C.cpp); same extern "C" convention as above.
#include "kyoshin/code_801A929C.hpp"
// More C-ABI imports used by this unit's functions.
extern "C" int CfSoundMan_PlayActorParam(int a, int b, u8* c, float f1, float f2);
extern "C" cf::SoundSlotEntry* CfSoundMan_TouchSlotById(u16 handle);
// More C-ABI imports used by seedReloadTmr / tickReloadState / runReloadMain.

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

// Reload-cycle helpers defined in code_8016F2E0.cpp.
void clearReloadGlobals();
float getReloadDelay();
extern "C" void updateReloadP1(const ml::CVec3* pos);
