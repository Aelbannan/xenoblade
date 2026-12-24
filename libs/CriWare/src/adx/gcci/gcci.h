#ifndef CRI_GCCI_H
#define CRI_GCCI_H

#include <types.h>
#include "libs/CriWare/src/adx/cvfs/cri_cvfs.h"

/* Disc device for cvFs */
/* gcci.c */
CVFS_IF* gcCiGetInterface(void);

/* gcci_sub.c */
#define GCCI_NAME_MAX 0x100
extern char gcg_ci_root_dir[GCCI_NAME_MAX]; /* put in front of every path */
extern u32 gcg_ci_rdmode;
void gcCiSetRdMode(void* a, void* b, void* c, u32 mode);

#endif
