#include "PowerPC_EABI_Support/MSL_C/MSL_Common/wstring.h"

size_t wcslen(const wchar_t* str) {
    size_t len = -1;
    wchar_t* p = (wchar_t*)str - 1;
    do {
        len++;
    } while(*++p);
    return len;
}

wchar_t* wcscpy(wchar_t* dest, const wchar_t* src) {
    const wchar_t* p = src - 1;
    wchar_t* q = dest - 1;
    while(*++q = *++p)
        ;
    return dest;
}

wchar_t* wcsncpy(wchar_t* dest, const wchar_t* src, size_t num) {
    const wchar_t* p = (const wchar_t*)src - 1;
    wchar_t* q = (wchar_t*)dest - 1;
    wchar_t zero = 0;

    num++;

    while(--num) {
        if(!(*++q = *++p)) {
            while(--num) {
                *++q = 0;
            }

            break;
        }
    }

    return dest;
}

int wcscmp(const wchar_t* str1, const wchar_t* str2) {
    const wchar_t* p1 = str1 - 1;
    const wchar_t* p2 = str2 - 1;
    wchar_t c1, c2;
    while((c1 = *++p1) == (c2 = *++p2)) {
        if(c1 == 0) return 0;
    }
    return (int)c1 - (int)c2;
}

wchar_t* wcschr(const wchar_t* s, wchar_t c) {
    const wchar_t* p = s - 1;
    wchar_t ch;
    while(ch = *++p) {
        if(ch == c) {
            return (wchar_t*)p;
        }
    }
    return c ? NULL : (wchar_t*)p;
}
