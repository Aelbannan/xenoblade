// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/sfh/sfh_main
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfh/sfh_types.h"

// name-guess: 8-byte BSS counter incremented by SFH_Init; the JP/EU maps leave it unnamed.
u32 SFH_InitCount;
static u32 sSFH_InitCountPad; /* pad to 0x8 */

void SFH_Init(void) {
    SFH_InitCount++;
}

SFHContext* SFH_Create(u8* header, s32 size, SFHContext* work) {
    SFHContext* sfh = NULL;

    if (work != NULL) {
        memset(work, 0, sizeof(SFHContext));
        if (size >= 0x800) {
            memset(work, 0, sizeof(SFHContext));
            sfh = work;
            sfh->state = 1;
            sfh->header = header;
            sfh->hdrSize = size;
        }
    }
    return sfh;
}

void SFH_Destroy(SFHContext* ctx) {
    memset(ctx, 0, sizeof(SFHContext));
}

s32 SFH_IsSfdHeader(SFHContext* ctx, s32* outIsValid) {
    s32 toolMajor = 0, toolMinor = 0;
    s32 sfhMajor = 0, sfhMinor = 0;
    s32 moduleMajor = 0, moduleMinor = 0;
    s32 isValid;

    *outIsValid = 0;

    if (ctx->hdrSize < 0x800) {
        ctx->state = -1;
        return 0;
    }

    if (VER1_IsSfdHeader(ctx, &isValid)) {
        if (!VER1_AnlyHdrToolVer(ctx, &toolMajor, &toolMinor)) {
            return 0;
        }
        if (!VER1_AnlyHdrSfhVer(ctx, &sfhMajor, &sfhMinor)) {
            return 0;
        }
        if (!VER1_AnlyHdrModuleVer(ctx, &moduleMajor, &moduleMinor)) {
            moduleMajor = 0;
            moduleMinor = 0;
        }
        ctx->state = 2;
        goto check_result;
    } else {
        if (!VER2_IsSfdHeader(ctx, &isValid)) {
            goto check_result;
        }
        VER2_AnlyHdrToolVer(ctx, &toolMajor, &toolMinor);
        if (!VER2_AnlyHdrSfhVer(ctx, &sfhMajor, &sfhMinor)) {
            return 0;
        }
        if (!VER2_AnlyHdrModuleVer(ctx, &moduleMajor, &moduleMinor)) {
            return 0;
        }
        ctx->state = 2;
    }

check_result:
    if (ctx->state == 2)
        goto success;
    ctx->state = -1;
    return 0;
success:
    ctx->toolVer = toolMinor + toolMajor * 100;
    ctx->sfhVer = sfhMinor + sfhMajor * 100;
    ctx->moduleVer = moduleMinor + moduleMajor * 100;
    *outIsValid = 1;
    return 1;
}

s32 SFH_IsExistStmId(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_IsExistStmId(sfh, stmId, out);
    if (ver < 300) return VER2_IsExistStmId(sfh, stmId, out);
    return 0;
}

s32 SFH_IsEffFtrInf(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_IsEffFtrInf(sfh, stmId, out);
    if (ver < 300) return VER2_IsEffFtrInf(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyHdrToolVer(SFHContext* sfh, s32* major, s32* minor) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyHdrToolVer(sfh, major, minor);
    if (ver < 300) return VER2_AnlyHdrToolVer(sfh, major, minor);
    return 0;
}

s32 SFH_AnlyHdrSiz(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyHdrSiz(sfh, out);
    if (ver < 300) return VER2_AnlyHdrSiz(sfh, out);
    return 0;
}

s32 SFH_AnlyPackType(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyPackType(sfh, out);
    if (ver < 300) return VER2_AnlyPackType(sfh, out);
    return 0;
}

s32 SFH_AnlyPketSizLen(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyPketSizLen(sfh, out);
    if (ver < 300) return VER2_AnlyPketSizLen(sfh, out);
    return 0;
}

s32 SFH_AnlyPackSiz(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyPackSiz(sfh, out);
    if (ver < 300) return VER2_AnlyPackSiz(sfh, out);
    return 0;
}

s32 SFH_AnlyNumElemTot(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyNumElemTot(sfh, out);
    if (ver < 300) return VER2_AnlyNumElemTot(sfh, out);
    return 0;
}

s32 SFH_AnlyNumElemAud(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyNumElemAud(sfh, out);
    if (ver < 300) return VER2_AnlyNumElemAud(sfh, out);
    return 0;
}

s32 SFH_AnlyNumElemVid(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyNumElemVid(sfh, out);
    if (ver < 300) return VER2_AnlyNumElemVid(sfh, out);
    return 0;
}

s32 SFH_AnlyNumElemPrv(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyNumElemPrv(sfh, out);
    if (ver < 300) return VER2_AnlyNumElemPrv(sfh, out);
    return 0;
}

s32 SFH_AnlyByteRate(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyByteRate(sfh, out);
    if (ver < 300) return VER2_AnlyByteRate(sfh, out);
    return 0;
}

s32 SFH_AnlyMaxPlyLenAud(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyMaxPlyLenAud(sfh, out);
    if (ver < 300) return VER2_AnlyMaxPlyLenAud(sfh, out);
    return 0;
}

s32 SFH_AnlyMaxPlyLenVid(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyMaxPlyLenVid(sfh, out);
    if (ver < 300) return VER2_AnlyMaxPlyLenVid(sfh, out);
    return 0;
}

s32 SFH_AnlyMaxFrmNum(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyMaxFrmNum(sfh, out);
    if (ver < 300) return VER2_AnlyMaxFrmNum(sfh, out);
    return 0;
}

s32 SFH_AnlyMaxPicSiz(SFHContext* sfh, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyMaxPicSiz(sfh, out);
    if (ver < 300) return VER2_AnlyMaxPicSiz(sfh, out);
    return 0;
}

s32 SFH_AnlyDiffTime(SFHContext* sfh, s64* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return 0;
    if (ver < 300) return VER2_AnlyDiffTime(sfh, out);
    return 0;
}

s32 SFH_AnlyElemCodecAud(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyElemCodecAud(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyElemCodecAud(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyElemLayer(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyElemLayer(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyElemLayer(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyElemChNum(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyElemChNum(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyElemChNum(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyElemSmpHz(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyElemSmpHz(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyElemSmpHz(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyElemCodecVid(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyElemCodecVid(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyElemCodecVid(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyElemBitRate(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyElemBitRate(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyElemAvrBitRate(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyElemPicSz(SFHContext* sfh, u8 stmId, s32* width, s32* height) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyElemPicSz(sfh, stmId, width, height);
    if (ver < 300) return VER2_AnlyElemPicSz(sfh, stmId, width, height);
    return 0;
}

s32 SFH_AnlyElemPicRate(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyElemPicRate(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyElemPicRate(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrColType(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrColType(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrColType(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrPicType(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrPicType(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrPicType(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrFixFlg(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrFixFlg(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrFixFlg(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrShcFixFlg(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrShcFixFlg(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrShcFixFlg(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrExpand(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrExpand(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrExpand(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrGopN(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrGopN(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrGopN(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrGopM(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrGopM(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrGopM(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrFxType(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrFxType(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrFxType(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrNetWidth(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrNetWidth(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrNetWidth(sfh, stmId, out);
    return 0;
}

s32 SFH_AnlyFtrNetHeight(SFHContext* sfh, u8 stmId, s32* out) {
    s32 ver = sfh->sfhVer;

    if (ver < 200) return VER1_AnlyFtrNetHeight(sfh, stmId, out);
    if (ver < 300) return VER2_AnlyFtrNetHeight(sfh, stmId, out);
    return 0;
}
