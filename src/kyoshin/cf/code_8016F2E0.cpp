// kyoshin/cf/code_8016F2E0: reload-state globals and the map-reload
// scheduler (timer seeding, bdat range/candidate checks, save/load of the
// reload info). A separate retail TU from CfResReloadImpl: its own .sdata2
// pool (starting at the 8-aligned 0x806676B0), @stringBase0 (.rodata
// 0x80503140), .sbss globals and the trailing static initializer.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_801A929C.hpp"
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
volatile u16 sReloadLocationChanged;  // volatile: getReloadCand re-reads it for the bit-0 clear

u16 getReloadParam0() { return sReloadCount; }

extern "C" void updateReloadFloat(short param_1)
{
    sReloadCount = param_1;
    sReloadTimer = 120.0f * gCfTFrameRate;
}

// Sound-slot fade delay for the current reload type: 1.0 while an event,
// menu or pause flag is up, 0.7 when the type's battle effect table is ready.
// The second flag read is volatile: retail issues two separate gmGameFlags
// loads (bit 22, then the bits 25/10 mask), and the first stays free to be
// scheduled ahead of surrounding stores.
static inline float reloadDelay() {
    float delay;
    u32 chkA = gmGameFlags;
    u32 chkB = *(volatile u32*)&gmGameFlags;
    if ((chkA & 0x00400000) || (chkB & (0x02000000 | 0x400))) {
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
            if (CtrlWork::checkEffectTableReady(sel) != 0) {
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
        u16 frames;
        calcReloadPrm(sReloadType, 100, (u16)CfT_DispatchFrameCounts(), &frames, &sReloadCount);
        sReloadTimer = (f32)frames * gCfTFrameRate;
    }
    float delay = reloadDelay();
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
extern "C" void loadReloadInfo(const cf::ReloadInfo* p) {
    f32 v0;
    u16 v5;
    u16 v4;
    u16 v3;
    u16 v2;
    u16 v1;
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
    if (sReloadAreaId == areaId && sReloadSubId == subId) {
        sReloadLocationChanged &= 0xFFFE;
    } else {
        sReloadLocationChanged |= 0x1;
    }
    sReloadTimer = 0.0f;
    sReloadAreaId = areaId;
    sReloadSubId = subId;
}

// name-guess: the retail string pool starts with an orphan "NONE" literal that has no surviving text reference; likely a dead-stripped debug-name helper. A real non-static function keeps MWCC's pool order while the linker drops the function itself.
const char* CfResReloadImpl_debugTypeName() { return "NONE"; }

// Whether `pos` lies inside the spawn area of reload type `type` (2 ->
// "wb_*", 1 -> "wa_*" columns of the field map list BDAT row): within the
// radius on the XZ plane and within the radius in height of the area centre.
// An area with no radius always passes; `shrink` narrows the radius by 10.
int reloadInRange(const ml::CVec3* pos, u32 type, int shrink) {
    void* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)gCurFldMapRow;
    ml::CVec3 center;
    f32 radius;
    if (type == 2) {
        center.x = BdatValue::toS16(getBdatStringColumnValue(bdat, "wb_size_X", row));
        center.y = BdatValue::toS16(getBdatStringColumnValue(bdat, "wb_size_Y", row));
        center.z = BdatValue::toS16(getBdatStringColumnValue(bdat, "wb_size_Z", row));
        radius = BdatValue::toU16(getBdatStringColumnValue(bdat, "wb_radius", row));
    } else if (type == 1) {
        center.x = BdatValue::toS16(getBdatStringColumnValue(bdat, "wa_size_X", row));
        center.y = BdatValue::toS16(getBdatStringColumnValue(bdat, "wa_size_Y", row));
        center.z = BdatValue::toS16(getBdatStringColumnValue(bdat, "wa_size_Z", row));
        radius = BdatValue::toU16(getBdatStringColumnValue(bdat, "wa_radius", row));
    }
    if (radius <= ml::epsilon) {
        return 1;
    }
    if (shrink != 0) {
        radius -= 10.0f;
    }
    ml::CVec3 diff = *pos - center;
    if (diff.x * diff.x + diff.z * diff.z < radius * radius &&
        (f32)__fabs(pos->y - center.y) < radius) {
        return 1;
    }
    return 0;
}

// Checks reload type `type` (1 -> "a_S_FLG_*", 2 -> "b_S_FLG_*") against the
// story-flag window of the field map list BDAT row. Returns 2 when the queued
// file-event count lies outside [min, max] (or the window is empty); otherwise
// 1 when the map's "mapATR" byte lacks the type's bit (4 for type 1, else
// 0x10), 0 when it has it.
int isReloadReady(u32 type) {
    void* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)gCurFldMapRow;
    u16 gm = (u16)cf::CfGameManager::getQueuedFileEventCount();
    u16 min;
    u16 max;
    if (type == 1) {
        min = BdatValue::toU16(getBdatStringColumnValue(bdat, "a_S_FLG_MIN", row));
        max = BdatValue::toU16(getBdatStringColumnValue(bdat, "a_S_FLG_MAX", row));
    } else if (type == 2) {
        min = BdatValue::toU16(getBdatStringColumnValue(bdat, "b_S_FLG_MIN", row));
        max = BdatValue::toU16(getBdatStringColumnValue(bdat, "b_S_FLG_MAX", row));
    } else {
        max = 0;
        min = 0;
    }
    if (gm < min) {
        return 2;
    }
    if (min == 0 && max == 0) {
        return 2;
    }
    if (min <= gm && gm <= max) {
        u8 atr = BdatValue::toU8(getBdatStringColumnValue(bdat, "mapATR", row));
        u32 mask = (type == 1) ? 0x4 : 0x10;
        return (atr & mask) == 0;
    }
    return 2;
}

// Tests the "time" column flags of the field map list BDAT row for reload type
// `type` (2 -> "wb_time", otherwise "wa_time"): bit 0 always passes; bit pairs
// 1-2, 3-4, 5-6 and 7-8 pass for frame-count slots 1..4.
int testReloadSub(u32 type, int sub) {
    void* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)gCurFldMapRow;
    BdatValue time;
    time.w = getBdatStringColumnValue(bdat, type == 2 ? "wb_time" : "wa_time", row);
    if (time.h & 1) {
        return 1;
    }
    if ((time.h & 0x6) && sub == 1) {
        return 1;
    }
    if ((time.h & 0x18) && sub == 2) {
        return 1;
    }
    if ((time.h & 0x60) && sub == 3) {
        return 1;
    }
    if ((time.h & 0x180) && sub == 4) {
        return 1;
    }
    return 0;
}

// Computes the spawn parameters for reload type `type` (2 -> the "wb_*"
// columns, otherwise "wa_*") from the field map list BDAT row: returns the
// pop rate (+5/+10 when the "time" flags match the frame-count slot arg3),
// writes the type column to out2 and the end time * 10 frames, less a random
// third, to out1. Flags 0x600 with arg2 < 3 instead write a fixed 360/720
// window and return 100.
u16 calcReloadPrm(u32 type, u32 arg2, int arg3, u16* out1, u16* out2) {
    void* bdat = ::cf::CfBdat::spFldMapListFileData;
    u16 row = (u16)gCurFldMapRow;
    BdatValue popRate;
    popRate.w = getBdatStringColumnValue(bdat, type == 2 ? "wb_pop_rate" : "wa_pop_rate", row);
    u16 rate = popRate.b;
    BdatValue endTime;
    endTime.w = getBdatStringColumnValue(bdat, type == 2 ? "wb_end_time" : "wa_end_time", row);
    u16 window = endTime.b;
    BdatValue time;
    time.w = getBdatStringColumnValue(bdat, type == 2 ? "wb_time" : "wa_time", row);
    BdatValue kind;
    kind.w = getBdatStringColumnValue(bdat, type == 2 ? "wb_type" : "wa_type", row);

    window *= 10;
    *out2 = kind.b;
    *out1 = window;

    if ((time.h & 0x600) && arg2 < 3) {
        u16 fixed = 360;
        if (time.h & 0x400) {
            fixed = 720;
        }
        *out1 = fixed;
        return 100;
    }
    if ((time.h & 0x6) && arg3 == 1) {
        int bump = 5;
        if (time.h & 0x4) {
            bump = 10;
        }
        rate += bump;
    } else if ((time.h & 0x18) && arg3 == 2) {
        int bump = 5;
        if (time.h & 0x10) {
            bump = 10;
        }
        rate += bump;
    } else if ((time.h & 0x60) && arg3 == 3) {
        int bump = 5;
        if (time.h & 0x40) {
            bump = 10;
        }
        rate += bump;
    } else if ((time.h & 0x180) && arg3 == 4) {
        int bump = 5;
        if (time.h & 0x100) {
            bump = 10;
        }
        rate += bump;
    }
    *out1 = (u16)(window - ml::math::mtRand(window / 3));
    return rate;
}

// Searches up to *counter reload candidates for one whose delay window fits
// the current state: picks a random offset (mtRand) and queries the reload
// helper, then validates the candidate against the type check (isReloadReady)
// and the 64288-flag state. On success writes the reload info to out1..out3
// and returns the candidate delay; on exhaustion resets to 0xB4 and returns 1.
u16 getReloadCand(const ml::CVec3* pos, u16* out1, u16* counter, u16* out2,
                  u16* out3) {
    u16 f0;
    u16 initial = *counter;
    if (::cf::CfBdat::spFldMapListFileData != 0) {
        u16 rnd = (u16)CfT_DispatchFrameCounts();
        f0 = sReloadLocationChanged & 1;
        sReloadLocationChanged &= 0xFFFE;
        u16 mrand = (u16)ml::math::mtRand(0x64);
        *counter = 2;
        while (*counter >= 1) {
            int typeRet;
            u16 mrand2;
            u16 spA;
            u16 spB;
            if (reloadInRange(pos, *counter, 1) == 0) {
                goto dec;
            }
            typeRet = isReloadReady(*counter);
            if (typeRet == 0) {
                goto dec;
            }
            mrand2 = (u16)ml::math::mtRand(0x64);
            u16 ret = calcReloadPrm(*counter, mrand, rnd, &spA, &spB);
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
// sReloadType (1 -> 0x65, 2 -> 0x66) passing through CtrlWork::checkEffectTableReady.
float getReloadDelay() { return reloadDelay(); }

// Main reload driver: when the type check (isReloadReady) reports 1, refresh
// the reload-count global from the BDAT column for the current type; otherwise
// tick the timer float and, once it expires, run the candidate search
// (getReloadCand), convert the result to the timer and drive the sound slots.
void runReloadMain(const ml::CVec3* pos) {
    int typeRet = isReloadReady(sReloadType);
    if (typeRet == 1) {
        u16 p = sReloadType;
        u16 row = (u16)gCurFldMapRow;
        void* bdat = ::cf::CfBdat::spFldMapListFileData;
        char* col = "wa_type";
        if (p == 2) {
            col = "wb_type";
        }
        sReloadCount = BdatValue::toU8(getBdatStringColumnValue(bdat, col, row));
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
        if ((u16)(pw - 1) <= 1 && reloadInRange(pos, p, 0) == 0) {
            sReloadTimer = 0.0f;
            return;
        }
        u16 rnd = (u16)CfT_DispatchFrameCounts();
        u16 r = (u16)testReloadSub(sReloadType, rnd);
        if (r != 0 && typeRet != 0) {
            return;
        }
    }
    // Timer expired (or the current spawn no longer applies): pick the next
    // reload candidate and re-arm the timer.
    u16 o1;
    u16 o3;
    u16 o2;
    sReloadCount = getReloadCand(pos, &o1, &sReloadType, &o2, &o3);
    sReloadTimer = (f32)o1 * gCfTFrameRate;
    float delay = reloadDelay();
    MenuSnd_PushSlotVolume_896C(0, 0, delay, 2.0f);
    MenuSnd_PushSlotVolume_896C(1, 0, delay, 2.0f);
}

// Weather column names read by updateReloadP1 for reload type 0, indexed by
// the frame-count dispatch slot (the short literals land in .sdata2).
const char* lbl_eu_80531068[] = {"", "wind_M", "wind_D", "wind_E", "wind_N", NULL};

// Refreshes the reload param 1 global (sReloadParam1) from the field map list
// BDAT when it is loaded; the column is selected by sReloadType (0 -> weather
// column for the current frame-count dispatch slot, 1 -> "wind_WA",
// 2 -> "wind_WB").
static inline void readReloadParam1(void* bdat, u16 row) {
    if (bdat != 0) {
        u16 p = sReloadType;
        if (p == 0) {
            sReloadParam1 = BdatValue::toU8(getBdatStringColumnValue(
                bdat, lbl_eu_80531068[(u16)CfT_DispatchFrameCounts()], row));
        } else if (p == 1) {
            sReloadParam1 = BdatValue::toU8(getBdatStringColumnValue(bdat, "wind_WA", row));
        } else if (p == 2) {
            sReloadParam1 = BdatValue::toU8(getBdatStringColumnValue(bdat, "wind_WB", row));
        }
    }
}

// Refreshes sReloadParam1, then forwards the object to runReloadMain.
extern "C" void updateReloadP1(const ml::CVec3* pos) {
    readReloadParam1(::cf::CfBdat::spFldMapListFileData, gCurFldMapRow);
    runReloadMain(pos);
}

// Static initializer for the reload-state flags (.ctors entry).
extern "C" void sinit_8016ED44() {
    sReloadLocationChanged = 0;
}
