#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnIdMan.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cfsys/CfObjectImpl.hpp"

// C-ABI import from the UI window manager (retail .text:0x8013F594, unmangled;
// cf/object/CfObjectPc.hpp declares the same prototype).

// Returns the object only when its +0x64 flags word marks it as a point
// object (bit 0x4000); otherwise NULL. Retail symbol getValidObject__FPv.
cf::CfObjectPoint* getValidObject(void* obj) {
    if (obj != NULL) {
        if (static_cast<cf::CfObject*>(obj)->mKindFlags & cf::CfObject::KIND_POINT) {
            return static_cast<cf::CfObjectPoint*>(obj);
        }
    }
    return NULL;
}

namespace cf {

int CfObjectPoint::initialize(CfObjectImpl* impl) {
    setImpl(impl);
    return 1;
}

CfObjectPoint::~CfObjectPoint() {
    if (mObjectFlags & OBJ_IN_SCRIPT) {
        ArtsSelect_Remove(ArtsSelect_GetContainer(), this);
    }
    release();
}

void CfObjectPoint::resetState() {
    setVisible(1);
    mFlag91 = cf::CfObjectPoint::CF_OBJECT_POINT_KIND_NONE;
    mFlag90 = 0;
}

void CfObjectPoint::CObjectParam_loadRow() {
    Bdat_GetTable_AA34();
    u8* fp = (u8*)getFP(mObjectName);
    CObjectParam_setObjectName(getBdatStringColumnValue(fp, "name", mDataIndex).str);
    mFlag91 = getBdatStringColumnValue(fp, "icon_type", mDataIndex).b;
}

} // namespace cf

// Genuine C-linkage function: the retail symbol is the bare unmangled name
// (no __Q2 class qualifier), so it must be defined with C linkage. Other TUs
// (CfGimmick, CfMapMineManager) call it through their own C-linkage
// declarations; the first parameter is the object pointer.
extern "C" void ObjPoint_SetName_13FC(cf::CfObjectPoint* ths, const char* name, int val) {
    ths->CObjectParam_setObjectName(name);
    ths->mFlag91 = val;
}

namespace cf {

void CfObjectPoint::release() {
    if (mImpl != nullptr) {
        mImpl->resetFull();
        if (mImpl != nullptr) {
            delete mImpl;
            mImpl = nullptr;
        }
    }
    mResToken = 0;
    mObjectFlags &= OBJ_IN_SCRIPT;
}

void CfObjectPoint::update() {
    setStateBitMask3();

    if ((gmGameFlags & 0x01000000) != 0) {
        if (checkStateFlags8(1) == 0 && checkStateFlags(1) == 0) {
            return;
        }
    }

    float dist = gmScene->getFrameDelta();
    if (dist > 0.0f) {
        if (checkStateFlags8(1) != 0) {
            if (checkStateFlags(1) == 0) {
                if (CUIWindowManager::isBlocking(1) == 0) {
                    clearStateFlags8(1);
                }
            }
        }
    }

    if (checkStateFlags(1) != 0) {
        applyStateFlags(1);
        setStateBitFlag(1);
    }

    if (mImpl != nullptr) {
        mImpl->updateState();
    }
}

// Forwards the position to the driver impl (slot 0xA8).
void CfObjectPoint::vfunc6C(const ml::CVec3* vec) {
    if (mImpl == nullptr)
        return;
    mImpl->noopA8(vec);
}

void CfObjectPoint::setImpl(CfObjectImpl* impl) {
    if (mImpl != nullptr) {
        delete mImpl;
        mImpl = nullptr;
    }
    mImpl = impl;
    if (impl != nullptr) {
        impl->bindDriver(this);
        mImpl->initFields();
    }
}

void CfObjectPoint::setVisible(int enable) {
    if (enable != 0) {
        mObjectFlags |= OBJ_VISIBLE;
    } else {
        mObjectFlags &= ~OBJ_VISIBLE;
    }
}

// Places the point at (x, z), snapping y to the ground under it when the
// scene's collision manager has data.
void CfObjectPoint::setPosXZ(float x, float z) {
    ml::CVec3 pos;
    ml::CVec3 first;
    ml::CVec3 second;
    pos.x = x;
    pos.y = -1.0f;
    pos.z = z;

    if (gmScene == nullptr) {
        if (func_8049E51C(gmScene->mIdMan) != 0) {
            if (ScnColi_QueryVertical(&pos, 5.0f, 0.0f, 0, 0, 0) != 0) {
                ScnColi_CopyHitPos(&first, 0);
                ScnColi_CopyHitNormal(&second, 0);
                pos = first;
            }
        }
    }

    mPos = pos;
}

} // namespace cf
