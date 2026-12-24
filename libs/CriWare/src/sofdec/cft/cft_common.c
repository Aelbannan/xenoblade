#include <types.h>

/* Names from the JP map. */
const char cft_ver_str[] =
    "\nCRI CFT/WII Ver.2.15 Build:Oct 28 2009 11:37:48\n\0"
    "Append: MW4302 WII30Jul2008Patch04\n";

static void* cri_verstr_ptr;

void CFT_Ycc420plnToArgb8888Init(void);
void CFT_Init(void) {
    cri_verstr_ptr = (void*)cft_ver_str;
    CFT_Ycc420plnToArgb8888Init();
}
