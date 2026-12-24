#pragma once

#include <types.h>
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"

struct MPFDrawSlot;

// Elements of one layer in a leaf of the cull tree. (name-guess)
struct MpfLayerRun {
    u16 mLayer;  // +0x00
    u16 mCount;  // +0x02
    u32 mFirst;  // +0x04 number of the first corner
};

// Layer of the map. A layer with levels of detail is followed by them, nearest first. (name-guess)
struct MpfLayer {
    u16 mLevelCount;      // +0x00 levels after this one
    u16 mDrawType;        // +0x02 index into sMpfDrawObjects
    f32 mMaxDistance;     // +0x04
    f32 mMaxDistanceSq;   // +0x08
    f32 mRadius;          // +0x0C
    f32 mFadeEnd;         // +0x10 translucent near drawing
    f32 mFadeStart;       // +0x14
    u32 mDataOffset;      // +0x18 data of the draw object, relative to the descriptor
    u8 mGroup;            // +0x1C bit of sMpfDispListBitMaskTable
    u8 field_0x1D;        // +0x1D
    u16 mFlags;           // +0x1E bit 0: drawn after the plain display lists
    u8 field_0x20[0x34 - 0x20];
};

// Draws the layers of one map part file: marks the visible elements of each layer and hands them to the
// draw objects. (name-guess)
struct MpfLayerDrawer {
    static MpfLayerDrawer* getInstance();
    void mpfCullMarkLayers(const MpfLayerRun* view, u32 count);
    void mpfDrawLayerOpa(MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32* marks,
                         nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 swapMode, f32 fovScale);
    void mpfDrawLayerXlu(MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32* marks,
                         nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 swapMode, f32 fovScale);

    // Mark list `i`: the index of its next free word, then the marked elements.
    u32* getMarkList(int i) { return &mMarks[mMarks[0] * i + 1]; }
    inline void drawLayers(MpfFileHeader* desc);
    inline void drawFlaggedLayers(MpfFileHeader* desc);
    inline void drawPairedLayers(MpfFileHeader* desc);

    MpfFileHeader* mDesc;  // +0x00
    u32* mMarks;             // +0x04 size of a mark list, then the lists
    u16 mLayerCount;         // +0x08
    ml::CVec3* mCorners;     // +0x0C
    MpfLayer* mLayers;   // +0x10
    u8* mTexCoords;          // +0x14
};
