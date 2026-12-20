#pragma once

#include <types.h>

namespace ml {
struct CVec3;
struct CVec4;
}

// Paired-single vector lerps (effect/code_804DB938.cpp): out = a + (b - a) * t.
void CEVec3LerpPS(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b, f32 t);
void CEVec4LerpPS(ml::CVec4* out, const ml::CVec4* a, const ml::CVec4* b, f32 t);
