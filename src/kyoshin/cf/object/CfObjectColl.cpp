// The five shape classes stand here ahead of CfObjectColl; they share its constant pool.

#include "kyoshin/code_800AA008.hpp"
#include "monolib/math/CVec3.hpp"
#include <nw4r/math.h>

#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/code_800AA008_Tok.hpp"
#include "types.h"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "monolib/math.hpp"
#include "monolib/math/CCol4.hpp"
#include "kyoshin/cf/CfDebugDrawManager.hpp"

namespace ml {
    struct CMat34;
}

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
namespace cf {


// ---- CfCollCircleImpl ----
// Filled debug circle at the shape position with the shape's radius
// (truncated to an integer).
void CfCollCircleImpl::drawDebug(CfObjectColl* coll) {
    CDrawGX gx;
    TexMan_ApplyCamPersp_034C(gmScene, &gx, NULL);

    ml::CCol4 col;
    col.r = 0.0f;
    col.g = 1.0f;
    col.b = 1.0f;
    col.a = 0.3f;
    gx.setCol(col);

    u32 uval = static_cast<u32>(coll->mRadius);
    ml::CVec3* pos = coll->getPosVector();
    gx.renderCircle(*pos, 0x24, static_cast<float>(uval));
}

int CfCollCircleImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    u32 uval = static_cast<u32>(coll->mRadius);
    ml::CVec3* pos = coll->getPosVector();
    return VecMath_PushOutCircleXZ(obj, *pos, static_cast<float>(uval), out);
}

// ---- CfCollSphereImpl ----
void CfCollSphereImpl::drawDebug(CfObjectColl* coll) {
    u32 uval = static_cast<u32>(coll->mRadius);
    ml::CVec3* pos = coll->getPosVector();
    cf::CfDebugDrawManager::renderSphere(pos, static_cast<float>(uval));
}

int CfCollSphereImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    u32 uval = static_cast<u32>(coll->mRadius);
    ml::CVec3* pos = coll->getPosVector();
    return VecMath_PushOutSphere(obj, *pos, static_cast<float>(uval), out);
}

// Debug box: turned by mBoxYaw, at the object's position, coloured by the area type.
void CfCollAABBImpl::drawDebug(CfObjectColl* coll) {
    float angle = coll->mBoxYaw;
    float sinVal = nw4r::math::SinRad(angle);
    float cosVal = nw4r::math::CosRad(angle);

    ml::CMat34 mat;
    mat.m[0][0] = cosVal;
    mat.m[0][1] = 0.0f;
    mat.m[0][2] = sinVal;
    mat.m[0][3] = 0.0f;
    mat.m[1][0] = 0.0f;
    mat.m[1][1] = 1.0f;
    mat.m[1][2] = 0.0f;
    mat.m[1][3] = 0.0f;
    mat.m[2][0] = -sinVal;
    mat.m[2][1] = 0.0f;
    mat.m[2][2] = cosVal;
    mat.m[2][3] = 0.0f;

    mat.replaceTranslation(*coll->getPosVector());

    ml::CCol4 lineCol;
    if ((int)coll->mAreaType == CfObjectColl::AREA_MAP_JUMP) {
        ml::CCol4 tmp;
        tmp.set(0.0f, 1.0f, 1.0f, 0.1f);
        lineCol = tmp;
    } else {
        ml::CCol4 tmp;
        tmp.set(0.0f, 0.5f, 1.0f, 0.15f);
        lineCol = tmp;
    }

    CDrawGX gx;
    TexMan_ApplyCamPersp_034C(gmScene, &gx, NULL);

    ml::CCol4 col(0.0f, 1.0f, 1.0f, 0.3f);
    gx.setCol(col);
    gx.setMatrix(mat);
    gx.setCol(lineCol);
    gx.renderCube(coll->mBoxMin, coll->mBoxMax);
}

int CfCollAABBImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    return VecMath_PushOutBoxMtx(obj, coll->mBoxMin, coll->mBoxMax, &coll->mBoxMtx, out);
}

// ---- CfCollCylinderImpl ----
// Debug cylinder coloured by collision kind (mAreaType).
void CfCollCylinderImpl::drawDebug(CfObjectColl* coll) {
    ml::CCol4 col;

    // Retail tests the map jump on its own, ahead of the chain, so a map jump ends up with the colour of the last
    // branch.
    if ((int)coll->mAreaType == CfObjectColl::AREA_MAP_JUMP) {
        float ca, cg, cr;
        cg = 1.0f;
        cr = 0.0f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cg, ca);
    }
    if ((int)coll->mAreaType == CfObjectColl::AREA_WARP) {
        float ca, cg, cr;
        cg = 0.7f;
        cr = 0.0f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cg, ca);
    } else if ((int)coll->mAreaType == CfObjectColl::AREA_ATTR) {
        if ((coll->mAreaParam & 0xFFFF) == 1) {
            float ca, cg, cr;
            cg = 0.0f;
            cr = 1.0f;
            ca = 0.2f;
            col = ml::CCol4(cr, cg, cg, ca);
        } else {
            float ca, cb, cg, cr;
            cr = 0.5f;
            cg = 0.0f;
            cb = 1.0f;
            ca = 0.1f;
            col = ml::CCol4(cr, cg, cb, ca);
        }
    } else if ((int)coll->mAreaType == CfObjectColl::AREA_MAP_PRELOAD) {
        float ca, cb, cg, cr;
        cr = 0.3f;
        cg = 1.0f;
        cb = 0.5f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cb, ca);
    } else if ((int)coll->mAreaType == CfObjectColl::AREA_EVENT) {
        float ca, cb, cg, cr;
        cr = 0.2f;
        cg = 0.3f;
        cb = 1.0f;
        ca = 0.15f;
        col = ml::CCol4(cr, cg, cb, ca);
    } else {
        float ca, cb, cg, cr;
        cr = 0.0f;
        cg = 0.5f;
        cb = 1.0f;
        ca = 0.15f;
        col = ml::CCol4(cr, cg, cb, ca);
    }

    cf::CfDebugDrawManager::renderCylinder(&coll->mSegStart, &coll->mSegEnd, &col, coll->mRadius);
}

// Push the object out of the cylinder grown by offset. A near-zero offset
// tests the whole cylinder; otherwise the probe origin drops by 0.4*offset
// and the height span grows by the remainder.
int CfCollCylinderImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    // Axis height span, used to clamp the probe point along Y.
    float heightDiff = coll->mSegEnd.y - coll->mSegStart.y;

    if (offset < 0.01f) {
        // Whole cylinder: probe straight from mStart with radius grown by offset.
        return VecMath_PushOutCylinder(obj, coll->mSegStart, out, coll->mRadius + offset, heightDiff);
    } else {
        // Truncated segment: drop the probe origin by 0.4*offset and extend the
        // height span by what remains (offset - 0.4*offset).
        ml::CVec3 pos = coll->mSegStart;
        float adj = 0.4f * offset;
        pos.y -= adj;
        float height = heightDiff + (offset - adj);
        return VecMath_PushOutCylinder(obj, pos, out, coll->mRadius + offset, height);
    }
}

// ---- CfCollCapsuleImpl ----
void CfCollCapsuleImpl::drawDebug(CfObjectColl* coll) {
    ml::CCol4 col(0.0f, 0.5f, 1.0f, 0.15f);

    if ((int)coll->mAreaType == CfObjectColl::AREA_MAP_JUMP) {
        col = ml::CCol4(0.0f, 1.0f, 1.0f, 0.1f);
    } else if ((int)coll->mAreaType == CfObjectColl::AREA_WARP) {
        col = ml::CCol4(0.0f, 0.75f, 0.75f, 0.1f);
    }

    cf::CfDebugDrawManager::renderCapsule(&coll->mSegStart, &coll->mSegEnd, &col, coll->mRadius);
}

int CfCollCapsuleImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    return VecMath_SegSphereProbe(obj, coll->mSegStart, coll->mSegEnd, out, coll->mRadius + offset);
}

} // namespace cf

// ---- CfObjectColl ----

// The object as an area, or null when it is none.
cf::CfObjectColl* toCollObject(cf::CfObject* obj) {
    if (obj && (obj->mKindFlags & cf::CfObject::KIND_ATTR))
        return static_cast<cf::CfObjectColl*>(obj);
    return 0;
}

namespace cf {

int CfObjectColl::initialize(CfObjectImpl* impl) {
    mHitTimer = 0.0f;
    setImpl(impl);
    return true;
}

CfObjectColl::~CfObjectColl() {
    release();
}

void CfObjectColl::resetState() {
    setVisible(1);
}

} // namespace cf

// Shape strategy for mShape (1..5); anything else tests as a sphere.
cf::CfCollImpl* getCollImpl(cf::CfObjectColl* coll) {
    static cf::CfCollCircleImpl sCircle;
    static cf::CfCollSphereImpl sSphere;
    static cf::CfCollAABBImpl sAABB;
    static cf::CfCollCylinderImpl sCylinder;
    static cf::CfCollCapsuleImpl sCapsule;
    static cf::CfCollImpl* sImpls[6] = {&sSphere, &sCircle, &sSphere, &sAABB, &sCylinder, &sCapsule};

    int id = coll->mShape;
    if (1 <= id) {
        if (id < 6) {
            return sImpls[id];
        }
    }
    return &sSphere;
}

namespace cf {

void CfObjectColl::vfunc6C(const ml::CVec3* vec) {
    CfObjectPoint::vfunc6C(vec);
}

} // namespace cf

// Whether obj is inside the area; *out gets the position pushed out of it. A new area with AREA_WAIT_LEAVE does
// not count until the object has left it once. Warp points and landmarks count only after some time inside.
int cf::CfObjectColl::hitTest(CfObject* obj, ml::CVec3* out, float f1) {
    if (obj == NULL)
        return 0;
    u32 flags = mObjectFlags;
    if (flags & 0x00040000)
        return 0;
    if (!(flags & 0x00010000) && out != NULL) {
        *out = *obj->getPosVector();
        out = NULL; // vector already captured; loader receives a null sink
    }
    int ok = getCollImpl(this)->pushOut(this, obj, out, f1);
    // Retail reads the word again for the clear, so the test goes through a const view.
    const u16& areaFlags = mAreaFlags;
    if (areaFlags & AREA_WAIT_LEAVE) {
        if (ok != 0) {
            ok = 0;
        } else {
            mAreaFlags &= ~AREA_WAIT_LEAVE;
        }
    }
    if ((int)mAreaType == AREA_WARP) {
        if (ok != 0) {
            if (gmGameFlags & 0x00200000) {
                mHitTimer = 30.0f;
            } else {
                mHitTimer += cf::CfGameManager::getPlayRate();
            }
            if (mHitTimer < 30.0f) {
                ok = 0;
            } else {
                mHitTimer = 30.0f;
            }
        } else {
            mHitTimer = 0.0f;
        }
    } else if ((int)mAreaType == AREA_LANDMARK) {
        if (ok != 0) {
            mHitTimer += cf::CfGameManager::getPlayRate();
            if (mHitTimer < 3.0f) {
                ok = 0;
            } else {
                mHitTimer = 3.0f;
            }
        } else {
            mHitTimer = 0.0f;
        }
    }
    if (ok != 0 && ((int)mAreaType == AREA_MAP_JUMP || (int)mAreaType == AREA_WARP)) {
        if ((int)mShape == SHAPE_BOX) {
            mHitRate = 0.0f;
        } else {
            mHitRate = VecMath_SegmentParam(
                mSegStart,
                mSegEnd,
                *obj->getPosVector());
        }
    }
    return ok;
}


namespace cf {

void CfObjectColl::warp(const ml::CVec3* vec) {
    setPos(vec);
}

// Set the position on the ground.
void CfObjectColl::warpToGround(const ml::CVec3* vec, float amount) {
    setPosOnGround(vec, amount);
    setPos(&mPos);
}

} // namespace cf

// Warp point (script command) with the sounds and effects of leaving and arriving.
void cf::CfObjectColl::setupWarp(const ml::CVec3* a, const ml::CVec3* b,
                   u32 p4, u32 p5, u32 p6, u32 p7, float val) {
    this->setPos(a);
    this->mSegStart = *a;
    this->mSegEnd = *b;
    this->mRadius = val;
    this->mShape = SHAPE_CYLINDER;
    this->mAreaType = AREA_WARP;
    this->mSoundOut = p5;
    this->mEffectOut = p4;
    this->mSoundIn = p7;
    this->mEffectIn = p6;
    this->mHitTimer = 0.0f;
    this->mAreaFlags |= AREA_WAIT_LEAVE;
}

// Map jump between two points.
void cf::CfObjectColl::setupMapJump(const ml::CVec3* a, const ml::CVec3* b, float val) {
    this->setPos(a);
    this->mSegStart = *a;
    this->mSegEnd = *b;
    this->mRadius = val;
    this->mShape = SHAPE_CAPSULE;
    this->mAreaType = AREA_MAP_JUMP;
    this->mAreaFlags |= AREA_WAIT_LEAVE;
}

// Line and direction the player arrives at after a map jump.
void cf::CfObjectColl::setJumpPos(const ml::CVec3* a, const ml::CVec3* b, float f1, float f2) {
    this->setPos(a);
    this->mLerpStart = *a;
    this->mLerpEnd = *b;
    this->mJumpRadius = f1;
    this->mJumpYaw = f2;
}

// Map jump with a turned box. Retail copies `a` into both ends of the segment; the pointers are not const because
// retail reads it again in between.
void cf::CfObjectColl::setupMapJumpBox(ml::CVec3* a, const ml::CVec3* ext,
                   float angle) {
    this->mSegStart = *a;
    this->mSegEnd = *a;
    this->mRadius = 0.0f;
    this->setPos(a);
    ml::CMat34& mat = this->mBoxMtx;
    this->mBoxMin.x = -ext->x;
    this->mBoxMin.y = 0.0f;
    this->mBoxMin.z = -ext->z;
    this->mBoxMax.x = ext->x;
    this->mBoxMax.y = ext->y;
    this->mBoxMax.z = ext->z;
    this->mBoxYaw = 0.0f;
    f32 s = nw4r::math::SinRad(angle);
    f32 c = nw4r::math::CosRad(angle);
    mat.m[0][0] = c;
    mat.m[0][1] = 0.0f;
    mat.m[0][2] = s;
    mat.m[0][3] = 0.0f;
    mat.m[1][0] = 0.0f;
    mat.m[1][1] = 1.0f;
    mat.m[1][2] = 0.0f;
    mat.m[1][3] = 0.0f;
    mat.m[2][0] = -s;
    mat.m[2][1] = 0.0f;
    mat.m[2][2] = c;
    mat.m[2][3] = 0.0f;
    mat.m[0][3] = a->x;
    mat.m[1][3] = a->y;
    mat.m[2][3] = a->z;
    PSMTXInverse(mat.mtx, mat.mtx);
    this->mShape = SHAPE_BOX;
    this->mAreaType = AREA_MAP_JUMP;
    this->mAreaFlags |= AREA_WAIT_LEAVE;
}

// Point of the arrival line at the rate the player crossed the jump. name-guess.
ml::CVec3 cf::CfObjectColl::getLerpPos() {
    float s = mHitRate;
    ml::CVec3 step = (mLerpEnd - mLerpStart) * s;
    return step + mLerpStart;
}

// Centre of the shape: the object's own position for the rotated box (kind 3),
// otherwise the midpoint of the segment. Name-guess; by value, as the map jump
// markers of CMiniMap::UpdateMapIcons take it straight from the call.
ml::CVec3 cf::CfObjectColl::getCenterPos() {
    if ((int)mShape == SHAPE_BOX) {
        return *getPosVector();
    }
    ml::CVec3 center = (mSegStart + mSegEnd) * 0.5f;
    return center;
}

// Area that loads another map ahead of time.
void cf::CfObjectColl::setupMapPreload(const ml::CVec3* a, const ml::CVec3* b, float val) {
    this->setPos(a);
    this->mSegStart = *a;
    this->mSegEnd = *b;
    this->mRadius = val;
    this->mShape = SHAPE_CYLINDER;
    this->mAreaType = AREA_MAP_PRELOAD;
}

// Area that starts an event.
void cf::CfObjectColl::setupEvent(const ml::CVec3* a, const ml::CVec3* b, float val) {
    this->setPos(a);
    this->mSegStart = *a;
    this->mSegEnd = *b;
    this->mRadius = val;
    this->mShape = SHAPE_CYLINDER;
    this->mAreaType = AREA_EVENT;
}

// Area of a town.
void cf::CfObjectColl::setupTown(const ml::CVec3* a, const ml::CVec3* b, float val) {
    this->setPos(a);
    this->mSegStart = *a;
    this->mSegEnd = *b;
    this->mRadius = val;
    this->mShape = SHAPE_CYLINDER;
    this->mAreaType = AREA_TOWN;
}

// Area with an attribute (see setAttrId).
void cf::CfObjectColl::setupAttr(const ml::CVec3* a, const ml::CVec3* b, float val) {
    this->setPos(a);
    this->mSegStart = *a;
    this->mSegEnd = *b;
    this->mRadius = val;
    this->mShape = SHAPE_CYLINDER;
    this->mAreaType = AREA_ATTR;
}

// Same with a turned box.
void cf::CfObjectColl::setupAttrBox(ml::CVec3* pos, const ml::CVec3* ext, float angle) {
    this->setPos(pos);
    ml::CMat34& mat = this->mBoxMtx;
    ml::CVec3 e;
    e.x = ext->x;
    e.y = ext->y;
    e.z = ext->z;
    this->mBoxMin.x = -e.x;
    this->mBoxMin.y = 0.0f;
    this->mBoxMin.z = -e.z;
    this->mBoxMax.x = e.x;
    this->mBoxMax.y = e.y;
    this->mBoxMax.z = e.z;
    this->mBoxYaw = angle;
    f32 s = nw4r::math::SinRad(angle);
    f32 c = nw4r::math::CosRad(angle);
    mat.m[0][0] = c;
    mat.m[0][1] = 0.0f;
    mat.m[0][2] = s;
    mat.m[0][3] = 0.0f;
    mat.m[1][0] = 0.0f;
    mat.m[1][1] = 1.0f;
    mat.m[1][2] = 0.0f;
    mat.m[1][3] = 0.0f;
    mat.m[2][0] = -s;
    mat.m[2][1] = 0.0f;
    mat.m[2][2] = c;
    mat.m[2][3] = 0.0f;
    mat.m[0][3] = pos->x;
    mat.m[1][3] = pos->y;
    mat.m[2][3] = pos->z;
    PSMTXInverse(mat.mtx, mat.mtx);
    this->mShape = SHAPE_BOX;
    this->mAreaType = AREA_ATTR;
}

// Area of a landmark or a location.
void cf::CfObjectColl::setupLandmark(const ml::CVec3* a, const ml::CVec3* b, float val) {
    mHitTimer = 0.0f;
    setPos(a);
    mSegStart = *a;
    mSegEnd = *b;
    mRadius = val;
    mShape = SHAPE_CYLINDER;
    mAreaType = AREA_LANDMARK;
}

// Same with a turned box. pos is not const because retail stores the translation twice.
void cf::CfObjectColl::setupLandmarkBox(ml::CVec3* pos, const ml::CVec3* ext, float angle) {
    setPos(pos);
    ml::CMat34& mat = mBoxMtx;
    ml::CVec3 e;
    e.x = ext->x;
    e.y = ext->y;
    e.z = ext->z;
    mBoxMin.x = -e.x;
    mBoxMin.y = 0.0f;
    mBoxMin.z = -e.z;
    mBoxMax.x = e.x;
    mBoxMax.y = e.y;
    mBoxMax.z = e.z;
    mBoxYaw = angle;
    mHitTimer = 0.0f;
    f32 s = nw4r::math::SinRad(angle);
    f32 c = nw4r::math::CosRad(angle);
    mat.m[0][0] = c;
    mat.m[0][1] = 0.0f;
    mat.m[0][2] = s;
    mat.m[0][3] = 0.0f;
    mat.m[1][0] = 0.0f;
    mat.m[1][1] = 1.0f;
    mat.m[1][2] = 0.0f;
    mat.m[1][3] = 0.0f;
    mat.m[2][0] = -s;
    mat.m[2][1] = 0.0f;
    mat.m[2][2] = c;
    mat.m[2][3] = 0.0f;
    mat.m[0][3] = pos->x;
    mat.m[1][3] = pos->y;
    mat.m[2][3] = pos->z;
    PSMTXInverse(mat.mtx, mat.mtx);
    mShape = SHAPE_BOX;
    mAreaType = AREA_LANDMARK;
}

// Set the map the area belongs to and the name made from it.
void cf::CfObjectColl::setMapArea(u32 a, u32 b, const char* name) {
    this->mAreaParam = Tok_Pack08(a, b);
    this->mNames[0].format("%02d%02df", a, b);
}

// Set or clear one of the two names.
void cf::CfObjectColl::setEventName(const char* name, int index) {
    if (name != NULL) {
        this->mNames[index].mLength = strlen(name);
        strcpy(this->mNames[index].mString, name);
    } else {
        this->mNames[index].mString[0] = '\0';
        this->mNames[index].mLength = 0;
    }
}

// Set the event file and the name made from it.
void cf::CfObjectColl::setEventFile(const char* name, const char* tag) {
    this->mAreaParam = Tok_ParseFile(name);
    this->mNames[0].format("%s", name);
}

void cf::CfObjectColl::setLandmark(u32 a, u32 b) {
    mAreaParam = (a << 16) + b;
}

#include "kyoshin/cf/CtrlRemoteApi.hpp"
void cf::CfObjectColl::setLandmarkFound(u32 value) {
    unsigned long v = mAreaParam;
    setGameFlag((v >> 16) + FLAG_LANDMARK, value);
}

bool cf::CfObjectColl::isLandmarkFound() {
    return getGameFlag((mAreaParam >> 16) + FLAG_LANDMARK) != 0;
}

void cf::CfObjectColl::setAttrId(u32 val) { mAreaParam = val; }
