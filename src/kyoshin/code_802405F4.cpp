// Camera shake entries (CfCamEventManager +0x38): per-entry pulse channels that
// wobble the camera position and aim.
#include "kyoshin/code_802405F4.hpp"
#include <types.h>
#include <monolib/math/MTRand.hpp>
#include <nw4r/math.h>
#include "monolib/math/FloatUtils.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfRes.hpp"

// name-guess: no retail name at .sbss:0x80664788 in config/{us,eu,jp}/symbols.txt;
// the only xref is the skip-zero wrap counter bumped by MapFxAllocEntry.
u32 sMapFxAllocCounter;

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

    if (p->durationAfterHoldIn == 0.0f || width == 0.0f) return;

    fx->swingWidth = width;
    fx->swingAmplitude = p->swingAmplitude;
    fx->holdInTime = 30.0f * p->holdInTime;
    fx->leadInFadeLength = 30.0f * p->leadInFadeTime;
    fx->tailFadeLength = 30.0f * p->tailFadeTime;
    fx->endScale = endScale;
    fx->duration = 30.0f * (p->holdInTime + p->durationAfterHoldIn);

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
bool MapFxChannel::update(float delta) {
    MapFxChannel* fx = this;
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
MenuFxObj::MenuFxObj() : flag(0), id(0) {}

// Retail keeps these helpers as unmangled symbols.

// Steps the menu landmark FX channels and folds their offsets into the
// object's two output positions. If nothing is alive, clears everything.
// The scene-delta fetch consumes CfRes_getScene()'s r3 return as its own
// argument (retail chains the two bl calls with no intervening arg setup).
// Indexed position writes keep the store anchored at +0x170 off the
// object base (retail strength-reduces them to a +4 byte walker); the
// !(x <= eps) form reproduces retail's cror eq,lt,eq branch fusion.
void MenuFxObj::update() {
    MenuFxObj* obj = this;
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
            fx->update(delta);
            posOut[0x5C + i] = fx->verticalOffset;
            mainHit = true;
        }
    }

    bool subHit = false;
    for (int j = 3; j <= 5; j++) {
        MapFxChannel* fx = &obj->fx[j];
        done = fx->duration <= ml::epsilon;
        if (!done) {
            fx->update(delta);
            posOut[0x5C + j] = fx->verticalOffset;
            subHit = true;
        }
    }

    if (!mainHit && !subHit) {
        obj->pos = ml::CVec3::zero;
        obj->pos2 = ml::CVec3::zero;
        obj->flag = 0;
        obj->id = 0;
    }
}

void MenuFxList::clear() {
    entries[0].flag = 0;
    entries[0].id = 0;
    entries[1].flag = 0;
    entries[1].id = 0;
    entries[2].flag = 0;
    entries[2].id = 0;
    entries[3].flag = 0;
    entries[3].id = 0;
    entries[4].flag = 0;
    entries[4].id = 0;
    entries[5].flag = 0;
    entries[5].id = 0;
    entries[6].flag = 0;
    entries[6].id = 0;
    entries[7].flag = 0;
    entries[7].id = 0;
}

// Advances the landmark FX for every active map point entry.
void MenuFxList::update() {
    u32 base = (u32)entries;
    u32 off = 0;
    for (u32 i = 0; i < 8; i++) {
        if (*(u8*)(base + off) != 0)
            ((MenuFxObj*)(base + off))->update();
        off += sizeof(MenuFxObj);
    }
}

// Accumulates positions from active map point entries and applies them
// to a camera or transform object via ScnCamShiftBy / ScnCamTurnAim.
// Retail keeps four zero-assigned locals (two are dead after optimization)
// and walks the 8 entries as an unrolled pair inside a 4-iteration ctr loop;
// the sums are in-place nw4r VEC3Add paired-single operations.
void MenuFxList::apply(CScnItemCamera* target) {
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
        MenuFxObj* e = reinterpret_cast<MenuFxObj*>(reinterpret_cast<u8*>(entries) + off);
        if (e->flag != 0) {
            nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&acc[0]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&acc[0]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&e->pos));
            nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&acc[1]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&acc[1]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&e->pos2));
            anyActive = true;
        }
        off += sizeof(MenuFxObj);
        e = reinterpret_cast<MenuFxObj*>(reinterpret_cast<u8*>(entries) + off);
        if (e->flag != 0) {
            nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&acc[0]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&acc[0]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&e->pos));
            nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&acc[1]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&acc[1]),
                                reinterpret_cast<const nw4r::math::VEC3*>(&e->pos2));
            anyActive = true;
        }
        off += sizeof(MenuFxObj);
    }

    if (anyActive) {
        target->shiftBy(&acc[0]);
        target->turnAim(&acc[1]);
    }
}

// Resets/initializes all 8 landmark FX entries. Entries already flagged active
// are skipped. Each fresh entry gets its 6 pulse channels initialized (widths
// for channels 3-5 come pre-scaled by pi/2), the active flag is set, live
// channels inherit the caller's enable byte, and a shared counter value is
// stamped into the entry id. Always returns 0.
s32 MenuFxList::alloc(FxParams* params, bool flagVal) {
    MenuFxObj* obj = entries;
    for (int i = 0; i < 8; i++, obj++) {
        if (obj->flag != 0) continue;
        // NOTE: retail returns immediately after initializing the first
        // inactive entry (returns the new counter value); 0 only when all
        // 8 entries were already active.

        InitFxChannel(&obj->fx[0], params, params->posWidth.x, params->endScalePrimary);
        InitFxChannel(&obj->fx[1], params, params->posWidth.y, params->endScalePrimary);
        InitFxChannel(&obj->fx[2], params, params->posWidth.z, params->endScalePrimary);

        // Channels 3-5 take pi/2-scaled widths from the reserved param block.
        // volatile pins the pi/2-scaled widths to stack slots across the
        // intervening randFloat1 calls (retail keeps no f14+ live ranges).
        float pi2 = ml::deg2rad;
        volatile float w3 = params->rotWidth.x * pi2;
        volatile float w4 = params->rotWidth.y * pi2;
        volatile float w5 = params->rotWidth.z * pi2;
        InitFxChannel(&obj->fx[3], params, w3, params->endScaleSecondary);
        InitFxChannel(&obj->fx[4], params, w4, params->endScaleSecondary);
        InitFxChannel(&obj->fx[5], params, w5, params->endScaleSecondary);

        obj->flag = 1;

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
        obj->id = count;
        return count;
    }
    return 0;
}

// Clears each landmark slot flag whose live counter has risen above the
// epsilon floor, for active entries matching id (or all when id == 0).
void MenuFxList::clearClampFlags(u32 id) {
    MenuFxObj* e = entries;
    for (int i = 0; i < 8; i++, e++) {
        if (e->flag == 0) continue;
        if (!(id == e->id || id == 0)) continue;
        MapFxChannel* s = e->fx;
        for (int j = 6; j != 0; j--) {
            u8 stop = s->duration <= ml::epsilon;
            if (!stop) s->clampEnable = 0;
            s++;
        }
    }
}

// Resets active landmark entries matching id (or all when id == 0):
// clears each live slot counter and zeroes the stored positions.
void MenuFxList::reset(u32 id) {
    MenuFxObj* e = entries;
    for (int i = 0; i < 8; i++, e++) {
        if (e->flag == 0) continue;
        if (!(id == e->id || id == 0)) continue;
        MapFxChannel* s = e->fx;
        for (int j = 0; j < 6; j++, s++) {
            u8 stop = s->duration <= ml::epsilon;
            if (!stop) s->clampEnable = 0;
        }
        e->pos = ml::CVec3::zero;
        e->pos2 = ml::CVec3::zero;
        e->flag = 0;
        e->id = 0;
    }
}
