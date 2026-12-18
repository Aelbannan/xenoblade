#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/math/CVec3.hpp"

// SDA floats owned by CfObjectPoint.cpp (.sdata2).
extern const float lbl_eu_80666B48;
extern const float lbl_eu_80666B4C;
// 2-word sdata2 entry: 5.0f vertical-ray length, then an emitted zero word
// (retail section is 0x10; no code reads the second word).
extern const float lbl_eu_80666B50[2];

// C-linkage imports (retail symbol names).
extern "C" u32 func_8049E51C(u8* idMan);

namespace cf {

// Map point object (factory kind 0x4000, 0x94 bytes). Retail vtable
// __vt__Q22cf13CfObjectPoint differs from CfObject's at the slots
// overridden below; the 0x160 query is inline (its weak copy survives in
// CfObjectColl.o, first in link order).
class CfObjectPoint : public CfObject {
public:
    // Inline: the factory (code_800B06A4) inlines it after the CfObject
    // part; the base's "constructed" flag (0x100000) is cleared again.
    CfObjectPoint() : mFlag90(0) {
        mFlags68 &= ~0x00100000;
    }

    virtual ~CfObjectPoint();
    virtual void CObjectParam_UnkVirtualFunc4();                 //0x48 load name/icon from bdat
    virtual int CfObject_initialize(CfObjectImpl* impl);         //0x58
    virtual void CfObject_UnkVirtualFunc3();                     //0x5C
    virtual void CfObject_UnkVirtualFunc4();                     //0x60
    virtual void CfObject_releaseMoveTargets();                  //0x68
    virtual void CfObject_UnkVirtualFunc7(const ml::CVec3* vec); //0x6C
    virtual void CfObject_setImpl(CfObjectImpl* impl);           //0x70
    virtual void CfObject_setMoveTargetVec(const ml::CVec3* vec); //0x9C (defined in pluginCfs.cpp)
    virtual void CfObject_setPosXZ(float x, float z);            //0xA0
    virtual void setPointEnabled(int flag);                      //0x158
    virtual int CfObject_checkSubReady() { return (mFlags68 >> 20) & 1; } //0x160

    // Object kind (0x91), widened to int for comparisons.
    int getKind() const { return mFlag91; }

    u8 mFlag90; // 0x90
    u8 mFlag91; // 0x91 object kind (CMenuKeyAssign / CHelp_Target / CfObjEnumList)

    enum Kind {
        CF_OBJECT_POINT_KIND_NONE = 0,
        CF_OBJECT_POINT_KIND_MAP_ICON = 6,
        CF_OBJECT_POINT_KIND_9 = 9,
        CF_OBJECT_POINT_KIND_10 = 10,
        CF_OBJECT_POINT_KIND_11 = 11,
        CF_OBJECT_POINT_KIND_TARGET = 12,
        CF_OBJECT_POINT_KIND_SYMBOL_MARK = 14,
        CF_OBJECT_POINT_KIND_15 = 15
    };
};

} // namespace cf

// Point-object test: the object when its +0x64 bit 0x4000 is set, else 0.
cf::CfObjectPoint* getValidObject(void* obj);

