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
struct Size;
}
}  // namespace nw4r

struct TagParam;
struct CTagProcessorBase;
struct CTagProcessor;
struct CTagProcessorSE;

// Tag-param blocks (12 bytes): reset to zero / init from a code and a value.
void TagParamClear(TagParam* p);
void initTagParam(TagParam* p, unsigned char code, unsigned char value, float speed);

// Talk-window message pump: run TagProcStepMessage until it reports a page or
// section end (<= 4); 3 when the message is exhausted.
int TagProcPumpMessage(CTagProcessor* tagProc, nw4r::lyt::TextBox* textBox,
                       nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* name);
int TagProcStepMessage(CTagProcessor* tagProc, nw4r::lyt::TextBox* textBox,
                       nw4r::lyt::TextBox* window, nw4r::lyt::TextBox* name);
// Page layout for the talk window: lay out the message (or text) into the
// three text boxes.
void TagProcRenderPage(CTagProcessor* tagProc, nw4r::lyt::TextBox* a, nw4r::lyt::TextBox* b,
                       nw4r::lyt::TextBox* c, const wchar_t* text);
void TagProcResetPage(CTagProcessor* tagProc, nw4r::lyt::Pane* a, nw4r::lyt::Pane* b,
                      nw4r::lyt::Pane* c);

// Sound-effect variant (CSimpleEveTalkWin): pump / step / page start.
int TagProcPumpSEMessage(CTagProcessorSE* tagProc, nw4r::lyt::TextBox* textBox);
int TagProcStepSEMessage(CTagProcessorSE* tagProc, nw4r::lyt::TextBox* textBox);
int TagProcStartMessage(CTagProcessorSE* tagProc, nw4r::lyt::Pane* pane);
// Talk-open text setup: build the display string from the message buffer (or
// str when non-null) and lay out the pane.
void TagProcBuildOpenText(CTagProcessorBase* tagProc, nw4r::lyt::Pane* pane, const wchar_t* str);

// Text measurement: (width, lines) of buf in the text box's font.
nw4r::lyt::Size TagProcMeasureText(nw4r::lyt::TextBox* textBox, wchar_t* buf);
// Window position clamp: measure the text box string, snap the height to the
// fixed step table and write the resulting VEC2 to out.
void TagProcCalcPageLayout(CTagProcessor* tagProc, nw4r::lyt::TextBox* textBox,
                           nw4r::lyt::Pane* out);
// Max line width + font height of a string.
nw4r::lyt::Size TagMeasureTextWidth(void* unused, nw4r::lyt::TextBox* textBox,
                                    const wchar_t* str);

