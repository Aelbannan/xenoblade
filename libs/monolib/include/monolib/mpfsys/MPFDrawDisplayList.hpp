#pragma once

#include <types.h>
#include <revolution/MTX.h>
struct MPFDrawSlot; struct MPFDrawListHdr;
struct MPFDrawNode; struct MPFDrawEntry; struct MPFDrawCell; struct MPFDrawCmd;
struct MPFDispEntryFull; struct MPFBillItem; struct MPFDrawCfg;
struct MPFDrawVert; struct MPFDrawTri; struct MPFDrawCol; struct MPFDrawProbe; struct MPFDrawItem;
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

    MPFDrawNode* mNode;         // +0x04 current node chain
    MPFDrawVert* mVerts;        // +0x08 vertex array
    MPFDrawTri* mTris;          // +0x0C triangle-height array
    MPFDrawCol* mCols;          // +0x10 vertex-color array
    MPFDrawProbe* mProbe;       // +0x14 current probe record
    MPFDrawItem* mItem;         // +0x18 per-item cursor
    MPFDrawVert* mCellVerts;    // +0x1C vertex array (cell walk)
    u32* mCellGrid;             // +0x20 cell grid
    u16* mCellIndex;            // +0x24 cell index array
    u8* mSrcArena;              // +0x28 source arena (0x300-byte slots)
    u8* mDstArena;              // +0x2C destination arena (0x600-byte slots)
    MPFDrawEntry* mEntries;     // +0x30 draw entries (0x10 stride)
    MPFDrawCell* mCells;        // +0x34 walk cells (0xC stride)
    u32 mFlagMask;              // +0x38 flag mask
    u32 mGate;                  // +0x3C slot-merge gate
    f32 mBoundsMinX;            // +0x40
    f32 mBoundsMinZ;            // +0x44
    f32 mBoundsMaxX;            // +0x48
    f32 mBoundsMaxZ;            // +0x4C
    MPFDrawSlot* mCurSlot;      // +0x50 current slot
    MPFDrawSlot* mBestSlot;     // +0x54 best-fit insertion slot
    MPFDrawSlot* mSlotHead;     // +0x58 chained slot head
    u8 pad_0x5C[4];             // +0x5C (sizeof(MPFDrawDisplayList) == 0x60)
};

} // namespace mpfsys
