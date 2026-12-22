// mwsfx_Y84C44.c - conversion of a movie frame to a Y84C44 texture pair

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

/* mwsfdsfx.c */
void MWSFD_CnvFrmInfToSfx(MWSFDPLY* self, MwlSfdFrmInf* frm, SFXStmInf* inf);

/* y and c receive the luma and the chroma texture */
void mwPlyFxCnvFrmY84C44(MWSFDPLY* self, MwlSfdFrmInf* frm, u8* y, u8* c) {
    SFXHandle* sfx = self->sfx;
    SFXStmInf inf;
    SFXCftBuf dst;

    MWSFD_CnvFrmInfToSfx(self, frm, &inf);
    SFX_SetBytePerPixelOutBuf(sfx, 1);
    SFX_Make2PlaneCftDstBuf(sfx, &inf, y, c, &dst, 0, 0, frm->width, frm->height);
    SFX_CnvFrmY84C44ByCbFunc(sfx, &inf, &dst);
}
