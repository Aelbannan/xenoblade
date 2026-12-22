#pragma once

#include <types.h>

#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/* Stamp queue of each ring buffer (sfd_pts.c) */
void SFPTS_InitPtsQue(SfdPtsQue* q);
void SFPTS_ResetPtsQue(SfdPtsQue* q);
s32 SFD_SetVideoPts(SfdHandle* self, void* pts, s32 size);
s32 SFPTS_WritePtsQue(SfdHandle* self, s32 idx, SfdPtsEntry* ent, s32* full);
s32 SFPTS_ReadPtsQue(SfdHandle* self, s32 idx, u8* pos, SfdPtsEntry* out);
int SFPTS_IsPtsQueFull(SfdHandle* self, int idx);
