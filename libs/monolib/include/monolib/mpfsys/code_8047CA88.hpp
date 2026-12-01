#pragma once

#include <types.h>
#include <nw4r/math.h>

// One 0x14-byte node of the map-part-file radius tree (laid out in the
// draw description; children are reached through the u16 index list).
struct UnkParam_8047CA88 {
    /* 0x00 */ u8 count;              // child / layer-record count
    /* 0x01 */ u8 type;               // 0 = leaf (layer records), else inner node
    /* 0x02 */ u16 index;             // first child index / first layer record
    /* 0x04 */ nw4r::math::VEC3 pos;  // node centre
    /* 0x10 */ f32 radius;
};

class UnkClass_8047CA88 {
public:
    static UnkClass_8047CA88* getInstance();
    void mpfQueryRadiusNodes(const UnkParam_8047CA88* node);

    // name-guess: projection of (p - origin) onto the segment direction.
    // Retail inlines it into mpfQueryRadiusNodes; the inline boundary is
    // visible in the codegen (origin is re-read after it and the scaled
    // direction is forwarded into the add).
    f32 projectOnDir(nw4r::math::VEC3* diff, const nw4r::math::VEC3* p) const {
        nw4r::math::VEC3Sub(diff, p, field_04);
        return nw4r::math::VEC3Dot(&field_08, diff);
    }
    void mpfRunDescQuery();

    // Fields discovered from asm
    /* 0x00 */ u8 _00[4];         // vtable or padding
    /* 0x04 */ const nw4r::math::VEC3* field_04; // segment origin (draw-description VEC3 buffer)
    /* 0x08 */ nw4r::math::VEC3 field_08;        // segment direction (vec * scale)
    /* 0x14 */ f32 field_14;      // scalar (inv length)
    /* 0x18 */ f32 field_18;      // scalar
    /* 0x1C */ void* field_1C;    // pointer (child data; written from void* target)
    /* 0x20 */ void* field_20;    // pointer (written via (u8*) base arithmetic)
    /* 0x24 */ void* field_24;    // pointer (u16 index list base; written via (u8*) arithmetic)
};

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// getMpfStatus takes no arguments: no retail caller sets r3 before the call
// (it is really a static accessor; the member declaration in
// code_8047BB54.hpp stays non-static until that unit can be built -ipa off,
// otherwise its definition gets inlined into initMpfDrawBuffer).
extern "C" void* getMpfStatus__17UnkClass_8047BB54Fv();
// mpfCullMarkLayers keeps the Fv mangling but receives its args in r3-r5.
extern "C" void mpfCullMarkLayers__17UnkClass_8047BB54Fv(void* self, void* ptr, u32 count);
