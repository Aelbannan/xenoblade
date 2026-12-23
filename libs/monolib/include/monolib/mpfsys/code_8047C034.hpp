#pragma once

#include <types.h>
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"

struct UnkDesc8047BB54;
struct UnkSceneDataObj;

// One record of a layer's element runs (8-byte stride). (name-guess)
struct UnkLayerRun {
    u16 field_0x0;   // +0x00 layer entry index into UnkDrawObj::field_0x10
    u16 field_0x2;   // +0x02 element count
    u32 field_0x4;   // +0x04 element base index into UnkDrawObj::field_0xC
};

// One 0x34-byte entry in the layer array (UnkDrawObj::field_0x10). field_0x0 is the
// sub-element count: the mark walk treats entry[0..field_0x0] of the same
// array as this entry's sub-elements.
struct UnkDrawEntry {
    u16 field_0x0;        // +0x00 sub-element count (mark-loop bound)
    u16 field_0x2;        // +0x02 index into the singleton draw table
    f32 field_0x4;        // +0x04
    f32 field_0x8;        // +0x08
    f32 field_0xC;        // +0x0C
    f32 field_0x10;       // +0x10
    f32 field_0x14;       // +0x14
    u32 field_0x18;       // +0x18 offset added to UnkDrawObj::field_0x0
    u8 field_0x1C;        // +0x1C group id (bitmask table index)
    u8 field_0x1D;        // +0x1D
    u16 field_0x1E;       // +0x1E layer flag (bit 0)
    u8 field_0x20[0x34 - 0x20];
};

// Draws the layers of one map part file: fills itself from the descriptor, marks
// the visible elements of each layer and hands them to the draw objects.
struct UnkDrawObj {
    static UnkDrawObj* getInstance();
    void mpfCullMarkLayers(const UnkLayerRun* view, u32 count);
    void mpfDrawLayerOpa(UnkDesc8047BB54* desc, UnkSceneDataObj* slotChain, u8* drawCfg, u8* markBuf,
                         nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 swapMode, f32 fovScale);
    void mpfDrawLayerXlu(UnkDesc8047BB54* desc, UnkSceneDataObj* slotChain, u8* drawCfg, u8* markBuf,
                         nw4r::g3d::ResFile* resFile, const ml::CMat34& camera, u32 swapMode, f32 fovScale);

    // Mark list `i`: a cursor word followed by the marked elements.
    u32* getMarkList(int i) { return &field_0x4[field_0x4[0] * i + 1]; }
    inline void drawLayers(UnkDesc8047BB54* desc);
    inline void drawFlaggedLayers(UnkDesc8047BB54* desc);
    inline void drawPairedLayers(UnkDesc8047BB54* desc);

    UnkDesc8047BB54* field_0x0; // +0x00 map descriptor
    u32* field_0x4;       // +0x04 mark array ([0] = per-list stride)
    u16 field_0x8;        // +0x08 layer count
    u8* field_0xC;        // +0x0C element positions
    UnkDrawEntry* field_0x10; // +0x10 per-layer entry array (0x34-byte stride)
    u8* field_0x14;       // +0x14 resolved relative pointer
};
