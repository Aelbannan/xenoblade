// Settings of the disc device.
// libs/CriWare/src/adx/gcci/gcci_sub.c

#include <types.h>
#include "libs/CriWare/src/adx/gcci/gcci.h"

char gcg_ci_root_dir[GCCI_NAME_MAX];
u32 gcg_ci_rdmode;

void gcCiSetRdMode(void* a, void* b, void* c, u32 mode) { gcg_ci_rdmode = mode; }
