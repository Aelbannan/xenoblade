// Paired-single kernels of the colour anim: tint and blend two colour channels at a
// time, converting them through the OS fast-cast quantisers (GQR2 = u8, GQR3 = u16).
// Only the kernels are asm (PLAN.md 17.6); other compilers use the scalar versions.

#ifndef MONOLIB_CORE_CSCHEDANIMCOLOR_PS_INL
#define MONOLIB_CORE_CSCHEDANIMCOLOR_PS_INL

#if defined(__MWERKS__) && !defined(NONMATCHING)

// clang-format off

// out = mRgba * mRate * tint
static inline void SchedAnim_TintMulPS(register const CSchedAnimColor* item,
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

// out = mRgba * mRate
static inline void SchedAnim_RateMulPS(register const CSchedAnimColor* item,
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

// mRgba = a + (b - a) * rate
static inline void SchedAnim_AdvanceColor10PS(register const CSchedEntryColor* a,
                                              register const CSchedEntryColor* b,
                                              register f32 rate,
                                              CSchedAnimColor* item) {
    u8 bytes[4];
    register u8* ptmp = bytes;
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
    item->mKey.mRgba.r = c0;
    item->mKey.mRgba.g = c1;
    item->mKey.mRgba.b = c2;
    item->mKey.mRgba.a = c3;
}

// clang-format on

#else

// Scalar fallbacks (PC / NONMATCHING builds).
static inline void SchedAnim_TintMulPS(const CSchedAnimColor* item, const ml::CCol4* tint,
                                       ml::CCol4* out) {
    out->r = item->mKey.mRgba.r * item->mKey.mRate.r * tint->r;
    out->g = item->mKey.mRgba.g * item->mKey.mRate.g * tint->g;
    out->b = item->mKey.mRgba.b * item->mKey.mRate.b * tint->b;
    out->a = item->mKey.mRgba.a * item->mKey.mRate.a * tint->a;
}

static inline void SchedAnim_RateMulPS(const CSchedAnimColor* item, ml::CCol4* out) {
    out->r = item->mKey.mRgba.r * item->mKey.mRate.r;
    out->g = item->mKey.mRgba.g * item->mKey.mRate.g;
    out->b = item->mKey.mRgba.b * item->mKey.mRate.b;
    out->a = item->mKey.mRgba.a * item->mKey.mRate.a;
}

static inline void SchedAnim_AdvanceColor10PS(const CSchedEntryColor* a,
                                              const CSchedEntryColor* b, f32 rate,
                                              CSchedAnimColor* item) {
    item->mKey.mRgba.r = (u8)(a->mColor[0] + rate * (b->mColor[0] - a->mColor[0]));
    item->mKey.mRgba.g = (u8)(a->mColor[1] + rate * (b->mColor[1] - a->mColor[1]));
    item->mKey.mRgba.b = (u8)(a->mColor[2] + rate * (b->mColor[2] - a->mColor[2]));
    item->mKey.mRgba.a = (u8)(a->mColor[3] + rate * (b->mColor[3] - a->mColor[3]));
}

#endif

#endif // MONOLIB_CORE_CSCHEDANIMCOLOR_PS_INL
