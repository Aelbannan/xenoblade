#pragma once

#include "monolib/math/CMat34.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"

#include "monolib/math/CVec3.hpp"

// How far along the segment a-b the point c is, 0 to 1 (code_800A3B24.cpp).
float VecMath_SegmentParam(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c);

namespace cf {

class CfObjectColl;

// One per CfObjectColl::Shape, without data of its own: reads the geometry from the area it is given.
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

// An area of the map: something happens when the player is inside it.
class CfObjectColl : public CfObjectPoint {
public:
    // What the area does; the setup functions below set it. name-guess
    enum AreaType {
        AREA_MAP_PRELOAD = 0,
        AREA_MAP_JUMP = 1,
        AREA_EVENT = 2,
        AREA_TOWN = 3,
        AREA_LANDMARK = 4,
        AREA_ATTR = 5,
        AREA_WARP = 6,
    };

    // name-guess, after the CfColl*Impl classes
    enum Shape {
        SHAPE_CIRCLE = 1,
        SHAPE_SPHERE = 2,
        SHAPE_BOX = 3,
        SHAPE_CYLINDER = 4,
        SHAPE_CAPSULE = 5,
    };

    // Bits of mAreaFlags. name-guess
    enum AreaFlag {
        AREA_WAIT_LEAVE = 0x1, // does not count until the object has been outside
        AREA_FOUND_LANDMARK = 0x100,
        AREA_FOUND_LOCATION = 0x200,
    };

    // Inline: the factory (code_800B06A4, kind 0x18000) inlines it after
    // the CfObject / CfObjectPoint parts.
    CfObjectColl()
        : mAreaType(AREA_MAP_PRELOAD), mShape(SHAPE_CIRCLE), mAreaParam(0), mJumpYaw(360.0f), mAreaFlags(0) {}

    virtual ~CfObjectColl();
    virtual int initialize(CfObjectImpl* impl);                       //0x58
    virtual void resetState();                                   //0x5C
    virtual void vfunc6C(const ml::CVec3* vec);               //0x6C
    virtual void warp(const ml::CVec3* vec);                //0xA8
    virtual void warpToGround(const ml::CVec3* vec, float amount); //0xB8

    // name-guess: the members below, except the segment and the box.
    s32 mAreaType;                     // AreaType
    u32 mShape;                        // Shape
    u32 mAreaParam;                    // map, event file, landmark or attribute id, by type
    ml::CVec3 mSegStart;               // 0xA0 segment / box corner A
    ml::CVec3 mSegEnd;                 // 0xAC segment / box corner B
    float mRadius;                     // 0xB8
    ml::CVec3 mLerpStart;              // 0xBC line the player arrives on after a map jump
    ml::CVec3 mLerpEnd;                // 0xC8
    float mJumpRadius;                 // 0xD4
    ml::CVec3 mBoxMin;                 // 0xD8 AABB minimum (box space)
    ml::CVec3 mBoxMax;                 // 0xE4 AABB maximum (box space)
    ml::CMat34 mBoxMtx;                // 0xF0 box placement matrix
    ml::FixStr<16> mNames[2];          // 0x120 map or event name
    float mJumpYaw;                    // 0x148 direction after the map jump in degrees, 360 for none
    float mBoxYaw;                     // 0x14C
    float mHitRate;                    // 0x150 where the player crossed the segment, 0 to 1
    float mHitTimer;                   // 0x154 time spent inside (warp points and landmarks)
    u16 mAreaFlags;                    // 0x158 AreaFlag
    // Warp points: sounds and effects of leaving and arriving.
    u16 mSoundOut;                     // 0x15A
    u16 mEffectOut;                    // 0x15C
    u16 mSoundIn;                      // 0x15E
    u16 mEffectIn;                     // 0x160

    // Setup, one function per AreaType and shape.
    void setupMapPreload(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupMapJump(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupEvent(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupTown(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupAttr(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupWarp(const ml::CVec3* a, const ml::CVec3* b,
                         u32 p4, u32 p5, u32 p6, u32 p7, f32 radius);
    void setJumpPos(const ml::CVec3* a, const ml::CVec3* b, f32 f1, f32 f2);
    void setupMapJumpBox(ml::CVec3* a, const ml::CVec3* ext, f32 angle);
    void setupAttrBox(ml::CVec3* pos, const ml::CVec3* ext, f32 angle);
    // Centre of the shape (position of a rotated box, midpoint of a segment). Name-guess.
    ml::CVec3 getCenterPos();
    // Point between mLerpStart and mLerpEnd at the factor mHitRate. Name-guess.
    ml::CVec3 getLerpPos();
    // Map, event or attribute the area belongs to. The last arguments of the first and third are not used.
    void setMapArea(u32 a, u32 b, const char* name);
    void setEventName(const char* name, int index);
    void setEventFile(const char* name, const char* tag);
    void setAttrId(u32 val);

    // Landmarks and locations (created by CfGameManager from the bdat tables).
    void setupLandmark(const ml::CVec3* a, const ml::CVec3* b, f32 radius);
    void setupLandmarkBox(ml::CVec3* pos, const ml::CVec3* ext, f32 angle);
    void setLandmark(u32 a, u32 b);
    void setLandmarkFound(u32 value);
    bool isLandmarkFound();
    // Whether obj is inside; *out gets the position pushed out of the shape.
    int hitTest(CfObject* obj, ml::CVec3* out, float f1);
};

} // namespace cf


// Free collision helpers defined in CfObjectColl.cpp (real C++ linkage).

// Null-guarded coll-object test: the object when its +0x64 bit 0x8000 (coll
// object) is set, else 0. Defined in CfObjectColl.cpp (flat retail name).
cf::CfObjectColl* toCollObject(cf::CfObject* obj);
