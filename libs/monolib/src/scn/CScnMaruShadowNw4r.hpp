#pragma once

#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/scn/code_804BC9EC.hpp"
#include <types.h>
#include <revolution/GX.h>
#include <revolution/gx/GXVert.h>
#include "monolib/math/CMat34.hpp"

// The nw4r g3d resource handles are single-pointer value types; use the
// real headers so member calls keep their canonical declarations.
#include <nw4r/g3d/res/g3d_resdict.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resnode.h>
// ResFile and ResTex are included by the .cpp for its local handles.
// No local stand-in resource types are needed here.

class CScnMaruShadowNw4r;
class CScnItemModelNw4r;

extern "C" {
extern void MaruShadowDrawBillboard(CScnMaruShadowNw4r* shadow, CScnItemModelNw4r* ctx, float scale);

} // extern "C"

#include "libs/monolib/src/scn/IScnPolyShadow.hpp"

