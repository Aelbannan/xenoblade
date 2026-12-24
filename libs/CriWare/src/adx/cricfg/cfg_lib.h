#ifndef CRI_CFG_LIB_H
#define CRI_CFG_LIB_H

#include <types.h>

/* Looks up a configuration value; 0 = found */
int CRICFG_Read(const char* key, int* value);

#endif
