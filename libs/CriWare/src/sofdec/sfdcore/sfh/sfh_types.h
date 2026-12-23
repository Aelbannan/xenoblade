#pragma once

#include <types.h>

/* Work area built by SFH_Create() and handed to the SFH version analysers.
 * The analysers keep their parse state, the header image they are reading and
 * the decoded version numbers here.  0x18 bytes. */
typedef struct SFHContext {
    s32  state;      /* 0x00 0 = created, -1 = invalid, 2 = analysed */
    u8*  header;     /* 0x04 Sofdec header image under analysis */
    u32  hdrSize;    /* 0x08 byte size of the image */
    s32  toolVer;    /* 0x0C tool version packed by VER1_IsSfdHeader */
    s32  sfhVer;     /* 0x10 SFH format version (0x100 for version 1) */
    s32  moduleVer;  /* 0x14 module version */
} SFHContext;

void SFH_Init(void);
SFHContext* SFH_Create(u8* header, s32 size, SFHContext* work);
void SFH_Destroy(SFHContext* ctx);
s32 SFH_IsSfdHeader(SFHContext* ctx, s32* outIsValid);
s32 SFH_IsExistStmId(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_IsEffFtrInf(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyHdrToolVer(SFHContext* sfh, s32* major, s32* minor);
s32 SFH_AnlyHdrSiz(SFHContext* sfh, s32* out);
s32 SFH_AnlyPackType(SFHContext* sfh, s32* out);
s32 SFH_AnlyPketSizLen(SFHContext* sfh, s32* out);
s32 SFH_AnlyPackSiz(SFHContext* sfh, s32* out);
s32 SFH_AnlyNumElemTot(SFHContext* sfh, s32* out);
s32 SFH_AnlyNumElemAud(SFHContext* sfh, s32* out);
s32 SFH_AnlyNumElemVid(SFHContext* sfh, s32* out);
s32 SFH_AnlyNumElemPrv(SFHContext* sfh, s32* out);
s32 SFH_AnlyByteRate(SFHContext* sfh, s32* out);
s32 SFH_AnlyMaxPlyLenAud(SFHContext* sfh, s32* out);
s32 SFH_AnlyMaxPlyLenVid(SFHContext* sfh, s32* out);
s32 SFH_AnlyMaxFrmNum(SFHContext* sfh, s32* out);
s32 SFH_AnlyMaxPicSiz(SFHContext* sfh, s32* out);
s32 SFH_AnlyDiffTime(SFHContext* sfh, s64* out);
s32 SFH_AnlyElemCodecAud(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyElemLayer(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyElemChNum(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyElemSmpHz(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyElemCodecVid(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyElemBitRate(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyElemPicSz(SFHContext* sfh, u8 stmId, s32* width, s32* height);
s32 SFH_AnlyElemPicRate(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrColType(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrPicType(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrFixFlg(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrShcFixFlg(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrExpand(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrGopN(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrGopM(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrFxType(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrNetWidth(SFHContext* sfh, u8 stmId, s32* out);
s32 SFH_AnlyFtrNetHeight(SFHContext* sfh, u8 stmId, s32* out);

/* sfh_ver1.c: headers before version 2.00, sfh_ver2.c: 2.xx */
s32 VER1_IsSfdHeader(SFHContext* sfh, s32* valid);
s32 VER2_IsSfdHeader(SFHContext* sfh, s32* valid);
s32 VER1_AnlyHdrSfhVer(SFHContext* sfh, s32* major, s32* minor);
s32 VER2_AnlyHdrSfhVer(SFHContext* sfh, s32* major, s32* minor);
s32 VER1_AnlyHdrModuleVer(SFHContext* sfh, s32* major, s32* minor);
s32 VER2_AnlyHdrModuleVer(SFHContext* sfh, s32* major, s32* minor);
s32 VER1_IsExistStmId(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_IsExistStmId(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_IsEffFtrInf(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_IsEffFtrInf(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyHdrToolVer(SFHContext* sfh, s32* major, s32* minor);
s32 VER2_AnlyHdrToolVer(SFHContext* sfh, s32* major, s32* minor);
s32 VER1_AnlyHdrSiz(SFHContext* sfh, s32* out);
s32 VER2_AnlyHdrSiz(SFHContext* sfh, s32* out);
s32 VER1_AnlyPackType(SFHContext* sfh, s32* out);
s32 VER2_AnlyPackType(SFHContext* sfh, s32* out);
s32 VER1_AnlyPketSizLen(SFHContext* sfh, s32* out);
s32 VER2_AnlyPketSizLen(SFHContext* sfh, s32* out);
s32 VER1_AnlyPackSiz(SFHContext* sfh, s32* out);
s32 VER2_AnlyPackSiz(SFHContext* sfh, s32* out);
s32 VER1_AnlyNumElemTot(SFHContext* sfh, s32* out);
s32 VER2_AnlyNumElemTot(SFHContext* sfh, s32* out);
s32 VER1_AnlyNumElemAud(SFHContext* sfh, s32* out);
s32 VER2_AnlyNumElemAud(SFHContext* sfh, s32* out);
s32 VER1_AnlyNumElemVid(SFHContext* sfh, s32* out);
s32 VER2_AnlyNumElemVid(SFHContext* sfh, s32* out);
s32 VER1_AnlyNumElemPrv(SFHContext* sfh, s32* out);
s32 VER2_AnlyNumElemPrv(SFHContext* sfh, s32* out);
s32 VER1_AnlyByteRate(SFHContext* sfh, s32* out);
s32 VER2_AnlyByteRate(SFHContext* sfh, s32* out);
s32 VER1_AnlyMaxPlyLenAud(SFHContext* sfh, s32* out);
s32 VER2_AnlyMaxPlyLenAud(SFHContext* sfh, s32* out);
s32 VER1_AnlyMaxPlyLenVid(SFHContext* sfh, s32* out);
s32 VER2_AnlyMaxPlyLenVid(SFHContext* sfh, s32* out);
s32 VER1_AnlyMaxFrmNum(SFHContext* sfh, s32* out);
s32 VER2_AnlyMaxFrmNum(SFHContext* sfh, s32* out);
s32 VER1_AnlyMaxPicSiz(SFHContext* sfh, s32* out);
s32 VER2_AnlyMaxPicSiz(SFHContext* sfh, s32* out);
s32 VER2_AnlyDiffTime(SFHContext* sfh, s64* out);
s32 VER1_AnlyElemCodecAud(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyElemCodecAud(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyElemLayer(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyElemLayer(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyElemChNum(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyElemChNum(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyElemSmpHz(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyElemSmpHz(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyElemCodecVid(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyElemCodecVid(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyElemBitRate(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyElemAvrBitRate(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyElemPicSz(SFHContext* sfh, u32 stmId, s32* width, s32* height);
s32 VER2_AnlyElemPicSz(SFHContext* sfh, s32 stmId, s32* width, s32* height);
s32 VER1_AnlyElemPicRate(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyElemPicRate(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrColType(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrColType(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrPicType(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrPicType(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrFixFlg(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrFixFlg(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrShcFixFlg(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrShcFixFlg(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrExpand(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrExpand(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrGopN(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrGopN(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrGopM(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrGopM(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrFxType(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrFxType(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrNetWidth(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrNetWidth(SFHContext* sfh, s32 stmId, s32* out);
s32 VER1_AnlyFtrNetHeight(SFHContext* sfh, u32 stmId, s32* out);
s32 VER2_AnlyFtrNetHeight(SFHContext* sfh, s32 stmId, s32* out);

/* sfh_local.c */
s32 SFHLOCAL_GetNbyteL(const u8* p, s32 n);
s32 SFHLOCAL_GetNbyteB(const u8* p, s32 n);
s64 SFHLOCAL_GetNbyteB64(const u8* p, s32 n);
s32 SFHLOCAL_GetSizeofMember(s32 ofst, s32 next);
