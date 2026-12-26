#pragma once

#include <types.h>
#include "monolib/mpfsys/MpfDrawState.hpp"

struct MPFDrawSlot;

// Elements of one layer in a leaf of the cull tree. (name-guess)
struct MpfLayerRun {
    u16 mLayer;  // +0x00
    u16 mCount;  // +0x02
    u32 mFirst;  // +0x04 number of the first element
};

// Layer of the map. A layer with levels of detail is followed by them, nearest first. (name-guess)
struct MpfLayer {
    u16 mLevelCount;      // +0x00 levels after this one
    u16 mDrawType;        // +0x02 index into sMpfDrawObjects
    f32 mMaxDistance;     // +0x04
    f32 mMaxDistanceSq;   // +0x08
    f32 mRadius;          // +0x0C
    f32 mFadeEnd;         // +0x10 elements closer than this are translucent
    f32 mFadeStart;       // +0x14 elements closer than this are not drawn
    u32 mDataOffset;      // +0x18 data of the draw object, relative to the descriptor
    u8 mPart;            // +0x1C part of the map it belongs to, see MpfDrawState::hidePart
    u8 pad_1D;            // +0x1D
    u16 mFlags;           // +0x1E bit 0: drawn after the opaque scatter billboards
    u8 pad_20[0x34 - 0x20];
};

// Draws the layers of one map part file: marks the visible elements of each layer and hands them to the
// draw objects. (name-guess)
struct MpfLayerDrawer {
    static MpfLayerDrawer* getInstance();
    void mpfCullMarkLayers(const MpfLayerRun* run, u32 count);
    void mpfDrawLayerOpa(MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32* marks,
                         nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 grey, f32 fovY);
    void mpfDrawLayerXlu(MpfFileHeader* desc, MPFDrawSlot* slotChain, u8* drawCfg, u32* marks,
                         nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 grey, f32 fovY);

    // Mark list `i`: the index of its next free word, then the marked elements.
    u32* getMarkList(int i) { return &mMarks[mMarks[0] * i + 1]; }
    inline void drawLayers(MpfFileHeader* desc);
    inline void drawFlaggedLayers(MpfFileHeader* desc);
    inline void drawPairedLayers(MpfFileHeader* desc);

    MpfFileHeader* mDesc;  // +0x00
    u32* mMarks;             // +0x04 size of a mark list, then the lists
    u16 mLayerCount;         // +0x08
    ml::CVec3* mPositions;     // +0x0C
    MpfLayer* mLayers;   // +0x10
    u8* mTexCoords;          // +0x14
};
