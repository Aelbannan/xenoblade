#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

struct UnkLayerRun;

// One 0x14-byte node of the map-part-file radius tree (laid out in the
// draw description; children are reached through the u16 index list).
struct UnkParam_8047CA88 {
    /* 0x00 */ u8 count;              // child / layer-record count
    /* 0x01 */ u8 type;               // 0 = leaf (layer records), else inner node
    /* 0x02 */ u16 index;             // first child index / first layer record
    /* 0x04 */ ml::CVec3 pos;  // node centre
    /* 0x10 */ f32 radius;
};

class UnkClass_8047CA88 {
public:
    static UnkClass_8047CA88* getInstance();
    void mpfQueryRadiusNodes(UnkParam_8047CA88* node);

    // name-guess: segment origin. The query reads the origin twice and retail
    // loads the pointer both times; MWCC keeps the second load only when one of
    // the two reads goes through a const accessor.
    const ml::CVec3& getOrigin() const { return *field_04; }
    void mpfRunDescQuery(u8* desc, ml::CVec3* dataPtr, ml::CVec3* vec, f32 scale);

    // Fields discovered from asm
    /* 0x00 */ u8 _00[4];         // vtable or padding
    /* 0x04 */ const ml::CVec3* field_04; // segment origin (draw-description VEC3 buffer)
    /* 0x08 */ ml::CVec3 field_08;        // segment direction (vec * scale)
    /* 0x14 */ f32 field_14;      // scalar (inv length)
    /* 0x18 */ f32 field_18;      // scalar
    /* 0x1C */ void* field_1C;    // pointer (child data; written from void* target)
    /* 0x20 */ const UnkLayerRun* field_20; // layer records
    /* 0x24 */ void* field_24;    // pointer (u16 index list base; written via (u8*) arithmetic)
};
