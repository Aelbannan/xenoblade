/**
 * monolib code_804DEDA8 - isolated Gekko paired-single backend for the
 * colour-tint kernel used by CSchedAnimItem::TintColor.
 *
 * Isolated PS backend under PLAN.md §17.6 ("Isolated MWCC Gekko paired-single
 * backend"). Included ONLY by code_804DEDA8.cpp.
 *
 * The retail tint step dequantises the item's RGBA bytes (+0x1C) two at a
 * time through GQR2 (the OS u8 fast-cast quantiser), multiplies each pair by
 * the item's rate quad (+0x0C) and, when given, by the caller's tint colour,
 * and stores the pairs into a float colour. MWCC never emits quantised
 * psq_l/ps_mul from C++ (there is no u8-pair builtin and the -O4,p scalar
 * path keeps lbz/fcfid-style conversions), so only this kernel is asm; the
 * prologue, clamps, calls and the float-to-byte stores stay in C++.
 *
 * Opcode set: psq_l (pair W=0, GQR0 and GQR2), ps_mul, psq_st (pair W=0).
 * Guard: __MWERKS__ && !NONMATCHING (Wii/MWCC matching build only).
 * Fallback: the scalar per-channel multiply below (numerically equivalent;
 * GQR2 is the unscaled u8 quantiser set up by OSInitFastCast).
 */

#ifndef MONOLIB_CORE_CODE_804DEDA8_PS_INL
#define MONOLIB_CORE_CODE_804DEDA8_PS_INL

#if defined(__MWERKS__) && !defined(NONMATCHING)

// clang-format off

// out = bytes(item+0x1C) * rate(item+0x0C) * tint, as two RGBA pairs.
static inline void SchedAnim_TintMulPS(register const CSchedAnimItem* item,
                                       register const ml::CCol4* tint,
                                       register ml::CCol4* out) {
    register f32 mul;
    register f32 rate;
    register f32 col;
    asm {
        psq_l   col, 0x1C(item), 0, 2
        psq_l   rate, 0x0C(item), 0, 0
        psq_l   mul, 0x0(tint), 0, 0
        ps_mul  col, col, rate
        ps_mul  col, col, mul
        psq_st  col, 0x0(out), 0, 0
        psq_l   col, 0x1E(item), 0, 2
        psq_l   rate, 0x14(item), 0, 0
        psq_l   mul, 0x8(tint), 0, 0
        ps_mul  col, col, rate
        ps_mul  col, col, mul
        psq_st  col, 0x8(out), 0, 0
    }
}

// out = bytes(item+0x1C) * rate(item+0x0C), as two RGBA pairs.
static inline void SchedAnim_RateMulPS(register const CSchedAnimItem* item,
                                       register ml::CCol4* out) {
    register f32 rate;
    register f32 col;
    asm {
        psq_l   col, 0x1C(item), 0, 2
        psq_l   rate, 0x0C(item), 0, 0
        ps_mul  col, col, rate
        psq_st  col, 0x0(out), 0, 0
        psq_l   col, 0x1E(item), 0, 2
        psq_l   rate, 0x14(item), 0, 0
        ps_mul  col, col, rate
        psq_st  col, 0x8(out), 0, 0
    }
}

// clang-format on

#else

// Scalar fallbacks (PC / NONMATCHING builds).
static inline void SchedAnim_TintMulPS(const CSchedAnimItem* item, const ml::CCol4* tint,
                                       ml::CCol4* out) {
    out->r = item->mByte1C * item->mField0C * tint->r;
    out->g = item->mByte1D * item->mField10 * tint->g;
    out->b = item->mByte1E * item->mField14 * tint->b;
    out->a = item->mByte1F * item->mField18 * tint->a;
}

static inline void SchedAnim_RateMulPS(const CSchedAnimItem* item, ml::CCol4* out) {
    out->r = item->mByte1C * item->mField0C;
    out->g = item->mByte1D * item->mField10;
    out->b = item->mByte1E * item->mField14;
    out->a = item->mByte1F * item->mField18;
}

#endif

#endif // MONOLIB_CORE_CODE_804DEDA8_PS_INL
