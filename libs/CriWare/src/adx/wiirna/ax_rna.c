#include <harness_catalog.h>
#include "libs/CriWare/src/adx/wiirna/ax_rna.h"

const char lbl_eu_80519120[] = "\nAXRNA Ver.1.15 Build:Oct 28 2009 21:11:24\n";

// CRI build-banner pointer: AXRNA_Init touches it so the linker retains the version banner.
__attribute__((section(".rodata"), aligned(1))) const char * const volatile axrna_build = lbl_eu_80519120; // volatile-ok: CRI *_build banner pointer (see ahx_sjd.c)

__attribute__((section(".rodata"), aligned(1))) const char lbl_eu_80519150[0x550] = {
    0x45, 0x31, 0x30, 0x37, 0x30, 0x33, 0x30, 0x31, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x6D, 0x61, 0x78, 0x6E, 0x63, 0x68, 0x3C, 0x3D, 0x30, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x31, 0x30, 0x37, 0x30, 0x33, 0x30, 0x32, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x73, 0x6A, 0x3D, 0x6E, 0x75, 0x6C, 0x6C, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x31, 0x30, 0x37, 0x30, 0x33, 0x30, 0x33, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x73, 0x6A, 0x5B, 0x5D, 0x3D, 0x6E, 0x75, 0x6C, 0x6C, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x31, 0x30, 0x37, 0x30, 0x33, 0x30, 0x34, 0x3A, 0x4E, 0x6F, 0x74, 0x20, 0x65, 0x6E, 0x6F, 0x75, 0x67, 0x68, 0x20, 0x52, 0x4E, 0x41, 0x20, 0x68, 0x61, 0x6E, 0x64, 0x6C, 0x65, 0x2E, 0x0A, 0x00, 0x45, 0x31, 0x30, 0x37, 0x30, 0x33, 0x30, 0x36, 0x3A, 0x43, 0x61, 0x6E, 0x27, 0x74, 0x20, 0x63, 0x72, 0x65, 0x61, 0x74, 0x65, 0x20, 0x53, 0x4A, 0x2E, 0x0A, 0x00, 0x45, 0x31, 0x30, 0x37, 0x30, 0x33, 0x30, 0x37, 0x3A, 0x43, 0x61, 0x6E, 0x27, 0x74, 0x20, 0x61, 0x63, 0x71, 0x75, 0x69, 0x72, 0x65, 0x20, 0x76, 0x6F, 0x69, 0x63, 0x65, 0x28, 0x41, 0x58, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x32, 0x30, 0x37, 0x31, 0x37, 0x30, 0x31, 0x3A, 0x44, 0x4D, 0x41, 0x20, 0x74, 0x72, 0x61, 0x6E, 0x73, 0x66, 0x65, 0x72, 0x28, 0x64, 0x61, 0x74, 0x61, 0x29, 0x20, 0x74, 0x6F, 0x20, 0x41, 0x2D, 0x52, 0x41, 0x4D, 0x20, 0x64, 0x69, 0x64, 0x20, 0x6E, 0x6F, 0x74, 0x20, 0x66, 0x69, 0x6E, 0x69, 0x73, 0x68, 0x2E, 0x0A, 0x00, 0x45, 0x32, 0x30, 0x37, 0x31, 0x37, 0x30, 0x31, 0x3A, 0x44, 0x4D, 0x41, 0x20, 0x74, 0x72, 0x61, 0x6E, 0x73, 0x66, 0x65, 0x72, 0x28, 0x66, 0x6C, 0x61, 0x73, 0x68, 0x29, 0x20, 0x74, 0x6F, 0x20, 0x41, 0x2D, 0x52, 0x41, 0x4D, 0x20, 0x64, 0x69, 0x64, 0x20, 0x6E, 0x6F, 0x74, 0x20, 0x66, 0x69, 0x6E, 0x69, 0x73, 0x68, 0x2E, 0x0A, 0x00, 0x45, 0x31, 0x30, 0x37, 0x30, 0x33, 0x30, 0x38, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x73, 0x77, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x31, 0x30, 0x37, 0x30, 0x33, 0x30, 0x39, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x73, 0x77, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x31, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x77, 0x6F, 0x72, 0x6B, 0x3D, 0x4E, 0x55, 0x4C, 0x4C, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x32, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x73, 0x69, 0x7A, 0x65, 0x20, 0x6F, 0x72, 0x20, 0x6D, 0x61, 0x78, 0x5F, 0x75, 0x6E, 0x69, 0x74, 0x5F, 0x6C, 0x65, 0x6E, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x33, 0x3A, 0x41, 0x44, 0x58, 0x57, 0x49, 0x49, 0x5F, 0x49, 0x6E, 0x69, 0x74, 0x54, 0x53, 0x28, 0x29, 0x20, 0x77, 0x61, 0x73, 0x20, 0x6E, 0x6F, 0x74, 0x20, 0x63, 0x61, 0x6C, 0x6C, 0x65, 0x64, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x32, 0x35, 0x30, 0x31, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x36, 0x30, 0x3C, 0x3D, 0x75, 0x6E, 0x69, 0x74, 0x5F, 0x6C, 0x65, 0x6E, 0x3C, 0x3D, 0x31, 0x30, 0x30, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x34, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x77, 0x6F, 0x72, 0x6B, 0x3D, 0x4E, 0x55, 0x4C, 0x4C, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x35, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x73, 0x69, 0x7A, 0x65, 0x20, 0x6F, 0x72, 0x20, 0x6D, 0x61, 0x78, 0x5F, 0x75, 0x6E, 0x69, 0x74, 0x5F, 0x6C, 0x65, 0x6E, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x36, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x61, 0x64, 0x78, 0x74, 0x3D, 0x4E, 0x55, 0x4C, 0x4C, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x37, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x61, 0x64, 0x78, 0x74, 0x3D, 0x4E, 0x55, 0x4C, 0x4C, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x38, 0x3A, 0x41, 0x44, 0x58, 0x57, 0x49, 0x49, 0x5F, 0x49, 0x6E, 0x69, 0x74, 0x54, 0x53, 0x28, 0x29, 0x20, 0x77, 0x61, 0x73, 0x20, 0x6E, 0x6F, 0x74, 0x20, 0x63, 0x61, 0x6C, 0x6C, 0x65, 0x64, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x30, 0x39, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x61, 0x64, 0x78, 0x74, 0x3D, 0x4E, 0x55, 0x4C, 0x4C, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x30, 0x38, 0x31, 0x31, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x75, 0x6E, 0x69, 0x74, 0x5F, 0x6C, 0x65, 0x6E, 0x3C, 0x36, 0x30, 0x20, 0x6F, 0x72, 0x20, 0x75, 0x6E, 0x69, 0x74, 0x5F, 0x6C, 0x65, 0x6E, 0x3E, 0x31, 0x30, 0x30, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x32, 0x30, 0x30, 0x31, 0x3A, 0x41, 0x44, 0x58, 0x57, 0x49, 0x49, 0x5F, 0x41, 0x74, 0x74, 0x61, 0x63, 0x68, 0x54, 0x53, 0x28, 0x29, 0x20, 0x77, 0x61, 0x73, 0x20, 0x6E, 0x6F, 0x74, 0x20, 0x63, 0x61, 0x6C, 0x6C, 0x65, 0x64, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x32, 0x35, 0x30, 0x32, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x75, 0x6E, 0x69, 0x74, 0x5F, 0x6C, 0x65, 0x6E, 0x20, 0x3E, 0x20, 0x6D, 0x61, 0x78, 0x5F, 0x75, 0x6E, 0x69, 0x74, 0x5F, 0x6C, 0x65, 0x6E, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x31, 0x39, 0x30, 0x32, 0x3A, 0x41, 0x44, 0x58, 0x57, 0x49, 0x49, 0x5F, 0x49, 0x6E, 0x69, 0x74, 0x54, 0x53, 0x28, 0x29, 0x20, 0x77, 0x61, 0x73, 0x20, 0x6E, 0x6F, 0x74, 0x20, 0x63, 0x61, 0x6C, 0x6C, 0x65, 0x64, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x31, 0x39, 0x30, 0x33, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x61, 0x64, 0x78, 0x74, 0x3D, 0x4E, 0x55, 0x4C, 0x4C, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x32, 0x30, 0x30, 0x32, 0x3A, 0x41, 0x44, 0x58, 0x57, 0x49, 0x49, 0x5F, 0x41, 0x74, 0x74, 0x61, 0x63, 0x68, 0x54, 0x53, 0x28, 0x29, 0x20, 0x77, 0x61, 0x73, 0x20, 0x6E, 0x6F, 0x74, 0x20, 0x63, 0x61, 0x6C, 0x6C, 0x65, 0x64, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x31, 0x39, 0x30, 0x31, 0x3A, 0x54, 0x6F, 0x6F, 0x20, 0x6D, 0x61, 0x6E, 0x79, 0x20, 0x63, 0x68, 0x61, 0x6E, 0x6E, 0x65, 0x6C, 0x73, 0x28, 0x54, 0x69, 0x6D, 0x65, 0x20, 0x53, 0x74, 0x72, 0x65, 0x74, 0x63, 0x68, 0x20, 0x69, 0x73, 0x20, 0x6F, 0x6E, 0x6C, 0x79, 0x20, 0x6D, 0x6F, 0x6E, 0x6F, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x32, 0x31, 0x39, 0x30, 0x32, 0x3A, 0x54, 0x53, 0x20, 0x6F, 0x75, 0x74, 0x70, 0x75, 0x74, 0x20, 0x62, 0x75, 0x66, 0x66, 0x65, 0x72, 0x20, 0x69, 0x73, 0x20, 0x64, 0x69, 0x73, 0x63, 0x6F, 0x6E, 0x74, 0x69, 0x6E, 0x75, 0x6F, 0x75, 0x73, 0x2E, 0x0A, 0x00, 0x45, 0x36, 0x31, 0x31, 0x32, 0x37, 0x30, 0x31, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x73, 0x61, 0x6D, 0x70, 0x6C, 0x69, 0x6E, 0x67, 0x20, 0x66, 0x72, 0x65, 0x71, 0x75, 0x65, 0x6E, 0x63, 0x79, 0x28, 0x33, 0x32, 0x30, 0x32, 0x38, 0x48, 0x7A, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x34, 0x33, 0x30, 0x30, 0x31, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x77, 0x70, 0x61, 0x64, 0x6E, 0x6F, 0x3C, 0x30, 0x20, 0x6F, 0x72, 0x20, 0x77, 0x70, 0x61, 0x64, 0x6E, 0x6F, 0x3E, 0x33, 0x29, 0x2E, 0x0A, 0x00, 0x45, 0x38, 0x30, 0x34, 0x33, 0x30, 0x30, 0x32, 0x3A, 0x49, 0x6E, 0x76, 0x61, 0x6C, 0x69, 0x64, 0x20, 0x70, 0x61, 0x72, 0x61, 0x6D, 0x65, 0x74, 0x65, 0x72, 0x28, 0x77, 0x70, 0x61, 0x64, 0x6E, 0x6F, 0x3C, 0x30, 0x20, 0x6F, 0x72, 0x20, 0x77, 0x70, 0x61, 0x64, 0x6E, 0x6F, 0x3E, 0x33, 0x29, 0x2E, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

__attribute__((section(".rodata"), aligned(1))) const char lbl_eu_805196A0[0x2D] = {
    0x0A, 0x41, 0x44, 0x58, 0x57, 0x49, 0x49, 0x20, 0x56, 0x65, 0x72, 0x2E, 0x31, 0x2E, 0x30, 0x35, 0x20, 0x42, 0x75, 0x69, 0x6C, 0x64, 0x3A, 0x4F, 0x63, 0x74, 0x20, 0x32, 0x38, 0x20, 0x32, 0x30, 0x30, 0x39, 0x20, 0x32, 0x31, 0x3A, 0x31, 0x31, 0x3A, 0x32, 0x35, 0x0A, 0x00
};


__attribute__((aligned(8))) u32 axrna_src_type = 1; // name-guess: copied into AXRNA_OBJ::srcType at handle creation; value matches AX_SRC_TYPE_LINEAR

__attribute__((aligned(4))) u32 axrna_pan_table[0x1F] = { // name-guess: MIX pan lookup indexed by pan+0xf in AXRNA_SetOutPan/Create
    0x00000000, 0x00000004, 0x00000008, 0x0000000C, 0x00000010, 0x00000014, 0x00000018, 0x0000001C, 0x00000021, 0x00000025, 0x00000029, 0x0000002D, 0x00000031, 0x00000035, 0x00000039, 0x00000040, 0x00000044, 0x00000048, 0x0000004C, 0x00000051, 0x00000055, 0x00000059, 0x0000005D, 0x00000062, 0x00000066, 0x0000006A, 0x0000006E, 0x00000073, 0x00000077, 0x0000007B, 0x0000007F
};



// Decompiled CriWare ax_rna TU - high-level C reconstruction
// Matches retail assembly at 0x8039C384..0x8039DD7C



typedef struct {
    u16 loopFlag;
    u16 format;
    u16 loopAddressHi;
    u16 loopAddressLo;
    u16 endAddressHi;
    u16 endAddressLo;
    u16 currentAddressHi;
    u16 currentAddressLo;
} AXPBADDR;

typedef struct {
    u16 ratioHi;
    u16 ratioLo;
    u16 currentAddressFrac;
    u16 last_samples[4];
} AXPBSRC;

// External globals

/* One handle per open RNA decoder: the module work table is 16 of them.  The
 * per-channel state lives in parallel arrays indexed by the channel number,
 * which is why every server walk uses one pointer per array (stride 4 for the
 * object/voice/flag slots, 8 for the chunk pairs). */
struct AXRNA_OBJ {
    u8 enable;           /* 0x000 1 = handle in use */
    u8 sw;               /* 0x001 bit0 transfer running, bit1 playback running */
    s8 numChan;          /* 0x002 decoded channel count (1 = mono, 2 = stereo) */
    s8 chanNum;          /* 0x003 channel count the switches and room queries use */
    s32 playPos;         /* 0x004 playback position in samples, -1 = resync */
    void* voice[2];      /* 0x008 AX voice handle per channel */
    u8* buf[2];          /* 0x010 ring buffer base per channel */
    u32 bufSmpl;         /* 0x018 ring capacity in samples */
    s32 sfreq;           /* 0x01c sampling frequency */
    u8 _pad0x20[8];      /* 0x020 */
    SJ sjIn[2];       /* 0x028 memory journals handed in by the caller */
    SJ sjPlay[2];     /* 0x030 playback journals created here */
    SJCK chunkB[2];  /* 0x038 transfer source chunks */
    SJCK chunkA[2];  /* 0x048 transfer staging chunks */
    s32 transBusy[2];    /* 0x058 1 = transfer of this channel in progress */
    s32 halfFeedPos;     /* 0x060 last fed block size in samples */
    s32 feedTotal;       /* 0x064 samples fed so far */
    s32 flashBusy[2];    /* 0x068 1 = flash fill of this channel in progress */
    s32 flashPos;        /* 0x070 last filled block size in samples */
    s32 flashTotal;      /* 0x074 samples filled so far */
    u32 bitPerSmpl;      /* 0x078 bits per sample */
    s32 vol;             /* 0x07c output volume in 0.1 dB */
    s32 pan[2];          /* 0x080 pan per channel (-15..15) */
    s32 mixPanR;         /* 0x088 MIXInitChannel panR */
    s32 mixAuxA;         /* 0x08c MIXInitChannel auxA level */
    s32 mixAuxB;         /* 0x090 MIXInitChannel auxB level */
    s32 mixPan;          /* 0x094 MIXInitChannel pan */
    s32 mixFader;        /* 0x098 MIXInitChannel fader */
    u16 field_0x9c;      /* 0x09c */
    u16 field_0x9e;      /* 0x09e */
    u32 srcType;         /* 0x0a0 AX voice source type */
    s32 feedPos;         /* 0x0a4 samples the voice has already played */
    u32 feedCount;       /* 0x0a8 samples the server transferred */
    u8 _pad0xac[8];      /* 0x0ac */
    s32 streamMode;      /* 0x0b4 1 = Time Stretch feed (criware_80399F4C) */
    u8 _pad0xb8[4];      /* 0x0b8 */
    s32 tsSrcLen;        /* 0x0bc Time Stretch input length in samples */
    s32 tsRatio;         /* 0x0c0 Time Stretch output/input ratio in percent */
    s32 tsSkipCnt;       /* 0x0c4 consecutive skipped feeds */
    SJ sjTs[2];       /* 0x0c8 Time Stretch output journals */
    s32 fader[4];        /* 0x0d0 remote faders (AXRNA_SetMain) */
    u8 rmtSw;            /* 0x0e0 remote-control flags */
    u8 _pad0xe1[3];      /* 0x0e1 */
};                       /* 0x0e4 */

extern u32 axrna_refcount;
extern u32 axrna_work_flags;
extern AXRNA_OBJ axrna_obj_pool[0x10];
extern u32 axrna_sfreq;
extern u32 axrna_chunk_pool;

// External functions
extern void RNAERR_CallErrFunc(const char* msg);
extern void RNAERR_EntryErrFunc();
extern void GCRNA_LockCs(void);
extern void GCRNA_UnlockCs(void);
extern void MIXReleaseChannel(void* vpb);
extern void MIXSetInput(void* vpb, s32 input);
extern void MIXSetPan(void* vpb, s32 pan);
extern void MIXSetFader(void* vpb, s32 fader);
extern void MIXRmtSetFader(void* chanInfo, s32 selector, s32 value);
extern void MIXRmtSetVolumes(void* chanInfo, u32 mask, s32 v0, s32 v1, s32 v2, s32 v3,
                             s32 v4, s32 v5, s32 v6, s32 v7);
extern void MIXInitChannel(void* vpb, u32 flags, s32 input, s32 auxA, s32 auxB, s32 pan,
                           s32 panL, s32 panR, s32 fader);
extern void* AXAcquireVoice(u32 prio, void* callback, u32 userContext);
extern void AXFreeVoice(void* vpb);
extern void AXSetVoiceAddr(void* vpb, AXPBADDR* addr);
extern void AXSetVoiceState(void* vpb, u16 state);
extern void AXSetVoiceSrcType(void* vpb, u32 type);
extern void AXSetVoiceSrc(void* vpb, AXPBSRC* src);
extern void AXSetVoiceRmtOn(void* vpb, u16 on);
extern void DCFlushRange(void* addr, u32 nbytes);
extern void criware_8039B4E0(s16* src, s32 src_len, s16* dst, s32 dst_len);

void AXRNA_EntryErrFunc(void (*func)(void* obj, const char* msg), void* obj) { RNAERR_EntryErrFunc(func, obj); }

void axrna_voice_drop(void* voice);
void AXRNA_SetMain(void* self, u32 index, s32 val);
void criware_8039A8E0(AXRNA_OBJ* self, u32 flags);
void axrna_update_play(AXRNA_OBJ* self);
void axrna_start_trans(AXRNA_OBJ* self);
void axrna_start_flash(AXRNA_OBJ* self);
void criware_80399F4C(AXRNA_OBJ* _this);

void AXRNA_Init(void) {
    axrna_build;
    if (axrna_refcount == 0) {
        memset(axrna_obj_pool, 0, 0xE40);
    }
    axrna_refcount++;
}

void AXRNA_Finish(void) {
    s32 i;
    if (--axrna_refcount == 0) {
        for (i = 0; i < 0x10; i++) {
            if ((s32)axrna_obj_pool[i].enable == 1) {
                AXRNA_Destroy(&axrna_obj_pool[i]);
            }
        }
        memset(axrna_obj_pool, 0, 0xE40);
    }
}

void axrna_voice_drop(void* voice) {
    u32* row;
    u32* w;
    s32 i, j;
    row = (u32*)axrna_obj_pool;
    for (i = 0; i < 0x10; i++) {
        w = row;
        for (j = 0; j < 2; j++) {
            if (voice == (void*)w[2]) {
                MIXReleaseChannel(axrna_obj_pool[i].voice[j]);
                axrna_obj_pool[i].voice[j] = NULL;
                return;
            }
            w++;
        }
        row += 0xE4 / 4;
    }
}

AXRNA_OBJ* AXRNA_Create(SJ* obj_arr, s32 maxnch, u8* buf) {
    AXRNA_OBJ* slot;
    SJ sj;
    void* vpb;
    u32 j;
    u32 n;
    u8* bufp;
    u8* ch;
    u32 i;

    if (maxnch <= 0) {
        RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0));
        return NULL;
    }
    if (obj_arr == NULL) {
        RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x28));
        return NULL;
    }
    {
        void** walk = (void**)obj_arr;
        u32 k;
        for (k = 0; k < (u32)maxnch; k++) {
            if (*walk == 0) {
                RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x4e));
                return NULL;
            }
            walk++;
        }
    }

    {
        AXRNA_OBJ* q = axrna_obj_pool;
        u32 cnt = 0;
        for (n = 0; n < 2; n++) {
            for (j = 0; j < 8; j++) {
                if ((s8)q->enable != 0) {
                    q++;
                    cnt++;
                } else {
                    goto found_slot;
                }
            }
        }
    found_slot:
        if (cnt == 0x10) {
            RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x76));
            return NULL;
        }
        slot = &axrna_obj_pool[cnt];
    }
    slot->chanNum = (u8)maxnch;
    slot->numChan = (u8)maxnch;

    {
        /* the caller's journals are copied into the handle word by word: the
         * destination walks the handle from its base (+0x28) like retail */
        u32* d = (u32*)slot;
        void** s = (void**)obj_arr;
        u32 k;
        for (k = 0; k < (u32)slot->numChan;) {
            u32 v = (u32)*s;
            k++;
            d[0xa] = v;
            s++;
            d++;
        }
    }

    slot->vol = 0;
    slot->mixPanR = 0x7f;
    slot->mixAuxA = -0x3c0;
    slot->mixAuxB = -0x3c0;
    slot->mixPan = -0x3c0;
    slot->mixFader = 0;

    bufp = buf;
    ch = (u8*)slot;
    for (i = 0; i < slot->numChan; i++) {
        *(u32*)(ch + 0x10) = (u32)bufp;
        slot->bufSmpl = 0x1000;
        sj = SJRBF_Create(*(u8**)(ch + 0x10), 0x2000, 0);
        *(u32*)(ch + 0x30) = (u32)sj;
        if (sj == NULL) {
            RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x97));
            AXRNA_Destroy(slot);
            return NULL;
        }
        vpb = AXAcquireVoice(0x1f, (void*)axrna_voice_drop, 0);
        *(u32*)(ch + 8) = (u32)vpb;
        if (vpb == NULL) {
            RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0xb2));
            AXRNA_Destroy(slot);
            return NULL;
        }
        GCRNA_LockCs();
        {
            void* v = *(void**)(ch + 8);
            if (v != 0) {
                MIXInitChannel(v, 3,
                               slot->vol, slot->mixAuxA, slot->mixAuxB, slot->mixPan,
                               0x40, slot->mixPanR, slot->mixFader);
            }
        }
        GCRNA_UnlockCs();
        bufp += 0x2000;
        ch += 4;
    }

    {
        u32 tbl;
        tbl = axrna_work_flags;
        if (slot != NULL) {
            slot->field_0x9c = (u16)tbl;
        }
        tbl = axrna_src_type;
        if (slot != NULL) {
            slot->srcType = tbl;
            slot->field_0x9e = 1;
        }
    }
    slot->field_0x9e = 0;
    AXRNA_SetSfreq(slot, 0xBB80);
    if (slot != NULL) {
        slot->bitPerSmpl = 0x10;
    }
    if (slot->numChan == 2) {
        if (slot != NULL) {
            if (slot->numChan > 0) {
                if (slot->pan[0] != -0xf) {
                    slot->pan[0] = -0xf;
                    GCRNA_LockCs();
                    if (slot->voice[0] != 0) {
MIXSetPan(slot->voice[0], (s32)axrna_pan_table[0]);
                    }
                    GCRNA_UnlockCs();
                }
            }
        }
        if (slot != NULL) {
            if (slot->numChan > 1) {
                if (slot->pan[1] != 0xf) {
                    slot->pan[1] = 0xf;
                    GCRNA_LockCs();
                    if (slot->voice[1] != 0) {
MIXSetPan(slot->voice[1], (s32)axrna_pan_table[0x1e]);
                    }
                    GCRNA_UnlockCs();
                }
            }
        }
    } else {
        if (slot != NULL) {
            if (slot->numChan > 0) {
                if (slot->pan[0] != 0) {
                    slot->pan[0] = 0;
                    GCRNA_LockCs();
                    if (slot->voice[0] != 0) {
MIXSetPan(slot->voice[0], (s32)axrna_pan_table[0xf]);
                    }
                    GCRNA_UnlockCs();
                }
            }
        }
    }
    slot->streamMode = 0;
    {
        s32 k;
        for (k = 0; k < 4; k++) {
            AXRNA_SetMain(slot, k, 0);
        }
    }
    criware_8039A8E0(slot, 0x10);
    slot->sw = 0;
    slot->enable = 1;
    return slot;
}

void AXRNA_Destroy(AXRNA_OBJ* self) {
    s32 i;
    if (self == NULL)
        return;
    AXRNA_SetPlaySw(self, 0);
    AXRNA_SetTransSw(self, 0);
    for (i = 0; i < self->numChan; i++) {
        SJ sj = self->sjPlay[i];
        if (sj != NULL) {
            sj->vtbl->Destroy(sj);
        }
        GCRNA_LockCs();
        {
            void* v = self->voice[i];
            if (v != NULL) {
                MIXReleaseChannel(v);
                AXFreeVoice(self->voice[i]);
            }
        }
        GCRNA_UnlockCs();
    }
    memset(self, 0, 0xE4);
}

void AXRNA_SetTransSw(AXRNA_OBJ* self, s32 sw) {
    /* Declaration order drives MWCC callee-saved assignment (retail:
     * ch=r29, p38=r28, p48=r27, loop counter=r26). */
    u8* ch;
    SJCK* p38;
    SJCK* p48;
    s32 cur;
    s32 i, j, k;
    if (self == NULL)
        return;
    if (self == NULL) {
        cur = -1;
    } else {
        cur = (s32)(self->sw & 1);
    }
    if (sw == cur)
        return;
    if (sw == 1) {
        GCRNA_LockCs();
        ch = (u8*)self;
        p38 = &self->chunkB[0];
        p48 = &self->chunkA[0];
        for (i = 0; i < (s8)self->chanNum; i++) {
            SJ sj = *(SJ*)(ch + 0x30);
            sj->vtbl->Reset(sj);
            memset(p38, 0, sizeof(*p38));
            memset(p48, 0, sizeof(*p48));
            if (self->streamMode == 1) {
                SJ sj2 = *(SJ*)(ch + 0xc8);
                sj2->vtbl->Reset(sj2);
            }
            *(s32*)(ch + 0x58) = 0;
            ch += 4;
            p38++;
            p48++;
        }
        self->halfFeedPos = 0;
        self->feedTotal = 0;
        self->flashPos = 0;
        self->flashTotal = 0;
        self->playPos = -1;
        self->feedPos = 0;
        self->tsSkipCnt = 0;
        self->sw |= 1;
        GCRNA_UnlockCs();
    } else if (sw == 0) {
        for (i = 0; i < (s32)(s8)self->chanNum; i++) {
            s32 cnt = 0;
            for (j = 0; j < 0x14; j++) {
                for (k = 0; k < 0xa; k++) {
                    if (*(volatile s32*)((u8*)self + i * 4 + 0x58) == 0)
                        goto wait1;
                    cnt++;
                }
            }
        wait1:
            if (cnt == 0xc8) {
                RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0xd5));
                return;
            }
            cnt = 0;
            for (j = 0; j < 0x14; j++) {
                for (k = 0; k < 0xa; k++) {
                    if (*(volatile s32*)((u8*)self + i * 4 + 0x68) == 0)
                        goto wait2;
                    cnt++;
                }
            }
        wait2:
            if (cnt == 0xc8) {
                RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x10b));
                return;
            }
        }
        /* NB: bug-for-bug, retail masks with 2 (clears every other flag bit) */
        self->sw &= 2;
    } else {
        RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x142));
    }
}

void AXRNA_SetPlaySw(AXRNA_OBJ* self, s32 sw) {
    /* Walking per-channel pointer (stride 4): voices at +8, buffer bases
     * at +0x10. Stop flag byte: bit1 = playing, bit0 = transferring.
     * NB: flag/fmt hold the hoisted AXPBADDR header words across the
     * AX calls (retail r30/r31); declaration order drives MWCC
     * callee-saved assignment. */
    u16 flag;
    u16 fmt;
    s32 cur;
    s32 i;
    u8* p;
    if (self == NULL)
        return;
    if (self == NULL) {
        cur = -1;
    } else {
        cur = (self->sw >> 1) & 1;
    }
    if (sw == cur)
        return;
    GCRNA_LockCs();
    if (sw == 1) {
        if (self->feedPos == 0 || self->feedPos > 0x800) {
            sw = 0;
        } else {
            sw = 0x800;
        }
        p = (u8*)self;
        i = 0;
        flag = 1;
        fmt = 0xa;
        for (; i < (s8)((u8*)self)[3]; i++) {
            if (*(void**)(p + 8) != NULL) {
                AXPBADDR addr;
                /* AX addresses split hi/lo around the 0x80000000 base */
                u32 mem = *(u32*)(p + 0x10);
                u32 loop = self->bufSmpl;
                u32 base = mem + 0x80000000u;
                u32 t = loop * 2;
                u32 endm = base + t - 2;
                u32 curad = base + sw;
                addr.loopFlag = flag;
                addr.format = fmt;
                addr.loopAddressHi = (u16)(base >> 17);
                addr.loopAddressLo = (u16)(base >> 15);
                addr.endAddressHi = (u16)(endm >> 17);
                addr.endAddressLo = (u16)(endm >> 15);
                addr.currentAddressHi = (u16)(curad >> 17);
                addr.currentAddressLo = (u16)(curad >> 15);
                AXSetVoiceAddr(*(void**)(p + 8), &addr);
                AXSetVoiceState(*(void**)(p + 8), flag);
            }
            p += 4;
        }
        self->sw |= 2;
    } else if (sw == 0) {
        p = (u8*)self;
        for (i = 0; i < (s8)((u8*)self)[3]; i++) {
            if (*(void**)(p + 8) != NULL)
                AXSetVoiceState(*(void**)(p + 8), 0);
            p += 4;
        }
        /* NB: bug-for-bug, retail masks with 1 (clears every other flag bit) */
        self->sw &= 1;
    } else {
        RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x163));
    }
    GCRNA_UnlockCs();
}

s32 AXRNA_GetNumData(AXRNA_OBJ* self) {
    SJ sj;

    if (self == NULL)
        return -1;
    sj = self->sjPlay[self->chanNum - 1];
    return 0x1000 - ((u32)sj->vtbl->GetNumData(sj, SJ_FREE) >> 1) - self->flashTotal;
}

s32 AXRNA_GetNumRoom(AXRNA_OBJ* rna) {
    SJ obj;
    if (rna == NULL) {
        return -1;
    }
    obj = rna->sjPlay[rna->chanNum - 1];
    return (unsigned int)obj->vtbl->GetNumData(obj, 0) >> 1;
}

void axrna_update_play(AXRNA_OBJ* self) {
    s32 i;
    s32 delta;
    s32 a4;
    void* voice;
    s32 cur;

    cur = self->playPos;
    voice = self->voice[self->chanNum - 1];
    if (voice == NULL)
        return;
    /* retail: (mem + 0x80000000) >> 1 -- addis/srwi pair */
    a4 = (s32)(*(u32*)((u8*)voice + 0xa2)
               - (((u32)self->buf[self->chanNum - 1] + 0x80000000u) >> 1));
    self->feedPos = a4;
    if (a4 < 0 || a4 > (s32)self->bufSmpl) {
        for (;;) {
        }
    }
    if (cur == -1) {
        if (a4 == 0) {
            delta = 0;
        } else {
            cur = 0;
            self->playPos = 0;
        }
    }
    if (cur != -1) {
        /* wrap-around delta: 0x1000 - (cur - a4), or plain a4 - cur when ahead */
        delta = 0x1000 - (cur - a4);
        if (a4 > cur) {
            delta = a4 - cur;
        }
    }
    delta = (delta / 0x800) * 0x800;
    if (delta > 0) {
        SJCK out;
        s32 bytes = delta * 2;
        for (i = 0; i < self->chanNum; i++) {
            /* NB: keep the un-hoisted object load; hoisting it here shifts
             * register allocation on this function (baseline diff profile). */
            self->sjPlay[i]->vtbl->GetChunk(self->sjPlay[i], 1, bytes, &out);
            self->sjPlay[i]->vtbl->PutChunk(self->sjPlay[i], 0, &out);
        }
        {
            s32 v = self->playPos + delta;
            self->playPos = v;
            if (v >= 0x1000) {
                self->playPos = v - 0x1000;
            }
        }
    }
    self->feedCount += delta;
}

void axrna_start_trans(AXRNA_OBJ* self) {
    /* Walkers per retail: the per-channel slots are parallel arrays, so the
     * staging chunks (stride 8) and the channel slots (stride 4) advance
     * separately. */
    s32 i;
    SJ sj;
    SJ obj;
    SJCK chunkB;
    SJCK chunkD;
    SJCK chunkA;
    SJCK chunkC;
    s32 size;

    for (i = 0; i < self->chanNum; i++) {
        if (self->voice[i] == 0)
            goto next;
        if (self->transBusy[i] != 0)
            goto next;
        sj = self->sjPlay[i];
        sj->vtbl->GetChunk(sj, 0, 0x2000, &chunkA);
        obj = self->sjIn[i];
        obj->vtbl->GetChunk(obj, 1, chunkA.len, &chunkB);
        /* signed truncating divide-by-32 round-down (srawi/addze in retail) */
        size = ((chunkB.len < chunkA.len) ? chunkB.len : chunkA.len) / 0x20
               * 0x20;
        SJ_SplitChunk(&chunkA, size, &chunkA, &chunkC);
        sj = self->sjPlay[i];
        sj->vtbl->UngetChunk(sj, 0, &chunkC);
        SJ_SplitChunk(&chunkB, size, &chunkB, &chunkD);
        obj = self->sjIn[i];
        obj->vtbl->UngetChunk(obj, 1, &chunkD);
        if (size == 0)
            return;
        self->chunkB[i] = chunkB;
        self->chunkA[i] = chunkA;
        /* logical shift right here (srwi in retail), unlike start_flash */
        self->halfFeedPos = (u32)size >> 1;
        DCFlushRange(self->chunkB[i].data, (u32)self->chunkB[i].len);
        self->transBusy[i] = 1;
        memcpy(chunkA.data, chunkB.data, size);
        DCFlushRange(chunkA.data, size);
        if (self->transBusy[i] == 1) {
            obj = self->sjIn[i];
            obj->vtbl->PutChunk(obj, 0, &self->chunkB[i]);
            obj = self->sjPlay[i];
            obj->vtbl->PutChunk(obj, 1, &self->chunkA[i]);
            self->transBusy[i] = 0;
            if (i == self->chanNum - 1) {
                self->feedTotal += self->halfFeedPos;
            }
        }
    next:
        ;
    }
}

/* Time Stretch feed: resamples input-ring data into the output rings, then
 * mirrors one chunk per channel from the output rings back into the
 * playback rings. NB (bug-for-bug): the availability probe reads sjIn[0] but
 * every actual chunk op walks the per-channel pointer chp, and the skip
 * counter only resets on a successful feed. */
void criware_80399F4C(AXRNA_OBJ* _this) {
    AXRNA_OBJ* chp;
    s32 dstx2;
    s32 srcx2;
    s32 i;
    s32 src_len;
    s32 dst_len;
    s32 m;
    s32 c4;
    SJCK chunk2;
    SJCK out;
    SJCK split1;
    SJCK chunk1;
    SJCK split2;

    src_len = _this->tsSrcLen;
    dst_len = (src_len * _this->tsRatio / 100) & ~3;
    if (_this->chanNum > 1) {
        RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x450));
        return;
    }

    chp = _this;
    dstx2 = dst_len * 2;
    srcx2 = src_len * 2;
    for (i = 0; i < _this->chanNum; i++) {
        /* NB: every SJ access reloads the object pointer from the slot,
         * matching retail (no caching across the opaque vtable calls). */
        if ((u32)chp->sjTs[0]->vtbl->GetNumData(chp->sjTs[0], 0)
            < (u32)dstx2) {
            goto tail;
        }
        if ((u32)_this->sjIn[0]->vtbl->GetNumData(_this->sjIn[0], 1)
            < (u32)srcx2) {
            c4 = _this->tsSkipCnt;
            if (c4 <= 2) {
                goto skip_inc;
            }
        }
        /* resample src_len input samples into a dst_len-sample chunk */
        chp->sjTs[0]->vtbl->GetChunk(chp->sjTs[0], 0, dstx2, &chunk1);
        if ((u32)chunk1.len < (u32)dstx2) {
            RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x488));
            /* retail recomputes this slot from the base (+i*4), not chp */
            _this->sjTs[i]->vtbl->UngetChunk(_this->sjTs[i], 0, &chunk1);
            return;
        }
        chp->sjIn[0]->vtbl->GetChunk(chp->sjIn[0], 1, srcx2, &chunk2);
        memcpy(axrna_chunk_pool, chunk2.data, chunk2.len);
        chp->sjIn[0]->vtbl->PutChunk(chp->sjIn[0], 0, &chunk2);
        m = (u32)chunk2.len >> 1;
        if (m < src_len) {
            /* ring wrapped: pull the remainder, zero-fill any shortfall */
            chp->sjIn[0]->vtbl->GetChunk(chp->sjIn[0], 1, (src_len - m) * 2,
                                          &chunk2);
            memcpy((char*)axrna_chunk_pool + m * 2, chunk2.data, chunk2.len);
            chp->sjIn[0]->vtbl->PutChunk(chp->sjIn[0], 0, &chunk2);
            m += (u32)chunk2.len >> 1;
            if (m < src_len) {
                memset((char*)axrna_chunk_pool + m * 2, 0, (src_len - m) * 2);
            }
        }
        criware_8039B4E0((s16*)axrna_chunk_pool, src_len, (s16*)chunk1.data,
                         dst_len);
        chp->sjTs[0]->vtbl->PutChunk(chp->sjTs[0], 1, &chunk1);
        _this->tsSkipCnt = 0;
        goto tail;
    skip_inc:
        _this->tsSkipCnt = c4 + 1;
    tail:
        /* mirror one aligned chunk from the output ring to the playback ring */
        chp->sjPlay[0]->vtbl->GetChunk(chp->sjPlay[0], 0, 0x2000, &out);
        chp->sjTs[0]->vtbl->GetChunk(chp->sjTs[0], 1, out.len, &chunk1);
        /* signed round-to-multiple-of-32 of the smaller chunk size */
        {
            s32 n = out.len;
            if (chunk1.len < n) {
                n = chunk1.len;
            }
            m = n / 0x20 * 0x20;
        }
        SJ_SplitChunk(&out, m, &out, &split1);
        chp->sjPlay[0]->vtbl->UngetChunk(chp->sjPlay[0], 0, &split1);
        SJ_SplitChunk(&chunk1, m, &chunk1, &split2);
        chp->sjTs[0]->vtbl->UngetChunk(chp->sjTs[0], 1, &split2);
        memcpy(out.data, chunk1.data, m);
        DCFlushRange(out.data, m);
        chp->sjTs[0]->vtbl->PutChunk(chp->sjTs[0], 0, &chunk1);
        chp->sjPlay[0]->vtbl->PutChunk(chp->sjPlay[0], 1, &out);
        _this->halfFeedPos = (u32)m >> 1;
        if (i == _this->chanNum - 1) {
            _this->feedTotal += (u32)m >> 1;
        }
        if (_this->feedTotal > 0xBB80) {
            axrna_sfreq++;
        }
        chp = (AXRNA_OBJ*)((char*)chp + 4);
    }
}

void axrna_start_flash(AXRNA_OBJ* self) {
    s32 i;
    s32 size;
    SJCK out;
    SJCK split;

    for (i = 0; i < self->chanNum; i++) {
        if (self->flashBusy[i] != 0)
            goto next;
        {
            SJ sj = self->sjPlay[i];
            sj->vtbl->GetChunk(sj, 0, 0x2000, &out);
        }
        /* signed round-to-zero divide by 32 (srawi/addze in retail) */
        size = (out.len / 0x20) * 0x20;
        SJ_SplitChunk(&out, size, &out, &split);
        {
            SJ sj = self->sjPlay[i];
            sj->vtbl->UngetChunk(sj, 0, &split);
        }
        if (size == 0)
            return;
        self->chunkA[i] = out;
        self->flashPos = (s32)((u32)size >> 1);
        self->flashBusy[i] = 1;
        memset(out.data, 0, size);
        DCFlushRange(out.data, size);
        if (self->flashBusy[i] == 1) {
            SJ obj;
            obj = self->sjPlay[i];
            obj->vtbl->PutChunk(obj, 1, &self->chunkA[i]);
            self->flashBusy[i] = 0;
            if (i == self->chanNum - 1) {
                self->flashTotal += self->flashPos;
            }
        }
    next:
        ;
    }
}

void AXRNA_ExecServer(void) {
    u32 i;
    AXRNA_OBJ* rna;
    s32 st;

    GCRNA_LockCs();
    for (i = 0; i < 0x10; i++) {
        rna = &axrna_obj_pool[i];
        if ((s32)rna->enable != 1)
            continue;
        if (rna == NULL)
            continue;
        if (rna == NULL) {
            st = -1;
        } else {
            st = ((rna->sw >> 1) & 1);
        }
        if (st == 1)
            axrna_update_play(rna);
        if (rna == NULL) {
            st = -1;
        } else {
            st = (rna->sw & 1);
        }
        if (st == 1) {
            if (rna->streamMode == 1)
                criware_80399F4C(rna);
            else
                axrna_start_trans(rna);
        } else {
            if (rna == NULL) {
                st = -1;
            } else {
                st = ((rna->sw >> 1) & 1);
            }
            if (st == 1 && rna->flashTotal < (s32)rna->bufSmpl)
                axrna_start_flash(rna);
        }
    }
    GCRNA_UnlockCs();
}

void AXRNA_SetNumChan(AXRNA_OBJ* self, s32 numChan) {
    if (self != NULL) {
        self->chanNum = numChan;
    }
}

void AXRNA_SetSfreq(AXRNA_OBJ* self, s32 sfreq) {
    u8* p;
    s32 hi;
    u16 lo;
    s32 i;
    AXPBSRC src;
    if (self == NULL)
        return;
    if (sfreq == 0x7d1c) {
        RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x4b5));
    }
    self->sfreq = sfreq;
    /* AX SRC ratio: integer part = rate/32000 (magic 0x10624dd3, shift 11);
     * fraction part computed as (rate<<8)/125 (same magic, shift 3). */
    hi = sfreq / 32000;
    lo = (sfreq << 8) / 125;
    p = (u8*)self;
    /* NB: reuse sfreq as the channel-loop counter so MWCC recycles its
     * register (retail: li r26, 0 over the dead parameter). */
    for (i = 0; i < self->numChan; i++) {
        GCRNA_LockCs();
        {
            void* e = *(void**)(p + 8);
            if (e != NULL) {
                src.ratioHi = (u16)hi;
                src.ratioLo = lo;
                src.currentAddressFrac = 0;
                src.last_samples[0] = 0;
                src.last_samples[1] = 0;
                src.last_samples[2] = 0;
                src.last_samples[3] = 0;
                AXSetVoiceSrcType(e, self->srcType);
                /* reload: AXSetVoiceSrcType may have changed the slot */
                AXSetVoiceSrc(*(void**)(p + 8), &src);
            }
        }
        GCRNA_UnlockCs();
        p += 4;
    }
}

void AXRNA_SetOutVol(AXRNA_OBJ* self, s32 vol) {
    s32 t;
    s32 v;
    s32 i;
    if (self == NULL)
        return;
    t = vol & (vol >> 31);
    v = -960;
    if (t > -960)
        v = t;
    if (v == self->vol)
        return;
    self->vol = v;
    for (i = 0; i < self->numChan; i++) {
        GCRNA_LockCs();
        if (self->voice[i] != NULL)
            MIXSetInput(self->voice[i], v);
        GCRNA_UnlockCs();
    }
}

void AXRNA_SetOutPan(AXRNA_OBJ* self, s32 index, s32 pan) {
    s32 p;
    s32 v;
    if (self == NULL)
        return;
    if (index >= self->numChan)
        return;
    /* clamp pan into [-15, 15] */
    p = (pan < 0xf) ? pan : 0xf;
    v = (p > -0xf) ? p : -0xf;
    if (self->pan[index] == v)
        return;
    self->pan[index] = v;
    GCRNA_LockCs();
    {
        void* e = self->voice[index];
        if (e != NULL) {
            MIXSetPan(e, (s32)axrna_pan_table[v + 0xf]);
        }
    }
    GCRNA_UnlockCs();
}

void AXRNA_SetBitPerSmpl(AXRNA_OBJ* self, s32 val) {
    if (self != NULL) {
        self->bitPerSmpl = val;
    }
}

s32 AXRNA_SetStmHdInfo(AXRNA_OBJ* self, u8* info) { return 0; }

s32 AXRNA_DiscardData(AXRNA_OBJ* self, s32 nsmpl) { return 0; }

void AXRNA_SetMain(void* self, u32 index, s32 val) {
    s32* p;
    s32 t;
    s32 v;
    u8* q;
    s32 i;
    if (self == NULL)
        return;
    if (index > 3) {
        RNAERR_CallErrFunc((const char*)(lbl_eu_80519150 + 0x4e4));
        return;
    }
    t = val & (val >> 31);
    v = -960;
    if (t > -960)
        v = t;
    p = (s32*)((u8*)self + index * 4);
    if (v == p[0xd0 / 4])
        return;
    p[0xd0 / 4] = v;
    {
        q = (u8*)self;
        for (i = 0; i < (s8)((u8*)self)[2]; i++) {
            GCRNA_LockCs();
            {
                void* e = *(void**)(q + 8);
                if (e != NULL)
                    MIXRmtSetFader(e, index, p[0xd0 / 4]);
            }
            GCRNA_UnlockCs();
            q += 4;
        }
    }
}

/* Per-channel remote (controller) volume update. NOTE (bug-for-bug):
 * retail gates the 0xd4 tap with flag bit 2 and the 0xd8 tap with bit 1
 * (crossed versus the natural bit order). */
void criware_8039A8E0(AXRNA_OBJ* self, u32 flags) {
    s32 vol;
    u32 b4;
    u32 b0;
    u32 b1;
    u32 b2;
    u32 b3;
    u32 msk;
    s32 i;
    s32 fader0;
    s32 fader1;
    s32 fader2;
    s32 fader3;

    fader0 = -0x3c0;
    fader1 = -0x3c0;
    fader2 = -0x3c0;
    fader3 = -0x3c0;
    if (self == NULL)
        return;
    self->rmtSw = (u8)(flags & 0x1f);
    i = 0;
    b4 = flags & 0x10;
    b0 = flags & 1;
    b1 = flags & 2;
    b2 = flags & 4;
    b3 = flags & 8;
    msk = flags & 0xf;
    vol = -0x3c0;
    while (i < self->numChan) {
        GCRNA_LockCs();
        if (self->voice[i] != NULL) {
            if (b4) {
                MIXSetFader(self->voice[i], self->mixFader);
            } else {
                MIXSetFader(self->voice[i], -0x3c0);
            }
            if (b0)
                fader0 = self->fader[0];
            if (b1)
                fader1 = self->fader[1];
            if (b2)
                fader2 = self->fader[2];
            if (b3)
                fader3 = self->fader[3];
            if (msk) {
                MIXRmtSetVolumes(self->voice[i], 0, fader0,
                                 fader1, fader2, fader3, vol, vol, vol, vol);
                AXSetVoiceRmtOn(self->voice[i], 1);
            } else {
                AXSetVoiceRmtOn(self->voice[i], 0);
            }
        }
        GCRNA_UnlockCs();
        i++;
    }
}

/* .bss: definitions after the code, reverse retail order for MWCC emission. */
u32 axrna_chunk_pool;
u32 axrna_sfreq;
AXRNA_OBJ axrna_obj_pool[0x10];
u32 axrna_work_flags;
u32 axrna_refcount;
