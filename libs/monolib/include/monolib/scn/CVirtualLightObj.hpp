#pragma once

#include <types.h>

#include "monolib/math/CCol4.hpp"

// Virtual light base object (size 0x34). Polymorphic: the compiler-emitted
// vtable (__vt__16CVirtualLightObj, CVirtualLightObj.cpp .data) holds
// [rtti, 0, dtor, getColor, getSentinel]. The dtor is inline, so its weak
// out-of-line copy lands in the first TU that needs it (CScnVirtualLight).
// getColor returns the struct by value (hidden result pointer in r3).
class CVirtualLightObj {
public:
    CVirtualLightObj();
    virtual ~CVirtualLightObj() {}
    virtual ml::CCol4 getColor() const;
    virtual f32 getSentinel();
    // Out of line in kyoshin/cf/CTaskEnvironment.cpp (retail text order;
    // CScnVirtualLight calls them too).
    void setColor(const ml::CCol4& color) { mColor = color; }
    void setTint(const ml::CCol4& tint) { if (mByte19 != 0) return; mTint = tint; }
    // Inline accessors; CScnVirtualLight (built with inlining off) emits them
    // out of line after their first caller there.
    void setIntensity(f32 intensity) { mIntensity = intensity; }
    s32 getType() { return mField2C; }

    ml::CCol4 mColor;   // +0x04 base colour (scnVlCreateAmb / setColor)
    f32 mIntensity;     // +0x14 rgb scale (setIntensity)
    u8 mByte18;         // +0x18 enabled (getColor returns black when 0)
    u8 mByte19;         // +0x19 tint lock (CTimeLightGrp skips locked lights)
    ml::CCol4 mTint;    // +0x1C time-of-day tint, multiplied into mColor
    s32 mField2C;     // +0x2C: light kind (0 base, 1 amb, 2 dir)
    s32 mField30;     // +0x30
};
