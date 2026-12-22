// Auto-scaffolded catalog TU for CriWare/src/adx/sj/sj_utl
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/sj/sj.h"

/* Splits ck after size bytes at most */
void SJ_SplitChunk(SJCK* ck, s32 size, SJCK* ck1, SJCK* ck2) {
    s32 len = ck->len;
    u8* data = ck->data;

    ck1->len = len;
    ck1->data = data;
    ck2->len = len;
    if (ck1->len > size) {
        ck1->len = size;
    }
    if ((ck2->len -= ck1->len) == 0) {
        ck2->data = NULL;
    } else {
        ck2->data = ck1->data + ck1->len;
    }
}

int strncmp(const char* s1, const char* s2, size_t n);
s32 sj_val_to_hexstr_tbl[0x70] = {
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000001, 0x00000002, 0x00000003, 0x00000004, 0x00000005, 0x00000006, 0x00000007, 0x00000008, 0x00000009, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0000000A, 0x0000000B, 0x0000000C, 0x0000000D, 0x0000000E, 0x0000000F, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0000000A, 0x0000000B, 0x0000000C, 0x0000000D, 0x0000000E, 0x0000000F, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

static inline s32 sj_hexstr_to_val(const signed char* s) {
    s32 h;
    h = sj_val_to_hexstr_tbl[s[0]];
    h = (h << 4) + sj_val_to_hexstr_tbl[s[1]];
    h = (h << 4) + sj_val_to_hexstr_tbl[s[2]];
    h = (h << 4) + sj_val_to_hexstr_tbl[s[3]];
    h = (h << 4) + sj_val_to_hexstr_tbl[s[4]];
    h = (h << 4) + sj_val_to_hexstr_tbl[s[5]];
    h = (h << 4) + sj_val_to_hexstr_tbl[s[6]];
    return h;
}

/* Finds the block named tag; every block starts with a 16-byte header of its
 * name and its size in hexadecimal digits.  Stops at a block named endTag. */
u8* SJ_SearchTag(SJCK* ck, const char* tag, const char* endTag, SJCK* out) {
    u8* p;
    u8* end;

    out->data = NULL;
    out->len = 0;
    p = ck->data;
    end = p + ck->len;
    while (p < end) {
        if (strncmp((const char*)p, tag, 7) == 0) {
            out->data = p + 16;
            out->len = sj_hexstr_to_val((const signed char*)(p + 8));
            break;
        }
        if (endTag != NULL && strncmp((const char*)p, endTag, 7) == 0) {
            return NULL;
        }
        p += sj_hexstr_to_val((const signed char*)(p + 8)) + 16;
    }
    if (p < end) {
        return p;
    }
    return NULL;
}
