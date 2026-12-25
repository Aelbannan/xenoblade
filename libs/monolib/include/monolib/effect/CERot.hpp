#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CMat34.hpp"

namespace ml {
struct CVec3;
struct CVec4;
}

// Paired-single vector lerps (effect/CERot.cpp): out = a + (b - a) * t.
void CEVec3LerpPS(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b, f32 t);
void CEVec4LerpPS(ml::CVec4* out, const ml::CVec4* a, const ml::CVec4* b, f32 t);

// Euler-angle matrix builders (monolib/src/effect/CERot.cpp).
// A rotation about a single axis takes a shortcut.
// name-guess: the axis orders; XYZ means mtx = Rz * (Ry * Rx).
enum RotOrder { ROT_ORDER_XYZ, ROT_ORDER_XZY, ROT_ORDER_YXZ, ROT_ORDER_YZX, ROT_ORDER_ZXY, ROT_ORDER_ZYX };

void CERotEulerOrder(ml::CMat34* mtx, Vec* ang, int order);
void CERotEulerXYZ(ml::CMat34* mtx, Vec* ang);
void CERotEulerZXY(ml::CMat34* mtx, Vec* ang);
// Single-axis rotation matrices.
void CERotXMatrix(Mtx mtx, f32 rad);
void CERotYMatrix(Mtx mtx, f32 rad);
void CERotZMatrix(Mtx mtx, f32 rad);
// mtx = RotY(rad) * mtx
void CERotYConcat(ml::CMat34* mtx, f32 rad);
// Maps the axis order of a file, which counts from ZYX, to a RotOrder.
int CERot_RemapIndex(int val);
