// kyoshin/cf/code_8016F2E0: reload-state globals and the map-reload
// scheduler (timer seeding, bdat range/candidate checks, save/load of the
// reload info). A separate retail TU from CfResReloadImpl: its own .sdata2
// pool (starting at the 8-aligned 0x806676B0), @stringBase0 (.rodata
// 0x80503140), .sbss globals and the trailing static initializer.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/object/CfObjectMoveApi.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"  // CfObjectMove_setAnimModeArgs (owner decl)
#include "kyoshin/cf/object/CfObjectActor.hpp"  // CActorParam_getScale on the owning actor
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"  // real owner of parent+0x98 (vfunc64/vfunc88)
#include "kyoshin/cf/IResInfo.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)

void* memset(void*, int, unsigned long);

// Reload-state globals owned by this unit (.sbss / .sdata2). Defined here so
// MWCC knows their addresses (enables load/store reordering like retail).
u16 sReloadCount;
u16 sReloadAreaId;
u16 sReloadSubId;
u16 sReloadParam1;
u16 sReloadType;
float sReloadTimer;
u16 sReloadLocationChanged;

u16 getReloadParam0() { return sReloadCount; }

extern "C" void updateReloadFloat(short param_1)
{
    sReloadCount = param_1;
    sReloadTimer = 120.0f * gCfTFrameRate;
}

// Refreshes the reload timer globals for a given type: stores the type,
// seeds the reload counter (either a fixed 1 with a constant timer, or a
// BDAT-derived value via calcReloadPrm), then picks the delay float by the
// same flag/selector logic as getReloadDelay and drives the two sound slots.
extern "C" void seedReloadTmr(u32 type) {
    sReloadType = (u16)type;
    if ((type & 0xFFFF) == 0) {
        sReloadCount = 1;
        sReloadTimer = 120.0f * gCfTFrameRate;
    } else {
        u16 v;
        // Cast through the stub so the -ipa inliner cannot fold the call.
        ((u16(*)(u16, u16, u16, u16*, u16*))calcReloadPrm)(
            sReloadType, 0x64, (u16)CfT_DispatchFrameCounts(), &v, &sReloadCount);
        // u16 -> float via the 2^52 double-magic trick.
        sReloadTimer = (f32)v * gCfTFrameRate;
    }
    float delay;
    if (gmGameFlags & 0x00400000) {
        goto defdelay;
    }
    if ((gmGameFlags & 0x02000000) || (gmGameFlags & 0x400)) {
    defdelay:
        delay = 1.0f;
    } else {
        int sel = 0;
        u16 p = sReloadType;
        if (p == 1) {
            sel = 0x65;
        } else if (p == 2) {
            sel = 0x66;
        }
        int ok = 0;
        if (sel != 0) {
            if (BattleWork_CheckEffectTableReady(sel) != 0) {
                ok = 1;
            }
        }
        if (ok != 0) {
            delay = 0.7f;
        } else {
            delay = 1.0f;
        }
    }
    MenuSnd_PushSlotVolume_896C(0, 0, delay, 2.0f);
    MenuSnd_PushSlotVolume_896C(1, 0, delay, 2.0f);
}

u16 getReloadParam2() { return sReloadType; }

u16 getReloadParam1() { return sReloadParam1; }

// Initializes a 0x10-byte struct from global reload params
void initReloadInfoStruct(void* self) {
    unsigned char* p = static_cast<unsigned char*>(self);
    memset(self, 0, 0x10);
    *reinterpret_cast<float*>(p + 0x0) = sReloadTimer;
    *reinterpret_cast<unsigned short*>(p + 0x4) = sReloadCount;
    *reinterpret_cast<unsigned short*>(p + 0x6) = sReloadParam1;
    *reinterpret_cast<unsigned short*>(p + 0xC) = sReloadType;
    *reinterpret_cast<unsigned short*>(p + 0x8) = sReloadAreaId;
    *reinterpret_cast<unsigned short*>(p + 0xA) = sReloadSubId;
}

// Reads a 0x10-byte reload-info struct back into the reload-state globals
// (inverse of initReloadInfoStruct) and clears sReloadLocationChanged. Loads are
// assigned in retail order; declarations are reversed to steer MWCC's
// register colors toward retail's descending r7..r3.
extern "C" void loadReloadInfo(cf::ReloadInfo* p) {
    f32 v0;
    u16 v5, v4, v3, v2, v1;
    v0 = p->field_00;
    v1 = p->field_04;
    v2 = p->field_06;
    v3 = p->field_0C;
    v4 = p->field_08;
    v5 = p->field_0A;
    sReloadTimer = v0;
    sReloadCount = v1;
    sReloadParam1 = v2;
    sReloadType = v3;
    sReloadAreaId = v4;
    sReloadSubId = v5;
    sReloadLocationChanged = 0;
}

// Clears the reload-state globals.
void clearReloadGlobals() {
    f32 f = 0.0f;
    sReloadCount = 0;
    sReloadAreaId = 0;
    sReloadSubId = 0;
    sReloadParam1 = 0;
    sReloadTimer = f;
    sReloadType = 0;
    sReloadLocationChanged = 0;
}

extern "C" void updateReloadTypeState(u16 areaId, u16 subId) {
    extern u16 sReloadAreaId;
    extern u16 sReloadSubId;
    extern u16 sReloadLocationChanged;
    if (sReloadAreaId == areaId && sReloadSubId == subId) {
        sReloadLocationChanged &= 0xFFFE;
    } else {
        sReloadLocationChanged |= 0x1;
    }
    sReloadTimer = 0.0f;
    sReloadAreaId = areaId;
    sReloadSubId = subId;
}

// Position vector view with the loop-operator -= so MWCC PS-vectorizes the
// component subtract into psq_l/ps_sub pairs (same idiom as the matched
// proximity check in code_800B06A4.cpp).
struct ReloadPosVec {
    float v[3];
    ReloadPosVec& operator-=(const ReloadPosVec& rhs) {
        for (int i = 0; i < 3; i++) {
            v[i] -= rhs.v[i];
        }
        return *this;
    }
};

// name-guess: the retail string pool starts with an orphan "NONE" literal that has no surviving text reference; likely a dead-stripped debug-name helper. A real non-static function keeps MWCC's pool order while the linker drops the function itself.
const char* CfResReloadImpl_debugTypeName() { return "NONE"; }

// Reload-distance check: reads three s16-derived floats plus a u16-derived
// radius from the BDAT table (two column sets selected by arg2), returns 1
// when the radius is non-positive or the horizontal distance between the
// self position and the point falls inside the radius. The y-difference is
// checked separately (from the raw positions) after the horizontal test.
// Conversions use plain casts so MWCC emits its native stw-spill/lha/xoris/
// lfd/fsubs/stfs int->float sequence (the manual 2^52 union form schedules
// worse here); the cast constants land as TU-local @N pool labels - known
// §7i residual.
int reloadInRange(cf::CfResReloadImpl* self, u32 arg2, int arg3) {
    void* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)gCurFldMapRow;
    f32 vals[3];
    f32 radius;
    // Distinct named locals per column: retail keeps four descending stack
    // slots per branch (0x24/0x20/0x1c/0x18), so each call result needs its
    // own variable.
    u32 c0;
    u32 c1;
    u32 c2;
    u32 cr;
    if (arg2 == 2) {
        c0 = getBdatStringColumnValue(bdat, "wb_size_X", row);
        vals[0] = (f32)(s16)(u16)c0;
        c1 = getBdatStringColumnValue(bdat, "wb_size_Y", row);
        vals[1] = (f32)(s16)(u16)c1;
        c2 = getBdatStringColumnValue(bdat, "wb_size_Z", row);
        vals[2] = (f32)(s16)(u16)c2;
        cr = getBdatStringColumnValue(bdat, "wb_radius", row);
        radius = (f32)(u16)cr;
    } else {
        c0 = getBdatStringColumnValue(bdat, "wa_size_X", row);
        vals[0] = (f32)(s16)(u16)c0;
        c1 = getBdatStringColumnValue(bdat, "wa_size_Y", row);
        vals[1] = (f32)(s16)(u16)c1;
        c2 = getBdatStringColumnValue(bdat, "wa_size_Z", row);
        vals[2] = (f32)(s16)(u16)c2;
        cr = getBdatStringColumnValue(bdat, "wa_radius", row);
        radius = (f32)(u16)cr;
    }
    if (radius <= ml::epsilon) {
        return 1;
    }
    if (arg3 != 0) {
        radius -= 10.0f;
    }
    ReloadPosVec delta = *(ReloadPosVec*)self;
    delta -= *(ReloadPosVec*)vals;
    if ((double)delta.v[0] * delta.v[0] + (double)delta.v[2] * delta.v[2] >=
        (double)radius * radius) {
        return 0;
    }
    if ((f32)__fabs((double)((f32*)self)[1] - vals[1]) >= radius) {
        return 0;
    }
    return 1;
}

// Checks the reload progression against the BDAT table: reads the column
// values for the type, compares them against the game-manager counter, and
// reports whether the current flag byte matches the type's expected bit
// mask (4 for type 1, 0x10 otherwise). Returns 2 on out-of-range.
int isReloadReady(u32 type) {
    void* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)gCurFldMapRow;
    u16 gm = (u16)cf::CfGameManager::getQueuedFileEventCount();
    u16 a;
    u16 b;
    if (type == 1) {
        a = (u16)getBdatStringColumnValue(bdat, "a_S_FLG_MIN", row);
        b = (u16)getBdatStringColumnValue(bdat, "a_S_FLG_MAX", row);
    } else if (type == 2) {
        a = (u16)getBdatStringColumnValue(bdat, "b_S_FLG_MIN", row);
        b = (u16)getBdatStringColumnValue(bdat, "b_S_FLG_MAX", row);
    } else {
        a = 0;
        b = 0;
    }
    if (gm < a) {
        return 2;
    }
    if (a == 0 && b == 0) {
        return 2;
    }
    if (a > gm) {
        return 2;
    }
    if (gm > b) {
        return 2;
    }
    u8 v = (u8)getBdatStringColumnValue(bdat, "mapATR", row);
    u32 mask = (type == 1) ? 0x4 : 0x10;
    return (v & mask) == 0 ? 1 : 0;
}

// Reads a BDAT column (table ::cf::CfBdat::spFldMapListFileData, row (u16)gCurFldMapRow) and
// returns whether the low byte's bit pattern matches the given sub-type:
// bit 0 -> 1, bit pair 1-2 -> sub 1, 3-4 -> sub 2, 5-6 -> sub 3, 7-8 -> sub 4.
// The column name depends on the type field (2 picks a different column).
int testReloadSub(u32 type, int sub) {
    char* col;
    if (type == 2) {
        col = "wb_time";
    } else {
        col = "wa_time";
    }
    u16 v = (u16)getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, col, (u16)gCurFldMapRow);
    if (v & 1) {
        return 1;
    }
    if ((v & 0x6) && sub == 1) {
        return 1;
    }
    if ((v & 0x18) && sub == 2) {
        return 1;
    }
    if ((v & 0x60) && sub == 3) {
        return 1;
    }
    if ((v & 0x180) && sub == 4) {
        return 1;
    }
    return 0;
}

// Computes reload parameters for a resource type: reads four BDAT columns
// (the column offset depends on whether the type is 2), returns the byte
// value of the first column (optionally boosted by 5/10 when the type's
// bit-pair matches arg3) and writes the second-column*10 product (or a magic
// constant / random-window value) to out1. out2 receives the fourth column.
// Column pointers are computed as "default then overwrite" so MWCC emits the
// speculative addi before the cmplwi/bne pair like retail. Each call result
// gets a full-word store through a byte buffer (retail stw slot + lbz/lhz
// reload); the halfword view of slot 3 is re-read per test because the
// *out1/*out2 pointer stores may alias it, so MWCC cannot cache it.
int calcReloadPrm(u32 type, u32 arg2, int arg3, u16* out1, u16* out2) {
    void* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)gCurFldMapRow;
    char* c1;
    if (type == 2) {
        c1 = "wb_pop_rate";
    } else {
        c1 = "wa_pop_rate";
    }

    u8 s1[4];
    *(u32*)s1 = getBdatStringColumnValue(bdat, c1, row);
    u8 v1 = s1[0];

    char* c2;
    if (type == 2) {
        c2 = "wb_end_time";
    } else {
        c2 = "wa_end_time";
    }
    u8 s2[4];
    *(u32*)s2 = getBdatStringColumnValue(bdat, c2, row);
    u8 v2 = s2[0];

    char* c3;
    if (type == 2) {
        c3 = "wb_time";
    } else {
        c3 = "wa_time";
    }
    u8 s3[4];
    *(u32*)s3 = getBdatStringColumnValue(bdat, c3, row);

    char* c4;
    if (type == 2) {
        c4 = "wb_type";
    } else {
        c4 = "wa_type";
    }
    u8 s4[4];
    *(u32*)s4 = getBdatStringColumnValue(bdat, c4, row);

    u16 m16 = v2 * 10;
    *out2 = s4[0];
    *out1 = m16;

    // halfword re-reads of the slot-3 word, one per flag test
#define V3 (*(u16*)s3)
    if ((V3 & 0x600) && arg2 < 3) {
        u16 big = 0x168;
        if (V3 & 0x200) {
            big = 0x2d0;
        }
        *out1 = big;
        return 0x64;
    }
    if ((V3 & 0x6) && arg3 == 1) {
        int bump = 0x5;
        if (V3 & 0x4) {
            bump = 0xa;
        }
        v1 += bump;
    } else if ((V3 & 0x18) && arg3 == 2) {
        int bump = 0x5;
        if (V3 & 0x10) {
            bump = 0xa;
        }
        v1 += bump;
    } else if ((V3 & 0x60) && arg3 == 3) {
        int bump = 0x5;
        if (V3 & 0x40) {
            bump = 0xa;
        }
        v1 += bump;
    } else if ((V3 & 0x180) && arg3 == 4) {
        int bump = 0x5;
        if (V3 & 0x80) {
            bump = 0xa;
        }
        v1 += bump;
    }
#undef V3
    *out1 = (u16)(m16 - ml::math::mtRand(m16 / 6));
    return v1;
}

// Searches up to *counter reload candidates for one whose delay window fits
// the current state: picks a random offset (mtRand) and queries the reload
// helper, then validates the candidate against the type check (isReloadReady)
// and the 64288-flag state. On success writes the reload info to out1..out3
// and returns the candidate delay; on exhaustion resets to 0xB4 and returns 1.
u16 getReloadCand(cf::CfResReloadImpl* self, u16* out1, u16* counter, u16* out2,
                  u16* out3) {
    u16 f0;
    u16 initial = *counter;
    if (::cf::CfBdat::spFldMapListFileData != 0) {
        u16 rnd = (u16)CfT_DispatchFrameCounts();
        // Two separate reads: retail keeps both SDA loads back to back
        // (first feeds the odd-bit test, second the even-mask clear).
        u16 f0raw = sReloadLocationChanged;
        f0 = f0raw & 1;
        u16 masked = sReloadLocationChanged & 0xFFFE;
        sReloadLocationChanged = masked;
        u16 mrand = (u16)ml::math::mtRand(0x64);
        *counter = 2;
        while (*counter >= 1) {
            int typeRet;
            u16 mrand2;
            u16 spA;
            u16 spB;
            if (((int(*)(cf::CfResReloadImpl*, u16, int))reloadInRange)(
                    self, *counter, 1) == 0) {
                goto dec;
            }
            typeRet = isReloadReady(*counter);
            if (typeRet == 0) {
                goto dec;
            }
            mrand2 = (u16)ml::math::mtRand(0x64);
            u16 ret;
            ret =
                ((u16(*)(u16, u16, u16, u16*, u16*))calcReloadPrm)(
                    *counter, mrand, rnd, &spA, &spB);
            u16 spBv = (u16)spB;
            if (spBv == 0) {
                goto dec;
            }
            if (ret == 0x64) {
                mrand2 = mrand;
            }
            u16 sel = ret;
            if (typeRet == 1) {
                sel = 0x64;
            } else if (f0 != 0) {
                if (spBv == sReloadCount) {
                    sel = 0x64;
                }
            } else if (*counter == initial) {
                goto dec;
            }
            if (mrand2 >= sel) {
                goto dec;
            }
            *out1 = (u16)spA;
            *out2 = mrand2;
            *out3 = sel;
            return (u16)spB;
        dec:
            (*counter)--;
        }
    }
    *counter = 0;
    *out2 = 0;
    *out3 = 0;
    *out1 = 0xB4;
    return 1;
}

// Returns a delay/timer float: two flag checks against gmGameFlags
// short-circuit to the default; otherwise the value depends on
// sReloadType (1 -> 0x65, 2 -> 0x66) passing through BattleWork_CheckEffectTableReady.
float getReloadDelay() {
    // Both true-paths share one 'delay = B4' block. Retail issues a separate
    // SDA load of gmGameFlags for the bit-25/10 merge, so the first test
    // reads its own copy.
    float delay;
    // Two hoisted reads (first volatile so they cannot be merged); retail
    // issues both SDA loads up front, testing bit 22 from the first.
    u32 chkA = *(volatile u32*)&gmGameFlags;
    u32 chkB = gmGameFlags;
    if ((chkA & 0x00400000) ||
        ((chkB & 0x02000000) | (chkB & 0x400))) {
        delay = 1.0f;
    } else {
        int sel = 0;
        u16 p = sReloadType;
        if (p == 1) {
            sel = 0x65;
        } else if (p == 2) {
            sel = 0x66;
        }
        int ok = 0;
        if (sel != 0) {
            if (BattleWork_CheckEffectTableReady(sel) != 0) {
                ok = 1;
            }
        }
        if (ok != 0) {
            delay = 0.7f;
        } else {
            delay = 1.0f;
        }
    }
    return delay;
}

// Main reload driver: when the type check (isReloadReady) reports 1, refresh
// the reload-count global from the BDAT column for the current type; otherwise
// tick the timer float and, once it expires, run the candidate search
// (getReloadCand), convert the result to the timer and drive the sound slots.
void runReloadMain(cf::CfResReloadImpl* self) {
    int typeRet = isReloadReady(sReloadType);
    if (typeRet == 1) {
        u16 p = sReloadType;
        u16 row = (u16)gCurFldMapRow;
        void* bdat = ::cf::CfBdat::spFldMapListFileData;
        char* col = "wa_type";
        if (p == 2) {
            col = "wb_type";
        }
        // Full-word store of the call result to the stack, then byte reload:
        // retail emits stw/lbz instead of folding the mask.
        u8 bytes[4];
        *(u32*)bytes = getBdatStringColumnValue(bdat, col, row);
        sReloadCount = bytes[0];
        return;
    }
    // Compound -=: ties the subtract to the store so the stfs lands ahead
    // of the compare like retail.
    sReloadTimer -= CfT_PlayTimeGet();
    if (sReloadTimer > 0.0f) {
        u16 p = sReloadType;
        if (p == 0) {
            return;
        }
        // (p + 0x10000 - 1) & 0xFFFF <= 1 lowers to retail's addis/subi pair.
        u32 pw = p + 0x10000;
        if ((u16)(pw - 1) <= 1 && reloadInRange(self, p, 0) == 0) {
            sReloadTimer = 0.0f;
            return;
        }
        u16 rnd = (u16)CfT_DispatchFrameCounts();
        u16 r = (u16)testReloadSub(sReloadType, rnd);
        if (r == 0 || typeRet == 0) {
            u16 o1;
            u16 o3;
            u16 o2;
            u16 ret = getReloadCand(self, &o1, &sReloadType, &o2, &o3);
            // Two SDA loads of gmGameFlags stay unmerged around the count
            // store.
            u32 chkA = gmGameFlags;
            sReloadCount = ret;
            u32 chkB = gmGameFlags;
            sReloadTimer = (f32)o1 * gCfTFrameRate;
            float delay;
            if ((chkA & 0x00400000) || ((chkB & 0x02000000) | (chkB & 0x400))) {
                delay = 1.0f;
            } else {
                int sel = 0;
                u16 p2 = sReloadType;
                if (p2 == 1) {
                    sel = 0x65;
                } else if (p2 == 2) {
                    sel = 0x66;
                }
                int ok = 0;
                if (sel != 0) {
                    if (BattleWork_CheckEffectTableReady(sel) != 0) {
                        ok = 1;
                    }
                }
                if (ok != 0) {
                    delay = 0.7f;
                } else {
                    delay = 1.0f;
                }
            }
            MenuSnd_PushSlotVolume_896C(0, 0, delay, 2.0f);
            MenuSnd_PushSlotVolume_896C(1, 0, delay, 2.0f);
        }
    }
}

// Weather column names read by updateReloadP1 for reload type 0, indexed by
// the frame-count dispatch slot (the short literals land in .sdata2).
const char* lbl_eu_80531068[] = {"", "wind_M", "wind_D", "wind_E", "wind_N", NULL};

// Refreshes the reload param 1 global (sReloadParam1) from the BDAT table
// when a table is loaded: the column is selected by sReloadType
// (0 -> table lbl_eu_80531068 indexed by CfT_DispatchFrameCounts, 1 -> +0xDC string,
// 2 -> +0xE4 string). Then forwards the object to runReloadMain.
extern "C" void updateReloadP1(cf::CfResReloadImpl* self) {
    void* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)gCurFldMapRow;
    if (bdat != 0) {
        u16 p = sReloadType;
        // Each branch owns its own result local: retail spills the three
        // call results to separate stack slots (0x8/0xc/0x10). The u32 ->
        // bytes[0] spill/reload forces the retail `stw r3,N(r1); lbz`
        // shape instead of a folded rlwinm.
        if (p == 0) {
            u32 v = getBdatStringColumnValue(
                bdat, lbl_eu_80531068[(u16)CfT_DispatchFrameCounts()], row);
            u8 bytes[4];
            *(u32*)bytes = v;
            sReloadParam1 = bytes[0];
        } else if (p == 1) {
            u32 v = getBdatStringColumnValue(bdat, "wind_WA", row);
            u8 bytes[4];
            *(u32*)bytes = v;
            sReloadParam1 = bytes[0];
        } else if (p == 2) {
            u32 v = getBdatStringColumnValue(bdat, "wind_WB", row);
            u8 bytes[4];
            *(u32*)bytes = v;
            sReloadParam1 = bytes[0];
        }
    }
    runReloadMain(self);
}

// --- hard-symbol stubs (scaffold_hard_symbols) ---
extern "C" void sinit_8016ED44() {
    extern unsigned short sReloadLocationChanged;
    sReloadLocationChanged = 0;
}
