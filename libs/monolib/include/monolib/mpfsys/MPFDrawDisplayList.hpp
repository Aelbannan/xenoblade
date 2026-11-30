#pragma once

#include <types.h>
struct MPFDrawSlot; struct MPFDrawListHdr;
#include "monolib/mpfsys/MPFDraw.hpp"

namespace mpfsys {

// Unofficial name
class MPFDrawDisplayList : public MPFDraw {
public:
    static MPFDrawDisplayList* getInstance();

    // Empty stubs (address-based names - semantics unknown)
    void updateSlotChain();
    void collectActiveSlots();
    MPFDrawSlot* allocateDrawSlot(u32 index, s32 v1, s32 v2, u16 v3, u16 v4, f32 f1, f32 f2);
    void createSlotFromPool(MPFDrawListHdr* hdr);
    void func_804753B4();
    void func_80475C78();
    void func_80475E64();
    void func_80476104();
    void func_80476344();
    void func_80476E50();
    void func_80477F80();
    void func_804782C4();
    void func_804783D0();
    bool checkProbeRange();
    void func_80478C94();
    void setPlainDrawNode();
    void setColorDrawNode();
    void func_804795BC();
    void drawColoredList();

    virtual void deallocate();
    virtual void destroy();
    bool shiftDrawSlot();
    bool walkDrawCells();
};

} // namespace mpfsys
