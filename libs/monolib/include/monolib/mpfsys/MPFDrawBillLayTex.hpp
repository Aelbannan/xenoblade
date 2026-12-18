#pragma once

#include <types.h>

#include "monolib/mpfsys/MPFDrawBillboard.hpp"

namespace mpfsys {

// Draw dispatcher for texture-layered billboards; overrides both billboard slots.
class MPFDrawBillLayTex : public MPFDrawBillboard {
public:
    static MPFDrawBillLayTex* getInstance();

    virtual void draw(void* data, void* list);
    virtual void drawPaired(void* data, void* list);
};

} // namespace mpfsys
