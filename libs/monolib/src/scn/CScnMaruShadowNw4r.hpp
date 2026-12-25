#pragma once

#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/scn/code_804BC9EC.hpp"
#include <types.h>
#include <revolution/GX.h>
#include <revolution/gx/GXVert.h>
#include "monolib/math/CMat34.hpp"

#include <nw4r/g3d/res/g3d_resdict.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resnode.h>

class CScnMaruShadowNw4r;
class CScnItemModelNw4r;

void MaruShadowDrawBillboard(CScnMaruShadowNw4r* shadow, CScnItemModelNw4r* model, f32 radius);

#include "libs/monolib/src/scn/IScnPolyShadow.hpp"
