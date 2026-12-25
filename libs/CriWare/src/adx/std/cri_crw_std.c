#include <types.h>
#include <stdio.h>
#include <string.h>
#include "libs/CriWare/src/adx/std/cri_crw_std.h"

/* Name from the JP map */
const char cricrwstd_build[] =
    "\nCRI CRW:STD/WII Ver.0.83 Build:Oct 28 2009 21:11:25\n\0"
    "Append: MW4302 WII30Jul2008Patch04\n";

// name-guess: only the first slot is used, for the version string
static const char* sCriCrwVersionSlots[8];

const char* criCrw_GetVersion(void) {
    return sCriCrwVersionSlots[0] = cricrwstd_build;
}

char* CRICRW_Strcpy(char* dst, s32 size, const char* src) {
    return strcpy(dst, src);
}

char* CRICRW_Strncpy(char* dst, s32 size, const char* src, size_t n) {
    return strncpy(dst, src, n);
}

char* CRICRW_Strcat(char* dst, s32 size, const char* src) {
    return strcat(dst, src);
}

char* CRICRW_Strncat(char* dst, s32 size, const char* src, size_t n) {
    return strncat(dst, src, n);
}

int CRICRW_Sprintf(char* dst, s32 size, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    return vsprintf(dst, fmt, ap);
}

int CRICRW_Vsprintf(char* dst, s32 size, const char* fmt, va_list ap) {
    return vsprintf(dst, fmt, ap);
}

static inline s32 clamp_s16(s32 val) {
    if (val > 0x7FFF) {
        return 0x7FFF;
    }
    if (val < -0x8000) {
        return -0x8000;
    }
    return val;
}

/* Fits src_len samples into dst_len by fading two shifted copies into each other */
void CRICRW_TimeStretch(s16* src, s32 src_len, s16* dst, s32 dst_len) { /* name-guess */
    s32 step;
    s32 overlap;
    s32 i;

    if (src_len < dst_len) {
        step = dst_len - src_len;
        overlap = src_len - step;

        for (i = 0; i < step; i++) {
            dst[i] = src[i];
        }

        for (i = 0; i < overlap; i++) {
            s32 fadeOut = (overlap - i) * src[step + i];
            s32 fadeIn = i * src[i];
            dst[step + i] = clamp_s16((s16)(fadeOut / overlap) + (s16)(fadeIn / overlap));
        }

        for (i = 0; i < step; i++) {
            dst[src_len + i] = src[overlap + i];
        }
    } else if (src_len == dst_len) {
        memcpy(dst, src, dst_len * sizeof(s16));
    } else if (src_len > dst_len) {
        step = src_len - dst_len;
        for (i = 0; i < dst_len; i++) {
            s32 fadeOut = src[i] * (dst_len - i);
            s32 fadeIn = i * src[step + i];
            dst[i] = clamp_s16((s16)(fadeOut / dst_len) + (s16)(fadeIn / dst_len));
        }
    }
}
