// CriWare ADX: ADXF subsystem init/finalize (libs/CriWare/src/adx/adxf/adx_fini.c)
//
// Matches retail ADXF_Init / ADXF_Finish. Absorbed from criware_data:
//   .rodata adxf_build (0x53) + .bss adxf_head (0x8 head).
// The rest of the ADXF work image (from +0x8) lives in contiguous .bss
// owned by adx_fs.c; we overlay the full struct for field access.

#include <harness_catalog.h>
#include <string.h>

// JP name for this CRI version string (.rodata, 0x53 bytes, scope:global,
// data:string_table). The single array, including both embedded terminators,
// is the whole object; the retail US/EU entry has linker tail padding.
const char adxf_build[] = "\nADXF/WII Ver.7.71 Build:Oct 28 2009 21:11:19\n\0Append: MW4302 WII30Jul2008Patch04\n";

s32 adxf_head = 0;
static const char* adxf_build_ptr = NULL;
u32 adxf_ptwork[0x340 / 4] = {0};
u32 adxf_pttbl[256] = {0};
u32 adxf_reqslot[0x100 / 4] = {0};
u16 adxf_reqseq[16] = {0};
s32 adxf_reqidx = 0;
s32 adxf_obci_flag = 0;
u32 adxf_ftbl_idx = 0;
void* adxf_curpt = NULL;
s32 adxf_pt_id = 0;
u32 adxf_pt_stat = 0;

// Forward declarations for ADXF functions defined in adx_fs.c
void ADXF_CloseAll(void);

void ADXF_Init(void) {
    adxf_build_ptr = adxf_build;

    if (adxf_head == 0) {
        memset(adxf_ptwork, 0, sizeof(adxf_ptwork));
        memset(adxf_pttbl, 0, sizeof(adxf_pttbl));
        memset(adxf_reqslot, 0xFF, sizeof(adxf_reqslot));
        memset(adxf_reqseq, 0, sizeof(adxf_reqseq));
        adxf_reqidx = 0;
        adxf_obci_flag = 0;
        adxf_ftbl_idx = 0;
        adxf_curpt = NULL;
        adxf_pt_id = -1;
        adxf_pt_stat = 1;
    }

    adxf_head++;
}

void ADXF_Finish(void) {
    if (--adxf_head == 0) {
        ADXF_CloseAll();
        adxf_pt_stat = 1;
        adxf_pt_id = -1;
        adxf_curpt = NULL;
        adxf_ftbl_idx = 0;
        adxf_obci_flag = 0;
        adxf_reqidx = 0;
        memset(adxf_reqseq, 0, sizeof(adxf_reqseq));
        memset(adxf_reqslot, 0xFF, sizeof(adxf_reqslot));
        memset(adxf_pttbl, 0, sizeof(adxf_pttbl));
        memset(adxf_ptwork, 0, sizeof(adxf_ptwork));
    }
}
