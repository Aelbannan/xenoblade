#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"

// Retail data symbols referenced from this unit.

#include "monolib/math/CVec3.hpp"

// Presentation/event bitfield owned by CUICfManager (.sbss).

// Shared distance helper (defined in code_800A3B24.cpp); retail symbol is flat.
float VecMath_SegmentParam(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c);

namespace cf {

// CfObject / CObjectParam / CObjectState virtuals and fields are declared once
// on the real classes in kyoshin/cf/object/CfObject.hpp, in retail vtable order
// (__vt__Q22cf12CfObjectColl). This header only adds the Coll family on top
// of CfObjectPoint (kyoshin/cf/object/CfObjectPoint.hpp).

class CfObjectColl;

// Stateless collision-shape strategy: CfObjectColl::field_0x98 selects one
// of the five function-local singletons in getCollImpl. Each reads the
// shape's geometry off the CfObjectColl it is handed.
class CfCollImpl {
public:
    virtual void drawDebug(CfObjectColl* coll) = 0;                                    //0x08
    virtual int pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) = 0; //0x0C
};

class CfCollCircleImpl : public CfCollImpl {
public:
    virtual void drawDebug(CfObjectColl* coll);
    virtual int pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset);
};

class CfCollSphereImpl : public CfCollImpl {
public:
    virtual void drawDebug(CfObjectColl* coll);
    virtual int pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset);
};

class CfCollAABBImpl : public CfCollImpl {
public:
    virtual void drawDebug(CfObjectColl* coll);
    virtual int pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset);
};

class CfCollCylinderImpl : public CfCollImpl {
public:
    virtual void drawDebug(CfObjectColl* coll);
    virtual int pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset);
};

class CfCollCapsuleImpl : public CfCollImpl {
public:
    virtual void drawDebug(CfObjectColl* coll);
    virtual int pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset);
};

class CfObjectColl : public CfObjectPoint {
public:
    // Inline: the factory (code_800B06A4, kind 0x18000) inlines it after
    // the CfObject / CfObjectPoint parts.
    CfObjectColl()
        : field_0x94(0), field_0x98(1), field_0x9C(0), field_0x148(360.0f), field_0x158(0) {}

    virtual ~CfObjectColl();
    virtual int CfObject_initialize(CfObjectImpl* impl);                       //0x58
    virtual void CfObject_UnkVirtualFunc3();                                   //0x5C
    virtual void CfObject_UnkVirtualFunc7(const ml::CVec3* vec);               //0x6C
    virtual void CfObject_syncMoveTarget(const ml::CVec3* vec);                //0xA8
    virtual void CfObject_applyMoveOffset(const ml::CVec3* vec, float amount); //0xB8

    s32 field_0x94;                    // state (signed: retail cmpwi)
    u32 field_0x98;                    // shape kind (selects the CfCollImpl)
    u32 field_0x9C;                    // packed resource id
    ml::CVec3 mSegStart;               // 0xA0 segment / box corner A
    ml::CVec3 mSegEnd;                 // 0xAC segment / box corner B
    float field_0xB8;                  // radius
    ml::CVec3 mLerpStart;              // 0xBC
    ml::CVec3 mLerpEnd;                // 0xC8
    float field_0xD4;
    ml::CVec3 mBoxMin;                 // 0xD8 AABB minimum (box space)
    ml::CVec3 mBoxMax;                 // 0xE4 AABB maximum (box space)
    Mtx mBoxMtx;                       // 0xF0 box placement matrix
    ml::FixStr<16> mNames[2];          // 0x120 display names (slot 0 formatted from the res id)
    float field_0x148;
    float field_0x14C;                 // AABB yaw
    float field_0x150;
    float field_0x154;                 // hit timer
    u16 field_0x158;
    u16 field_0x15A;
    u16 field_0x15C;
    u16 field_0x15E;
    u16 field_0x160;

    // Shape setup (field_0x98 = shape kind, field_0x94 = state).
    void setupVecsState0(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupVecsState1(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupVecsState2(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupVecsState3(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupVecsState5(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupVecsState6(const ml::CVec3* a, const ml::CVec3* b,
                         u16 p4, u16 p5, u16 p6, u16 p7, f32 radius);
    void setupVecPair(const ml::CVec3* a, const ml::CVec3* b, f32 f1, f32 f2);
    void setupRotBoxFromAVec(ml::CVec3* a, const ml::CVec3* ext, f32 angle);
    void setupRotBoxState5(ml::CVec3* pos, const ml::CVec3* ext, f32 angle);
    // Resource id / display names. The trailing name/tag arguments are passed
    // by every retail caller (pluginCfs r6/r5) but unused by the body.
    void setResIdPairName(u32 a, u32 b, const char* name);
    void setNameSlot(const char* name, int index);
    void setResIdPathName(const char* name, const char* tag);
    void storeResIdRaw(u32 val);
};

} // namespace cf


// Shape setup helper defined in CfObjectColl.cpp, called from CfGameManager.
extern "C" {
void CollObjSetupVecsState4(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, f32 radius);
}

// Free collision helpers defined in CfObjectColl.cpp (real C++ linkage).
void CollObjSetupRotBoxState4Timed(cf::CfObjectColl* self, ml::CVec3* pos,
                                   const ml::CVec3* ext, f32 angle);
void CollObjPackResIdWords(void* self, u32 a, u32 b);
void CollObjSetResIdReady(void* self, u32 value);
bool CollObjTestResIdReady(void* self);
void CollObjLerpVecPair(ml::CVec3* out, cf::CfObjectColl* coll);
// Proximity probe against obj (state-dependent shape test, +0x154 timer).
extern "C" int CollObjLoadResourceTimed(cf::CfObjectColl* self, cf::CfObject* obj, ml::CVec3* out, float f1);

// Null-guarded coll-object test: the object when its +0x64 bit 0x8000 (coll
// object) is set, else 0. Defined in CfObjectColl.cpp (flat retail name).
extern "C" cf::CfObjectColl* CollObjHasFlag64Bit15(cf::CfObject* obj);
void CollObjScaledVecSum(ml::CVec3* out, cf::CfObjectColl* coll);
