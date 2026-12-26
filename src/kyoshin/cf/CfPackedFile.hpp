#pragma once

#include <types.h>

// A packed file: an 8-byte header and the payload.
struct CfPackedFile {
    char mKind[4];  // 0x00 - kind of the file, "map" or "lgt" for example (map archives)
    u32 mSize;      // 0x04 - unpacked size
    u8 mData[4];    // 0x08
};

u32 decodeBuffer(void* dest, CfPackedFile* src, s32 type, u32 packedSize);
