#pragma once

#include <types.h>

namespace LOD {
// name-guess (all structs down to LODVisibleKey): place of a table in the curve data.
struct LODTableRef {
    u32 offset;   // from LODCacheHeader
    u32 count;
};

// The curves of a file or of a block.
struct LODCacheHeader {
    LODTableRef curves;       // 0x00 LODCurve
    LODTableRef linearKeys;   // 0x08 LODLinearKey
    LODTableRef listOffsets;  // 0x10 u32, start of each curve list
    LODTableRef lists;        // 0x18 u16, count and curve indices
    LODTableRef hermiteKeys;  // 0x20 LODHermiteKey
    LODTableRef texKeys;      // 0x28 LODTexKey
    LODTableRef visibleKeys;  // 0x30 LODVisibleKey

    template <typename T> T* getData(const LODTableRef& table) { return (T*)((u8*)this + table.offset); }
};

// Key of a linear curve.
struct LODLinearKey {
    f32 mValue;       // 0x00
    u16 mFrame;       // 0x04
};

// Key of a Hermite curve.
struct LODHermiteKey {
    f32 mValue;       // 0x00
    f32 mTangentOut;  // 0x04
    f32 mTangentIn;   // 0x08
    u16 mFrame;       // 0x0C
};

// Key of a texture curve.
struct LODTexKey {
    s16 mValue;       // 0x00 number of the key, decides which one is nearer
    s16 mTexIndex;    // 0x02
    s16 mPlttIndex;   // 0x04
    u16 mFrame;       // 0x06
};

// Key of a visibility curve.
struct LODVisibleKey {
    s16 mVisible;     // 0x00
    u16 mFrame;       // 0x02
};

// name-guess: animation curve of a map LOD file. Which key table it uses depends
// on what reads it.
struct LODCurve {
    u16 mFirstFrame;   // 0x00
    u16 mLastFrame;    // 0x02
    u16 mKind;         // 0x04 which value it animates
    u16 mKeyCount;     // 0x06
    u32 mFirstKey;     // 0x08 index into the key table

    static void setTables(LODCacheHeader* data);
    // Value at sLodFrame.
    bool isVisible() const;
    static f32 evalLinear(const LODCurve* rec);
    static f32 evalHermite(const LODCurve* rec);
    static void getTexKey(int* outTex, int* outPltt, u32 list);
};
}

// Tables of the current file or block.
extern LOD::LODCurve* sLodCurves;
extern LOD::LODLinearKey* sLodLinearKeys;
extern LOD::LODHermiteKey* sLodHermiteKeys;
extern LOD::LODTexKey* sLodTexKeys;
extern LOD::LODVisibleKey* sLodVisibleKeys;
extern u32* sLodCurveListOffsets;  // start of each curve list
extern u16* sLodCurveLists;        // count, then curve indices
extern f32 sLodFrame;              // frame the curves are read at
extern u16 sLodFrameInt;           // its integer part
