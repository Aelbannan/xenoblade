#include <revolution/cx/CXUncompression.h>

// Byte-swap a 32-bit word (the CX streams store integers big-endian).
static inline u32 CXSwap32(u32 val) {
    return ((val & 0xFF000000) >> 24) | ((val & 0xFF0000) >> 8) |
           ((val & 0xFF00) << 8) | ((val & 0xFF) << 24);
}

// Load a big-endian 32-bit word and return its numeric value.
static inline u32 CXLoadBE32(const void* p) {
    return CXSwap32(*(const u32*)p);
}

u32 CXGetUncompressedSize(const u8* src) {
    u32 size = CXLoadBE32(src) >> 8;
    if (size == 0) {
        size = CXLoadBE32(src + 4);
    }
    return size;
}

void CXUncompressHuffman(const u8* src, u8* dst) {
    s32 size;
    const u8* treeBase;
    u32 shift;
    u32 bitBuffer;
    u32 byteCount;
    u32 countMax;
    const u8* data;
    const u8* words;
    const u8* tree;
    s32 bitsLeft;
    u32 bits;
    s32 bit;
    u32 node;
    u32 flags;
    u32 tmp;

    size = CXLoadBE32(src) >> 8;
    if (size != 0) {
        data = src + 4;
    } else {
        data = src + 8;
    }

    bitBuffer = 0;
    treeBase = data + 1;
    flags = src[0];
    countMax = 4 + (flags & 7);
    byteCount = 0;
    shift = flags & 0xF;
    if (size == 0) {
        size = CXLoadBE32(src + 4);
    }

    // Walk the Huffman tree: each node's low 6 bits give the child-block
    // offset, bit 0 marks a leaf whose target holds one output byte.
    tree = treeBase;
    words = data + 2 * (data[0] + 1);

    while (size > 0) {
        bits = CXLoadBE32(words);
        words += 4;
        bitsLeft = 32;
        while (--bitsLeft >= 0) {
            node = *tree;
            bit = bits >> 31;
            tree = (const u8*)(bit + ((u32)tree & ~1) + 2 * ((node & 0x3F) + 1));
            tmp = node;
            tmp <<= bit;
            if (tmp & 0x80) {
                // Leaf reached: emit the byte stored at the leaf offset.
                u32 out = *tree;
                bitBuffer = (bitBuffer >> shift) | (out << (32 - shift));
                tree = (const u8*)treeBase;
                if (++byteCount == countMax) {
                    *(u32*)dst = CXSwap32(bitBuffer);
                    dst += 4;
                    byteCount = 0;
                    size -= 4;
                }
            }
            if (size <= 0)
                break;
            bits <<= 1;
        }
    }
}
