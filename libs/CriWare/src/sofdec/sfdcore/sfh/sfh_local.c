// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/sfh/sfh_local
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfh/sfh_types.h"

// Reads `n` bytes at `p` as an integer: "L" shifts the byte stream in from
// the end of the window (p[n-1] .. p[0]), "B" from the start (p[0] .. p[n-1]);
// only the low 32 (or 64) bits of the shifted-in stream are kept.

s32 SFHLOCAL_GetNbyteL(const u8* p, s32 n) {
    s32 i = n - 1;
    u32 r = 0;
    while (i >= 0) {
        r = (r << 8) | p[i];
        i--;
    }
    return r;
}

s32 SFHLOCAL_GetNbyteB(const u8* p, s32 n) {
    u32 r = 0;
    s32 i;
    for (i = 0; i < n; i++) {
        r = (r << 8) | p[i];
    }
    return r;
}

s64 SFHLOCAL_GetNbyteB64(const u8* p, s32 n) {
    u64 r = 0;
    s32 i;
    for (i = 0; i < n; i++) {
        r = (r << 8) | p[i];
    }
    return r;
}

s32 SFHLOCAL_GetSizeofMember(s32 ofst, s32 next) { return next - ofst; }
