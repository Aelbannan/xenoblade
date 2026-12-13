#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"

// Retail data symbols referenced from this unit.

#include "monolib/math/CVec3.hpp"

// Presentation/event bitfield owned by CUICfManager (.sbss).

// Shared distance helper (defined in code_800A3B24.cpp); retail symbol is flat.
float VecMath_SegmentParam(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c);

namespace cf {

// CfObject / CObjectParam / CObjectState virtuals and fields are declared once
// on the real classes in kyoshin/cf/object/CfObject.hpp, in retail vtable order
// (lbl_eu_80528600). This header only adds the Point/Coll family on top.

class CfObjectPoint : public CfObject {
public:
    virtual ~CfObjectPoint();          // +0x54 override; defined in CfObjectPoint.cpp

    void notifyChildUpdate(const ml::CVec3* pos); // non-virtual helper (external)
    virtual void CfObject_setMoveTargetVec(const ml::CVec3* vec); // +0x9C (defined in pluginCfs.cpp)
    int isCollEnabled();                          // +0x160 retail spelling

    // size 0x94: the factory's 0x4000 case allocates 0x94 bytes, stores the
    // CfObjectPoint vtable and clears +0x90 (code_800B06A4).
    u8 mFlag90;     // 0x90
    u8 mFlag91;     // 0x91 object kind (CMenuKeyAssign / CHelp_Target / CfObjEnumList)
};

class CfObjectColl : public CfObjectPoint {
public:
    ~CfObjectColl();                   // +0x54 most-derived destructor
    int resetCollTimer(CfObjectImpl* impl); // +0x58
    void enableCollision();              // +0x5C
    void refreshCollLink(const ml::CVec3* pos); // +0x6C
    void copyCollPosition();              // +0xB8

    u32 field_0x94;
    u32 field_0x98;
    u32 field_0x9C;                    // packed resource id
    ml::CVec3 mSegStart;               // 0xA0 segment / box corner A
    ml::CVec3 mSegEnd;                 // 0xAC segment / box corner B
    float field_0xB8;
    ml::CVec3 mLerpStart;              // 0xBC
    ml::CVec3 mLerpEnd;                // 0xC8
    float field_0xD4;
    float field_0xD8;
    float field_0xDC;
    float field_0xE0;
    float field_0xE4;
    float field_0xE8;
    float field_0xEC;
    Mtx field_0xF0;
    ml::FixStr<16> fieldName120;       // formatted display name (0x14-byte entry)
    u8 pad134[0x148 - 0x134];
    float field_0x148;
    float field_0x14C;
    float field_0x150;
    float field_0x154;
    u16 field_0x158;
    u16 field_0x15A;
    u16 field_0x15C;
    u16 field_0x15E;
    u16 field_0x160;
};

// Stateless collision-implementation interface.
// (CfCollCapsuleImpl / CfCollCylinderImpl / CfCollAABBImpl / CfCollSphereImpl /
// CfCollCircleImpl) carry no data members: each instance is just its vptr
// storage, and the registry slots below double as those instances.
class CfCollImpl {
public:
    virtual void CfCollImpl_UnkVirtualFunc1(); // +0x08
    virtual int load(CfObjectColl* self, CfObject* obj, ml::CVec3* out,
                     float angle);             // +0x0C
};

} // namespace cf

// Static coll-impl instance registry (lazily initialized singletons). Each
// lbl_eu_80663Exx word is the instance itself; its content becomes the vptr
// (one of the five leaf vtables below) on first use.
extern s8 lbl_eu_80663EA0;
extern s8 lbl_eu_80663EA8;
extern s8 lbl_eu_80663EB0;
extern s8 lbl_eu_80663EB8;
extern s8 lbl_eu_80663EC0;
extern cf::CfCollImpl lbl_eu_80663EA4;
extern cf::CfCollImpl lbl_eu_80663EAC;
extern cf::CfCollImpl lbl_eu_80663EB4;
extern cf::CfCollImpl lbl_eu_80663EBC;
extern cf::CfCollImpl lbl_eu_80663EC4;
extern cf::CfCollImpl* lbl_eu_805285E8[6];
// Leaf vtables: CfCollCircleImpl / SphereImpl / AABBImpl / CylinderImpl /
// CapsuleImpl (split1.s lbl_eu_80528820..87A0, RTTI typestrs confirmed).
extern u8 lbl_eu_80528820[];
extern u8 lbl_eu_80528800[];
extern u8 lbl_eu_805287E0[];
extern u8 lbl_eu_805287C0[];
extern u8 lbl_eu_805287A0[];

// Shape setup helpers defined in CfObjectColl.cpp (flat retail names).
extern "C" {
void CollObjSetupVecsState0(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, f32 radius);
void CollObjSetupVecsState1(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, f32 radius);
void CollObjSetupVecsState2(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, f32 radius);
void CollObjSetupVecsState3(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, f32 radius);
void CollObjSetupVecsState4(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, f32 radius);
void CollObjSetupVecsState5(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, f32 radius);
void CollObjSetupVecsState6(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b,
                            u16 p4, u16 p5, u16 p6, u16 p7, f32 radius);
void CollObjSetupVecPair(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, f32 f1, f32 f2);
}

// Free collision helpers defined in CfObjectColl.cpp (real C++ linkage).
void CollObjSetupRotBoxFromAVec(cf::CfObjectColl* self, ml::CVec3* a,
                                const ml::CVec3* ext, f32 angle);
void CollObjSetupRotBoxState5(cf::CfObjectColl* self, ml::CVec3* pos,
                              const ml::CVec3* ext, f32 angle);
void CollObjSetupRotBoxState4Timed(cf::CfObjectColl* self, ml::CVec3* pos,
                                   const ml::CVec3* ext, f32 angle);
void CollObjSetNameSlot(cf::CfObjectColl* self, const char* name, int index);
void CollObjPackResIdWords(void* self, u32 a, u32 b);
void CollObjSetResIdReady(void* self, u32 value);

// Null-guarded coll-object test: the object when its +0x64 bit 0x8000 (coll
// object) is set, else 0. Defined in CfObjectColl.cpp (flat retail name).
extern "C" cf::CfObjectColl* CollObjHasFlag64Bit15(cf::CfObject* obj);
