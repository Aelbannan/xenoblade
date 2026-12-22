// zlib 1.2.3 inftrees.c: Huffman decoding tables for inflate
// (UnkClass_80460C34.cpp). Retail keeps its tables after inflate's strings, so it is
// a separate TU.
#include "monolib/lib/UnkClass_80460C34.hpp"

#define Z_MAXBITS 15

int inflate_table(
        z_codetype type, z_ushort* lens, z_uint codes,
        z_code** table, z_uint* bits, z_ushort* work) {
    z_uint len;
    z_uint sym;
    z_uint min;
    z_uint max;
    z_uint root;
    z_uint curr;
    z_uint drop;
    int left;
    z_uint used;
    z_uint huff;
    z_uint incr;
    z_uint fill;
    z_uint low;
    z_uint mask;
    z_code here;
    z_code* next;
    const z_ushort* base;
    const z_ushort* extra;
    int end;
    z_ushort count[Z_MAXBITS + 1];
    z_ushort offs[Z_MAXBITS + 1];
    static const z_ushort lbase[31] = {
        0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xA,
        0xB, 0xD, 0xF, 0x11, 0x13, 0x17, 0x1B, 0x1F,
        0x23, 0x2B, 0x33, 0x3B, 0x43, 0x53, 0x63, 0x73,
        0x83, 0xA3, 0xC3, 0xE3, 0x102, 0x0, 0x0,
    };
    static const z_ushort lext[31] = {
        0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
        0x11, 0x11, 0x11, 0x11, 0x12, 0x12, 0x12, 0x12,
        0x13, 0x13, 0x13, 0x13, 0x14, 0x14, 0x14, 0x14,
        0x15, 0x15, 0x15, 0x15, 0x10, 0xC9, 0xC4,
    };
    static const z_ushort dbase[32] = {
        0x1, 0x2, 0x3, 0x4, 0x5, 0x7, 0x9, 0xD,
        0x11, 0x19, 0x21, 0x31, 0x41, 0x61, 0x81, 0xC1,
        0x101, 0x181, 0x201, 0x301, 0x401, 0x601, 0x801, 0xC01,
        0x1001, 0x1801, 0x2001, 0x3001, 0x4001, 0x6001, 0x0, 0x0,
    };
    static const z_ushort dext[32] = {
        0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x12, 0x12,
        0x13, 0x13, 0x14, 0x14, 0x15, 0x15, 0x16, 0x16,
        0x17, 0x17, 0x18, 0x18, 0x19, 0x19, 0x1A, 0x1A,
        0x1B, 0x1B, 0x1C, 0x1C, 0x1D, 0x1D, 0x40, 0x40,
    };

    for (len = 0; len <= Z_MAXBITS; len++)
        count[len] = 0;
    for (sym = 0; sym < codes; sym++)
        count[lens[sym]]++;

    root = *bits;
    for (max = Z_MAXBITS; max >= 1; max--)
        if (count[max] != 0) break;
    if (root > max) root = max;
    if (max == 0) {
        here.op = 64;
        here.bits = 1;
        here.val = 0;
        *(*table)++ = here;
        *(*table)++ = here;
        *bits = 1;
        return 0;
    }
    for (min = 1; min <= Z_MAXBITS; min++)
        if (count[min] != 0) break;
    if (root < min) root = min;

    left = 1;
    for (len = 1; len <= Z_MAXBITS; len++) {
        left <<= 1;
        left -= count[len];
        if (left < 0) return -1;
    }
    if (left > 0 && (type == Z_CODES || max != 1))
        return -1;

    offs[1] = 0;
    for (len = 1; len < Z_MAXBITS; len++)
        offs[len + 1] = offs[len] + count[len];

    for (sym = 0; sym < codes; sym++)
        if (lens[sym] != 0) work[offs[lens[sym]]++] = (z_ushort)sym;

    switch (type) {
    case Z_CODES:
        base = extra = work;
        end = 19;
        break;
    case Z_LENS:
        base = lbase;
        base -= 257;
        extra = lext;
        extra -= 257;
        end = 256;
        break;
    default:
        base = dbase;
        extra = dext;
        end = -1;
    }

    huff = 0;
    sym = 0;
    len = min;
    next = *table;
    curr = root;
    drop = 0;
    low = (z_uint)-1;
    used = 1U << root;
    mask = used - 1;
    if (type == Z_LENS && used >= 0x5b0)
        return 1;
    for (;;) {
        here.bits = (z_uchar)(len - drop);
        if ((int)work[sym] < end) {
            here.op = 0;
            here.val = work[sym];
        }
        else if ((int)work[sym] > end) {
            here.op = (z_uchar)extra[work[sym]];
            here.val = base[work[sym]];
        }
        else {
            here.op = 96;
            here.val = 0;
        }

        incr = 1U << (len - drop);
        fill = 1U << curr;
        min = fill;
        do {
            fill -= incr;
            next[(huff >> drop) + fill] = here;
        } while (fill != 0);

        incr = 1U << (len - 1);
        while (huff & incr)
            incr >>= 1;
        if (incr != 0) {
            huff &= incr - 1;
            huff += incr;
        }
        else
            huff = 0;

        sym++;
        if (--count[len] == 0) {
            if (len == max) break;
            len = lens[work[sym]];
        }

        if (len > root && (huff & mask) != low) {
            if (drop == 0)
                drop = root;
            next += min;
            curr = len - drop;
            left = (1 << curr);
            while (curr + drop < max) {
                left -= count[curr + drop];
                if (left <= 0) break;
                curr++;
                left <<= 1;
            }
            used += 1U << curr;
            if (type == Z_LENS && used >= 0x5b0)
                return 1;
            low = huff & mask;
            (*table)[low].op = (z_uchar)curr;
            (*table)[low].bits = (z_uchar)root;
            (*table)[low].val = (z_ushort)(next - *table);
        }
    }

    here.op = 64;
    here.bits = (z_uchar)(len - drop);
    here.val = 0;
    while (huff != 0) {
        if (drop != 0 && (huff & mask) != low) {
            drop = 0;
            len = root;
            next = *table;
            here.bits = (z_uchar)len;
        }
        next[huff >> drop] = here;
        incr = 1U << (len - 1);
        while (huff & incr)
            incr >>= 1;
        if (incr != 0) {
            huff &= incr - 1;
            huff += incr;
        }
        else
            huff = 0;
    }

    *table += used;
    *bits = root;
    return 0;
}
