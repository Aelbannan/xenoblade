#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cfsys/CfObjectImpl.hpp"

// C-ABI import from the UI window manager (retail .text:0x8013F594, unmangled;
// cf/object/CfObjectPc.hpp declares the same prototype).
extern "C" int UIWin_HasPendingUpdate(int flag);

// Returns the object only when its +0x64 flags word marks it as a point
// object (bit 0x4000); otherwise NULL. Retail symbol getValidObject__FPv.
cf::CfObjectPoint* getValidObject(void* obj) {
    if (obj != NULL) {
        if (static_cast<cf::CfObject*>(obj)->unk64 & 0x4000) {
            return static_cast<cf::CfObjectPoint*>(obj);
        }
    }
    return NULL;
}

namespace cf {

int CfObjectPoint::CfObject_initialize(CfObjectImpl* impl) {
    CfObject_setImpl(impl);
    return 1;
}

CfObjectPoint::~CfObjectPoint() {
    if (mFlags68 & 0x40000000) {
        ArtsSelect_Remove(ArtsSelect_GetContainer(), this);
    }
    CfObject_releaseMoveTargets();
}

void CfObjectPoint::CfObject_UnkVirtualFunc3() {
    setPointEnabled(1);
    mFlag91 = cf::CfObjectPoint::CF_OBJECT_POINT_KIND_NONE;
    mFlag90 = 0;
}

void CfObjectPoint::CObjectParam_UnkVirtualFunc4() {
    Bdat_GetTable_AA34();
    u8* fp = (u8*)getFP(mObjectName);
    u32 name = getBdatStringColumnValue(fp, "name", unk8C_3);
    CObjectParam_setObjectName(reinterpret_cast<const char*>(name));
    u32 val = getBdatStringColumnValue(fp, "icon_type", unk8C_3);
    mFlag91 = *(u8*)&val;
}

} // namespace cf

// Genuine C-linkage function: the retail symbol is the bare unmangled name
// (no __Q2 class qualifier), so it must be defined with C linkage. Other TUs
// (CfGimmick, CfMapMineManager) call it through their own C-linkage
// declarations; the first parameter is the object pointer.
extern "C" void ObjPoint_SetName_13FC(cf::CfObjectPoint* ths, u32 a, u8 val) {
    ths->CObjectParam_setObjectName(reinterpret_cast<const char*>(a));
    ths->mFlag91 = val;
}

namespace cf {

void CfObjectPoint::CfObject_releaseMoveTargets() {
    if (mSubObj38 != nullptr) {
        mSubObj38->resetFull();
        if (mSubObj38 != nullptr) {
            delete mSubObj38;
            mSubObj38 = nullptr;
        }
    }
    mTarget70 = 0;
    mFlags68 &= 0x40000000;
}

void CfObjectPoint::CfObject_UnkVirtualFunc4() {
    setStateBitMask3();

    if ((gmGameFlags & 0x01000000) != 0) {
        if (checkStateFlags8(1) == 0 && checkStateFlags(1) == 0) {
            return;
        }
    }

    float dist = gmScene->getFrameDelta();
    if (dist > lbl_eu_80666B48) {
        if (checkStateFlags8(1) != 0) {
            if (checkStateFlags(1) == 0) {
                if (UIWin_HasPendingUpdate(1) == 0) {
                    clearStateFlags8(1);
                }
            }
        }
    }

    if (checkStateFlags(1) != 0) {
        applyStateFlags(1);
        setStateBitFlag(1);
    }

    if (mSubObj38 != nullptr) {
        mSubObj38->updateState();
    }
}

// Forwards the position to the driver impl (slot 0xA8).
void CfObjectPoint::CfObject_UnkVirtualFunc7(const ml::CVec3* vec) {
    if (mSubObj38 == nullptr)
        return;
    mSubObj38->noopA8(vec);
}

void CfObjectPoint::CfObject_setImpl(CfObjectImpl* impl) {
    if (mSubObj38 != nullptr) {
        delete mSubObj38;
        mSubObj38 = nullptr;
    }
    mSubObj38 = impl;
    if (impl != nullptr) {
        impl->bindDriver(this);
        mSubObj38->initFields();
    }
}

void CfObjectPoint::setPointEnabled(int enable) {
    if (enable != 0) {
        mFlags68 |= 0x00100000;
    } else {
        mFlags68 &= ~0x00100000;
    }
}

// Places the point at (x, z), snapping y to the ground under it when the
// scene's collision manager has data.
void CfObjectPoint::CfObject_setPosXZ(float x, float z) {
    ml::CVec3 pos;
    ml::CVec3 first;
    ml::CVec3 second;
    pos.x = x;
    pos.y = lbl_eu_80666B4C;
    pos.z = z;

    if (gmScene == nullptr) {
        u8* source = *(u8**)((u8*)gmScene + 0x74);
        if (func_8049E51C(source) != 0) {
            if (ScnRes_VertRayForward_E398(&pos, 0, 0, 0,
                              lbl_eu_80666B50[0], lbl_eu_80666B48) != 0) {
                ScnRes_CopyEntryHead(&first, 0);
                ScnRes_CopyEntryMid(&second, 0);
                pos = first;
            }
        }
    }

    mPos = pos;
}

} // namespace cf

// Retail tables owned by this unit.
// .sdata2: 0.0f frame-delta floor (updatePointState), -1.0f default height
// (setPosXZ), 5.0f vertical-ray length (setPosXZ). The retail section is
// 0x10: the trailing word past the 5.0f is section alignment padding (no
// code reads it).
#pragma section data_type ".sdata2" ".sdata2"
extern __declspec(section ".sdata2") const float lbl_eu_80666B48 = 0.0f;
extern __declspec(section ".sdata2") const float lbl_eu_80666B4C = -1.0f;
extern __declspec(section ".sdata2") const float lbl_eu_80666B50[2] = { 5.0f, 0.0f };
