// sfx_cnv_to_Y84C44.c - conversion to a luma and a packed chroma texture

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

void SFX_CnvFrmY84C44ByCbFunc(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* dst) {
    self->work = NULL;
    SFX_SetCnvFrmCbFunc(self, CFT_Ycc420plnToY84C44);
    SFX_SetCopyAlphaCbFunc(self, NULL);
    SFX_SetMakeLumiTableCbFunc(self, NULL);
    SFX_SetMakeAlp3TableCbFunc(self, NULL);
    SFX_SetMakeAlp3110TableCbFunc(self, NULL);
    SFX_SetMakeColAdjTableCbFunc(self, NULL);
    SFX_CnvFrmByCbFunc(self, inf, dst);
}
