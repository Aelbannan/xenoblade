#pragma once

#include <types.h>

namespace ml {
struct CVec3;
struct CMat34;
struct CAttrTransform;
} // namespace ml
namespace nw4r {
namespace math {
struct MTX34;
} // namespace math
} // namespace nw4r

class IScnItemModelCallback;

// What the effects see of the model they belong to.
class __declspec(novtable) IEffectAct {
public:
    virtual ~IEffectAct() {} // 0x08
    virtual void release() = 0; // 0x0C
    virtual const char* getName() = 0; // 0x10
    virtual void setAnimSpeed(f32 speed) = 0; // 0x14
    virtual void setVisible(u32 enable) = 0; // 0x18
    virtual void setMonochrome(u32 enable) = 0; // 0x1C
    virtual void setTransparency(f32 value) = 0; // 0x20
    virtual ml::CAttrTransform* getTransform() = 0; // 0x24
    virtual void setScale(const ml::CVec3* scale) = 0; // 0x28
    virtual const ml::CMat34* getMtx() const = 0; // 0x2C
    virtual const ml::CMat34* getMtxInv() const = 0; // 0x30
    virtual const ml::CVec3* getPos() const = 0; // 0x34
    virtual ml::CVec3* getRot() const = 0; // 0x38
    virtual nw4r::math::MTX34* getNodeMtx(const char* name) const = 0; // 0x3C
    virtual ml::CVec3 getNodePos(const char* name) const = 0; // 0x40
    virtual ml::CMat34* getEffectPointMtx(u32 id) const = 0; // 0x44
    virtual u32 getEffectPointPos(u32 id, ml::CVec3* out) const = 0; // 0x48
    virtual u32 getEffectPointCount() = 0; // 0x4C
    virtual ml::CMat34* getEffectPointMtxAt(u32 idx) const = 0; // 0x50
    virtual void addCallback(IScnItemModelCallback* callback) = 0; // 0x54
    virtual void removeCallback(IScnItemModelCallback* callback) = 0; // 0x58
    virtual void applyTransform() = 0; // 0x5C
    virtual bool isScaled() = 0; // 0x60
    virtual bool isMtxReady() = 0; // 0x64
};
