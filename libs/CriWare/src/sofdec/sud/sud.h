#ifndef CRIWARE_SOFDEC_SUD_H
#define CRIWARE_SOFDEC_SUD_H

#include <types.h>

/* Text fields in the user data of a picture (sud_lib.c) */
void SUD_Init(void);
s32 SUD_AnalyTypeDivField(const char* buf, s32 len);
s32 SUD_AnalyTypeCcs(const char* buf, s32 len);
void SUD_SearchSudDat(char* data, s32 len, char** outDat, s32* outSize);

#endif
