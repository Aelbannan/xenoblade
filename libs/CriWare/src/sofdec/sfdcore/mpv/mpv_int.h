#ifndef CRIWARE_SOFDEC_MPV_INT_H
#define CRIWARE_SOFDEC_MPV_INT_H

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_api.h"
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/uty/uty.h"

/* Functions and tables the units of the MPV library share */

/* mpv_lib.c */
s32 MPVLIB_CheckHn(MpvHn* hn); /* 0 = handle in use */

/* mpv_err.c */
void MPVERR_Init(void);
void MPVERR_InitErrInf(MpvErrInf* inf);
s32 MPVERR_SetCode(MpvHn* hn, u32 err); /* returns err */

/* mpv_hdec.c */
void MPVHDEC_Init(void);
s32 MPVHDEC_RecoverSj(MpvHn* hn, s32 mask, SJ sj);

/* mpv_frm.c, mpv_slice.c */
void MPVFRM_Init(void);
void MPVSL_Init(void);
void MPVSL_Finish(void);
void MPVSL_Create(MpvHn* hn);
void MPVSL_Destroy(MpvHn* hn);
s32 MPVSL_DecPicture(MpvHn* hn, SJ sj);

/* mpv_dec.c */
s32 MPVDEC_CheckVersion(const char* ver, u32 hnSiz, s32 atrSiz); /* 0 = the library's own */
s32 MPVDEC_DecIpicMb(MpvHn* hn, SJ sj);
s32 MPVDEC_DecPpicMb(MpvHn* hn, SJ sj);
s32 MPVDEC_DecBpicMb(MpvHn* hn, SJ sj);
void MPVDEC_ResetMv(MpvMvPair* mv);
void MPVDEC_ResetDc(MpvHn* hn);

/* mpv_bdec.c, mpvabdec.c */
extern s8* mpvbdec_zigzag_idct[3];
extern u8* mpvbdec_dfl_iqm[3];
void MPVBDEC_Init(MpvTblWork* work);
void MPVBDEC_StartFrame(MpvHn* hn);
extern const MpvBlkFn* mpvabdec_funcs_idct[3];
void MPVABDEC_Init(void);

/* mpv_cdec.c */
void MPVCDEC_Init(MpvTblWork* work);
void MPVCDEC_StartFrame(MpvHn* hn);

/* mpv_cmc.c */
void MPVCMC_InitObj(MpvHn* hn);
void MPVCMC_InitMcOiRt(MpvHn* hn);
void MPVCMC_SetCcnt(MpvHn* hn);

/* mpv_umc.c */
void MPVUMC_Init(void);
void MPVUMC_Finish(void);
void MPVUMC_InitOutRfb(MpvHn* hn);
void MPVUMC_EndOfFrame(MpvHn* hn);
void MPVUMC_Intra(MpvHn* hn);
void MPVUMC_Forward(MpvHn* hn);
void MPVUMC_Backward(MpvHn* hn);
void MPVUMC_BiDirect(MpvHn* hn);
void MPVUMC_PpicSkipped(MpvHn* hn, s32 n);
void MPVUMC_BpicSkipped(MpvHn* hn, s32 n);

/* mpv_mc.c, mpv_mcy.c */
void MPVMC08_Init(MpvMcPrm* prm);
void MPVMC08_OneRef1p_TuneC(MpvMcPrm* prm);
void MPVMC08_OneRefV2_TuneC(MpvMcPrm* prm);
void MPVMC08_OneRefH2_TuneC(MpvMcPrm* prm);
void MPVMC08_OneRef4p_TuneC(MpvMcPrm* prm);
void MPVMC16_Init(MpvMcPrm* prm);
void MPVMC16_OneRef1p_TuneC(MpvMcPrm* prm);
void MPVMC16_OneRefV2_TuneC(MpvMcPrm* prm);
void MPVMC16_OneRefH2_TuneC(MpvMcPrm* prm);
void MPVMC16_OneRef4p_TuneC(MpvMcPrm* prm);

/* mpv_deli.c */
s32 MPVDELI_CheckTypeTbl(void); /* 0 = the table of start codes is right */

/* mpv_m2v.c: the MPEG-2 decoder is not in this build */
void MPVM2V_Init(void);
void MPVM2V_Finish(void);
void* MPVM2V_Create(MpvHn* hn);
void MPVM2V_Destroy(MpvHn* hn);
void MPVM2V_SetCond(MpvHn* hn);
void MPVM2V_SetMbCb(MpvHn* hn, s32 num, void (*func)(void* obj), void* obj);
s32 MPVM2V_DecodePicAtr(MpvHn* hn, SJ sj);
s32 MPVM2V_DecodeFrm(MpvHn* hn, SJ sj, SfdMpvFrmPara* para);
s32 MPVM2V_RequestStop(MpvHn* hn);

/* mpv_vlc.c: the tables in use.  Entries are 16 bits, the length of the code in
 * one byte and its meaning in the other. */
void MPVVLC_Init(u32* work, MpvTblWork* tbl); /* tbl is not used */
s32 MPVVLC_IsVlcSizErr(void);
extern s16* mpvvlc_mbai_i_0;     /* macroblock_address_increment and type, I pictures */
extern s16* mpvvlc_mbai_i_1;
extern s16* mpvvlc_mbai_p_0;     /* macroblock_address_increment, P pictures */
extern s16* mpvvlc_mbai_p_1;
extern s16* mpvvlc_mbai_b_0;     /* the same for B pictures */
extern s16* mpvvlc_mbai_b_1;
extern s16* mpvvlc_p_mbtype;     /* macroblock_type */
extern s16* mpvvlc_b_mbtype;
extern s16* mpvvlc_motion_0;     /* motion_code */
extern s16* mpvvlc_motion_1;
extern s16* mpvvlc_cbp;          /* coded_block_pattern */
extern u8* mpvvlc_y_dcsiz;       /* dct_dc_size_luminance */
extern u8* mpvvlc_c_dcsiz;       /* dct_dc_size_chrominance */
extern u8* mpvvlc2_y_dcsiz;
extern u8* mpvvlc2_c_dcsiz;
extern u32* mpvvlc_run_level_8;
extern s16* mpvvlc_run_level_4;
extern s16* mpvvlc_run_level_2;
extern s16* mpvvlc_run_level_1;
extern s16* mpvvlc_run_level_0a;
extern s16* mpvvlc_run_level_0b;
extern s16* mpvvlc_run_level_0c;

#endif
