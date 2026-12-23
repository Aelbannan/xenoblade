#include <harness_catalog.h>

/* The path prefix of gcci.c is not used in this unit, but retail has it here */
u8 gcg_ci_root_dir[0x100];
u32 gcg_ci_rdmode;

void gcCiSetRdMode(void* a, void* b, void* c, u32 val) { gcg_ci_rdmode = val; }
