#pragma once

#include <types.h>

// The functions of CTagProcessor.cpp alone, for headers that cannot include CTagProcessor.hpp.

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

// Text measurement: (width, lines) of buf in the text box's font.
nw4r::lyt::Size TagProcMeasureText(nw4r::lyt::TextBox* textBox, wchar_t* buf);
// Max line width + font height of a string.
nw4r::lyt::Size TagMeasureTextWidth(void* unused, nw4r::lyt::TextBox* textBox,
                                    const wchar_t* str);

