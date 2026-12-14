// Auto-scaffolded catalog TU for kyoshin/code_802405F4
// Replace stubs with high-level C/C++ during decomp.

// CMapSelImports.hpp carries a legacy (void*, float) pseudo-import for AnimRewindFrame;
// code_80135FDC.hpp (included below) declares the canonical
// (nw4r::lyt::AnimTransform*, float). Skip the legacy decl so the two
// extern "C" declarations don't clash (10197). Must be defined before any
// header that pulls in CMapSelImports.hpp (code_802405F4.hpp includes it).
#define KYOSHIN_SKIP_CMAPSEL_LEGACY_LAYOUT_IMPORTS
// code_80135FDC.hpp declares ml::epsilon as u32; we need the float
// (.sdata2 epsilon) view, so rename that declaration away.
// (BdatGetU16ByTableKey: CFloorMap.hpp's legacy u32-returning copy moved TU-local
// into CFloorMap.cpp; the canonical u16 decl on code_80135FDC.hpp is now the
// only shared one - no rename guard needed here.)
#include <types.h>
#include "monolib/scn/CScn.hpp"
#include <monolib/math/CVec3.hpp>
#include <monolib/math/MTRand.hpp>

#include "kyoshin/code_802405F4.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include <monolib/scn/CScn.hpp>
#include <monolib/math/CVec3.hpp>
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CMapSel.hpp"
#include "kyoshin/CFade.hpp"
#include <monolib/math/MTRand.hpp>
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// name-guess: no retail name at .sbss:0x80664788 in config/{us,eu,jp}/symbols.txt;
// the only xref is the skip-zero wrap counter bumped by MapFxAllocEntry.
u32 sMapFxAllocCounter;

// Entry within an array of map landmark positions (stride 0x188, 8 entries)
// One 0x3C status/value slot per landmark; value is a live counter cleared
// when it drops back to the epsilon floor.
struct MapPointSlot {
    u8 _00[0x18];       // +0x00 - lead padding (array starts at entry +0x08)
    u8 flag;            // +0x18 - enabled byte
    u8 _19[0x13];
    float value;        // +0x2C
    u8 _30[0x0C];
};

struct MapPointEntry {
    u8 flag;            // +0x000 - active flag (non-zero = enabled)
    u8 _01[3];
    u32 id;             // +0x004 - entry id
    MapPointSlot slots[6]; // +0x008..0x16F (stride 0x3C, flag/value live at slot+0x18/+0x2C)
    ml::CVec3 pos;      // +0x170 - primary position
    ml::CVec3 pos2;     // +0x17C - secondary position
};

// Initializes one landmark pulse channel from the shared parameter block.
// Zeroes the channel first; when both duration reference and width are
// non-zero, populates timing/amplitude fields and draws two random values
// (phase base and wobble accumulator limit). Retail inlines this at every
// call site, hence the forced inline.
static inline void InitFxChannel(MapFxChannel* fx, const FxParams* p, float width,
                                 float endScale) {
    // Zero-fill order mirrors retail's scheduled stores; constants are read
    // as source literals at every use (retail reloads them from its pool).
    fx->playbackTime = 0.0f;
    fx->duration = 0.0f;
    fx->wobbleAccumulator = 0.0f;
    fx->currentAmplitude = 0.0f;
    fx->previousAmplitude = 0.0f;
    fx->verticalOffset = 0.0f;
    fx->phaseBase = 0.0f;
    fx->clampEnable = 0;

    if (p->field_20 == 0.0f || width == 0.0f) return;

    fx->swingWidth = width;
    fx->swingAmplitude = p->field_00;
    fx->holdInTime = 30.0f * p->field_1c;
    fx->leadInFadeLength = 30.0f * p->field_24;
    fx->tailFadeLength = 30.0f * p->field_28;
    fx->endScale = endScale;
    fx->duration = 30.0f * (p->field_1c + p->field_20);

    float rnd1 = ml::MTRand::getInstance()->randFloat1();
    fx->phaseBase = rnd1 * 0.5f;

    float rnd2 = ml::MTRand::getInstance()->randFloat1();
    float amp = fx->swingAmplitude;
    float lim = 0.25f * (amp * rnd2) + amp;
    fx->wobbleLimit = lim;
    fx->wobbleAccumulator = lim;
}

// Retail keeps this helper as an unmangled symbol.
/* Per-landmark pulse channel step. Advances the playback time and computes
   the vertical offset (verticalOffset) from a damped sine wobble with lead-in /
   tail-out fading. Returns whether the channel is still alive. */
bool MapFxStepPulseChannel(MapFxChannel* fx, float delta) {
    if (fx->duration <= ml::epsilon) return false;
    if (delta <= ml::epsilon) return true;

    float t = fx->playbackTime + delta;
    if (fx->clampEnable == 0 || t < fx->duration - fx->tailFadeLength) {
        fx->playbackTime = t;
    }

    float dur = fx->duration;
    if (fx->playbackTime >= dur) {
        // Playback reached the duration: reset the whole channel.
        fx->playbackTime = 0.0f;
        fx->duration = 0.0f;
        fx->wobbleAccumulator = 0.0f;
        fx->currentAmplitude = 0.0f;
        fx->previousAmplitude = 0.0f;
        fx->verticalOffset = 0.0f;
        fx->phaseBase = 0.0f;
        fx->clampEnable = 0;
        return false;
    }
    if (fx->playbackTime < fx->holdInTime) return true;

    // Wobble phase: accumulate time; when the accumulator wraps past its
    // limit, pick a fresh random amplitude/period pair.
    float acc = fx->wobbleAccumulator + delta;
    fx->wobbleAccumulator = acc;
    if (acc < fx->wobbleLimit) {
        fx->previousAmplitude = fx->currentAmplitude;
        float rnd1 = ml::MTRand::getInstance()->randFloat1();
        float amp = fx->swingAmplitude * rnd1;
        fx->wobbleAccumulator = 0.0f;
        float lim = 0.25f * amp + fx->swingAmplitude;
        float scale = 1.0f;
        if (fx->currentAmplitude > 0.0f) scale = -1.0f;
        fx->wobbleLimit = lim;
        float rnd2 = ml::MTRand::getInstance()->randFloat1();
        float w = (2.0f * rnd2 - 1.0f) * fx->swingWidth;
        w = (fx->endScale * w + fx->swingWidth) * scale;
        fx->currentAmplitude = w;
    }

    float ph;
    if (fx->wobbleLimit > ml::epsilon) {
        ph = fx->wobbleAccumulator / fx->wobbleLimit;
    } else {
        ph = 1.0f;
    }
    float s = nw4r::math::SinFIdx(40.743664f *
                                  ((ph + fx->phaseBase) * ml::halfpi));
    float y = (fx->currentAmplitude - fx->previousAmplitude) * s + fx->previousAmplitude;
    fx->verticalOffset = y;

    dur = fx->duration;
    if (fx->playbackTime >= dur) {
        // Finished during this frame: flatten the output offset.
        fx->verticalOffset = 0.0f;
        return true;
    }
    if (fx->leadInFadeLength > ml::epsilon) {
        float lim = fx->holdInTime + fx->leadInFadeLength;
        if (fx->playbackTime < lim) {
            fx->verticalOffset = y * (1.0f -
                (lim - fx->playbackTime) / fx->leadInFadeLength);
            return true;
        }
    }
    if (fx->tailFadeLength > ml::epsilon) {
        float lim = fx->duration - fx->tailFadeLength;
        if (fx->playbackTime > lim) {
            fx->verticalOffset = y * (1.0f -
                (fx->tailFadeLength - (fx->duration - fx->playbackTime)) /
                fx->tailFadeLength);
        }
    }
    return true;
}

// Constructed eight at a time by the CfCamEventManager ctor (0x188 stride).
MenuFxObj::MenuFxObj() : field_00(0), field_04(0) {}

// Retail keeps these helpers as unmangled symbols.

// Steps the menu landmark FX channels and folds their offsets into the
// object's two output positions. If nothing is alive, clears everything.
// The scene-delta fetch consumes CfRes_getScene()'s r3 return as its own
// argument (retail chains the two bl calls with no intervening arg setup).
// Indexed position writes keep the store anchored at +0x170 off the
// object base (retail strength-reduces them to a +4 byte walker); the
// !(x <= eps) form reproduces retail's cror eq,lt,eq branch fusion.
void MapFxStepMenuChannels(MenuFxObj* obj) {
    float delta = CfRes_getScene()->getFrameDelta();

    obj->pos = ml::CVec3::zero;
    obj->pos2 = ml::CVec3::zero;

    // Channels are contiguous (fx[0..2] then fx[3..5]); retail walks indices 0-2
    // into pos and 3-5 into pos2 via one shared counter. The destination is
    // a float view of the object indexed 0x5C+i, which keeps the +0x170 in
    // the store displacement while the walker starts at obj+4i.
    float* posOut = reinterpret_cast<float*>(obj);
    bool mainHit = false;
    bool done;
    for (int i = 0; i <= 2; i++) {
        MapFxChannel* fx = &obj->fx[i];
        // Materializing the le-test (CfGimmick.cpp pattern) yields retail's
        // fcmpo + cror eq,lt,eq + mfcr/extrwi sequence.
        done = fx->duration <= ml::epsilon;
        if (!done) {
            MapFxStepPulseChannel(fx, delta);
            posOut[0x5C + i] = fx->verticalOffset;
            mainHit = true;
        }
    }

    bool subHit = false;
    for (int j = 3; j <= 5; j++) {
        MapFxChannel* fx = &obj->fx[j];
        done = fx->duration <= ml::epsilon;
        if (!done) {
            MapFxStepPulseChannel(fx, delta);
            posOut[0x5C + j] = fx->verticalOffset;
            subHit = true;
        }
    }

    if (!mainHit && !subHit) {
        obj->pos = ml::CVec3::zero;
        obj->pos2 = ml::CVec3::zero;
        obj->field_00 = 0;
        obj->field_04 = 0;
    }
}

void MenuFx_ClearSlotFlags(u8* base) {
    MenuFxObj* entries = (MenuFxObj*)base;
    entries[0].field_00 = 0;
    entries[0].field_04 = 0;
    entries[1].field_00 = 0;
    entries[1].field_04 = 0;
    entries[2].field_00 = 0;
    entries[2].field_04 = 0;
    entries[3].field_00 = 0;
    entries[3].field_04 = 0;
    entries[4].field_00 = 0;
    entries[4].field_04 = 0;
    entries[5].field_00 = 0;
    entries[5].field_04 = 0;
    entries[6].field_00 = 0;
    entries[6].field_04 = 0;
    entries[7].field_00 = 0;
    entries[7].field_04 = 0;
}

// Advances the landmark FX for every active map point entry.
extern "C" void MapFxStepAllEntries(MenuFxObj* entries) {
    u32 base = (u32)entries;
    u32 off = 0;
    for (u32 i = 0; i < 8; i++) {
        if (*(u8*)(base + off) != 0)
            MapFxStepMenuChannels((MenuFxObj*)(base + off));
        off += sizeof(MenuFxObj);
    }
}

// Accumulates positions from active map point entries and applies them
// to a camera or transform object via ScnCamShiftBy / ScnCamTurnAim.
// Retail keeps four zero-assigned locals (two are dead after optimization)
// and walks the 8 entries as an unrolled pair inside a 4-iteration ctr loop;
// the sums are in-place nw4r VEC3Add paired-single operations.
extern "C" void MapFxApplyEntryPositions(MapPointEntry* entries, void* target) {
    if (cf::CfGameManager::isSceneLoading() != 0) {
        return;
    }

    // Retail retains all four slots; the array keeps the unused elements'
    // initialization stores alive (MWCC DCEs standalone dead locals).
    ml::CVec3 acc[4];
    acc[0] = ml::CVec3::zero;
    acc[1] = ml::CVec3::zero;
    acc[2] = ml::CVec3::zero;
    acc[3] = ml::CVec3::zero;

    bool anyActive = false;

    // Walk by byte offset so MWCC strength-reduces to a base+offset counter
    // (lbzx/add r4 form) instead of a dedicated cursor register.
    u32 off = 0;
    for (int i = 0; i < 4; i++) {
        MapPointEntry* e = reinterpret_cast<MapPointEntry*>(reinterpret_cast<u8*>(entries) + off);
        if (e->flag != 0) {
            nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&acc[0]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&acc[0]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&e->pos));
            nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&acc[1]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&acc[1]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&e->pos2));
            anyActive = true;
        }
        off += sizeof(MapPointEntry);
        e = reinterpret_cast<MapPointEntry*>(reinterpret_cast<u8*>(entries) + off);
        if (e->flag != 0) {
            nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&acc[0]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&acc[0]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&e->pos));
            nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&acc[1]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&acc[1]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&e->pos2));
            anyActive = true;
        }
        off += sizeof(MapPointEntry);
    }

    if (anyActive) {
        ScnCamShiftBy(target, &acc[0]);
        ScnCamTurnAim(target, &acc[1]);
    }
}

// Resets/initializes all 8 landmark FX entries. Entries already flagged active
// are skipped. Each fresh entry gets its 6 pulse channels initialized (widths
// for channels 3-5 come pre-scaled by pi/2), the active flag is set, live
// channels inherit the caller's enable byte, and a shared counter value is
// stamped into the entry id. Always returns 0.
extern "C" s32 MapFxAllocEntry(MenuFxObj* entries, FxParams* params, u8 flagVal) {
    MenuFxObj* obj = entries;
    for (int i = 0; i < 8; i++, obj++) {
        if (obj->field_00 != 0) continue;
        // NOTE: retail returns immediately after initializing the first
        // inactive entry (returns the new counter value); 0 only when all
        // 8 entries were already active.

        InitFxChannel(&obj->fx[0], params, params->field_04, params->field_2c);
        InitFxChannel(&obj->fx[1], params, params->field_08, params->field_2c);
        InitFxChannel(&obj->fx[2], params, params->field_0c, params->field_2c);

        // Channels 3-5 take pi/2-scaled widths from the reserved param block.
        // volatile pins the pi/2-scaled widths to stack slots across the
        // intervening randFloat1 calls (retail keeps no f14+ live ranges).
        float pi2 = ml::deg2rad;
        volatile float w3 = params->field_10 * pi2;
        volatile float w4 = params->field_14 * pi2;
        volatile float w5 = params->field_18 * pi2;
        InitFxChannel(&obj->fx[3], params, w3, params->field_30);
        InitFxChannel(&obj->fx[4], params, w4, params->field_30);
        InitFxChannel(&obj->fx[5], params, w5, params->field_30);

        obj->field_00 = 1;

        const float eps = ml::epsilon;
        if (obj->fx[0].duration > eps) obj->fx[0].clampEnable = flagVal;
        if (obj->fx[1].duration > eps) obj->fx[1].clampEnable = flagVal;
        if (obj->fx[2].duration > eps) obj->fx[2].clampEnable = flagVal;
        if (obj->fx[3].duration > eps) obj->fx[3].clampEnable = flagVal;
        if (obj->fx[4].duration > eps) obj->fx[4].clampEnable = flagVal;
        if (obj->fx[5].duration > eps) obj->fx[5].clampEnable = flagVal;

        // Shared landmark counter with skip-zero wrap handling.
        u32 count = sMapFxAllocCounter + 1;
        sMapFxAllocCounter = count;
        if (count == 0) {
            count = count + 1;
            sMapFxAllocCounter = count;
        }
        obj->field_04 = count;
        return count;
    }
    return 0;
}

// Clears each landmark slot flag whose live counter has risen above the
// epsilon floor, for active entries matching id (or all when id == 0).
void MapFxClearSlotFlags(MapPointEntry* entries, u32 id) {
    MapPointEntry* e = entries;
    for (int i = 0; i < 8; i++, e++) {
        if (e->flag == 0) continue;
        if (!(id == e->id || id == 0)) continue;
        MapPointSlot* s = e->slots;
        for (int j = 6; j != 0; j--) {
            u8 stop = s->value <= ml::epsilon;
            if (!stop) s->flag = 0;
            s++;
        }
    }
}

// Resets active landmark entries matching id (or all when id == 0):
// clears each live slot counter and zeroes the stored positions.
void MapFxResetEntries(MapPointEntry* entries, u32 id) {
    MapPointEntry* e = entries;
    for (int i = 0; i < 8; i++, e++) {
        if (e->flag == 0) continue;
        if (!(id == e->id || id == 0)) continue;
        MapPointSlot* s = e->slots;
        for (int j = 0; j < 6; j++, s++) {
            u8 stop = s->value <= ml::epsilon;
            if (!stop) s->flag = 0;
        }
        e->pos = ml::CVec3::zero;
        e->pos2 = ml::CVec3::zero;
        e->flag = 0;
        e->id = 0;
    }
}
