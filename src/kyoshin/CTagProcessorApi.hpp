#pragma once

#include <types.h>

// Thin owner-API header for the free functions defined in
// kyoshin/CTagProcessor.cpp (the tag-writer family and its pane-list helpers).
// CTagProcessor.hpp includes it; window/menu units whose include closure
// cannot take CTagProcessor.hpp (CKizunagram.hpp, CFloorMap.hpp, ...) include
// this instead. One declaration per function, C++ linkage.

namespace nw4r {
namespace ut {
class LinkListNode;
}
namespace lyt {
class Pane;
class TextBox;
}
}  // namespace nw4r

struct TagParam;
struct CTagProcessorBase;
struct CTagProcessor;
struct CTagProcessorSE;
struct CTagProcMsg;

// Tag-param blocks (12 bytes): reset to zero / init from a code and a value.
void TagParamClear(TagParam* p);
void initTagParam(TagParam* p, unsigned char code, unsigned char value, float speed);

// Talk-window message pump: run TagProcStepMessage until it reports a page or
// section end (<= 4); 3 when the message is exhausted.
int TagProcPumpMessage(CTagProcessor* tagProc, nw4r::lyt::Pane* a, nw4r::lyt::Pane* b,
                       nw4r::lyt::Pane* c);
int TagProcStepMessage(CTagProcessor* tagProc, nw4r::lyt::Pane* a, nw4r::lyt::Pane* b,
                       nw4r::lyt::Pane* c);
// Page layout for the talk window: lay out the message (or text) into the
// three text boxes. Takes the CTagProcMsg view of the CTagProcessor (the view
// still has to be folded into the class; retail colours the param directly).
void TagProcRenderPage(CTagProcMsg* msg, nw4r::lyt::TextBox* a, nw4r::lyt::TextBox* b,
                       nw4r::lyt::TextBox* c, const wchar_t* text);
void TagProcResetPage(CTagProcessor* tagProc, nw4r::lyt::Pane* a, nw4r::lyt::Pane* b,
                      nw4r::lyt::Pane* c);

// Sound-effect variant (CSimpleEveTalkWin): pump / step / page start.
int TagProcPumpSEMessage(CTagProcessorSE* tagProc, nw4r::lyt::Pane* pane);
int TagProcStepSEMessage(CTagProcessorSE* tagProc, nw4r::lyt::Pane* pane);
int TagProcStartMessage(CTagProcessorSE* tagProc, nw4r::lyt::Pane* pane);
// Talk-open text setup: build the display string from the message buffer (or
// str when non-null) and lay out the pane.
void TagProcBuildOpenText(CTagProcessorBase* tagProc, nw4r::lyt::Pane* pane, const wchar_t* str);

// Text measurement: out = (width, lines) of buf in the text box's font.
void TagProcMeasureText(f32* out, nw4r::lyt::TextBox* textBox, wchar_t* buf);
// Window position clamp: measure the text box string, snap the height to the
// fixed step table and write the resulting VEC2 to out.
void TagProcCalcPageLayout(CTagProcessor* tagProc, nw4r::lyt::TextBox* textBox,
                           nw4r::lyt::Pane* out);
// Max line width + font height of a string.
void TagMeasureTextWidth(f32* out, void* unused, nw4r::lyt::TextBox* textBox,
                         const wchar_t* str);

// Out-of-line VEC2 copy.
void copyVEC2(float* dst, const float* src);

// Pane-list iterator helpers: operator-> and post-increment of a
// nw4r::lyt::Pane::PaneList::Iterator held at iter, and operator!= of two
// iterators (callers pass the address of the iterator's node pointer).
nw4r::lyt::Pane* TagCtxGetNodeHeader(void* iter);
nw4r::ut::LinkListNode* TagCtxAdvanceHead(void* iter, int);
int TagProcCompareIds(const void* a, const void* b);
// Pane-list begin/end node reads (ctx = &pane->GetChildList()).
const wchar_t* getContextStr(u8* ctx);
const wchar_t** getContextStrPtr(u8* ctx);
