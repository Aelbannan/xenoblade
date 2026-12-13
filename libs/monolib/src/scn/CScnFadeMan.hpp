#pragma once

#include <types.h>
#include "monolib/scn/IScnRender.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/core/CViewFrame.hpp" // ml::CRect / ml::CRect16 + forward-declared CView

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnFadeMan.hpp"

// Static CView helpers needed by cbRenderBefore. getCurrentView is declared in
// monotlib/include/monolib/core/CView.hpp; fitRectToView is not, so both are
// surfaced here as a minimal definition (this TU never fully includes CView.hpp).
class CView {
public:
    static CView* getCurrentView();
    static void fitRectToView(ml::CRect& rect, CView* view);
};
