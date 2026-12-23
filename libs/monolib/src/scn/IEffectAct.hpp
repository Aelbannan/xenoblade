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

// Retail effect-act interface (__RTTI__10IEffectAct at 0x80663A28; no
// IEffectAct vtable survives, so it is novtable). CScnEffectActNw4r is the
// only implementation; owners such as CSchedule and the effect managers call
// through this interface. Slot offsets are those of the derived vtable.
class __declspec(novtable) IEffectAct {
public:
    virtual ~IEffectAct() {}                                                          // 0x08
    virtual void EffectActNw4rProbeAnimActive() = 0;                                  // 0x0C
    virtual const char* EffectActNw4rGetName() = 0;                                   // 0x10
    virtual void EffectActNw4rSetLeafDist(f32 dist) = 0;                              // 0x14
    virtual void EffectActNw4rSetTreeFlag2(u32 enable) = 0;                           // 0x18
    virtual void EffectActNw4rSetB4(u32 enable) = 0;                                  // 0x1C
    virtual void EffectActNw4rSet48(f32 value) = 0;                                   // 0x20
    virtual ml::CAttrTransform* EffectActNw4rGetLeafActData() = 0;                    // 0x24
    virtual void EffectActNw4rStoreMgrScale(const ml::CVec3* scale) = 0;              // 0x28
    virtual const ml::CMat34* EffectActNw4rGetLocalMat() const = 0;                   // 0x2C
    virtual const ml::CMat34* EffectActNw4rGetLocalMatInv() const = 0;                // 0x30
    virtual const ml::CVec3* EffectActNw4rGetPrevPos() const = 0;                     // 0x34
    virtual ml::CVec3* EffectActNw4rGetPrevRot() const = 0;                     // 0x38
    virtual nw4r::math::MTX34* EffectActNw4rFindActGated(const char* name) const = 0; // 0x3C
    virtual ml::CVec3 EffectActNw4rGetActPos(const char* name) const = 0;             // 0x40
    virtual ml::CMat34* EffectActNw4rFindActById(u32 id) const = 0;            // 0x44
    virtual u32 EffectActNw4rGetActPosById(u32 id, ml::CVec3* out) const = 0;         // 0x48
    virtual u32 EffectActNw4rGetActCount() = 0;                                       // 0x4C
    virtual ml::CMat34* EffectActNw4rFindActIndexed(u32 idx) const = 0;        // 0x50
    virtual void EffectActNw4rAddCallback(IScnItemModelCallback* callback) = 0;                              // 0x54
    virtual void EffectActNw4rRemoveCallback(IScnItemModelCallback* callback) = 0;                            // 0x58
    virtual void EffectActNw4rPushXform() = 0;                                        // 0x5C
    virtual u32 EffectActNw4rCheckRange() = 0;                                        // 0x60
    virtual u32 EffectActNw4rHasDirectAct() = 0;                                      // 0x64
};
