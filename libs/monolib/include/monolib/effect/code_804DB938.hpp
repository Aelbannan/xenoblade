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
// The order index picks one of the six axis orders; XYZ means mtx = Rz * (Ry * Rx).
// A rotation about a single axis takes a shortcut.
void CERotEulerOrder(ml::CMat34* mtx, Vec* ang, int order);
void CERotEulerXYZ(ml::CMat34* mtx, Vec* ang);
void CERotEulerZXY(ml::CMat34* mtx, Vec* ang);
// Single-axis rotation matrices.
void CERotXMatrix(Mtx mtx, f32 rad);
void CERotYMatrix(Mtx mtx, f32 rad);
void CERotZMatrix(Mtx mtx, f32 rad);
// mtx = RotY(rad) * mtx
void CERotYConcat(ml::CMat34* mtx, f32 rad);
// Maps the file's axis order to the order index above.
int CERot_RemapIndex(int val);
