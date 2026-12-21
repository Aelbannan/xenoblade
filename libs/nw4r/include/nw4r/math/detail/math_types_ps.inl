/**
 * nw4r::math::MTX34RotXYZFIdx — isolated Gekko paired-single backend.
 *
 * Isolated PS backend under PLAN.md §17.6 ("Isolated MWCC Gekko paired-single
 * backend").  Included ONLY by math_types.cpp on the Wii/MWCC build;
 * non-MWCC / PC builds compile the readable scalar fallback in that TU.
 *
 * The retail nw4r SDK shipped this function as a whole `asm` function body:
 * paired-single reduction loops (ps_abs/ps_cmpu0/ps_cmpu1/ps_sum0/
 * ps_merge10/ps_neg/ps_sub), u16 quantized stores to the stack (psq_st/psq_l
 * with qr3 = OSInitFastCast U16), the sin/cos lookup-table indexing
 * (lwz/lhz/rlwinm/add/psq_l/ps_madds0/ps_madds1), and the final rotation
 * matrix assembly (ps_muls0/ps_muls1/ps_madds0/ps_merge00/ps_merge10/
 * ps_neg/psq_st).  GPR/stack support is exactly the retail kernel's: the
 * stwu/stack spill for the u16 conversions, lis/addi address setup, the
 * lhz/lwz/rlwinm index math, and the li/blr returns.  None of this can be
 * expressed through MWCC high-level C++ (MWCC never emits psq/ps_* from
 * scalar C++ and reschedules register-operand ASM() blocks).
 *
 * Opcode set: psq_lx, psq_l, psq_st, ps_merge00, ps_merge10, ps_abs, ps_neg,
 * ps_sub, ps_cmpu0, ps_cmpu1, ps_sum0, ps_madds0, ps_madds1, ps_muls0,
 * ps_muls1, plus the minimal scalar/GPR/branch support (fabs, fcmpu, fsubs,
 * lhz, lwz, rlwinm, add, lis/addi, stwu/addi r1, li, bge/ble/bgt, blr).
 *
 * Guard: __MWERKS__ && !NONMATCHING (Wii/MWCC matching build only).
 * Fallback: the scalar SinCosFIdx-based C++ in math_types.cpp (validated for
 * numerical equivalence, not PS bit identity).
 *
 * Notes:
 *  - Initializing `register __vec2x32float__ idxmax = 65536.0f` causes MWCC
 *    3.0a5.2 to emit the exact 8-byte `.sdata2` constant `(65536.0f, 65536.0f)`
 *    and load it via `li r0, @const@sda21` (`R_PPC_EMB_SDA21`) +
 *    `psq_lx f0, r0, r0, 0, 0`, matching both retail code and `.sdata2` bytes
 *    100%.
 *  - The retail never calls MTX34RotXYZFIdx (nor SinCosFIdx) in the Xenoblade
 *    binary; it is SDK dead code.  The scalar fallback in math_types.cpp
 *    implements the intended rotation for PC / NONMATCHING builds.
 */

#ifndef NW4R_MATH_DETAIL_MATH_TYPES_PS_INL
#define NW4R_MATH_DETAIL_MATH_TYPES_PS_INL

#if defined(__MWERKS__) && !defined(NONMATCHING)

// The sin/cos table (256 entries of {sin_val, cos_val, sin_delta,
// cos_delta} = 16 bytes each), defined in math_triangular.cpp.
namespace detail {
extern const f32 gSinCosTbl[];
}

// clang-format off

MTX34* MTX34RotXYZFIdx(register MTX34* pMtx, register f32 fx, register f32 fy, register f32 fz) {
    u32 work;
    register const f32* pTbl = detail::gSinCosTbl;
    register __vec2x32float__ idxmax = 65536.0f;
    register __vec2x32float__ neg_idxmax, c_zero, abs_fxy;
    register f32 abs_fz;
    register __vec2x32float__ fxy, frac, scdel, sc_neg;
    register u32 idx, pTblX, pTblY;

    ASM (
        ps_merge00 fxy, fx, fy
        ps_merge00 idxmax, idxmax, idxmax
        ps_abs     abs_fxy, fxy
        ps_neg     neg_idxmax, idxmax
        ps_sub     c_zero, idxmax, idxmax
        ps_cmpu0   cr0, abs_fxy, idxmax
        ble        fx_reduced
    fx_loop:
        ps_sum0    abs_fxy, abs_fxy, abs_fxy, neg_idxmax
        ps_cmpu0   cr0, abs_fxy, idxmax
        bgt        fx_loop
    fx_reduced:
        ps_cmpu1   cr0, abs_fxy, idxmax
        ble        fy_reduced
        ps_merge10 abs_fxy, abs_fxy, abs_fxy
    fy_loop:
        ps_sum0    abs_fxy, abs_fxy, abs_fxy, neg_idxmax
        ps_cmpu0   cr0, abs_fxy, idxmax
        bgt        fy_loop
        ps_merge10 abs_fxy, abs_fxy, abs_fxy
    fy_reduced:
        psq_st     abs_fxy, 0x8(r1), 0, 3
        psq_l      frac, 0x8(r1), 0, 3
        fabs       abs_fz, fz
        lwz        idx, work
        fcmpu      cr0, abs_fz, idxmax
        ble        fz_reduced
    fz_loop:
        fsubs      abs_fz, abs_fz, idxmax
        fcmpu      cr0, abs_fz, idxmax
        bgt        fz_loop
    fz_reduced:
        psq_st     abs_fz, 0x8(r1), 1, 3
        rlwinm     pTblX, idx, 20, 20, 27
        add        pTblX, pTbl, pTblX
        ps_sub     frac, abs_fxy, frac
        psq_l      abs_fxy, 0x0(pTblX), 0, 0
        rlwinm     pTblY, idx, 4, 20, 27
        psq_l      scdel, 0x8(pTblX), 0, 0
        ps_cmpu0   cr0, fxy, c_zero
        add        pTblY, pTbl, pTblY
        ps_madds0  idxmax, scdel, frac, abs_fxy
        psq_l      abs_fxy, 0x0(pTblY), 0, 0
        psq_l      scdel, 0x8(pTblY), 0, 0
        lhz        idx, work
        bge        fx_positive
        ps_neg     sc_neg, idxmax
        ps_merge01 idxmax, sc_neg, idxmax
    fx_positive:
        ps_madds1  neg_idxmax, scdel, frac, abs_fxy
        psq_l      frac, 0x8(r1), 1, 3
        rlwinm     idx, idx, 4, 20, 27
        ps_cmpu1   cr0, fxy, c_zero
        add        pTblX, pTbl, idx
        fsubs      frac, abs_fz, frac
        psq_l      abs_fxy, 0x0(pTblX), 0, 0
        psq_l      scdel, 0x8(pTblX), 0, 0
        bge        fy_positive
        ps_neg     sc_neg, neg_idxmax
        ps_merge01 neg_idxmax, sc_neg, neg_idxmax
    fy_positive:
        fcmpu      cr0, fz, c_zero
        ps_madds0  c_zero, scdel, frac, abs_fxy
        bge        fz_positive
        ps_neg     sc_neg, c_zero
        ps_merge01 c_zero, sc_neg, c_zero
    fz_positive:
        ps_neg     fz, idxmax
        ps_muls1   abs_fz, c_zero, neg_idxmax
        ps_sub     frac, idxmax, idxmax
        ps_merge10 fz, fz, idxmax
        ps_merge10 fxy, abs_fz, abs_fz
        ps_muls0   abs_fxy, idxmax, c_zero
        psq_st     frac, 0x2c(pMtx), 1, 0
        ps_muls0   scdel, fz, c_zero
        psq_st     fxy, 0x0(pMtx), 1, 0
        ps_muls1   fxy, idxmax, c_zero
        ps_muls1   c_zero, fz, c_zero
        ps_madds0  fxy, fxy, neg_idxmax, scdel
        ps_neg     c_zero, c_zero
        psq_st     fxy, 0x4(pMtx), 0, 0
        ps_merge00 fxy, frac, abs_fz
        psq_st     fxy, 0xc(pMtx), 0, 0
        ps_madds0  fxy, abs_fxy, neg_idxmax, c_zero
        psq_st     fxy, 0x14(pMtx), 0, 0
        ps_neg     fxy, neg_idxmax
        ps_merge00 fxy, frac, fxy
        psq_st     fxy, 0x1c(pMtx), 0, 0
        ps_muls1   fxy, idxmax, neg_idxmax
        psq_st     fxy, 0x24(pMtx), 0, 0
    )

    return pMtx;
}

// MTX34Add — retail is a pure six-pair PS load/add/store kernel (no frame,
// no scalar tails) with a software-pipelined schedule: the loads of row N+1
// precede the store of row N.  Scalar fallback in math_types.cpp is guarded to
// non-MWCC / NONMATCHING builds.
asm MTX34* MTX34Add(register MTX34* pOut, register const MTX34* pA, register const MTX34* pB) {
    nofralloc
    psq_l      f0, 0x0(r4), 0, 0
    psq_l      f1, 0x0(r5), 0, 0
    ps_add     f2, f0, f1
    psq_l      f0, 0x8(r4), 0, 0
    psq_l      f1, 0x8(r5), 0, 0
    psq_st     f2, 0x0(r3), 0, 0
    ps_add     f2, f0, f1
    psq_l      f0, 0x10(r4), 0, 0
    psq_l      f1, 0x10(r5), 0, 0
    psq_st     f2, 0x8(r3), 0, 0
    ps_add     f2, f0, f1
    psq_l      f0, 0x18(r4), 0, 0
    psq_l      f1, 0x18(r5), 0, 0
    psq_st     f2, 0x10(r3), 0, 0
    ps_add     f2, f0, f1
    psq_l      f0, 0x20(r4), 0, 0
    psq_l      f1, 0x20(r5), 0, 0
    psq_st     f2, 0x18(r3), 0, 0
    ps_add     f2, f0, f1
    psq_l      f0, 0x28(r4), 0, 0
    psq_l      f1, 0x28(r5), 0, 0
    psq_st     f2, 0x20(r3), 0, 0
    ps_add     f2, f0, f1
    psq_st     f2, 0x28(r3), 0, 0
    blr
}

// MTX34Mult (scalar factor) — retail scales all six paired rows by the f32
// factor in f1 with the same software-pipelined schedule (the row N+1 load
// precedes the row N store).  Scalar fallback in math_types.cpp is guarded to
// non-MWCC / NONMATCHING builds.
asm MTX34* MTX34Mult(register MTX34* pOut, register const MTX34* pIn, register f32 factor) {
    nofralloc
    psq_l      f0, 0x0(r4), 0, 0
    ps_muls0   f2, f0, f1
    psq_l      f0, 0x8(r4), 0, 0
    psq_st     f2, 0x0(r3), 0, 0
    ps_muls0   f2, f0, f1
    psq_l      f0, 0x10(r4), 0, 0
    psq_st     f2, 0x8(r3), 0, 0
    ps_muls0   f2, f0, f1
    psq_l      f0, 0x18(r4), 0, 0
    psq_st     f2, 0x10(r3), 0, 0
    ps_muls0   f2, f0, f1
    psq_l      f0, 0x20(r4), 0, 0
    psq_st     f2, 0x18(r3), 0, 0
    ps_muls0   f2, f0, f1
    psq_l      f0, 0x28(r4), 0, 0
    psq_st     f2, 0x20(r3), 0, 0
    ps_muls0   f2, f0, f1
    psq_st     f2, 0x28(r3), 0, 0
    blr
}

// clang-format on

#endif // __MWERKS__ && !NONMATCHING

#endif // NW4R_MATH_DETAIL_MATH_TYPES_PS_INL
