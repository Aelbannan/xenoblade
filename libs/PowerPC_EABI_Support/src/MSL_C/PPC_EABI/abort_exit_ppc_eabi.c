#include <signal.h>

void (*__stdio_exit)(void);
BOOL __aborting;

void abort(void) {
    raise(SIGABRT);
    __aborting = TRUE;
    exit(1);
}
