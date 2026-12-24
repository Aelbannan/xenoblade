// RVL_SDK/src/revolution/bte/bta/sys/utl

#include <revolution/BTE/bta/include/utl.h>
#include <revolution/BTE/gki/common/gki.h>

void utl_freebuf(void** p)
{
    if (*p != NULL) {
        GKI_freebuf(*p);
        *p = NULL;
    }
}
