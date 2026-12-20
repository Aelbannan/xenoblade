/**
 * monolib code_804DEDA8 - isolated Gekko paired-single backend for the
 * colour-tint and colour-anim kernels.
 *
 * Isolated PS backend under PLAN.md §17.6 ("Isolated MWCC Gekko paired-single
 * backend"). Included ONLY by code_804DEDA8.cpp.
 *
 * The retail tint step dequantises the item's RGBA bytes (+0x1C) two at a
 * time through GQR2 (the OS u8 fast-cast quantiser), multiplies each pair by
 * the item's rate quad (+0x0C) and, when given, by the caller's tint colour,
 * and stores the pairs into a float colour. CSchedAnimItem::AdvanceColor10 (target
 * us-804e6ef8) lerps four u16 colour channels at entry +0x04 toward the
 * frame-span element using GQR3 u16 pair loads, ps_sub and ps_madds0 with the
 * scalar rate, then quantises each pair to u8 through GQR2 into the item's
 * colour bytes. MWCC never emits quantised psq_l/psq_st or paired arithmetic
 * from C++ (there is no u8/u16-pair builtin and the -O4,p scalar path keeps
 * lbz/fcfid-style conversions), so only these kernels are asm; the prologue,
 * clamps, calls and control flow stay in C++.
 *
 * Opcode set: psq_l (pair W=0, GQR0, GQR2 and GQR3), ps_mul, ps_sub,
 * ps_madds0, psq_st (pair W=0, GQR0 and GQR2).
 * Guard: __MWERKS__ && !NONMATCHING (Wii/MWCC matching build only).
 * Fallback: the scalar per-channel multiply/lerp below (numerically
 * equivalent; GQR2/GQR3 are the unscaled u8/u16 quantisers set up by
 * OSInitFastCast).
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

// Lerp entry u16 colour pair a[0..1] / b[0..1] at `rate` and quantise to two
// u8 item bytes: GQR3 pair load, ps_sub, ps_madds0, GQR2 pair store.
static inline void SchedAnim_AdvanceColor10PS(register const CEntryColor10* a,
                                              register const CEntryColor10* b,
                                              register f32 rate,
                                              CSchedAnimItem* item) {
    u8 tmp[4];
    register u8* ptmp = tmp;
    register f32 vb, va;
    register u8 c3, c1, c0, c2;
    asm {
        psq_l va, 4(a), 0, 3
        psq_l vb, 4(b), 0, 3
        ps_sub vb, vb, va
        ps_madds0 va, vb, rate, va
        psq_st va, 0(ptmp), 0, 2
        lbz c0, 0(ptmp)
        lbz c1, 1(ptmp)
        psq_l va, 8(a), 0, 3
        psq_l vb, 8(b), 0, 3
        ps_sub vb, vb, va
        ps_madds0 va, vb, rate, va
        psq_st va, 0(ptmp), 0, 2
        lbz c2, 0(ptmp)
        lbz c3, 1(ptmp)
    }
    item->mByte1C = c0;
    item->mByte1D = c1;
    item->mByte1E = c2;
    item->mByte1F = c3;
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

static inline void SchedAnim_AdvanceColor10PS(const CEntryColor10* a,
                                              const CEntryColor10* b, f32 rate,
                                              CSchedAnimItem* item) {
    item->mByte1C = (u8)(a->mChannel[0] + rate * (b->mChannel[0] - a->mChannel[0]));
    item->mByte1D = (u8)(a->mChannel[1] + rate * (b->mChannel[1] - a->mChannel[1]));
    item->mByte1E = (u8)(a->mChannel[2] + rate * (b->mChannel[2] - a->mChannel[2]));
    item->mByte1F = (u8)(a->mChannel[3] + rate * (b->mChannel[3] - a->mChannel[3]));
}

#endif

#endif // MONOLIB_CORE_CODE_804DEDA8_PS_INL
