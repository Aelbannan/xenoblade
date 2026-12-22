#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CMat34.hpp"

namespace ml {
struct CVec3;
struct CVec4;
}

// Paired-single vector lerps (effect/code_804DB938.cpp): out = a + (b - a) * t.
void CEVec3LerpPS(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b, f32 t);
void CEVec4LerpPS(ml::CVec4* out, const ml::CVec4* a, const ml::CVec4* b, f32 t);

// Euler-angle matrix builders (monolib/src/effect/code_804DB938.cpp).
// Retail exports these with C linkage (unmangled names).
extern "C" {
// Order X, Y, Z: mtx = Rz * (Ry * Rx); single-axis angles take a shortcut.
void CERotEulerXYZ(ml::CMat34* mtx, Vec* ang);
void CERotEulerZXY(ml::CMat34* mtx, Vec* ang);
// Single-axis rotation matrices.
void CERotYMatrix(Mtx mtx, f32 rad);
void CERotZMatrix(Mtx mtx, f32 rad);
}
