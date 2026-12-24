// zlib 1.2.3 inftrees.c: Huffman decoding tables
#include "monolib/lib/UnkClass_80460C34.hpp"

#define MAXBITS 15

int inflate_table(
        codetype type, unsigned short* lens, uInt codes,
        code** table, uInt* bits, unsigned short* work) {
    uInt len;
    uInt sym;
    uInt min;
    uInt max;
    uInt root;
    uInt curr;
    uInt drop;
    int left;
    uInt used;
    uInt huff;
    uInt incr;
    uInt fill;
    uInt low;
    uInt mask;
    code here;
    code* next;
    const unsigned short* base;
    const unsigned short* extra;
    int end;
    unsigned short count[MAXBITS + 1];
    unsigned short offs[MAXBITS + 1];
    static const unsigned short lbase[31] = {
        0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xA,
        0xB, 0xD, 0xF, 0x11, 0x13, 0x17, 0x1B, 0x1F,
        0x23, 0x2B, 0x33, 0x3B, 0x43, 0x53, 0x63, 0x73,
        0x83, 0xA3, 0xC3, 0xE3, 0x102, 0x0, 0x0,
    };
    static const unsigned short lext[31] = {
        0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
        0x11, 0x11, 0x11, 0x11, 0x12, 0x12, 0x12, 0x12,
        0x13, 0x13, 0x13, 0x13, 0x14, 0x14, 0x14, 0x14,
        0x15, 0x15, 0x15, 0x15, 0x10, 0xC9, 0xC4,
    };
    static const unsigned short dbase[32] = {
        0x1, 0x2, 0x3, 0x4, 0x5, 0x7, 0x9, 0xD,
        0x11, 0x19, 0x21, 0x31, 0x41, 0x61, 0x81, 0xC1,
        0x101, 0x181, 0x201, 0x301, 0x401, 0x601, 0x801, 0xC01,
        0x1001, 0x1801, 0x2001, 0x3001, 0x4001, 0x6001, 0x0, 0x0,
    };
    static const unsigned short dext[32] = {
        0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x12, 0x12,
        0x13, 0x13, 0x14, 0x14, 0x15, 0x15, 0x16, 0x16,
        0x17, 0x17, 0x18, 0x18, 0x19, 0x19, 0x1A, 0x1A,
        0x1B, 0x1B, 0x1C, 0x1C, 0x1D, 0x1D, 0x40, 0x40,
    };

    for (len = 0; len <= MAXBITS; len++)
        count[len] = 0;
    for (sym = 0; sym < codes; sym++)
        count[lens[sym]]++;

    root = *bits;
    for (max = MAXBITS; max >= 1; max--)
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
    for (min = 1; min <= MAXBITS; min++)
        if (count[min] != 0) break;
    if (root < min) root = min;

    left = 1;
    for (len = 1; len <= MAXBITS; len++) {
        left <<= 1;
        left -= count[len];
        if (left < 0) return -1;
    }
    if (left > 0 && (type == CODES || max != 1))
        return -1;

    offs[1] = 0;
    for (len = 1; len < MAXBITS; len++)
        offs[len + 1] = offs[len] + count[len];

    for (sym = 0; sym < codes; sym++)
        if (lens[sym] != 0) work[offs[lens[sym]]++] = (unsigned short)sym;

    switch (type) {
    case CODES:
        base = extra = work;
        end = 19;
        break;
    case LENS:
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
    low = (uInt)-1;
    used = 1U << root;
    mask = used - 1;
    if (type == LENS && used >= 0x5b0)
        return 1;
    for (;;) {
        here.bits = (Byte)(len - drop);
        if ((int)work[sym] < end) {
            here.op = 0;
            here.val = work[sym];
        }
        else if ((int)work[sym] > end) {
            here.op = (Byte)extra[work[sym]];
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
            if (type == LENS && used >= 0x5b0)
                return 1;
            low = huff & mask;
            (*table)[low].op = (Byte)curr;
            (*table)[low].bits = (Byte)root;
            (*table)[low].val = (unsigned short)(next - *table);
        }
    }

    here.op = 64;
    here.bits = (Byte)(len - drop);
    here.val = 0;
    while (huff != 0) {
        if (drop != 0 && (huff & mask) != low) {
            drop = 0;
            len = root;
            next = *table;
            here.bits = (Byte)len;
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
