/**
 * CEVec3LerpPS and CEVec4LerpPS in paired singles: out = a + (b - a) * t, both pairs at a time.
 * Included only by CESinCos.cpp, which has the scalar versions for other compilers.
 */

#ifndef MONOLIB_EFFECT_CESINCOS_PS_INL
#define MONOLIB_EFFECT_CESINCOS_PS_INL

#if defined(__MWERKS__) && !defined(NONMATCHING)

// clang-format off

// 3-component lerp: a.xy/b.xy as one pair, a.z/b.z as 32-bit singles.
asm void CEVec3LerpPS(register ml::CVec3* out, register const ml::CVec3* a,
                       register const ml::CVec3* b, register f32 t) {
    nofralloc
    psq_l      f0, 0x0(r4), 0, 0
    psq_l      f3, 0x0(r5), 0, 0
    psq_l      f2, 0x8(r4), 1, 0
    psq_l      f4, 0x8(r5), 1, 0
    ps_sub     f3, f3, f0
    ps_sub     f4, f4, f2
    ps_madds0  f0, f3, f1, f0
    ps_madds0  f1, f4, f1, f2
    psq_st     f0, 0x0(r3), 0, 0
    psq_st     f1, 0x8(r3), 1, 0
    blr
}

// 4-component lerp: two full pairs (all W=0 loads/stores).
asm void CEVec4LerpPS(register ml::CVec4* out, register const ml::CVec4* a,
                       register const ml::CVec4* b, register f32 t) {
    nofralloc
    psq_l      f0, 0x0(r4), 0, 0
    psq_l      f3, 0x0(r5), 0, 0
    psq_l      f2, 0x8(r4), 0, 0
    psq_l      f4, 0x8(r5), 0, 0
    ps_sub     f3, f3, f0
    ps_sub     f4, f4, f2
    ps_madds0  f0, f3, f1, f0
    ps_madds0  f1, f4, f1, f2
    psq_st     f0, 0x0(r3), 0, 0
    psq_st     f1, 0x8(r3), 0, 0
    blr
}

// clang-format on

#else

// Scalar fallbacks (PC / NONMATCHING builds).
void CEVec3LerpPS(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b, f32 t) {
    out->x = a->x + (b->x - a->x) * t;
    out->y = a->y + (b->y - a->y) * t;
    out->z = a->z + (b->z - a->z) * t;
}

void CEVec4LerpPS(ml::CVec4* out, const ml::CVec4* a, const ml::CVec4* b, f32 t) {
    out->x = a->x + (b->x - a->x) * t;
    out->y = a->y + (b->y - a->y) * t;
    out->z = a->z + (b->z - a->z) * t;
    out->w = a->w + (b->w - a->w) * t;
}

#endif

#endif // MONOLIB_EFFECT_CESINCOS_PS_INL
