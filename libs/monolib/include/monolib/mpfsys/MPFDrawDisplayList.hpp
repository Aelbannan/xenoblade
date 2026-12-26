#pragma once

#include <types.h>
#include <macros.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/mpfsys/MPFDraw.hpp"

// Map scatter-billboard data (the draw-data arena of an MPF map resource) and the
// per-view buffers built from it.  Member names are inferred from use.

// Colours are packed RGB bytes.
struct MPFDrawCol {
    u8 r; // 0x0
    u8 g; // 0x1
    u8 b; // 0x2
};

// Ground vertex on the xz plane.
struct MPFDrawVert {
    f32 x; // 0x0
    f32 z; // 0x4
};

// Height plane of a ground triangle: y = slopeX * x + slopeZ * z + height.
struct MPFDrawPlane {
    s16 slopeX; // 0x0 (GQR5 fixed point, scale 14)
    s16 slopeZ; // 0x2
    f32 height; // 0x4
};

// Ground triangle.
struct MPFDrawFace {
    u16 vertex0;       // 0x0
    u16 vertex1;       // 0x2
    u16 vertex2;       // 0x4
    u16 color0;        // 0x6
    u16 color1;        // 0x8
    u16 color2;        // 0xA
    u16 plane;         // 0xC
    u16 itemMask;      // 0xE items that grow on this triangle
};

// Node of the ground search tree. A grid entry is 0 (empty), the index of another cell, or
// with the top bit set the index of a counted triangle list.
struct MPFDrawCell {
    enum {
        GRID_LEAF = 0x80000000
    };

    u32 gridOffset; // 0x0
    u16 scale;      // 0x4 vertex holding 1 / cell size
    u16 origin;     // 0x6 vertex holding the grid origin
    u8 countX;      // 0x8
    u8 countZ;      // 0x9
    u16 itemMask;   // 0xA
};

// One kind of billboard.
struct MPFDrawItem {
    enum Flags {
        FLAG_TRANSLUCENT = 1 << 0, // never drawn in the opaque pass
        FLAG_SWAYS = 1 << 1,       // with the chains of chainSet
        FLAG_FLIP = 1 << 2,        // upside down
        FLAG_AMBIENT = 1 << 3      // second ambient colour
    };
    enum Scatter {
        SCATTER_GRID = 0,
        SCATTER_JITTER = 1,
        SCATTER_RANDOM = 2
    };

    f32 halfWidth;     // 0x00
    f32 height;        // 0x04
    u8 pad_08[4];      // 0x08
    u8 texCoord[4];    // 0x0C texture coordinate index of each corner
    u32 flags;         // 0x10
    s16 texIndex;      // 0x14
    u8 density;        // 0x16
    u8 scatter;        // 0x17
    u8 colorJitter;    // 0x18
    u8 fogIndex;       // 0x19 see MpfDrawState::setFogIndex
    u8 pad_1A;         // 0x1A
    u8 chainSet;     // 0x1B
    f32 lodBias;       // 0x1C
    f32 heightSpread;  // 0x20
    u8 pad_24[4];      // 0x24
    f32 range;         // 0x28
    f32 nearRange;     // 0x2C
    f32 fadeEnd;       // 0x30
    u8 mapPart;        // 0x34 part of the map it belongs to, see MpfDrawState::hidePart
    u8 pad_35[3];      // 0x35
    f32 fadeStart;     // 0x38
    u8 pad_3C[16]; // 0x3C
};

// Header of the arena: offsets of the tables, and the area they cover.
struct MPFDrawHeader {
    u32 itemOffset;       // 0x00
    u32 itemCount;        // 0x04
    u32 faceOffset;      // 0x08
    u32 vertexOffset;     // 0x0C
    u32 planeOffset;      // 0x10
    u32 colorOffset;      // 0x14
    u32 cellOffset;       // 0x18
    u32 cellIndexOffset;  // 0x1C
    u32 gridOffset;       // 0x20
    u32 pad_24;           // 0x24
    u32 cellVertexOffset; // 0x28
    f32 maxX;             // 0x2C
    f32 maxZ;             // 0x30
    f32 minX;             // 0x34
    f32 minZ;             // 0x38
};

// One placed billboard. (name-guess)
struct MPFDrawSprite {
    ml::CVec3 pos;    // 0x0
    MPFDrawCol color; // 0xC
    u8 fade;          // 0xF (0: hidden, 15: fully faded in)
};

// Block of the slot buffer: the billboards placed on one grid square.
struct MPFDrawSlot {
    enum Flags {
        FLAG_STALE = 1 << 0, // set by every update, cleared while the square is in range (name-guess)
        FLAG_USED = 1 << 1,
        FLAG_FADE_OUT = 1 << 2,
        FLAG_FADING = 1 << 3,
        FLAG_ALL_LEVELS = 1 << 4, // the empty square counts for every level
        FLAG_RADIUS_20 = 1 << 5,
        FLAG_RADIUS_40 = 1 << 6
    };

    u32 size;               // 0x00
    MPFDrawSlot* next;      // 0x04
    MPFDrawSlot* chainNext; // 0x08 (list sorted by item)
    u8 item;                // 0x0C
    u8 part;                // 0x0D level * 10 + continuation number
    u8 flags;               // 0x0E
    u16 gridX;              // 0x10
    u16 gridZ;              // 0x12
    ml::CVec3 pos;          // 0x14 (y: lowest billboard)
    f32 maxY;               // 0x20
    f32 range;              // 0x24
    u16 count;              // 0x28
    u16 capacity;           // 0x2A
    MPFDrawSprite sprites[1]; // 0x2C

    ~MPFDrawSlot() {}

    bool isInFront();
};

// One display list with its vertex arrays.
struct MPFDispEntry {
    enum Flags {
        FLAG_TRANSLUCENT = 1 << 1
    };
    enum {
        VERTEX_MAX = 252
    };

    u16 item;                         // 0x000
    u16 flags;                        // 0x002
    s32 vertexCount;                  // 0x004
    u32 byteCount;                    // 0x008
    s32 displayListSize;              // 0x00C
    ml::CVec3* nextPosition;          // 0x010
    MPFDrawCol* nextColor;            // 0x014
    u8* displayList;                  // 0x018
    // The vertex arrays are read by the graphics FIFO, so they start on cache lines.
    ml::CVec3 positions[VERTEX_MAX] ALIGN(32);   // 0x020
    MPFDrawCol colors[VERTEX_MAX / 4] ALIGN(32); // 0xC00
};

// Double-buffered display-list output.
struct MPFDrawCfg {
    enum Flags {
        FLAG_FIRST = 1 << 0,         // the first buffer is the current one
        FLAG_FIRST_WRITTEN = 1 << 1, // never read (name-guess)
        FLAG_SECOND = 1 << 2         // the second buffer is the current one
    };

    s32 firstCount;        // 0x00
    s32 secondCount;       // 0x04
    u16 flags;             // 0x08
    s32 capacity;          // 0x0C (entries per buffer)
    MPFDispEntry* entries; // 0x10
    u8 pad_14[0xC];        // 0x14
    u8 displayLists[1];    // 0x20
};

// Per-view draw walk state, published by MpfDrawState's draw setup.
extern MPFDrawSlot* MpfSlotChainHead;  // global slot-chain head (.sbss)
// Display-list memory of the map part being drawn; starts with an MPFDrawCfg. Raw bytes in retail, too.
extern u8* MpfDispListBuffer;

namespace mpfsys {

// Unofficial name
class MPFDrawDisplayList : public MPFDraw {
public:
    static MPFDrawDisplayList* getInstance();

    void updateSlotChain(u32 mask);
    void collectActiveSlots();
    MPFDrawSlot* allocateDrawSlot(u32 count, s32 item, s32 part, s32 gridX, s32 gridZ, f32 x, f32 z);
    void closeSlot(MPFDrawSlot* slot);
    bool standsOnFace(const MPFDrawFace* entry);
    bool findGround();
    bool hasGround(MPFDrawCell* cell);
    bool nextSprite();
    bool placeSparseItem(s32 index, s32 density, f32 range);
    bool placeDenseItem(s32 index, s32 density, f32 range);
    void updateItems(MPFDrawHeader* node, s32 updateAll, s32 place);
    void finishEntry(MPFDispEntry* entry);
    static void calcCorners(MPFDrawItem* item, ml::CVec3* corners, s32* countOut, s32* maskOut);
    void writeDispList(MPFDispEntry* entries, s32* counter, s32 limit);
    void drawOpaque(MPFDrawHeader* node);
    void drawTranslucent(MPFDrawHeader* node);
    void drawOpaqueEntries();
    void drawTranslucentEntries();

    virtual void draw(void* data, void* list);
    virtual void drawPaired(void* data, void* list);

private:
    // Inline helpers (names inferred).
    void nextItem();
    bool probeSquare(f32 x, f32 z, f32 size);
    void useBestSlot();
    void finishSlot();
    void setSpriteColor(const MPFDrawCol* color);
    void setSpriteColor(const ml::CVec3& color);

    MPFDrawHeader* mHeader;         // 0x04
    MPFDrawVert* mVerts;        // 0x08
    MPFDrawPlane* mPlanes;          // 0x0C
    MPFDrawCol* mCols;          // 0x10
    MPFDrawSprite* mSprite;       // 0x14 billboard being placed
    MPFDrawItem* mItem;         // 0x18
    MPFDrawVert* mCellVerts;    // 0x1C
    u32* mCellGrid;             // 0x20
    u16* mCellIndex;            // 0x24
    u8* mSrcArena;              // 0x28 display-list templates, 0x300 bytes per item
    u8* mDstArena;              // 0x2C cut display lists, two of 0x300 bytes per item
    MPFDrawFace* mFaces;     // 0x30
    MPFDrawCell* mCells;        // 0x34
    u32 mItemMask;              // 0x38
    u32 mInitialFade;           // 0x3C (15 while everything is placed at once)
    f32 mBoundsMinX;            // 0x40
    f32 mBoundsMinZ;            // 0x44
    f32 mBoundsMaxX;            // 0x48
    f32 mBoundsMaxZ;            // 0x4C
    MPFDrawSlot* mCurSlot;      // 0x50
    MPFDrawSlot* mBestSlot;     // 0x54 smallest free slot seen by a failed allocation
    MPFDrawSlot* mSlotHead;     // 0x58
    u8 pad_5C[4];               // 0x5C
};

} // namespace mpfsys
