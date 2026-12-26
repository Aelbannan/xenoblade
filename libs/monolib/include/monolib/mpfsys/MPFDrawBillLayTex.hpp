#pragma once

#include <types.h>

#include "monolib/mpfsys/MPFDrawBillboard.hpp"

namespace mpfsys {

// Draws billboards with two textures: the second is added to the first.
class MPFDrawBillLayTex : public MPFDrawBillboard {
public:
    static MPFDrawBillLayTex* getInstance();

    virtual void draw(void* data, void* list);
    virtual void drawPaired(void* data, void* list);
};

} // namespace mpfsys
