#ifndef MSL_ANSI_PARMS_H
#define MSL_ANSI_PARMS_H

// MSL declares every C library function as unable to throw, so a call to one
// opens no exception range in a C++ caller.
#ifdef __cplusplus
#define _MSL_CANT_THROW __attribute__((nothrow))
#else
#define _MSL_CANT_THROW
#endif

#endif
