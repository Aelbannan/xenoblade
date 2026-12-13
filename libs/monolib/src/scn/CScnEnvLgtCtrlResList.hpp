#pragma once

#include <types.h>
#include "monolib/util/reslist.hpp"

// Env-controller list owner (the object at CScn+0x7C). Split out of
// CScnEnvLgtCtrl.hpp so scene-side TUs (CScn, CTaskEnvironment, ...) can use the
// real owner type without pulling in the whole light-controller header.

// Light-item ring entries (real interface defined in CScnEnvLgtCtrl.hpp).
class IScnEnvCtl;

// Ring-list node for the light-item ring of the env-controller list owner
// (CScnEnvLgtCtrlResList::base, sentinel pointer at owner+0x0C).
typedef _reslist_node<IScnEnvCtl*> CScnEnvLgtCtrlListNode;

struct CScnItemModelNw4rOwner;  // full definition in CScnItemModelNw4r.hpp

// Forward decls for the blend/bloom objects owned by the reslist (full
// definitions in CScnEnvLgtCtrl.hpp; ~CScnEnvLgtCtrlResList releases them).
struct CScnEnvLgtBlend;
class CScnBloom;

struct CScnEnvLgtCtrlLgtParamCtl;

// name-guess: CScnEnvLgtCtrlResList (no retail/jp name; the owner is
// non-polymorphic, so it has no RTTI string). The scene's env-light controller
// list owner (CScn::mLgtCtrl, CScn+0x7C). Holds an 8-byte prefix (flags word +
// scene-owner pointer) ahead of the embedded reslist<IScnEnvCtl*> at +0x08
// (whose mStartNodePtr at +0x0C is the light-item ring sentinel walked by the
// scnLgt* owner functions), then the fields at +0x28..+0x40 (the blend/bloom
// pair released by the destructor, the light-param control, the slot-blend pair
// and the flash counter).
struct CScnEnvLgtCtrlResList {
    CScnEnvLgtCtrlResList(CScnItemModelNw4rOwner* owner);
    ~CScnEnvLgtCtrlResList();

    union {
        u32 mCount;                        // +0x00 interface vtable slot / count
        u32 flags;                         // +0x00 flags view (bit 3 = blend/bloom pair)
    };
    CScnItemModelNw4rOwner* mOwner;    // +0x04 owning scene (a CScn view)
    reslist<IScnEnvCtl*> base;         // +0x08 embedded reslist<IScnEnvCtl*>
    CScnEnvLgtBlend* field_0x28;       // +0x28 blend object (released via vtable slot 2)
    CScnBloom* field_0x2C;             // +0x2C bloom filter
    CScnEnvLgtCtrlLgtParamCtl* field_0x30;  // +0x30 the scene bloom (CScn::getBloom; CScnBloomView)
    f32 field_0x34;                    // +0x34 slot-blend weight (scnLgtPushSlotBlend)
    f32 field_0x38;                    // +0x38 slot-blend direction (scnLgtPushSlotBlend)
    void* field_0x3C;                  // +0x3C light-data arg (scnLgtBindLightArg; blend bound word)
    u32 field_0x40;                    // +0x40 flash step counter (scnLgtUpdateSceneLights)
    void CallLightV26(void* a, void* b);
    void CallLightV27(void* a, void* b, float f);
};
