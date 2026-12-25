#ifndef CRI_CRW_STD_H
#define CRI_CRW_STD_H

#include <types.h>
#include <stdarg.h>

/* CRI's wrappers of the C library's string functions. The size argument is the size of the
 * destination; the Wii version ignores it. */
const char* criCrw_GetVersion(void);
char* CRICRW_Strcpy(char* dst, s32 size, const char* src);
char* CRICRW_Strncpy(char* dst, s32 size, const char* src, size_t n);
char* CRICRW_Strcat(char* dst, s32 size, const char* src);
char* CRICRW_Strncat(char* dst, s32 size, const char* src, size_t n);
int CRICRW_Sprintf(char* dst, s32 size, const char* fmt, ...);
int CRICRW_Vsprintf(char* dst, s32 size, const char* fmt, va_list ap);
void CRICRW_TimeStretch(s16* src, s32 src_len, s16* dst, s32 dst_len);

#endif
