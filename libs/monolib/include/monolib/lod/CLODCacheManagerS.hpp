#pragma once

#include <types.h>

namespace LOD {
struct LODCacheHeader;

// name-guess: animation curve of a map LOD file. Which key table it uses depends
// on what reads it.
struct LODCurve {
    u16 mFirstFrame;   // 0x00
    u16 mLastFrame;    // 0x02
    u16 mKind;         // 0x04 which value it animates
    u16 mKeyCount;     // 0x06
    u32 mFirstKey;     // 0x08 index into the key table

    static void initLodTables(LODCacheHeader* data);
    // Value at sLodFrame.
    bool isVisible() const;
    static f32 evalLinear(const LODCurve* rec);
    static f32 evalHermite(const LODCurve* rec);
    static void getTexKey(int* outTex, int* outPltt, u32 list);
};
struct LODLinearKey;
struct LODHermiteKey;
struct LODTexKey;
struct LODVisibleKey;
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
