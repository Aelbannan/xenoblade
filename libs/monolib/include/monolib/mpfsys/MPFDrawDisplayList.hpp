#pragma once

#include <types.h>
#include <revolution/MTX.h>
struct MPFDrawSlot; struct MPFDrawListHdr;
struct MPFDrawNode; struct MPFDrawEntry; struct MPFDrawCell; struct MPFDrawCmd;
struct MPFDispEntryFull; struct MPFBillItem; struct MPFDrawCfg;
#include "monolib/mpfsys/MPFDraw.hpp"

// Per-view draw walk state, published by UnkClass_80471EC8's draw setup.
extern MPFDrawSlot* MpfSlotChainHead;  // global slot-chain head (.sbss)
extern MPFDrawCfg* MpfDrawWalkConfig;  // display-list walk config (.sbss)

namespace mpfsys {

// Unofficial name
class MPFDrawDisplayList : public MPFDraw {
public:
    static MPFDrawDisplayList* getInstance();

    // Empty stubs (address-based names - semantics unknown)
    void updateSlotChain(u32 mask);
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
    void setPlainDrawNode(MPFDrawNode* node);
    void setColorDrawNode(MPFDrawNode* node);
    void paintDrawNode(MPFDrawNode* node, s32 flagA, s32 flagB);
    static void scanBillboard(MPFBillItem* item, Vec* dst, s32* countOut, s32* flagsOut);
    void func_804795BC();
    void drawPlainList();
    void drawColoredList();
    bool testDrawEntry(const MPFDrawEntry* e);
    bool probeDrawCell(MPFDrawCell* cell);
    void writeDispList(MPFDispEntryFull* dst, s32* counter, s32 limit);
    void setupDrawCmds(MPFDrawCmd* arg);
    bool buildDrawItem(s32 index, s32 mode, f32 scale);
    bool trackGridStep(s32 index, s32 mode, f32 scale);

    virtual void draw(void* data, void* list);
    virtual void drawPaired(void* data, void* list);
    bool shiftDrawSlot();
    bool walkDrawCells();

    u8 mData[0x5C]; // +0x04..+0x5F (sizeof(MPFDrawDisplayList) == 0x60)
};

} // namespace mpfsys
