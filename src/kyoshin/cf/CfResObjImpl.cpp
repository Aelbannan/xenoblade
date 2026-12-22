// CfResObjImpl - resource implementation base of the kyoshin cf resource
// family (siblings: CfResTboxImpl / CfResPcImpl / CfResReloadImpl).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfRes.hpp"  // CfRes_getInstPtr*/getPcGridEntry (ResInfoEntry slots)
#include <string.h>

#include "kyoshin/cf/CfResObjImpl.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

namespace cf {}
using namespace cf;

// The CfResImpl base ctor seeds the parent ref, the 0.0f float and the state
// halfwords (its +0x08 zero and its vptr store are dead, overwritten below),
// then the CfResObjImpl vptr goes to +0x10 and the 2-word work area at +0x14
// is zeroed.
CfResObjImpl::CfResObjImpl(CfObjectMove* parent) : CfResImpl(parent) {
    field_08 = 1;
    memset(field_14, 0, sizeof(field_14));
}

// Arithmetic booleanization of the u16 "state >= 2" test on the halfword
// at +0x08 (MWCC's value-first `>=` idiom: subi(v-2)/orc(v|~2)/srwi(1)/
// subf/srwi(31)). Vtable slot +0x14 (ResObj_PollActive_C950 dispatches it).
int CfResObjImpl::ResObj_IsInUse_C860() const {
    return (u32)field_08 >= 2;
}

int CfResObjImpl::ResObj_DefaultParam_C880() { return 128; }

// us-8016dbe4 - resource sound-notify: when the +0x14 in-use test passes,
// fetch the sound id from the +0x60 slot and, when the resolved sound slot
// holds a live sound object and arg4 is nonzero, set its player priority to
// arg4. f1/f2 pass through to CfSoundMan_PlayActorParam; arg3 (r5) is an unused
// register-slot parameter (retail never reads it).
void CfResObjImpl::ResObj_NotifySound_C888(int arg2, int arg3, int arg4, f32 f1, f32 f2) {
    if (ResObj_IsInUse_C860() != 0) {
        int id = ResObj_PollActive_C950();
        cf::CfSoundSlot* slot =
            CfSoundMan_TouchSlotById((u16)CfSoundMan_PlayActorParam(id, arg2, field_00->field_0x74, f1, f2));
        if (slot != 0 && arg4 != 0 && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(arg4);
        }
    }
}

// Dispatch the in-use test (vtable slot +0x14); map the boolean result to
// -1/1 (retail preloads -1 and skips the 1 on a zero result).
int CfResObjImpl::ResObj_PollActive_C950() const {
    if (ResObj_IsInUse_C860() != 0) {
        return 1;
    }
    return -1;
}

// us-8016dce8 - resource open/activate. Runs the parent's 0x17C/0x178 init
// slots, gates on CfGameManager state / the +0x2C resolution probe, then
// builds the model + text resources through the parent's +0x90/+0x94/+0x9C
// slots (selected by parent flag bits 0x20/0x10), dispatches the +0xDC anim
// setter and finally runs the +0x38/+0x98 sub-objects.
void cf::CfResObjImpl::ResObj_ReleaseModels_C98C() {
    u8 buf64[0x44];    // sp+0x8 (FixStr<64> name buffer)

    this->field_00->CfObjectModel_releaseModelList();
    this->field_00->CfObjectModel_releaseModelSub();
    this->field_00->field_0x90 = 0;
    cf::CfObjectMove* parent = this->field_00;
    parent->field_0x94 = 0;
    if (cf::CfGameManager::getEffectFlagState() == 0) return;
    ResInfoEntry* entry = CfRes_getInstPtr170();
    int ok = 1;
    if (entry->field_0x2C->isInUse(entry) == 0) ok = 0;
    if (!ok) return;
    this->field_08 = this->field_08 + 1;
    mtl::MemManager::setMemInitFlag(false);
    if ((this->field_00->field_0x6C & 0x20) && this->field_00->mSubObj98 == 0) {
        u32 handle1 = this->ResObj_GetWork_CCBC(1);
        this->field_00->field_0x90 = CfRes_findEntryById(entry, handle1);
        f32 anim = this->field_00->CfObject_getObjScale();
        CScnItemModelNw4r* obj = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)this->field_00->field_0x90, 6, 1, 0, 0x70);
        this->field_00->installSub(obj);
        if (this->field_00->mSubObj98 != 0 &&
            (this->field_00->mSubObj98->flags7A4 & 0x800000) != 0 &&
            cf::CfGameManager::getGameSubManager() != 0 &&
            ((cf::CfResObjGm98View*)cf::CfGameManager::getGameSubManager())->field_98 != 0) {
            ((CScnItemModel*)this->field_00->mSubObj98)->vfunc78(((cf::CfResObjGm98View*)cf::CfGameManager::getGameSubManager())->field_98);
        }
        this->field_00->CfObject_setObjScale(anim);
    }
    if (this->field_00->field_0x6C & 0x10) {
        // Direct buffer derefs so the address is recomputed at each use
        // (retail emits stb/stw against sp and `addi r3, sp, 8` before the
        // formatter call, rather than keeping &buf64 in a saved register).
        ((ml::FixStr<64>*)buf64)->mString[0] = 0;   // retail stb/stw init (no bl ctor)
        ((ml::FixStr<64>*)buf64)->mLength = 0;
        if (this->field_00->field_0x9C == 0) {
            u32 handle0 = this->ResObj_GetWork_CCBC(0);
            Tok_FormatStr(*(ml::FixStr<64>*)buf64, handle0, 0, 0);
            u32 handle1 = this->ResObj_GetWork_CCBC(0);
            this->field_00->field_0x94 = (s32)CfRes_findEntryById(entry, handle1);
            this->field_00->field_0x9C = initMcaFile(
                CfRes_getScene(), (u8*)this->field_00->field_0x94, (const char*)buf64);
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    this->field_00->initAnimTarget();
    u32 handle = this->ResObj_GetWork_CCBC(1);
    u8* obj = CfRes_findEntryById(entry, (handle & 0x07FFFFFF) | 0xF0000000);
    if (obj != 0) {
        this->field_00->mColi.SetTarget((CColiProcTarget*)obj);
        CfObjectMove_setRegionAttached(this->field_00, 1);
        this->field_00->mColi.mFilter = 2;
        this->field_00->mColi.mFlags |= 0x800;
    }
    if (this->field_00->mSubObj38 != 0) {
        this->field_00->mSubObj38->pushEventId();
    }
    if (this->field_00->mSubObj98 != 0) {
        ((CScnItemModel*)this->field_00->mSubObj98)->vfunc88((this->field_00->field_0x6C >> 28) & 1);
    }
}

// Indexed read of the 2-word work area at +0x14 (index must be < 2).
u32 CfResObjImpl::ResObj_GetWork_CCBC(int index) {
    if (index < 2) {
        return field_14[index];
    }
    return 0;
}

void cf::CfResObjImpl::ResObj_Noop_CCDC() {}

// State dispatch through a function-local static PTMF table (state at +0x08
// selects the row when < 3). Row 0 is the null member pointer, which MWCC
// installs from __ptmf_null once under the static's guard byte; the other
// two rows are static {0,-1,func} data.
void CfResObjImpl::ResObj_DispatchState_CCE0() {
    static void (cf::CfResObjImpl::*table[3])() = {
        0,
        &cf::CfResObjImpl::ResObj_ReleaseModels_C98C,
        &cf::CfResObjImpl::ResObj_Noop_CCDC,
    };
    u16 idx = field_08;
    if (idx < 3) {
        (this->*table[idx])();
    }
}
