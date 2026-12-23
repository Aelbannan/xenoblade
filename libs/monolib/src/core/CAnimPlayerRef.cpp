// Joint binding of an effect act (see CLytBind.hpp).
#include <harness_catalog.h>
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <math.h>
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/effect/CERand.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/core/code_804F0258.hpp"
#include "monolib/core/CLytBind.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceGX.hpp"

namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

CAnimPlayerRef::CAnimPlayerRef() {
    mMtx = NULL;
    mAct = NULL;
    mName = NULL;
}

void CAnimPlayerRef::bind(IEffectAct* act, const char* name) {
    mAct = act;
    mName = name;
    mMtx = NULL;
    if (act != NULL && name != NULL) {
        if (act->EffectActNw4rHasDirectAct()) {
            mMtx = mAct->EffectActNw4rFindActGated(mName);
        }
    }
}

void CAnimPlayerRef::attach(IEffectAct* act) {
    if (mAct != act) {
        bind(act, mName);
    }
    if (mMtx == NULL && mAct != NULL && mName != NULL) {
        if (mAct->EffectActNw4rHasDirectAct()) {
            mMtx = mAct->EffectActNw4rFindActGated(mName);
        }
    }
}

// Copy a joint matrix with each basis column rescaled to unit length.
static inline void removeScale(const nw4r::math::MTX34* in, nw4r::math::MTX34* out) {
    for (int i = 0; i < 3; i++) {
        ml::CVec3 col(in->m[0][i], in->m[1][i], in->m[2][i]);
        f32 mag = nw4r::math::VEC3LenSq(col);
        if (mag) {
            nw4r::math::VEC3Scale(col, col, 1.0f / nw4r::math::FSqrt(mag));
            out->m[0][i] = col.x;
            out->m[1][i] = col.y;
            out->m[2][i] = col.z;
        } else {
            out->m[0][i] = in->m[0][i];
            out->m[1][i] = in->m[1][i];
            out->m[2][i] = in->m[2][i];
        }
        out->m[0][3] = in->m[0][3];
        out->m[1][3] = in->m[1][3];
        out->m[2][3] = in->m[2][3];
    }
}

// Rotation of the bound joint matrix as an axis/angle MTX34, without its scale
// when the act reports itself in range.
bool CAnimPlayerRef::getRotMtx(nw4r::math::MTX34* out) {
    if (mMtx == NULL) return false;

    f32 angle;
    ml::CVec3 axis;
    if (mAct->EffectActNw4rCheckRange()) {
        ml::CMat34 mat;
        removeScale(mMtx, mat);
        mat.getRotAxis(axis, &angle);
    } else {
        reinterpret_cast<ml::CMat34*>(mMtx)->getRotAxis(axis, &angle);
    }
    nw4r::math::MTX34RotAxisRad(out, axis, angle);
    return true;
}

s32 CAnimPlayerRef::getPos(ml::CVec3* out) const {
    if (mMtx == NULL) return 0;
    const nw4r::math::MTX34* p = mMtx;
    // Translation column of the joint matrix.
    f32 z = p->m[2][3];
    f32 y = p->m[1][3];
    f32 x = p->m[0][3];
    *out = ml::CVec3(x, y, z);
    return 1;
}
