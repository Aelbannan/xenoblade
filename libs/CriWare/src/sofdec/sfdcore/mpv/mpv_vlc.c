// CriWare Sofdec MPEG video decoder: tables of the variable length codes
// (mpv_vlc.c).

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

// Names from the JP map.  mpvvlt_* are the tables, the others point to the ones
// in use, which are these or copies in the work area (MPVVLC_Init).
s16 mpvvlt_cbp[0x200];
u8* mpvvlc_y_dcsiz;
u8 mpvvlt_y_dcsiz[0x80];
u8* mpvvlc_c_dcsiz;
u8 mpvvlt_c_dcsiz[0x80];
s16* mpvvlc_motion_0;
s16 mpvvlt_motion_0[0x80];
s16* mpvvlc_motion_1;
s16 mpvvlt_motion_1[0x20];
s16* mpvvlc_p_mbtype;
s16 mpvvlt_p_mbtype[0x20];
s16* mpvvlc_b_mbtype;
s16 mpvvlt_b_mbtype[0x40];
s16 mpvvlt_mbai_i_0[0x100];
s16 mpvvlt_mbai_i_1[0x40];
s16 mpvvlt_mbai_p_0[0x80];
s16 mpvvlt_mbai_p_1[0x20];
s16 mpvvlt_mbai_b_0[0x80];
s16 mpvvlt_mbai_b_1[0x20];
u8 mpvvlt2_y_dcsiz[0x400];
u8 mpvvlt2_c_dcsiz[0x400];
u32 mpvvlt_run_level_8[0x80];
s16* mpvvlc_mbai_i_0;
s16* mpvvlc_mbai_i_1;
s16* mpvvlc_mbai_p_0;
s16* mpvvlc_mbai_p_1;
s16* mpvvlc_mbai_b_0;
s16* mpvvlc_mbai_b_1;
s16* mpvvlc_cbp;
u8* mpvvlc2_y_dcsiz;
u8* mpvvlc2_c_dcsiz;
s16* mpvvlc_run_level_0c;
s16* mpvvlc_run_level_0b;
s16* mpvvlc_run_level_0a;
s16* mpvvlc_run_level_1;
s16* mpvvlc_run_level_2;
s16* mpvvlc_run_level_4;
u32* mpvvlc_run_level_8;

// Run/level tables
const s16 mpvvlt_run_level_0c[16] = {
    0x1201, 0x1101, 0x1001, 0x0F01, 0x0306, 0x0210, 0x020F, 0x020E,
    0x020D, 0x020C, 0x020B, 0x011F, 0x011E, 0x011D, 0x011C, 0x011B,
};
const s16 mpvvlt_run_level_0b[16] = {
    0x2800, 0x2700, 0x2600, 0x2500, 0x2400, 0x2300, 0x2200, 0x2100,
    0x2000, 0x0E01, 0x0D01, 0x0C01, 0x0B01, 0x0A01, 0x0901, 0x0801,
};
const s16 mpvvlt_run_level_0a[16] = {
    0x1F00, 0x1E00, 0x1D00, 0x1C00, 0x1B00, 0x1A00, 0x1900, 0x1800,
    0x1700, 0x1600, 0x1500, 0x1400, 0x1300, 0x1200, 0x1100, 0x1000,
};
const s16 mpvvlt_run_level_1[16] = {
    0x020A, 0x0209, 0x0305, 0x0403, 0x0502, 0x0701, 0x0601, 0x0F00,
    0x0E00, 0x0D00, 0x0C00, 0x011A, 0x0119, 0x0118, 0x0117, 0x0116,
};
const s16 mpvvlt_run_level_2[16] = {
    0x0B00, 0x0208, 0x0304, 0x0A00, 0x0402, 0x0207, 0x0115, 0x0114,
    0x0900, 0x0113, 0x0112, 0x0501, 0x0303, 0x0800, 0x0206, 0x0111,
};
const s16 mpvvlt_run_level_4[8] = {
    0x0110, 0x0205, 0x0700, 0x0302, 0x0401, 0x010F, 0x010E, 0x0204,
};


void mpvvlc_InitMbaiIpic(void);
void mpvvlc_InitMbaiPpic(void);
void mpvvlc_InitMbaiBpic(void);
void mpvvlc_InitMbTypePpic(void);
void mpvvlc_InitMbTypeBpic(void);
void mpvvlc_InitMotion(void);
s16* mpvvlc_InitCbpSub1(s16* tbl);
s16* mpvvlc_InitCbpSub2(s16* tbl);
void mpvvlc_InitDcSizY(void);
void mpvvlc_InitDcSizC(void);
void mpvvlc2_InitDcSizY(void);
void mpvvlc2_InitDcSizC(void);
void mpvvlc_InitIntRunLevel(void);
void mpvvlc_SetDflPtr(void);
u32* mpvvlc_SetVlcRunLevel(u32* tbl);

s32 MPVVLC_IsVlcSizErr(void) { return 0; }

/* Master VLC table initialization; optionally installs per-context copies
   of the run/level and small tables 0x16c dwords into the supplied work area. */
void MPVVLC_Init(u32* work, MpvTblWork* tbl) {
    mpvvlc_InitMbaiIpic();
    mpvvlc_InitMbaiPpic();
    mpvvlc_InitMbaiBpic();
    mpvvlc_InitMbTypePpic();
    mpvvlc_InitMbTypeBpic();
    mpvvlc_InitMotion();
    mpvvlc_InitCbpSub2(mpvvlc_InitCbpSub1(mpvvlt_cbp));
    mpvvlc_InitDcSizY();
    mpvvlc_InitDcSizC();
    mpvvlc2_InitDcSizY();
    mpvvlc2_InitDcSizC();
    mpvvlc_InitIntRunLevel();
    mpvvlc_SetDflPtr();

    if (work != NULL) {
        work = mpvvlc_SetVlcRunLevel(work + 0x16c);
        work -= 0x20;
        mpvvlc_y_dcsiz = (u8*)work;
        UTY_MemcpyDword(work, mpvvlt_y_dcsiz, 0x20);
        work -= 0x20;
        mpvvlc_c_dcsiz = (u8*)work;
        UTY_MemcpyDword(work, mpvvlt_c_dcsiz, 0x20);
        work -= 0x40;
        mpvvlc_motion_0 = (s16*)work;
        UTY_MemcpyDword(work, mpvvlt_motion_0, 0x40);
        work -= 0x10;
        mpvvlc_motion_1 = (s16*)work;
        UTY_MemcpyDword(work, mpvvlt_motion_1, 0x10);
        work -= 0x10;
        mpvvlc_p_mbtype = (s16*)work;
        UTY_MemcpyDword(work, mpvvlt_p_mbtype, 0x10);
        work -= 0x20;
        mpvvlc_b_mbtype = (s16*)work;
        UTY_MemcpyDword(work, mpvvlt_b_mbtype, 0x20);
    }
}

/* I-picture macroblock address increment VLC tables */
void mpvvlc_InitMbaiIpic(void) {
    s16* p;
    s16 c;
    s32 i;
    s32 n;

    p = mpvvlt_mbai_i_0;
    c = 0x0240;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x023b;
    for (i = 0; i < 2; i++) {
        *p++ = c;
    }
    c = 0x0240;
    for (i = 0; i < 12; i++) {
        *p++ = c;
    }
    c = 0x022b;
    for (i = 0; i < 2; i++) {
        *p++ = c;
    }
    c = 0x0240;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    for (n = 33; n >= 22; n--) {
        c = n << 4 | 0x440d;
        for (i = 0; i < 1; i++) {
            *p++ = c;
        }
        c = n << 4 | 0x40c;
        for (i = 0; i < 1; i++) {
            *p++ = c;
        }
    }
    for (n = 21; n >= 16; n--) {
        c = n << 4 | 0x440c;
        for (i = 0; i < 2; i++) {
            *p++ = c;
        }
        c = n << 4 | 0x40b;
        for (i = 0; i < 2; i++) {
            *p++ = c;
        }
    }
    for (n = 15; n >= 10; n--) {
        c = n << 4 | 0x440a;
        for (i = 0; i < 8; i++) {
            *p++ = c;
        }
        c = n << 4 | 0x409;
        for (i = 0; i < 8; i++) {
            *p++ = c;
        }
    }
    for (n = 9; n >= 8; n--) {
        c = n << 4 | 0x4409;
        for (i = 0; i < 16; i++) {
            *p++ = c;
        }
        c = n << 4 | 0x408;
        for (i = 0; i < 16; i++) {
            *p++ = c;
        }
    }
    p = mpvvlt_mbai_i_1;
    c = 0x0240;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    for (n = 7; n >= 6; n--) {
        c = n << 4 | 0x4407;
        for (i = 0; i < 1; i++) {
            *p++ = c;
        }
        c = n << 4 | 0x406;
        for (i = 0; i < 1; i++) {
            *p++ = c;
        }
    }
    for (n = 5; n >= 4; n--) {
        c = n << 4 | 0x4406;
        for (i = 0; i < 2; i++) {
            *p++ = c;
        }
        c = n << 4 | 0x405;
        for (i = 0; i < 2; i++) {
            *p++ = c;
        }
    }
    for (n = 3; n >= 2; n--) {
        c = n << 4 | 0x4405;
        for (i = 0; i < 4; i++) {
            *p++ = c;
        }
        c = n << 4 | 0x404;
        for (i = 0; i < 4; i++) {
            *p++ = c;
        }
    }
    for (n = 1; n >= 1; n--) {
        c = n << 4 | 0x4403;
        for (i = 0; i < 16; i++) {
            *p++ = c;
        }
        c = n << 4 | 0x402;
        for (i = 0; i < 16; i++) {
            *p++ = c;
        }
    }
}

/* P-picture macroblock address increment VLC tables */
void mpvvlc_InitMbaiPpic(void) {
    s16* p;
    s32 i;
    s32 n;

    p = mpvvlt_mbai_p_0;
    for (i = 0; i < 8; i++) {
        *p++ = 0x0240;
    }
    *p++ = 0x023b;
    for (i = 0; i < 6; i++) {
        *p++ = 0x0240;
    }
    *p++ = 0x022b;
    for (i = 0; i < 8; i++) {
        *p++ = 0x0240;
    }
    for (n = 33; n >= 22; n--) {
        *p++ = n << 4 | 0xb;
    }
    for (n = 21; n >= 16; n--) {
        *p++ = n << 4 | 0xa;
        *p++ = n << 4 | 0xa80b;
    }
    for (n = 15; n >= 10; n--) {
        *p++ = n << 4 | 0x8;
        *p++ = n << 4 | 0xa00b;
        *p++ = n << 4 | 0x880a;
        *p++ = n << 4 | 0x880a;
        for (i = 0; i < 4; i++) {
            *p++ = n << 4 | 0xa809;
        }
    }
    for (n = 9; n >= 8; n--) {
        *p++ = n << 4 | 0x7;
        *p++ = n << 4 | 0x7;
        *p++ = n << 4 | 0xa00a;
        *p++ = n << 4 | 0xa00a;
        for (i = 0; i < 4; i++) {
            *p++ = n << 4 | 0x8809;
        }
        for (i = 0; i < 8; i++) {
            *p++ = n << 4 | 0xa808;
        }
    }
    p = mpvvlt_mbai_p_1;
    *p++ = 0x0240;
    *p++ = 0x0240;
    for (n = 7; n >= 6; n--) {
        *p++ = n << 4 | 0x5;
    }
    for (n = 5; n >= 4; n--) {
        *p++ = n << 4 | 0x4;
        *p++ = n << 4 | 0xa805;
    }
    for (n = 3; n >= 2; n--) {
        *p++ = n << 4 | 0x3;
        *p++ = n << 4 | 0x8805;
        *p++ = n << 4 | 0xa804;
        *p++ = n << 4 | 0xa804;
    }
    for (n = 1; n >= 1; n--) {
        *p++ = n << 4 | 0x1;
        *p++ = n << 4 | 0x1;
        *p++ = n << 4 | 0xa004;
        *p++ = n << 4 | 0xa004;
        for (i = 0; i < 4; i++) {
            *p++ = n << 4 | 0x8803;
        }
        for (i = 0; i < 8; i++) {
            *p++ = n << 4 | 0xa802;
        }
    }
}

/* B-picture macroblock address increment VLC tables */
void mpvvlc_InitMbaiBpic(void) {
    s16* p;
    s32 i;
    s32 n;

    p = mpvvlt_mbai_b_0;
    for (i = 0; i < 8; i++) {
        *p++ = 0x0240;
    }
    *p++ = 0x023b;
    for (i = 0; i < 6; i++) {
        *p++ = 0x0240;
    }
    *p++ = 0x022b;
    for (i = 0; i < 8; i++) {
        *p++ = 0x0240;
    }
    for (n = 33; n >= 22; n--) {
        *p++ = n << 4 | 0xb;
    }
    for (n = 21; n >= 16; n--) {
        *p++ = n << 4 | 0xa;
        *p++ = n << 4 | 0xa;
    }
    for (n = 15; n >= 10; n--) {
        *p++ = n << 4 | 0x8;
        *p++ = n << 4 | 0x8;
        *p++ = n << 4 | 0x900b;
        *p++ = n << 4 | 0x980b;
        *p++ = n << 4 | 0xb00a;
        *p++ = n << 4 | 0xb00a;
        *p++ = n << 4 | 0xb80a;
        *p++ = n << 4 | 0xb80a;
    }
    for (n = 9; n >= 8; n--) {
        *p++ = n << 4 | 0x7;
        *p++ = n << 4 | 0x7;
        *p++ = n << 4 | 0xa00b;
        *p++ = n << 4 | 0xa80b;
        *p++ = n << 4 | 0x900a;
        *p++ = n << 4 | 0x900a;
        *p++ = n << 4 | 0x980a;
        *p++ = n << 4 | 0x980a;
        for (i = 0; i < 4; i++) {
            *p++ = n << 4 | 0xb009;
        }
        for (i = 0; i < 4; i++) {
            *p++ = n << 4 | 0xb809;
        }
    }
    p = mpvvlt_mbai_b_1;
    *p++ = 0x0240;
    *p++ = 0x0240;
    for (n = 7; n >= 6; n--) {
        *p++ = n << 4 | 0x5;
    }
    for (n = 5; n >= 4; n--) {
        *p++ = n << 4 | 0x4;
        *p++ = n << 4 | 0x4;
    }
    for (n = 3; n >= 2; n--) {
        *p++ = n << 4 | 0x3;
        *p++ = n << 4 | 0x3;
        *p++ = n << 4 | 0xb005;
        *p++ = n << 4 | 0xb805;
    }
    for (n = 1; n >= 1; n--) {
        *p++ = n << 4 | 0x1;
        *p++ = n << 4 | 0x1;
        *p++ = n << 4 | 0xa005;
        *p++ = n << 4 | 0xa805;
        *p++ = n << 4 | 0x9004;
        *p++ = n << 4 | 0x9004;
        *p++ = n << 4 | 0x9804;
        *p++ = n << 4 | 0x9804;
        for (i = 0; i < 4; i++) {
            *p++ = n << 4 | 0xb003;
        }
        for (i = 0; i < 4; i++) {
            *p++ = n << 4 | 0xb803;
        }
    }
}

/* P-picture macroblock type VLC table (32 entries) */
void mpvvlc_InitMbTypePpic(void) {
    s16* p = mpvvlt_p_mbtype;
    int i;

    *p++ = 0x1106;
    *p++ = 0x1205;
    *p++ = 0x1a05;
    *p++ = 0x0105;
    for (i = 0; i < 4; i++)
        *p++ = 0x0803;
    for (i = 0; i < 8; i++)
        *p++ = 0x0202;
    for (i = 0; i < 16; i++)
        *p++ = 0x0a01;
}

/* B-picture macroblock type VLC table (48 entries) */
void mpvvlc_InitMbTypeBpic(void) {
    s16* p = mpvvlt_b_mbtype;
    int i;

    *p++ = 0x1f00;
    *p++ = 0x1106;
    *p++ = 0x1606;
    *p++ = 0x1a06;
    *p++ = 0x1e05;
    *p++ = 0x1e05;
    *p++ = 0x0105;
    *p++ = 0x0105;
    for (i = 0; i < 4; i++)
        *p++ = 0x0804;
    for (i = 0; i < 4; i++)
        *p++ = 0x0a04;
    for (i = 0; i < 8; i++)
        *p++ = 0x0403;
    for (i = 0; i < 8; i++)
        *p++ = 0x0603;
    for (i = 0; i < 16; i++)
        *p++ = 0x0c02;
    for (i = 0; i < 16; i++)
        *p++ = 0x0e02;
}

/* Appends num entries for the motion code val; len is the length of the code */
#define SET_MOTION(p, val, num, len)                                              \
    {                                                                             \
        s16 code;                                                                 \
        s32 i;                                                                    \
                                                                                  \
        code = (u8)(val) | (len) << 8;                                            \
        for (i = 0; i < (num); i++) {                                             \
            *(p)++ = code;                                                        \
        }                                                                         \
    }
/* Appends the entries of the codes first to last, each followed by its negative */
#define SET_MOTIONS(p, first, last, num, len)                                     \
    {                                                                             \
        s32 n;                                                                    \
                                                                                  \
        for (n = (first); n >= (last); n--) {                                     \
            SET_MOTION(p, n, num, len);                                           \
            SET_MOTION(p, -n, num, len);                                          \
        }                                                                         \
    }

/* Tables of the motion codes: _0 for codes of up to 11 bits, _1 for those of up
 * to 5; the entries that no code uses hold 0x7f */
void mpvvlc_InitMotion(void) {
    s16* p;
    s32 i;

    p = mpvvlt_motion_0;
    for (i = 0; i < 24; i++) {
        *p++ = 0x7f;
    }
    SET_MOTIONS(p, 16, 11, 1, 11);
    SET_MOTIONS(p, 10, 8, 2, 10);
    SET_MOTIONS(p, 7, 5, 8, 8);
    SET_MOTIONS(p, 4, 4, 16, 7);

    p = mpvvlt_motion_1;
    for (i = 0; i < 2; i++) {
        *p++ = 0x7f;
    }
    SET_MOTIONS(p, 3, 3, 1, 5);
    SET_MOTIONS(p, 2, 2, 2, 4);
    SET_MOTIONS(p, 1, 1, 4, 3);
    {
        s32 n;

        for (n = 0; n >= 0; n--) {
            SET_MOTION(p, n, 16, 1);
        }
    }
}

/* Coded-block-pattern sub-table 1 (luma pattern code table) */
s16* mpvvlc_InitCbpSub1(s16* tbl) {
    s16* p = tbl;

    p[0] = 0x0000;
    p[1] = 0x0000;
    p[2] = 0xe709;
    p[3] = 0xdb09;
    p[4] = 0xfb09;
    p[5] = 0xf709;
    p[6] = 0xef09;
    p[7] = 0xdf09;
    p[8] = 0xba08;
    p[9] = 0xba08;
    p[10] = 0xb608;
    p[11] = 0xb608;
    p[12] = 0xae08;
    p[13] = 0xae08;
    p[14] = 0x9e08;
    p[15] = 0x9e08;
    p[16] = 0x7908;
    p[17] = 0x7908;
    p[18] = 0x7508;
    p[19] = 0x7508;
    p[20] = 0x6d08;
    p[21] = 0x6d08;
    p[22] = 0x5d08;
    p[23] = 0x5d08;
    p[24] = 0xa608;
    p[25] = 0xa608;
    p[26] = 0x9a08;
    p[27] = 0x9a08;
    p[28] = 0x6508;
    p[29] = 0x6508;
    p[30] = 0x5908;
    p[31] = 0x5908;
    p[32] = 0xeb08;
    p[33] = 0xeb08;
    p[34] = 0xd708;
    p[35] = 0xd708;
    p[36] = 0xf308;
    p[37] = 0xf308;
    p[38] = 0xcf08;
    p[39] = 0xcf08;
    p[40] = 0xaa08;
    p[41] = 0xaa08;
    p[42] = 0x9608;
    p[43] = 0x9608;
    p[44] = 0xb208;
    p[45] = 0xb208;
    p[46] = 0x8e08;
    p[47] = 0x8e08;
    p[48] = 0x6908;
    p[49] = 0x6908;
    p[50] = 0x5508;
    p[51] = 0x5508;
    p[52] = 0x7108;
    p[53] = 0x7108;
    p[54] = 0x4d08;
    p[55] = 0x4d08;
    p[56] = 0xe308;
    p[57] = 0xe308;
    p[58] = 0xd308;
    p[59] = 0xd308;
    p[60] = 0xcb08;
    p[61] = 0xcb08;
    p[62] = 0xc708;
    p[63] = 0xc708;
    return tbl + 0x40;
}

s16* mpvvlc_InitCbpSub2(s16* tbl) {
    s16* p = tbl;
    s16 c;
    s32 i;

    c = 0xa207;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    c = 0x9207;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    c = 0x8a07;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    c = 0x8607;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    c = 0x6107;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    c = 0x5107;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    c = 0x4907;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    c = 0x4507;
    for (i = 0; i < 4; i++) {
        *p++ = c;
    }
    c = 0xff06;
    for (i = 0; i < 8; i++) {
        *p++ = c;
    }
    c = 0xc306;
    for (i = 0; i < 8; i++) {
        *p++ = c;
    }
    c = 0x2406;
    for (i = 0; i < 8; i++) {
        *p++ = c;
    }
    c = 0x1806;
    for (i = 0; i < 8; i++) {
        *p++ = c;
    }
    c = 0xbe05;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x8205;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x7d05;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x4105;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x3805;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x3405;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x2c05;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x1c05;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x2805;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x1405;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x3005;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x0c05;
    for (i = 0; i < 16; i++) {
        *p++ = c;
    }
    c = 0x2004;
    for (i = 0; i < 32; i++) {
        *p++ = c;
    }
    c = 0x1004;
    for (i = 0; i < 32; i++) {
        *p++ = c;
    }
    c = 0x0804;
    for (i = 0; i < 32; i++) {
        *p++ = c;
    }
    c = 0x0404;
    for (i = 0; i < 32; i++) {
        *p++ = c;
    }
    c = 0x3c03;
    for (i = 0; i < 64; i++) {
        *p++ = c;
    }
    return p;
}

/* Luma DC size table */
void mpvvlc_InitDcSizY(void) {
    int i;
    s8 *p = (s8*)mpvvlt_y_dcsiz;
    s8 v = 0x12;

    for (i = 0; i < 32; i++) *p++ = v;
    for (i = 0; i < 32; i++) *p++ = 0x22;
    for (i = 0; i < 16; i++) *p++ = 0x03;
    for (i = 0; i < 16; i++) *p++ = 0x33;
    for (i = 0; i < 16; i++) *p++ = 0x43;
    for (i = 0; i < 8; i++) *p++ = 0x54;
    for (i = 0; i < 4; i++) *p++ = 0x65;
    for (i = 0; i < 2; i++) *p++ = 0x76;
    for (i = 0; i < 2; i++) *p++ = -121;
}

/* Chroma DC size table */
void mpvvlc_InitDcSizC(void) {
    s8 *p = (s8*)mpvvlt_c_dcsiz;
    int i;

    for (i = 0; i < 32; i++) *p++ = 0x02;
    for (i = 0; i < 32; i++) *p++ = 0x12;
    for (i = 0; i < 32; i++) *p++ = 0x22;
    for (i = 0; i < 16; i++) *p++ = 0x33;
    for (i = 0; i < 8; i++) *p++ = 0x44;
    for (i = 0; i < 4; i++) *p++ = 0x55;
    for (i = 0; i < 2; i++) *p++ = 0x66;
    *p++ = 0x77;
    *p++ = -120;
}

/* Luma DC size table (2nd form) */
void mpvvlc2_InitDcSizY(void) {
    s8 *p = (s8 *)mpvvlt2_y_dcsiz;
    int i;

    for (i = 0; i < 256; i++)
        *p++ = 0x12;
    for (i = 0; i < 256; i++)
        *p++ = 0x22;
    for (i = 0; i < 128; i++)
        *p++ = 0x03;
    for (i = 0; i < 128; i++)
        *p++ = 0x33;
    for (i = 0; i < 128; i++)
        *p++ = 0x43;
    for (i = 0; i < 64; i++)
        *p++ = 0x54;
    for (i = 0; i < 32; i++)
        *p++ = 0x65;
    for (i = 0; i < 16; i++)
        *p++ = 0x76;
    for (i = 0; i < 8; i++)
        *p++ = -0x79;
    for (i = 0; i < 4; i++)
        *p++ = -0x68;
    *p++ = -0x57;
    *p++ = -0x57;
    *p++ = -0x47;
    *p++ = -0x47;
}

/* Chroma DC size table (2nd form) */
void mpvvlc2_InitDcSizC(void) {
    s8 *p = (s8 *)mpvvlt2_c_dcsiz;
    int i;

    for (i = 0; i < 256; i++)
        *p++ = 0x02;
    for (i = 0; i < 256; i++)
        *p++ = 0x12;
    for (i = 0; i < 256; i++)
        *p++ = 0x22;
    for (i = 0; i < 128; i++)
        *p++ = 0x33;
    for (i = 0; i < 64; i++)
        *p++ = 0x44;
    for (i = 0; i < 32; i++)
        *p++ = 0x55;
    for (i = 0; i < 16; i++)
        *p++ = 0x66;
    for (i = 0; i < 8; i++)
        *p++ = 0x77;
    for (i = 0; i < 4; i++)
        *p++ = -0x78;
    *p++ = -0x67;
    *p++ = -0x67;
    *p++ = -0x56;
    *p++ = -0x46;
}

/* Intra run/level VLC table (128 dwords) */
void mpvvlc_InitIntRunLevel(void) {
    u32* p = mpvvlt_run_level_8;
    int i;

    for (i = 0; i < 4; i++) *p++ = 0x00000000;
    for (i = 0; i < 4; i++) *p++ = 0x00064040;
    for (i = 0; i < 2; i++) *p++ = 0x00080202;
    for (i = 0; i < 2; i++) *p++ = 0x00080109;
    for (i = 0; i < 2; i++) *p++ = 0x00080400;
    for (i = 0; i < 2; i++) *p++ = 0x00080108;
    for (i = 0; i < 4; i++) *p++ = 0x00070107;
    for (i = 0; i < 4; i++) *p++ = 0x00070106;
    for (i = 0; i < 4; i++) *p++ = 0x00070201;
    for (i = 0; i < 4; i++) *p++ = 0x00070105;
    *p++ = 0x0009010d;
    *p++ = 0x00090600;
    *p++ = 0x0009010c;
    *p++ = 0x0009010b;
    *p++ = 0x00090203;
    *p++ = 0x00090301;
    *p++ = 0x00090500;
    *p++ = 0x0009010a;
    for (i = 0; i < 8; i++) *p++ = 0x00060300;
    for (i = 0; i < 8; i++) *p++ = 0x00060104;
    for (i = 0; i < 8; i++) *p++ = 0x00060103;
    for (i = 0; i < 16; i++) *p++ = 0x00050200;
    for (i = 0; i < 16; i++) *p++ = 0x00050102;
    for (i = 0; i < 32; i++) *p++ = 0x00040101;
}

/* Point every VLC table pointer at its default table. */
void mpvvlc_SetDflPtr(void) {
    mpvvlc_mbai_i_0 = mpvvlt_mbai_i_0;
    mpvvlc_mbai_i_1 = mpvvlt_mbai_i_1;
    mpvvlc_mbai_p_0 = mpvvlt_mbai_p_0;
    mpvvlc_mbai_p_1 = mpvvlt_mbai_p_1;
    mpvvlc_mbai_b_0 = mpvvlt_mbai_b_0;
    mpvvlc_mbai_b_1 = mpvvlt_mbai_b_1;
    mpvvlc_p_mbtype = mpvvlt_p_mbtype;
    mpvvlc_b_mbtype = mpvvlt_b_mbtype;
    mpvvlc_motion_0 = mpvvlt_motion_0;
    mpvvlc_motion_1 = mpvvlt_motion_1;
    mpvvlc_cbp = mpvvlt_cbp;
    mpvvlc_y_dcsiz = mpvvlt_y_dcsiz;
    mpvvlc_c_dcsiz = mpvvlt_c_dcsiz;
    mpvvlc2_y_dcsiz = mpvvlt2_y_dcsiz;
    mpvvlc2_c_dcsiz = mpvvlt2_c_dcsiz;
    mpvvlc_run_level_0c = (s16*)mpvvlt_run_level_0c;
    mpvvlc_run_level_0b = (s16*)mpvvlt_run_level_0b;
    mpvvlc_run_level_0a = (s16*)mpvvlt_run_level_0a;
    mpvvlc_run_level_1 = (s16*)mpvvlt_run_level_1;
    mpvvlc_run_level_2 = (s16*)mpvvlt_run_level_2;
    mpvvlc_run_level_4 = (s16*)mpvvlt_run_level_4;
    mpvvlc_run_level_8 = mpvvlt_run_level_8;
}

/* Install per-context run/level VLC tables (copied from the defaults). */
u32* mpvvlc_SetVlcRunLevel(u32* tbl) {
    tbl -= 0x80;
    mpvvlc_run_level_8 = tbl;
    UTY_MemcpyDword(tbl, mpvvlt_run_level_8, 0x80);
    tbl -= 4;
    mpvvlc_run_level_4 = (s16*)tbl;
    UTY_MemcpyDword(tbl, mpvvlt_run_level_4, 4);
    tbl -= 8;
    mpvvlc_run_level_2 = (s16*)tbl;
    UTY_MemcpyDword(tbl, mpvvlt_run_level_2, 8);
    tbl -= 8;
    mpvvlc_run_level_1 = (s16*)tbl;
    UTY_MemcpyDword(tbl, mpvvlt_run_level_1, 8);
    tbl -= 8;
    mpvvlc_run_level_0a = (s16*)tbl;
    UTY_MemcpyDword(tbl, mpvvlt_run_level_0a, 8);
    tbl -= 8;
    mpvvlc_run_level_0b = (s16*)tbl;
    UTY_MemcpyDword(tbl, mpvvlt_run_level_0b, 8);
    tbl -= 8;
    mpvvlc_run_level_0c = (s16*)tbl;
    UTY_MemcpyDword(tbl, mpvvlt_run_level_0c, 8);
    return tbl;
}
