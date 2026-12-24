#ifndef MSL_SIGNAL_H
#define MSL_SIGNAL_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

extern void exit(int);

typedef void (*sig_func)(int sig);

#define SIG_DFL ((sig_func)0)
#define SIG_IGN ((sig_func)1)

#define SIGABRT 1

int raise(int sig);

#ifdef __cplusplus
}
#endif

#endif
