// CriWare Sofdec MPEG video decoder: test for pictures without coded
// macroblocks (mpv_emp.c).

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

const s16 mpvemp_mbai[0x24] = {0, 257, 771, 515, 772, 516, 773, 517, 1799, 1543, 2824, 2568, 2312, 2056, 1800, 1544, 5898, 5642, 5386, 5130, 4874, 4618, 8971, 8715, 8459, 8203, 7947, 7691, 7435, 7179, 6923, 6667, 6411, 6155, 3851, 2059};

/* MPEG start-code type lookup (16-bit entries: low byte = bit length of the
 * value read at index `count`, high byte = the expected value). */

/* Check that a B-picture region contains no coded macroblocks.
 *
 * `data`/`size` bound the picture payload; `flags` is the number of
 * macroblocks to tolerate as empty.  Bitstream is read MSB-first using a
 * two-word carry register (`cur` holds the unread bits at the top, `next` is
 * the prefetched following word, `bitpos` counts consumed bits in `cur`).
 */
s32 MPV_IsEmptyBpic(const u8* data, s32 size, s32 numMb) {
    u32 d = (u32)data;
    int bitpos;
    const u32 *p = (const u32 *)(d & ~3u);
    bitpos = (int)(d - (u32)p) << 3;
    u32 second = p[1];
    u32 cur;
    u32 mbType;
    int m;
    int tc;
    int rb;
    int len;
    u32 val;
    u32 next;
    u32 first = p[0];
    first <<= bitpos;

    /* First 32 bits: slice_start_code | vertical_position == 0x101 */
    if (bitpos != 0) {
        cur = second << bitpos;
        first |= second >> (32 - bitpos);
    } else {
        cur = second;
    }

    next = p[2];
    p += 3;
    if (first != 0x101) return 0;
    /* quantiser_scale_code (5 bits) */
    if (bitpos >= 27) {
        bitpos -= 27;
        cur = next;
        if (bitpos != 0) cur = next << bitpos;
        next = *p++;
    } else {
        cur <<= 5;
        bitpos += 5;
    }

    /* extra_bit_slice (1 bit) must be 0 */
    {
        u32 bit = cur >> 31;
        if (bitpos == 31) { cur = next; next = *p++; bitpos = 0; }
        else { cur <<= 1; bitpos += 1; }
        if (bit != 0) return 0;
    }

    /* second flag bit must be 1 */
    {
        u32 bit = cur >> 31;
        if (bitpos == 31) { cur = next; next = *p++; bitpos = 0; }
        else { cur <<= 1; bitpos += 1; }
        if (bit == 0) return 0;
    }

    /* macroblock_type of first block (peek 6 bits). */
    {
        mbType = cur >> 26;
        if (bitpos > 26) mbType |= next >> (58 - bitpos);
        switch (mbType) {
        case 22:
        case 23:
            bitpos += 5;
            if (bitpos >= 32) { bitpos -= 32; cur = next << bitpos; next = *p++; }
            else cur <<= 5;
            break;
        case 11:
            bitpos += 6;
            if (bitpos >= 32) { bitpos -= 32; cur = next << bitpos; next = *p++; }
            else cur <<= 6;
            break;
        default:
            return 0;
        }
    }

    /* skip a run of "empty" macroblock codes */
    {
        m = numMb - 1;
        do {
            u32 mbEsc = cur >> 21;
            if (bitpos > 21) mbEsc |= next >> (53 - bitpos);
            if (mbEsc != 8u) break;
            bitpos += 11;
            if (bitpos >= 32) { bitpos -= 32; cur = next << bitpos; next = *p++; /* refill */ }
            else cur <<= 11;
            m -= 33;
        } while (m > 33);
        if ((u32)(m - 1) > 32u) return 0;

        /* read the trailing dynamic-length code from the lookup */
        {
            tc = mpvemp_mbai[m];
            rb = tc & 0xFF;
            len = 32 - rb;
            if (bitpos >= len) {
                bitpos -= len;
                if (bitpos != 0) {
                    cur |= next >> (rb - bitpos);
                    val = cur >> len;
                    cur = next << bitpos;
                } else {
                    val = cur >> len;
                    cur = next;
                }
                next = *p++;
            } else {
                val = cur >> len;
                bitpos += rb;
                cur <<= rb;
            }
            if (val != ((u32)tc >> 8)) return 0;
        }
    }

    /* one more macroblock_type (peek 6 bits). `cur`/`next` are dead after
     * this point: only the bit position and read pointer advance. */
    {
        mbType = cur >> 26;
        if (bitpos > 26) mbType |= next >> (58 - bitpos);
        switch (mbType) {
        case 22:
        case 23:
            bitpos += 5;
            if (bitpos >= 32) { bitpos -= 32; p++; }
            break;
        case 11:
            bitpos += 6;
            if (bitpos >= 32) { bitpos -= 32; p++; }
            break;
        default:
            return 0;
        }
    }

    /* byte offset of the next unconsumed bit must stay within `size` */
    {
        int consumed = (int)(((const u8 *)p) + ((bitpos + 7) >> 3) - 8 - data);
        return consumed <= size;
    }
}

/* Check that a P-picture region is empty, then walk the following start codes
 * until the picture/sequence boundary expected of an empty region.
 */
s32 MPV_IsEmptyPpic(const u8* data, s32 size, s32 numMb) {
    u32 d = (u32)data;
    int bitpos;
    const u32 *p = (const u32 *)(d & ~3u);
    bitpos = (int)(d - (u32)p) << 3;
    u32 second = p[1];
    u32 cur;
    u32 mbType;
    int m;
    int tc;
    int rb;
    int len;
    u32 val;
    u32 next;
    u32 first = p[0];
    first <<= bitpos;

    /* First 32 bits: slice_start_code | vertical_position == 0x101 */
    if (bitpos != 0) {
        cur = second << bitpos;
        first |= second >> (32 - bitpos);
    } else {
        cur = second;
    }
    next = p[2];
    p += 3;
    if (first != 0x101) return 0;

    /* quantiser_scale_code (5 bits) */
    if (bitpos >= 27) {
        bitpos -= 27;
        cur = next;
        if (bitpos != 0) cur = next << bitpos;
        next = *p++;
    } else {
        cur <<= 5;
        bitpos += 5;
    }

    /* extra_bit_slice (1 bit) must be 0 */
    {
        u32 bit = cur >> 31;
        if (bitpos == 31) { cur = next; next = *p++; bitpos = 0; }
        else { cur <<= 1; bitpos += 1; }
        if (bit != 0) return 0;
    }

    /* second flag bit must be 1 */
    {
        u32 bit = cur >> 31;
        if (bitpos == 31) { cur = next; next = *p++; bitpos = 0; }
        else { cur <<= 1; bitpos += 1; }
        if (bit == 0) return 0;
    }

    /* macroblock_type of first block (peek 5 bits) must be 7 */
    {
        mbType = cur >> 27;
        if (bitpos > 27) mbType |= next >> (59 - bitpos);
        if (mbType != 7u) return 0;
        bitpos += 5;
        if (bitpos >= 32) { bitpos -= 32; cur = next << bitpos; next = *p++; }
        else cur <<= 5;
    }

    /* skip a run of "empty" macroblock codes */
    {
        m = numMb - 1;
        for (;;) {
            u32 mbEsc = cur >> 21;
            if (bitpos > 21) mbEsc |= next >> (53 - bitpos);
            if (mbEsc != 8u) break;
            bitpos += 11;
            if (bitpos >= 32) { bitpos -= 32; cur = next << bitpos; next = *p++; }
            else cur <<= 11;
            m -= 33;
            if (m <= 33) break;
        }
        if ((u32)(m - 1) > 32u) return 0;

        /* read the trailing dynamic-length code from the lookup */
        {
            tc = mpvemp_mbai[m];
            rb = tc & 0xFF;
            len = 32 - rb;
            if (bitpos >= len) {
                bitpos -= len;
                if (bitpos != 0) {
                    cur |= next >> (rb - bitpos);
                    val = cur >> len;
                    cur = next << bitpos;
                } else {
                    val = cur >> len;
                    cur = next;
                }
                next = *p++;
            } else {
                val = cur >> len;
                bitpos += rb;
                cur <<= rb;
            }
            if (val != ((u32)tc >> 8)) return 0;
        }
    }

    /* second macroblock_type (peek 5 bits) must be 7 */
    {
        mbType = cur >> 27;
        if (bitpos > 27) mbType |= next >> (59 - bitpos);
        if (mbType != 7u) return 0;
        bitpos += 5;
        if (bitpos >= 32) { bitpos -= 32; cur = next << bitpos; next = *p++; }
        else cur <<= 5;
    }

    /* current bit position in bytes, then walk following start codes */
    {
        const u8 *addr;
        int consumed;
        addr = (const u8 *)(p - 2) + ((bitpos + 7) >> 3);
        consumed = (int)(addr - data);
        if (consumed > size) return 0;
        for (;;) {
            const u8 *d = (const u8 *)MPV_SearchDelim(addr, size - consumed, 0xcc);
            int cr;
            if (d == 0) return 0;
            cr = MPV_CheckDelim(d);
            if (cr & 0x4) {
                /* picture_start: keep walking while it is an extension-free,
                 * single-slice picture */
                int picType = ((d[5] & 3) << 1) | ((d[6] & 0x80) >> 7);
                if (picType != 3) return 0;
                addr = d + 1;
                consumed = (int)(addr - data);
                continue;
            }
            if (cr & 0x40) {
                /* sequence_header: skip its 4-byte code and keep walking */
                addr = d + 1;
                consumed = (int)(addr - data);
                continue;
            }
            if (cr & 0x80) {
                /* sequence_end: region ends here if it fits */
                if ((int)((d + 4) - data) <= size) break;
                return 0;
            }
            if (cr & 0x8) {
                /* group_start: 7-byte code, but only if its extension bit is set */
                if ((d[7] & 0x40) != 0) {
                    if ((int)((d + 7) - data) <= size) break;
                    return 0;
                }
                return 0;
            }
            return 0;
        }
        return 1;
    }
}
