// adx_fini.c - start and end of the ADXF library

#include <types.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxf/adxf.h"

// Name from the JP map
const char adxf_build[] = "\nADXF/WII Ver.7.71 Build:Oct 28 2009 21:11:19\n\0Append: MW4302 WII30Jul2008Patch04\n";

s32 adxf_init_cnt = 0;
static const char* cri_verstr_ptr = NULL;
ADXF adxf_obj[ADXF_MAX_HN] = {0};
ADXF_PTINFO* adxf_ptinfo[ADXF_MAX_PT] = {0};
ADXF_LOG adxf_cmd_hstry[ADXF_MAX_LOG] = {0};
u16 adxf_cmd_ncall[16] = {0};
s32 adxf_hstry_no = 0;
s32 adxf_ocbi_fg = 0;
s32 adxf_flno = 0;
ADXF* adxf_ldptnw_hn = NULL;
s32 adxf_ldptnw_ptid = 0;
s32 adxf_ldptnw_last_stat = 0;

void ADXF_Init(void) {
    cri_verstr_ptr = adxf_build;

    if (adxf_init_cnt == 0) {
        memset(adxf_obj, 0, sizeof(adxf_obj));
        memset(adxf_ptinfo, 0, sizeof(adxf_ptinfo));
        memset(adxf_cmd_hstry, 0xFF, sizeof(adxf_cmd_hstry));
        memset(adxf_cmd_ncall, 0, sizeof(adxf_cmd_ncall));
        adxf_hstry_no = 0;
        adxf_ocbi_fg = 0;
        adxf_flno = 0;
        adxf_ldptnw_hn = NULL;
        adxf_ldptnw_ptid = -1;
        adxf_ldptnw_last_stat = ADXF_STAT_STOP;
    }

    adxf_init_cnt++;
}

void ADXF_Finish(void) {
    if (--adxf_init_cnt == 0) {
        ADXF_CloseAll();
        adxf_ldptnw_last_stat = ADXF_STAT_STOP;
        adxf_ldptnw_ptid = -1;
        adxf_ldptnw_hn = NULL;
        adxf_flno = 0;
        adxf_ocbi_fg = 0;
        adxf_hstry_no = 0;
        memset(adxf_cmd_ncall, 0, sizeof(adxf_cmd_ncall));
        memset(adxf_cmd_hstry, 0xFF, sizeof(adxf_cmd_hstry));
        memset(adxf_ptinfo, 0, sizeof(adxf_ptinfo));
        memset(adxf_obj, 0, sizeof(adxf_obj));
    }
}
