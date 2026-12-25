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

// Text measurement: (width, lines) of buf in the text box's font.
nw4r::lyt::Size TagProcMeasureText(nw4r::lyt::TextBox* textBox, wchar_t* buf);
// Max line width + font height of a string.
nw4r::lyt::Size TagMeasureTextWidth(void* unused, nw4r::lyt::TextBox* textBox,
                                    const wchar_t* str);

