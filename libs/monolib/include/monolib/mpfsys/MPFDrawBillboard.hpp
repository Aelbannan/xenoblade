#pragma once

#include <types.h>

#include "monolib/mpfsys/MPFDraw.hpp"

struct MPFDrawBillData;
struct MPFDrawBillIndexList;
struct MPFDrawBillPairList;

namespace mpfsys {

// Draw dispatcher for unlayered billboards.
class MPFDrawBillboard : public MPFDraw {
public:
    static MPFDrawBillboard* getInstance();

    virtual void draw(void* data, void* list);
    virtual void drawPaired(void* data, void* list);
};

} // namespace mpfsys
