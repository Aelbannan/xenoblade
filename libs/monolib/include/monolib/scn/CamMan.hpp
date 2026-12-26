#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <nw4r/math.h>
#include "monolib/math/CVec3.hpp"

class CScnItemCamera;

// Projects world-space `pos` through `item` into screen space (x/y in pixels);
// FALSE (and out = -500) when the point is nearer than the near plane or behind the camera.
BOOL CamMan_ProjectToScreen(ml::CVec3* out, CScnItemCamera* item, nw4r::math::VEC3* pos);

// Builds the camera's perspective projection from its field of view and near/far planes.
void CamMan_BuildPerspective(Mtx44 mtx, const CScnItemCamera* item);
// Volume factor (1 within fMin, 0 beyond fMax) and side (-1..1) of `pos` as heard from the camera.
void CamMan_ComputeViewFalloff(f32* outDirX, f32* outFall, const CScnItemCamera* item,
                               const ml::CVec3* pos, f32 fMin, f32 fMax);
