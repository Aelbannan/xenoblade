// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/sfh/sfh_ver1
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <string.h>

#include "libs/CriWare/src/sofdec/sfdcore/sfh/sfh_types.h"


s32 criware_803D2C98(u32 pic_rate_code);

/* Stream entries exist from tool version 1.10 on, and in 1.07. */
static inline u8* ver1_SearchStmId(const SFHContext* work, u32 stm_id) {
    u8* found;
    u8* cur;
    s32 i;
    u32 id;
    s32 anly;
    s32 ver;
    s32 ok;
    s32 exist;

    anly = (u32)(work->state + 1) > 2;
    if (anly == 0) {
        exist = 0;
    } else {
        ver = work->toolVer;
        ok = ver == 0x6B || ver >= 0x6E;
        exist = ok != 0;
    }
    if (exist == 0) return NULL;
    found = NULL;
    cur = work->header + 0x180;
    for (i = 0; i < 26; i++) {
        id = SFHLOCAL_GetNbyteL(cur + 0x18, SFHLOCAL_GetSizeofMember(0x18, 0x19));
        if (id == stm_id) {
            found = cur;
            break;
        }
        cur += 0x40;
    }
    return found;
}

s32 VER1_IsSfdHeader(SFHContext* work, s32* out) {
    u8 *src;
    s32 tool_ver;
    s32 tool_sub;

    *out = 0;
    src = work->header + 0x20;
    if (memcmp(src, "SofdecStream            ", 0x18) != 0) {
        work->state = -1;
        return 0;
    }
    work->sfhVer = 0x100;
    if (VER1_AnlyHdrToolVer(work, &tool_ver, &tool_sub)) {
        work->toolVer = (tool_ver << 8) | tool_sub;
    }
    work->state = 2;
    *out = 1;
    return 1;
}

s32 VER1_IsExistStmId(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u8 *cur;
    s32 i;
    u32 v;

    *out = 0;
    found = NULL;
    i = 0;
    cur = work->header + 0x180;
    do {
        v = (u32)SFHLOCAL_GetNbyteL(cur + 0x18, SFHLOCAL_GetSizeofMember(0x18, 0x19));
        if (v == stm_id) {
            found = cur;
            break;
        }
        i++;
        cur += 0x40;
    } while (i < 0x1A);
    if (found != NULL) {
        *out = 1;
    } else {
        *out = 0;
    }
    return *out;
}

s32 VER1_IsEffFtrInf(SFHContext* work, u32 stm_id, s32* out) {
    u32 kind;
    u8 *found;
    u32 f;
    u32 r;

    *out = 0;
    if (work->toolVer < 0x6E) {
        return 0;
    }
    if (stm_id - 0xC0 <= 0x1F) {
        kind = 0xC0;
    } else if (stm_id - 0xE0 <= 0x0F) {
        kind = 0xE0;
    } else if (stm_id == 0xBD || stm_id == 0xBF) {
        kind = 0xBD;
    } else {
        kind = 0;
    }
    if (kind != 0xC0 && kind != 0xE0) {
        return 0;
    }
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    f = SFHLOCAL_GetNbyteL(found + 0x20, SFHLOCAL_GetSizeofMember(0x20, 0x21));
    if (f > 1) {
        r = 0;
    } else {
        r = f != 0;
    }
    *out = r;
    return r;
}

/* Parse a decimal version component; advances *pp past the parsed number and
   its terminator (the second call's trailing pointer bump is dead and removed). */
static inline void VER1_ParseVerNum(char **pp, u32 *out) {
    u32 zz_acc = 0;
    u32 zz_flg;
    s32 zz_ch;
    char *zz_ptr = *pp;
    for (;;) {
        zz_ch = *zz_ptr;
        if (zz_ch == '.' || zz_ch == ' ' || zz_ch == 0) {
            break;
        }
        zz_flg = 0;
        if ((u32)(zz_ch - '0') <= 9) {
            zz_flg = 1;
        }
        if (zz_flg == 0) {
            break;
        }
        zz_acc = zz_acc * 10 + zz_ch - '0';
        zz_ptr++;
    }
    *out = zz_acc;
    *pp = zz_ptr + 1;
}

s32 VER1_AnlyHdrToolVer(SFHContext* work, s32* out1, s32* out2) {
    u32 hdr_minor;
    u32 hdr_major;
    u32 t2;
    u32 t1;
    char buf[0x50];
    char *p;
    u32 ok;

    *out1 = 0;
    *out2 = 0;
    hdr_major = SFHLOCAL_GetNbyteL(work->header + 0x38, SFHLOCAL_GetSizeofMember(0x38, 0x39));
    hdr_minor = SFHLOCAL_GetNbyteL(work->header + 0x39, SFHLOCAL_GetSizeofMember(0x39, 0x3A));
    memset(buf, 0, 0x20);
    memcpy(buf, work->header + 0x60, 0x20);
    t1 = 0;
    t2 = 0;
    p = strstr(buf, "Ver.");
    if (p == NULL) {
        ok = 0;
    } else {
        p += 4;
        VER1_ParseVerNum(&p, &t1);
        VER1_ParseVerNum(&p, &t2);
        ok = 1;
    }
    if (ok == 0) {
        return 0;
    }
    if ((s32)(hdr_major * 100 + hdr_minor) >= (s32)(t1 * 100 + t2)) {
        *out1 = hdr_major;
        *out2 = hdr_minor;
    } else {
        *out1 = t1;
        *out2 = t2;
    }
    return 1;
}

s32 VER1_AnlyHdrSfhVer(SFHContext* buf, s32* out1, s32* out2) {
    u32 r;
    *out1 = 1;
    r = 0;
    *out2 = r;
    return 1;
}

s32 VER1_AnlyHdrModuleVer(SFHContext* self, s32* out1, s32* out2) {
    *out1 = 0;
    *out2 = 0;
    return 0;
}

s32 VER1_AnlyHdrSiz(SFHContext* obj, s32* out_siz) {
    s32 sz;
    *out_siz = 0;
    sz = SFHLOCAL_GetSizeofMember(0x80, 0x84);
    *out_siz = SFHLOCAL_GetNbyteL(obj->header + 0x80, sz);
    return 1;
}

s32 VER1_AnlyPackType(SFHContext* work, s32* out) {
    *out = -1;
    *out = SFHLOCAL_GetNbyteL(work->header + 0x84, SFHLOCAL_GetSizeofMember(0x84, 0x85));
    return 1;
}

s32 VER1_AnlyPketSizLen(SFHContext* work, s32* out) {
    *out = 0;
    *out = SFHLOCAL_GetNbyteL(work->header + 0x88, SFHLOCAL_GetSizeofMember(0x88, 0x8A));
    return 1;
}

s32 VER1_AnlyPackSiz(SFHContext* work, s32* out_size) {
    *out_size = 0;
    *out_size = SFHLOCAL_GetNbyteL(work->header + 0x8c, SFHLOCAL_GetSizeofMember(0x8c, 0x90));
    return 1;
}

s32 VER1_AnlyNumElemTot(SFHContext* work, s32* out) {
    *out = 0;
    *out = SFHLOCAL_GetNbyteL(work->header + 0xB0, SFHLOCAL_GetSizeofMember(0xB0, 0xB1));
    return 1;
}

s32 VER1_AnlyNumElemAud(SFHContext* work, s32* out) {
    *out = 0;
    *out = SFHLOCAL_GetNbyteL(work->header + 0xB1, SFHLOCAL_GetSizeofMember(0xB1, 0xB2));
    return 1;
}

s32 VER1_AnlyNumElemVid(SFHContext* h, s32* num) {
    *num = 0;
    s32 size = SFHLOCAL_GetSizeofMember(0xb2, 0xb3);
    *num = SFHLOCAL_GetNbyteL(h->header + 0xb2, size);
    return 1;
}

s32 VER1_AnlyNumElemPrv(SFHContext* work, s32* out) {
    *out = 0;
    *out = SFHLOCAL_GetNbyteL(work->header + 0xB3, SFHLOCAL_GetSizeofMember(0xB3, 0xB4));
    return 1;
}

s32 VER1_AnlyByteRate(SFHContext* work, s32* out) {
    *out = 0;
    if (work->toolVer < 0x6E) {
        return 0;
    }
    *out = SFHLOCAL_GetNbyteL(work->header + 0xB4, SFHLOCAL_GetSizeofMember(0xB4, 0xB8));
    return 1;
}

s32 VER1_AnlyMaxPlyLenAud(SFHContext* work, s32* out_len) {
    s32 size;
    *out_len = 0;
    size = SFHLOCAL_GetSizeofMember(0xb8, 0xbc);
    *out_len = SFHLOCAL_GetNbyteL(work->header + 0xb8, size);
    return 1;
}

s32 VER1_AnlyMaxPlyLenVid(SFHContext* work, s32* out) {
    *out = 0;
    *out = SFHLOCAL_GetNbyteL(work->header + 0xBC, SFHLOCAL_GetSizeofMember(0xBC, 0xC0));
    return 1;
}

s32 VER1_AnlyMaxFrmNum(SFHContext* work, s32* out) {
    *out = 0;
    *out = SFHLOCAL_GetNbyteL(work->header + 0xC0, SFHLOCAL_GetSizeofMember(0xC0, 0xC4));
    return 1;
}

s32 VER1_AnlyMaxPicSiz(SFHContext* work, s32* out) {
    *out = 0;
    if (work->toolVer < 0xE1) {
        return 0;
    }
    *out = SFHLOCAL_GetNbyteL(work->header + 0xC4, SFHLOCAL_GetSizeofMember(0xC4, 0xC8));
    return 1;
}

s32 VER1_AnlyElemCodecAud(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;
    u32 r;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x19, SFHLOCAL_GetSizeofMember(0x19, 0x1A));
    if ((s32)v == 0) goto set1;
    if ((s32)v == 1) goto set2;
    if ((s32)v == 2) goto set6;
    if ((s32)v == 3) goto set7;
    if ((s32)v != 4) {
        goto setdef;
    } else {
        goto set8;
    }
set1:
    r = 1;
    goto store;
set2:
    r = 2;
    goto store;
set6:
    r = 6;
    goto store;
set7:
    r = 7;
    goto store;
set8:
    r = 8;
    goto store;
setdef:
    r = 0;
store:
    *out = r;
    return 1;
}

s32 VER1_AnlyElemLayer(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    s32 codec;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    if (!VER1_AnlyElemCodecAud(work, stm_id, &codec)) {
        return 0;
    }
    if ((s32)codec != 2) {
        return 0;
    }
    *out = (u32)SFHLOCAL_GetNbyteL(found + 0x1A, SFHLOCAL_GetSizeofMember(0x1A, 0x1B));
    return 1;
}

s32 VER1_AnlyElemChNum(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    *out = (u32)SFHLOCAL_GetNbyteL(found + 0x1B, SFHLOCAL_GetSizeofMember(0x1B, 0x1C));
    return 1;
}

s32 VER1_AnlyElemSmpHz(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    *out = (u32)SFHLOCAL_GetNbyteL(found + 0x1C, SFHLOCAL_GetSizeofMember(0x1C, 0x20));
    return 1;
}

s32 VER1_AnlyElemCodecVid(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;
    u32 r;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x19, SFHLOCAL_GetSizeofMember(0x19, 0x1A));
    if ((s32)v == 0) goto set1;
    if ((s32)v == 1) goto set3;
    if ((s32)v == 2) goto set3b;
    if ((s32)v == 3) goto set4;
    if ((s32)v == 4) goto set5;
    if ((s32)v == 5) goto set6;
    if ((s32)v != 6) {
        goto setdef;
    } else {
        goto set7;
    }
set1:
    r = 1;
    goto store;
set3:
    r = 3;
    goto store;
set3b:
    r = 3;
    goto store;
set4:
    r = 4;
    goto store;
set5:
    r = 5;
    goto store;
set6:
    r = 6;
    goto store;
set7:
    r = 7;
    goto store;
setdef:
    r = 0;
store:
    *out = r;
    return 1;
}

s32 VER1_AnlyElemBitRate(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x1A, SFHLOCAL_GetSizeofMember(0x1A, 0x1C));
    if (v == 0xFFFF) {
        v = 0;
    }
    *out = v;
    return 1;
}

s32 VER1_AnlyElemPicSz(SFHContext* work, u32 stm_id, s32* out_w, s32* out_h) {
    u8 *found;
    u32 v;

    *out_w = 0;
    *out_h = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteB(found + 0x1C, SFHLOCAL_GetSizeofMember(0x1C, 0x1F));
    *out_w = (v >> 12) & 0xFFF;
    *out_h = v & 0xFFF;
    return 1;
}

s32 VER1_AnlyElemPicRate(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x1F, SFHLOCAL_GetSizeofMember(0x1F, 0x20));
    *out = (u32)criware_803D2C98(v);
    return 1;
}

s32 VER1_AnlyFtrColType(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    *out = (u32)SFHLOCAL_GetNbyteL(found + 0x21, SFHLOCAL_GetSizeofMember(0x21, 0x22));
    return 1;
}

s32 VER1_AnlyFtrPicType(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    *out = (u32)SFHLOCAL_GetNbyteL(found + 0x22, SFHLOCAL_GetSizeofMember(0x22, 0x23));
    return 1;
}

s32 VER1_AnlyFtrFixFlg(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x23, SFHLOCAL_GetSizeofMember(0x23, 0x24));
    v &= 1;
    *out = v;
    return 1;
}

s32 VER1_AnlyFtrShcFixFlg(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x23, SFHLOCAL_GetSizeofMember(0x23, 0x24));
    v = (v >> 4) & 1;
    *out = v;
    return 1;
}

s32 VER1_AnlyFtrExpand(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    *out = (u32)SFHLOCAL_GetNbyteL(found + 0x24, SFHLOCAL_GetSizeofMember(0x24, 0x25));
    return 1;
}

s32 VER1_AnlyFtrGopN(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x25, SFHLOCAL_GetSizeofMember(0x25, 0x26));
    *out = v;
    if ((s32)v > 0x3F) {
        *out = (u32)-1;
    }
    return 1;
}

s32 VER1_AnlyFtrGopM(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x26, SFHLOCAL_GetSizeofMember(0x26, 0x27));
    *out = v;
    if ((s32)v > 0x3F) {
        *out = (u32)-1;
    }
    return 1;
}

s32 VER1_AnlyFtrFxType(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    if (work->toolVer < 0xD2) {
        return 0;
    }
    *out = (u32)SFHLOCAL_GetNbyteL(found + 0x27, SFHLOCAL_GetSizeofMember(0x27, 0x28));
    return 1;
}

s32 VER1_AnlyFtrNetWidth(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x28, SFHLOCAL_GetSizeofMember(0x28, 0x2A));
    v = ((v >> 8 & 0x7F) << 7) | (v & 0x7F);
    if (v == 0) {
        return 0;
    }
    *out = v;
    return 1;
}

s32 VER1_AnlyFtrNetHeight(SFHContext* work, u32 stm_id, s32* out) {
    u8 *found;
    u32 v;

    *out = 0;
    found = ver1_SearchStmId(work, stm_id);
    if (found == NULL) {
        return 0;
    }
    v = (u32)SFHLOCAL_GetNbyteL(found + 0x2A, SFHLOCAL_GetSizeofMember(0x2A, 0x2C));
    v = ((v >> 8 & 0x7F) << 7) | (v & 0x7F);
    if (v == 0) {
        return 0;
    }
    *out = v;
    return 1;
}

s32 criware_803D2C98(u32 pic_rate_code) {
    switch (pic_rate_code) {
    case 1: return 23976;
    case 2: return 24000;
    case 3: return 25000;
    case 4: return 29970;
    case 5: return 30000;
    case 6: return 50000;
    case 7: return 59940;
    case 8: return 60000;
    case 0:
    default: return 0;
    }
}
