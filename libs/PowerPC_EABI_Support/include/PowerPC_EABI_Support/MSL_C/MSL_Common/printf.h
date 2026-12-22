#ifndef MSL_PRINTF_H
#define MSL_PRINTF_H

#include <stdarg.h>
#include <stdio.h>
#include "PowerPC_EABI_Support/MSL_C/MSL_Common/ansi_parms.h"

//printf
//printf_s
int fprintf(FILE*, const char* format, ...) _MSL_CANT_THROW;
//fprintf_s
int vprintf(const char*, va_list) _MSL_CANT_THROW;
//vprintf_s
//vfprintf
//vfprintf_s
int vsnprintf(char*, size_t, const char*, va_list) _MSL_CANT_THROW;
//vsnprintf_s
int vsprintf(char*, const char*, va_list) _MSL_CANT_THROW;
//vsprintf_s
int snprintf(char*, size_t, const char*, ...) _MSL_CANT_THROW;
//snprintf_s
int sprintf(char*, const char*, ...) _MSL_CANT_THROW;
//sprintf_s

#endif
