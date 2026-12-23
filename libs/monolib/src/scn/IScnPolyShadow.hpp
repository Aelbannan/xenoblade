#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/util/CFlag.hpp"

class CScnItemModelNw4r;

// IScnPolyShadow - polymorphic shadow interface held by CScnItemModel
// (+0x7EC). RTTI "IScnPolyShadow" (no bases). novtable: no retail
// IScnPolyShadow vtable exists and the CScnMaruShadowNw4r ctor stores only
// its own vtable.
class __declspec(novtable) IScnPolyShadow {
public:
    virtual void pickScale(int condition) = 0;        // 0x08
    virtual int isEnabled() = 0;                      // 0x0C
    virtual void update(CScnItemModelNw4r* model) = 0; // 0x10 (CScnRootNw4r opaque pass)
    virtual void setOffsetFrom(const void* src) = 0;  // 0x14 (sets flag 0x40)
    virtual void setFlag100(u32 enable) = 0;          // 0x18
    virtual void setFlag80(u32 enable, float v) = 0;  // 0x1C
};

// 4-byte joint entry of the per-limb shadow quads.
struct MaruShadowEntry {
    u16 scaleQ; // quantized scale
    u16 nodeId; // node id/name from the model resource
};

/**
 * CScnMaruShadowNw4r - round ("maru") shadow (0x54 bytes), embedded in
 * CScnItemModelNw4r at 0x1650. Compiler vtable (six slots, no destructor
 * slot) and ctor/dtor in CScnMaruShadowNw4r.cpp; the weak type_info is kept
 * by cf::CREvtModel's dynamic_cast.
 */
class CScnMaruShadowNw4r : public IScnPolyShadow {
public:
    CScnMaruShadowNw4r();
    ~CScnMaruShadowNw4r();

    virtual void pickScale(int condition);
    virtual int isEnabled() { return 1; }
    virtual void update(CScnItemModelNw4r* model);
    virtual void setOffsetFrom(const void* src);
    virtual void setFlag100(u32 enable);
    virtual void setFlag80(u32 enable, float v);

    // mFlags bits (names are guesses).
    enum {
        FLAG_ENABLE = 0x1,
        FLAG_DIST_FADE = 0x2,     // fade between the camera distances 0x0C and 0x10
        FLAG_FIXED_PLANE = 0x4,   // one quad on mPlanePos/mPlaneNormal
        FLAG_SCALE_TABLE = 0x8,   // entries[] is filled
        FLAG_PROJECT = 0x10,      // projected onto the ground polygons
        FLAG_NO_DRAW = 0x20,
        FLAG_GROUND_SET = 0x40,   // field_0x14 holds the ground height (setOffsetFrom)
        FLAG_SLOPE_LIMIT = 0x80,  // nothing on ground steeper than field_0x24
        FLAG_GROUND_FIXED = 0x100 // level ground at field_0x14
    };

    bool setupColor(CScnItemModelNw4r* model);
    void drawJoint(CScnItemModelNw4r* model, const char* name, f32 radius, f32 depth);

    void setColor(const ml::CCol4& rgba) {
        GXColor color = rgba;
        mColorR = color.r;
        mColorG = color.g;
        mColorB = color.b;
        mColorA = color.a;
    }

    /* 0x04 */ u8 mColorR;
    /* 0x05 */ u8 mColorG;
    /* 0x06 */ u8 mColorB;
    /* 0x07 */ u8 mColorA;       // init 0x80
    /* 0x08 */ f32 mRadiusScale;
    /* 0x0C */ f32 field_0x0C;   // shadow inner radius
    /* 0x10 */ f32 field_0x10;   // shadow outer radius
    /* 0x14 */ f32 field_0x14;
    /* 0x18 */ f32 field_0x18;
    /* 0x1C */ f32 field_0x1c;
    /* 0x20 */ f32 field_0x20;
    /* 0x24 */ f32 field_0x24;
    /* 0x28 */ CFlag16 mFlags;   // FLAG_ bits
    /* 0x2A */ u8 mMono;
    /* 0x2B */ u8 field_0x2b;
    /* 0x2C */ MaruShadowEntry entries[8];
    /* 0x4C */ const ml::CVec3* mPlanePos;    // ground plane for FLAG_FIXED_PLANE
    /* 0x50 */ const ml::CVec3* mPlaneNormal;
};

// Per-limb shadow table build (plain C retail symbol), run by the model ctor.
extern "C" void MaruShadowBuildScaleTable(CScnMaruShadowNw4r* shadow, u32* flagAcc, CScnItemModelNw4r* model);
