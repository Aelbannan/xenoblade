#include <signal.h>

#define SIGNAL_MAX 7 // name-guess: number of signals raise() accepts

sig_func signal_funcs[SIGNAL_MAX];

int raise(int sig) {
    sig_func func;
    u32 index;

    index = sig - 1;
    if(index > SIGNAL_MAX - 1) {
        return -1;
    }
    func = signal_funcs[index];
    if(func != SIG_IGN) {
        signal_funcs[index] = SIG_DFL;
    }
    if(func == SIG_IGN || (func == SIG_DFL && sig == SIGABRT)) {
        return 0;
    }
    if(func == SIG_DFL) {
        exit(0);
    }
    func(sig);
    return 0;
}
