#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"

class CScnItemModelNw4r;

// IScnPolyShadow - polymorphic shadow interface held by CScnItemModel
// (+0x7EC). RTTI "IScnPolyShadow" (no bases). novtable: no retail
// IScnPolyShadow vtable exists and the CScnMaruShadowNw4r ctor stores only
// its own vtable.
class __declspec(novtable) IScnPolyShadow {
public:
    virtual void pickScale(int condition, float scale) = 0;  // 0x08 (callers pass f1; the maru shadow ignores it)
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

    virtual void pickScale(int condition, float scale);
    virtual int isEnabled() { return 1; }
    virtual void update(CScnItemModelNw4r* model);
    virtual void setOffsetFrom(const void* src);
    virtual void setFlag100(u32 enable);
    virtual void setFlag80(u32 enable, float v);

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
    /* 0x28 */ u16 field_0x28;   // flags
    /* 0x2A */ u8 mMono;
    /* 0x2B */ u8 field_0x2b;
    /* 0x2C */ MaruShadowEntry entries[8];
    /* 0x4C */ u32 field_0x4c;
    /* 0x50 */ u32 field_0x50;
};

// Per-limb shadow table build (plain C retail symbol), run by the model ctor.
extern "C" void MaruShadowBuildScaleTable(CScnMaruShadowNw4r* shadow, u32* flagAcc, CScnItemModelNw4r* model);
