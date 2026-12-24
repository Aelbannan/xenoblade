#pragma once
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"

#include <types.h>
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfRes.hpp"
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


// Model objects at parent+0x6F8/+0x6FC are CScnItemModel (created by
// scnImN4BuildByIdx in monolib/src/scn/CScnItemModel.cpp). Use CScnItemModel
// virtuals directly: vfunc48(float) at +0x48, vfunc9C(u32,u32) at +0x9C.
// ResModel pads deleted (both variants).

// Object stored at parent+0x700: the first word is a handle pointer
// (null-checked after the entry-build dispatch by CfResPcImpl_open).
struct CfResPc700Obj {
    /* 0x00 */ u8* field_00;
};

// cf::CfResPcImpl - player-character resource impl (retail __vt__ at .data
// 0x80532774: RTTI + 0 + 25 slots; base list names cf::CfResImpl).
class CfResPcImpl : public CfResImpl {
public:
    CfResPcImpl(CfObjectMove* parent);
    bool isParentLive() const;                                                  // name-guess
    void requestWeaponEffect(u32 token);                                        // name-guess
    void requestWeaponSound(u32 token);                                         // name-guess
    void requestWeaponRes(u32 id);                                              // name-guess
    u8* getBodyRes();                                                           // name-guess: slot 1's resource
    int requestResourceByBits(u32 token, u32 part);
    void loadPcState(int keepPartIds);
    void reload();
    void advance();
    void open();
    void reloadStateMachine();
    virtual ~CfResPcImpl();                                                     // 0x08
    virtual void update();                                                      // 0x0C
    virtual void countEntryUsers();                                             // 0x10
    virtual int isReady() const;                                                // 0x14
    virtual int getObjectTypeMask();                                            // 0x20
    virtual void cancelRequests();                                              // 0x24
    virtual void release();                                                     // 0x28
    virtual void forceReload();                                                 // 0x2C
    virtual void setResId(int index, u32 value);                                // 0x30
    virtual u32 getResId(int index);                                            // 0x34
    virtual int requestBattleMotion();                                          // 0x38
    virtual int requestWeapon(u32 id, u32 hand);                                // 0x3C
    virtual void setSuspended(int suspended);                                   // 0x40
    virtual void releaseEffectRes();                                            // 0x44
    virtual int requestModel(u32 id);                                           // 0x48
    virtual int requestMotion(int id);                                          // 0x4C
    virtual int requestWeaponMotion(int id);                                    // 0x50
    virtual void playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume); // 0x54
    virtual void stopSound(int soundId, int fade);                              // 0x58
    virtual void pauseSound(int soundId, bool pause, int fade);                 // 0x5C
    virtual int getSoundRecord() const;                                         // 0x60

    /* 0x14 */ u32 mResIds[8]; // resource tokens: 0 = motion, 1..5 = body parts, 6/7 = weapons
    /* 0x34 */ ResInfoEntry* mWeaponMotionEntry; // entry already in memory, else mWeaponMotionEntryIndex
    /* 0x38 */ s16 mMotionEntryIndex;            // table row of the shared motion file, -1 = none
    /* 0x3A */ s16 field_3A;                     // like its neighbours, but only ever set to -1
    /* 0x3C */ s16 mWeaponMotionEntryIndex;      // table row of the shared weapon motion, -1 = none
    /* 0x3E */ s16 mReloadDelay;                 // frames until reload requests the files
    /* 0x40 */ u16 mKeepPartIds;                 // name-guess: use mResIds 1..5, not the worn equipment
};

} // namespace cf


#include <nw4r/snd/snd_BasicSound.h>
// Forward decl so the cast-only parent vtable view can return/accept VEC3
// (the real definition comes from <nw4r/math/math_types.h> in the .cpp).
namespace nw4r { namespace math { struct VEC3; } }

namespace cf {

} // namespace cf

// Forward decl so the C-ABI import below can name the type.

// C-ABI import previously pulled in via cf/CfBdat.hpp (not included here;
// see the note in CfResPcImpl.cpp).
extern "C" int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);

// C-ABI imports (defined in CfRes.cpp / IResInfo.cpp / CfScript.cpp /
// CtrlObjectParam.cpp / code_8018F8D8.cpp / CfGameManagerUnityHelpers.hpp).
// extern "C" keeps the call-site relocs at the plain retail names (same
// convention as CfResReloadImpl.hpp / the existing CfTFile_LoadEventArchive below).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
int CfRes_tryResolveByBits(s32 destination, u32 source, u32 size);
int CfRes_tryResolveType0(int a, int b, int c);
int CfRes_tryRefreshSlot16C(int a, int b);

// C-ABI imports used by CfResPcImpl_cleanupMgrSlotTable2 (slot reset) and CfResPcImpl_setResourceOpen /
// CfResPcImpl_detachResources (resource lookup / notify helpers, defined in CfRes.cpp).
void CfRes_decTblRefByIdx(int idx);
void CfRes_setTblHandle(int a, int b);
#include "kyoshin/cf/object/CfObjectModel.hpp"  // CfModel_ReleaseAll / CfModel_ReattachTrg


// Game-manager flag words read/written by CfResPcImpl_handleMapChangeEvent / CfResPcImpl_loadFileEventTable /
// CfResPcImpl::requestResourceLoad / CfResPcImpl_reloadMapSection.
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
int CfRes_tryDelegateLoad0(int a, int b);
class CScn;
CScn* CfRes_getScene();
class CMcaFile;

// Model-layer global passed as the first scnImN4BuildByIdx argument (.sbss).

// C-ABI imports used by CfResPcImpl_advance (defined in CfRes.cpp / IResInfo.cpp /
// the model layer / monolib scn). extern "C" keeps the call-site relocs at
// the plain retail names.
namespace cf { class CfObjectModel; } class CScnItemModelNw4r;
#include "kyoshin/cf/CMcaFile.hpp"

// name-guess: 32.2 (ft/s^2). Defined in CfObjectPc.cpp.
extern const float gCharacterGravity;

