#include "monolib/mpfsys/code_8047CA88.hpp"
#include "monolib/mpfsys/code_8047BB54.hpp"
#include <nw4r/math.h>
#include <monolib/math/CVec3.hpp>

// .sbss 0x806658C0 (8B): initialized-flag byte + 7 pad bytes (the retail
// splitter sized the flag symbol 8B). The singleton object buffer (0x28B)
// and the three foreign float constants below are the unit's only other
// data: the floats live in other units' ranges and stay extern.
struct SFlag_806658C0 {
    s8 flag;      // 0x00 initialized flag
    u8 pad[7];    // 0x01..0x07
};

struct SFlag_806658C0 sUnkSingletonInitFlag;
u8 sUnkClass8047CA88Storage[sizeof(UnkClass_8047CA88)];
extern float sBillboardProbeScaleB;

UnkClass_8047CA88* UnkClass_8047CA88::getInstance(){
    if(!sUnkSingletonInitFlag.flag){
        sUnkSingletonInitFlag.flag = 1;
    }
    return (UnkClass_8047CA88*)&sUnkClass8047CA88Storage;
}

void UnkClass_8047CA88::mpfQueryRadiusNodes(const UnkParam_8047CA88* node) {
    nw4r::math::VEC3 tmp;
    f32 t = field_14 * projectOnDir(&tmp, &node->pos);
    if (0.0f > t) t = 0.0f;
    if (1.0f < t) t = 1.0f;
    nw4r::math::VEC3Scale(&tmp, &field_08, t);
    nw4r::math::VEC3Add(&tmp, field_04, &tmp);

    f32 radius = field_18 * (t * sBillboardProbeScaleB) + node->radius;

    nw4r::math::VEC3Sub(&tmp, &node->pos, &tmp);
    if (nw4r::math::VEC3Dot(&tmp, &tmp) < radius * radius) {
        if (node->type != 0) {
            const u16* idx = (u16*)field_24 + node->index;
            int count = node->count;
            for (int i = 0; i < count; i++) {
                mpfQueryRadiusNodes((UnkParam_8047CA88*)field_1C + idx[i]);
            }
        } else {
            UnkClass_8047BB54::mpfCullMarkLayers(
                (UnkDrawObj*)getMpfStatus__17UnkClass_8047BB54Fv(),
                (u8*)field_20 + node->index * 8, node->count);
        }
    }
}

void UnkClass_8047CA88::mpfRunDescQuery(
    u8* desc, nw4r::math::VEC3* dataPtr, nw4r::math::VEC3* vec, f32 scale)
{
    u32 off = *(u32*)(desc + 0x24);
    field_04 = dataPtr;
    u8* base = desc + off;

    nw4r::math::VEC3 raw;
    nw4r::math::VEC3 v;
    nw4r::math::VEC3Scale(&v, vec, scale);

    raw.x = v.x;
    raw.y = v.y;
    raw.z = v.z;

    *(u32*)&field_08.x = *(u32*)&raw.x;
    *(u32*)&field_08.y = *(u32*)&raw.y;
    *(u32*)&field_08.z = *(u32*)&raw.z;

    f32 dot = ml::CVec3::dot(*(ml::CVec3*)&field_08,
                             *(ml::CVec3*)&field_08);
    field_14 = 1.0f / dot;

    field_20 = desc + *(u32*)(base + 4);
    field_24 = desc + *(u32*)(base + 8);
    field_18 = scale;
    field_1C = base + 0x20;

    mpfQueryRadiusNodes((UnkParam_8047CA88*)(base + 0x20));
}
