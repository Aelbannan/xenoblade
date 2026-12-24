#pragma once

#include <types.h>
#include "monolib/core/code_804DEDA8.hpp"
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include "monolib/effect/EffectNode.hpp"
#include "monolib/effect/code_804DB938.hpp"
struct CLytBind;
struct CSchedule;

#include "monolib/effect/CETrail.hpp"

struct EffectScene;

void EffFxEmptyStub();

extern const s8 sEffectPosPalette0[] ALIGN(32);
extern const s8 sEffectPosPalette1[] ALIGN(32);
extern "C" s32 sCachedZMode;
extern "C" s32 sCachedTevMode;
extern "C" s32 sCachedMatColor;
extern "C" s32 sCachedTexGenCount;

