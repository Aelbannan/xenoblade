// Sound volume of the SFD output.
// libs/CriWare/src/sofdec/mwply/mwsfdrna.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"

void MWSFRNA_SetOutVol(MWSFDPLY* self, s32 vol) { SFD_SetOutVol(self->sfd, vol); }

s32 MWSFRNA_GetOutVol(MWSFDPLY* self) { return SFD_GetOutVol(self->sfd); }
