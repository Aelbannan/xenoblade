#pragma once

#include <types.h>

#include "monolib/mpfsys/MPFDraw.hpp"

struct MPFDrawMdlData;
struct MPFDrawMdlGroupList;
struct MPFDrawMdlGroupPairList;

namespace mpfsys {

class MPFDrawMdlNoColor : public MPFDraw {
public:
    static MPFDrawMdlNoColor* getInstance();

    virtual void draw(void* data, void* list);
    virtual void drawPaired(void* data, void* list);
};

} // namespace mpfsys
