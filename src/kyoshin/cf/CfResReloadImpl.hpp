#pragma once

#include "monolib/coli/CColiNode.hpp"
#include "kyoshin/cf/ReloadInfo.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "monolib/util/flagword.hpp"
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
    virtual void update();                                                      // 0x0C
    virtual void countEntryUsers();                                             // 0x10
    virtual int isReady() const;                                                // 0x14
    virtual int isModelLoaded() const;                                          // 0x18
    virtual void setupModel();                                                  // 0x1C
    virtual int getObjectTypeMask();                                            // 0x20
    virtual void release();                                                     // 0x28
    virtual void forceReload();                                                 // 0x2C
    virtual void setResId(int index, u32 value);                                // 0x30
    virtual u32 getResId(int index);                                            // 0x34
    virtual int requestModel(u32 id);                                           // 0x48
    virtual int requestMotion(int id);                                          // 0x4C
    virtual void playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume); // 0x54
    virtual void stopSound(int soundId, int fade);                              // 0x58
    virtual void pauseSound(int soundId, bool pause, int fade);                 // 0x5C
    virtual int getSoundRecord() const;                                         // 0x60
    virtual int vfunc64();                                                      // 0x64
    virtual int getSizeUnits();                                                 // 0x68

    // State handlers run by update.
    void runReloadDrive();
    void advanceReload();
    void tickReloadState();
    void resetReloadIfFlagged();

    // Attribute id (entry +0x32 + 5) of the current state index, or -1.
    inline int resolveReloadAttrId() const;


    /* 0x14 */ u32 mResIds[2];   // resource tokens: 1 = the archive with model and motion
    /* 0x1C */ s16 mReloadDelay; // frames until the archive is requested
    /* 0x1E */ u8 mHoldTime;     // name-guess: ticks an enemy is held still after the load
    /* 0x1F */ u8 mSizeUnits;    // archive size in units of 0xBD000 bytes, 0 = not known yet
};






} // namespace cf

// PMTF dispatch table (4 x 12-byte member pointers) selected by mState in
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
// More C-ABI imports (defined in CfSoundMan.cpp / CfRes.cpp /
// code_801A929C.cpp); same extern "C" convention as above.
#include "kyoshin/code_801A929C.hpp"
// More C-ABI imports used by this unit's functions.
// More C-ABI imports used by seedReloadTmr / tickReloadState / runReloadMain.

// Flag words defined in CUICfManager.cpp (.sbss); read by tryResolveReloadSlot30 /
// getReloadDelay.

// BDAT table pointer and cached row index read by testReloadSub / updateReloadP1.

// Reload-state globals owned by this unit (.sbss / .sdata2). Global-scope
// declarations keep the retail symbol names unmangled.
extern u16 sReloadCount;
extern u16 sReloadAreaId;
extern u16 sReloadSubId;
extern u16 sReloadParam1;
extern u16 sReloadType;
extern float sReloadTimer;
extern ml::CFlags<u16> sReloadLocationChanged;

// Reload-cycle helpers defined in code_8016F2E0.cpp.
void clearReloadGlobals();
float getReloadDelay();
extern "C" void updateReloadP1(const ml::CVec3* pos);
