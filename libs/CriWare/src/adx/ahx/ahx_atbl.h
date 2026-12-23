#ifndef AHX_ATBL_H
#define AHX_ATBL_H

#include <types.h>

/* Quantiser picked by one bit allocation index */
typedef struct ATblSubEntry {
    s32 nlev;    /* 0x00 number of quantiser steps */
    s32 nbits;   /* 0x04 bits per code; in entry 0, of the bit allocation itself */
    s32 numCode; /* 0x08 codes per triplet: 3, or 1 when the triplet is grouped */
    s32 index;   /* 0x0C */
    f32 mul;     /* 0x10 */
    f32 add;     /* 0x14 */
} ATblSubEntry;  /* 0x18 */

/* Quantisers of one level */
typedef struct ATblEntry {
    ATblSubEntry entries[16];
} ATblEntry;

void AHXTBL_GetAtblInfo(ATblEntry** array_ptr, s32* size_ptr);
void AHXTBL_GetMtblInfo(float** array_ptr, s32* size_ptr);

#endif
