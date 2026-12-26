#pragma once

#include <types.h>

#include "monolib/mpfsys/MPFDraw.hpp"

namespace mpfsys {

// Draw dispatcher object for textured models with vertex colors.
class MPFDrawMdlColor : public MPFDraw {
public:
    static MPFDrawMdlColor* getInstance();

    virtual void draw(void* data, void* list);
    virtual void drawPaired(void* data, void* list);
};

} // namespace mpfsys
