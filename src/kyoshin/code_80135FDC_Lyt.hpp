#pragma once

#include <types.h>
#include <revolution/tpl/TPL.h>
#include <revolution/gx/GXTypes.h>
#include "monolib/math/CVec3.hpp"

namespace nw4r {
namespace ut {
class Font;
}
namespace math {
struct VEC3;
}
namespace lyt {
class Layout;
class Pane;
class AnimTransform;
class AnimResource;
class AnimationLink;
class ArcResourceAccessor;
class DrawInfo;
} // namespace lyt
} // namespace nw4r

struct CTagProcessorBase;

// Helpers for layouts, panes and vectors. `name` is a pane of the layout, `color` a packed RGBA value, and
// `tagProc`, if given, processes the text first.

// --- text boxes ---
void ApplyFontToTxtPanes(nw4r::lyt::Pane* pane, const nw4r::ut::Font* font);
void LayoutSetTextBoxText(nw4r::lyt::Layout* layout, const char* name, const char* text,
                          CTagProcessorBase* tagProc);
// The text is printed through "%s", so percent signs in it are safe.
void LayoutSetTextBoxFmtValue(nw4r::lyt::Layout* layout, const char* name, const char* text,
                              CTagProcessorBase* tagProc);
void LayoutSetTextBoxInt(nw4r::lyt::Pane* textBox, u32 value);
void SetLayoutSelfText(nw4r::lyt::Pane* textBox, const char* text, CTagProcessorBase* tagProc);

// --- animation ---
u32 AnimRewindFrame(nw4r::lyt::AnimTransform* anim, f32 delta);
// Pane-tree animation links (pane, its materials, then children recursively).
nw4r::lyt::AnimationLink* FindAnimLink(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res);
void SetAnimLinkFrame(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res, f32 frame);
// Advances the frame by one; returns 1 when the last frame was reached (or no
// link exists), 0 otherwise.
int StepAnimLinkFrame(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res);
void AnimResetToFirst(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res);
void AnimJumpToLast(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res);

// --- pane world positions / vectors ---
nw4r::math::VEC3 AccumPaneWorldPos(nw4r::lyt::Pane* pane);
nw4r::math::VEC3 AccumPaneWorldPosB(nw4r::lyt::Pane* pane);
nw4r::math::VEC3 ScalePaneWorldPos(nw4r::lyt::Pane* pane, nw4r::lyt::Pane* scale,
                                   nw4r::lyt::Pane* offset);
bool CheckViewAngle60(const ml::CVec3& eye, const ml::CVec3& target, const ml::CVec3& pos);

// --- pane vertex colours / textures ---
void PaneSetVtxColorByName(nw4r::lyt::Layout* layout, const char* name, u32 color);
void PaneSetVtxColorAll(nw4r::lyt::Pane* pane, u32 color);
void PaneSetVtxColorPairsByName(nw4r::lyt::Layout* layout, const char* name, u32 colorA,
                                u32 colorB);
void PaneSetVtxColorPairs(nw4r::lyt::Pane* pane, u32 colorA, u32 colorB);
void PaneSetTexPaletteByName(nw4r::lyt::Layout* layout, const char* name, TPLPalette* palette);
void PaneSetTexPalette(nw4r::lyt::Pane* pane, TPLPalette* palette);

// --- material TEV colours (Material::mTevCols; idx < 3) --- An absent pane or material gives {0, 0, 0, 0}.
GXColorS10 PaneMatGetS16QuadByName(nw4r::lyt::Layout* layout, const char* name, u8 idx);
GXColorS10 PaneMatGetS16Quad(nw4r::lyt::Pane* pane, u8 idx);
void PaneMatSetS16QuadByName(nw4r::lyt::Layout* layout, const char* name, const GXColorS10* color,
                             u8 idx);
void PaneMatSetS16Quad(nw4r::lyt::Pane* pane, const GXColorS10* color, u8 idx);
// Sets TEV colours 0 and 1 (the black/white interpolation pair).
void PaneMatSetTevColorsByName(nw4r::lyt::Layout* layout, const char* name, const GXColorS10* black,
                               const GXColorS10* white);
void PaneMatSetTevColors(nw4r::lyt::Pane* pane, const GXColorS10* black, const GXColorS10* white);

// --- text box colours ---
void PaneSetColorFieldSingle(nw4r::lyt::Layout* layout, const char* name, u32 color);
void PaneSetColorFieldPair(nw4r::lyt::Layout* layout, const char* name, u32 top, u32 bottom);

// --- layouts ---
void buildLayout(nw4r::lyt::Layout** ppLayout, nw4r::lyt::ArcResourceAccessor* accessor,
                 const char* name);
void bindLayoutAnimTransform(nw4r::lyt::Layout* layout, nw4r::lyt::AnimTransform** ppAnim,
                             nw4r::lyt::ArcResourceAccessor* accessor, const char* name);
void drawLayout(nw4r::lyt::Layout* layout, nw4r::lyt::DrawInfo* drawInfo, int useProjection,
                int calcMtx);
void SetWideLocAdjust(nw4r::lyt::DrawInfo* drawInfo);
// name-guess: turns a place in screen pixels into one of a layout, whose origin is the middle, with y upwards.
static inline void screenToLayoutPos(ml::CVec3& pos) {
    pos.x -= 320.0f;
    pos.y -= 224.0f;
    pos.y *= -1.0f;
    pos.z = 0.0f;
}
// Advances the frame by `delta`; returns 1 once the last frame is reached.
u32 advanceAnimTransform(nw4r::lyt::AnimTransform* anim, f32 delta);
void releaseArcResourceAccessor(nw4r::lyt::ArcResourceAccessor* accessor);
void setLayoutTextBoxFont(nw4r::lyt::Layout* layout, const char* name, const nw4r::ut::Font* font);
void setLayoutTextBoxNumber(nw4r::lyt::Layout* layout, const char* name, int value);

void LayoutBindAnimResource(nw4r::lyt::Layout* layout, nw4r::lyt::AnimResource** ppAnimRes,
                            nw4r::lyt::ArcResourceAccessor* accessor, const char* name);
