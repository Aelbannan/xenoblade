#pragma once

#include <types.h>
#include "kyoshin/cf/CfResImpl.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include <nw4r/snd/snd_BasicSound.h>
class CScnItemModel; // fwd; real owner of parent+0x98 model (hot header)

namespace cf {

class CfObjectMove;      // fwd; CfObjectMove_initAnimTarget operand (real def in object/CfObjectMove.hpp)
class CScn;              // fwd; shared scene (CfObjectMove.hpp declares gmScene as CScn*)

// Slot entry returned by CfSoundMan_TouchSlotById (CfSoundMan slot lookup); +0x00 holds
// the active sound object, which ResObj_NotifySound_C888 calls SetPlayerPriority on.
struct SoundSlotEntry {
    /* 0x00 */ nw4r::snd::detail::BasicSound* field_00;
};

// View of the object returned by cf::CfGameManager::getGameSubManager: only the
// +0x98 pointer is read (the real class UnkClass_80083298 keeps +0x98 inside
// opaque padding).
struct CfResObjGm98View {
    u8 field_00[0x98];
    /* 0x98 */ ::CScnItemModel* field_98;  // model object
};

// cf::CfResObjImpl - plain-object resource impl (retail __vt__ at .data
// 0x80530F44: RTTI + 0 + 25 slots; base list names cf::CfResImpl).
class CfResObjImpl : public CfResImpl {
public:
    CfResObjImpl(CfObjectMove* parent);
    virtual ~CfResObjImpl() {}                                                  // 0x08
    virtual void ResObj_DispatchState_CCE0();                                   // 0x0C
    virtual int ResObj_IsInUse_C860();                                          // 0x14
    virtual int ResObj_DefaultParam_C880();                                     // 0x20
    virtual void ResObj_SetWork_CD68(int index, u32 value) {                    // 0x30
        if (index < 2) {
            field_14[index] = value;
        }
    }
    virtual u32 ResObj_GetWork_CCBC(int index);                                 // 0x34
    virtual void ResObj_NotifySound_C888(int arg2, int arg3, int arg4, f32 f1, f32 f2); // 0x54
    virtual int ResObj_PollActive_C950();                                       // 0x60

    // Non-virtual state handlers dispatched through the function-local
    // static PTMF table in ResObj_DispatchState_CCE0 (retail .data
    // 0x80530F20 + .sbss guard 0x80664270).
    // name-guess: no JP/US symbol names exist for these two handlers.
    void ResObj_ReleaseModels_C98C();
    void ResObj_Noop_CCDC();

    /* 0x14 */ u32 field_14[2];
};

} // namespace cf

// ---------------------------------------------------------------------------
// C-ABI imports (retail unmangled names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

struct ResInfoEntry;     // fwd; full def in kyoshin/cf/IResInfo.hpp (global scope)

// CfRes_getInstPtr170: return the manager's +0x170 region (entry-table base) if
// the CfRes manager exists (CfRes.cpp).
char* CfRes_getInstPtr170();
extern "C" u8* CfRes_findEntryById(ResInfoEntry* entry, u32 id);
extern "C" u8* scnImN4BuildByIdx(u8* global, u8* handle, int a, int b, int c, int d);
namespace cf { class CfObjectModel; struct CfObjectModelSub98; } void CfModel_InstallSub(cf::CfObjectModel* self, cf::CfObjectModelSub98* arg);  // kyoshin/cf/object/CfObjectModel.hpp
extern "C" u8* initMcaFile(CScn* scene, u32 id, const char* name);
class CScn;
CScn* CfRes_getScene();
// (initAnimTarget moved to cf::CfObjectMove::initAnimTarget)
void CfObjectMove_setRegionAttached(void* parent, int flag);
extern "C" void ColiNodeSetWord0Rebuild(u8* subObj, u8* handle);
extern "C" int CfSoundMan_PlayActorParam(int a, int b, u8* c, float f1, float f2);
extern "C" cf::SoundSlotEntry* CfSoundMan_TouchSlotById(u16 handle);

