/**
 * monolib code_804DD754 — isolated Gekko paired-single backend for the
 * CEVec3LerpPS / CEVec4LerpPS vector lerps.
 *
 * Isolated PS backend under PLAN.md §17.6 ("Isolated MWCC Gekko paired-single
 * backend").  Included ONLY by code_804DD754.cpp on the Wii/MWCC build;
 * non-MWCC / PC builds compile the readable scalar fallback in that TU.
 *
 * The retail functions are straight paired-single lerp kernels
 * (out = a + (b - a) * t): psq_l both pairs, ps_sub, ps_madds0 with the
 * scalar t in f1, psq_st both halves.  MWCC never emits psq/ps instructions
 * from scalar C++ for this shape (the -O4,p auto-vectorizer keeps
 * lfs/fsubs/fmadds/stfs), and the nw4r VEC3Lerp inline-asm helper
 * interleaves XY and Z instead of the retail load-all-first schedule — so
 * the whole retail kernel body is shipped as `asm` with nofralloc, exactly
 * like the nw4r math_types_ps.inl / g3d_transform_ps.inl backends.
 *
 * Opcode set: psq_l (pair W=0 and single W=1), ps_sub, ps_madds0, psq_st.
 * Guard: __MWERKS__ && !NONMATCHING (Wii/MWCC matching build only).
 * Fallback: the scalar field lerp in code_804DD754.cpp (validated for
 * numerical equivalence, not PS bit identity).
 */

#ifndef MONOLIB_EFFECT_CODE_804DD754_PS_INL
#define MONOLIB_EFFECT_CODE_804DD754_PS_INL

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

#endif // MONOLIB_EFFECT_CODE_804DD754_PS_INL
