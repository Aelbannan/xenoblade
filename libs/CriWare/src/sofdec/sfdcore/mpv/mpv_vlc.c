// CriWare Sofdec MPEG-2 VLC table initialization.
// All tables live in .bss and are filled at MPVVLC_Init time.
// Entries pack MPEG-2 VLC code info: (run << 8) | level-style codes for
// mb_type / mb_addr_inc / cbp / dc_size / run-level tables.

#include <harness_catalog.h>

// Names come from the JP map. Each mpvvlt_* array is a VLC table and each
// mpvvlc_* word points at the table currently in use: mpvvlc_SetDflPtr points
// them at the defaults here, and MPVVLC_Init/mpvvlc_SetVlcRunLevel can move
// copies into a caller work area. .bss layout follows first reference
// (MPVVLC_Init references the small tables and their pointers first), which
// is what interleaves each pointer word with its 8-aligned table.
// .bss spans 0x80602FF8..0x80604668 (US).
s16 mpvvlt_cbp[0x200];
void *mpvvlc_y_dcsiz;
u8 mpvvlt_y_dcsiz[0x80];
void *mpvvlc_c_dcsiz;
u8 mpvvlt_c_dcsiz[0x80];
void *mpvvlc_motion_0;
s16 mpvvlt_motion_0[0x80];
void *mpvvlc_motion_1;
s16 mpvvlt_motion_1[0x20];
void *mpvvlc_p_mbtype;
u16 mpvvlt_p_mbtype[0x20];
void *mpvvlc_b_mbtype;
u16 mpvvlt_b_mbtype[0x40];
s16 mpvvlt_mbai_i_0[0x100];
s16 mpvvlt_mbai_i_1[0x40];
s16 mpvvlt_mbai_p_0[0x80];
s16 mpvvlt_mbai_p_1[0x20];
s16 mpvvlt_mbai_b_0[0x80];
s16 mpvvlt_mbai_b_1[0x20];
u8 mpvvlt2_y_dcsiz[0x400];
u8 mpvvlt2_c_dcsiz[0x400];
u32 mpvvlt_run_level_8[0x80];
void *mpvvlc_mbai_i_0;
void *mpvvlc_mbai_i_1;
void *mpvvlc_mbai_p_0;
void *mpvvlc_mbai_p_1;
void *mpvvlc_mbai_b_0;
void *mpvvlc_mbai_b_1;
void *mpvvlc_cbp;
void *mpvvlc2_y_dcsiz;
void *mpvvlc2_c_dcsiz;
// Run/level table pointers; MPVBDEC and MPVLIB read them.
u32 mpvvlc_run_level_0c;
u32 mpvvlc_run_level_0b;
u32 mpvvlc_run_level_0a;
u32 mpvvlc_run_level_1;
u32 mpvvlc_run_level_2;
u32 mpvvlc_run_level_4;
u32 mpvvlc_run_level_8;

// Default run/level tables (.rodata, declaration order).
const u32 mpvvlt_run_level_0c[8] = {0x12011101, 0x10010F01, 0x03060210, 0x020F020E, 0x020D020C, 0x020B011F, 0x011E011D, 0x011C011B};
const u32 mpvvlt_run_level_0b[8] = {0x28002700, 0x26002500, 0x24002300, 0x22002100, 0x20000E01, 0x0D010C01, 0x0B010A01, 0x09010801};
const u32 mpvvlt_run_level_0a[8] = {0x1F001E00, 0x1D001C00, 0x1B001A00, 0x19001800, 0x17001600, 0x15001400, 0x13001200, 0x11001000};
const u32 mpvvlt_run_level_1[8] = {0x020A0209, 0x03050403, 0x05020701, 0x06010F00, 0x0E000D00, 0x0C00011A, 0x01190118, 0x01170116};
const u32 mpvvlt_run_level_2[8] = {0x0B000208, 0x03040A00, 0x04020207, 0x01150114, 0x09000113, 0x01120501, 0x03030800, 0x02060111};
const u32 mpvvlt_run_level_4[4] = {0x01100205, 0x07000302, 0x0401010F, 0x010E0204};


extern int UTY_MemcpyDword(u32 *dst, const u32 *src, u32 n);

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
u32 *mpvvlc_SetVlcRunLevel(u32 *tbl);

int MPVVLC_IsVlcSizErr(void) { return 0x0; }

/* Master VLC table initialization; optionally installs per-context copies
   of the run/level and small tables 0x16c dwords into the supplied work area. */
void MPVVLC_Init(u32 *work) {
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
        mpvvlc_y_dcsiz = work - 0x20;
        UTY_MemcpyDword(work - 0x20, (u32 *)mpvvlt_y_dcsiz, 0x20);
        mpvvlc_c_dcsiz = work - 0x40;
        UTY_MemcpyDword(work - 0x40, (u32 *)mpvvlt_c_dcsiz, 0x20);
        mpvvlc_motion_0 = work - 0x80;
        UTY_MemcpyDword(work - 0x80, (u32 *)mpvvlt_motion_0, 0x40);
        mpvvlc_motion_1 = work - 0x90;
        UTY_MemcpyDword(work - 0x90, (u32 *)mpvvlt_motion_1, 0x10);
        mpvvlc_p_mbtype = work - 0xa0;
        UTY_MemcpyDword(work - 0xa0, (u32 *)mpvvlt_p_mbtype, 0x10);
        mpvvlc_b_mbtype = work - 0xc0;
        UTY_MemcpyDword(work - 0xc0, (u32 *)mpvvlt_b_mbtype, 0x20);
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
    u16 *p = mpvvlt_p_mbtype;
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
    u16 *p = mpvvlt_b_mbtype;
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

/* Set a motion vector code pair: (n | base) and ((u8)(-n) | base) */

/* Motion vector code tables.
   Entry for magnitude n is (n | base) or ((u8)-n | base); copy counts grow
   as magnitude shrinks (1/2/8/16), so MWCC fully unrolls every loop here. */
void mpvvlc_InitMotion(void) {
    s16* p;
    u16 a;
    u16 b;
    s32 i;
    s32 n;

    p = mpvvlt_motion_0;
    for (i = 0; i < 24; i++) {
        *p++ = 0x7f;
    }
    for (n = 16; n >= 11; n--) {
        a = n | 0xb00;
        b = (u8)-n | 0xb00;
        for (i = 0; i < 1; i++) {
            *p++ = a;
        }
        for (i = 0; i < 1; i++) {
            *p++ = b;
        }
    }
    for (n = 10; n >= 8; n--) {
        a = n | 0xa00;
        b = (u8)-n | 0xa00;
        for (i = 0; i < 2; i++) {
            *p++ = a;
        }
        for (i = 0; i < 2; i++) {
            *p++ = b;
        }
    }
    for (n = 7; n >= 5; n--) {
        a = n | 0x800;
        b = (u8)-n | 0x800;
        for (i = 0; i < 8; i++) {
            *p++ = a;
        }
        for (i = 0; i < 8; i++) {
            *p++ = b;
        }
    }
    for (n = 4; n >= 4; n--) {
        a = n | 0x700;
        b = (u8)-n | 0x700;
        for (i = 0; i < 16; i++) {
            *p++ = a;
        }
        for (i = 0; i < 16; i++) {
            *p++ = b;
        }
    }

    p = mpvvlt_motion_1;
    for (i = 0; i < 2; i++) {
        *p++ = 0x7f;
    }
    for (n = 3; n >= 3; n--) {
        a = n | 0x500;
        b = (u8)-n | 0x500;
        for (i = 0; i < 1; i++) {
            *p++ = a;
        }
        for (i = 0; i < 1; i++) {
            *p++ = b;
        }
    }
    for (n = 2; n >= 2; n--) {
        a = n | 0x400;
        b = (u8)-n | 0x400;
        for (i = 0; i < 2; i++) {
            *p++ = a;
        }
        for (i = 0; i < 2; i++) {
            *p++ = b;
        }
    }
    for (n = 1; n >= 1; n--) {
        a = n | 0x300;
        b = (u8)-n | 0x300;
        for (i = 0; i < 4; i++) {
            *p++ = a;
        }
        for (i = 0; i < 4; i++) {
            *p++ = b;
        }
    }
    for (n = 0; n >= 0; n--) {
        a = n | 0x100;
        for (i = 0; i < 16; i++) {
            *p++ = a;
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
    u32 *p = mpvvlt_run_level_8;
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
    mpvvlc_run_level_0c = (u32)mpvvlt_run_level_0c;
    mpvvlc_run_level_0b = (u32)mpvvlt_run_level_0b;
    mpvvlc_run_level_0a = (u32)mpvvlt_run_level_0a;
    mpvvlc_run_level_1 = (u32)mpvvlt_run_level_1;
    mpvvlc_run_level_2 = (u32)mpvvlt_run_level_2;
    mpvvlc_run_level_4 = (u32)mpvvlt_run_level_4;
    mpvvlc_run_level_8 = (u32)mpvvlt_run_level_8;
}

/* Install per-context run/level VLC tables (copied from the defaults). */
u32 *mpvvlc_SetVlcRunLevel(u32 *tbl) {
    mpvvlc_run_level_8 = (u32)(tbl - 0x80);
    UTY_MemcpyDword(tbl - 0x80, mpvvlt_run_level_8, 0x80);
    mpvvlc_run_level_4 = (u32)(tbl - 0x84);
    UTY_MemcpyDword(tbl - 0x84, mpvvlt_run_level_4, 4);
    mpvvlc_run_level_2 = (u32)(tbl - 0x8c);
    UTY_MemcpyDword(tbl - 0x8c, mpvvlt_run_level_2, 8);
    mpvvlc_run_level_1 = (u32)(tbl - 0x94);
    UTY_MemcpyDword(tbl - 0x94, mpvvlt_run_level_1, 8);
    mpvvlc_run_level_0a = (u32)(tbl - 0x9c);
    UTY_MemcpyDword(tbl - 0x9c, mpvvlt_run_level_0a, 8);
    mpvvlc_run_level_0b = (u32)(tbl - 0xa4);
    UTY_MemcpyDword(tbl - 0xa4, mpvvlt_run_level_0b, 8);
    mpvvlc_run_level_0c = (u32)(tbl - 0xac);
    UTY_MemcpyDword(tbl - 0xac, mpvvlt_run_level_0c, 8);
    return tbl - 0xac;
}
