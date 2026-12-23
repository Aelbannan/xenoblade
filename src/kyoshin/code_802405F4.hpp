#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

class CScnItemCamera;

// Camera shake parameter block (0x34): the CfCam per-depth defaults, the
// CfCamEvent weight table, plugin and move-event shakes all hand one of these
// to MapFxAllocEntry. posWidth feeds the positional channels 0-2, rotWidth
// (degrees) the rotational channels 3-5.
struct FxParams {
    float swingAmplitude;      // +0x00 -> channel swingAmplitude
    ml::CVec3 posWidth;        // +0x04 swing widths, channels 0-2
    ml::CVec3 rotWidth;        // +0x10 swing widths in degrees, channels 3-5
    float holdInTime;          // +0x1c hold-in time (x30 -> channel holdInTime)
    float durationAfterHoldIn; // +0x20 duration after hold-in (x30; gate for init)
    float leadInFadeTime;      // +0x24 lead-in fade time (x30 -> leadInFadeLength)
    float tailFadeTime;        // +0x28 tail fade time (x30 -> tailFadeLength)
    float endScalePrimary;     // +0x2c end-scale (channels 0-2)
    float endScaleSecondary;   // +0x30 end-scale (channels 3-5)
};

// One shake channel (0x3C bytes): a sine wobble with fades at both ends.
struct MapFxChannel {
    MapFxChannel() {
        playbackTime = 0.0f;
        clampEnable = 0;
        duration = 0.0f;
    }
    void reset() {
        playbackTime = 0.0f;
        duration = 0.0f;
        wobbleAccumulator = 0.0f;
        currentAmplitude = 0.0f;
        previousAmplitude = 0.0f;
        verticalOffset = 0.0f;
        phaseBase = 0.0f;
        clampEnable = 0;
    }

    bool isFinished() const {
        return duration <= ml::epsilon;
    }

    void init(float amplitude, float width, float holdIn, float time, float leadIn,
              float tail, float scale);
    bool update(float delta);

    float playbackTime;       // +0x00 playback time
    float wobbleAccumulator;  // +0x04 wobble accumulator
    float currentAmplitude;   // +0x08 amplitude
    float previousAmplitude;  // +0x0c previous amplitude
    float verticalOffset;     // +0x10 computed vertical offset (output)
    float phaseBase;          // +0x14 phase base
    u8 clampEnable;           // +0x18 clamping enable
    u8 _pad19[3];
    float wobbleLimit;        // +0x1c accumulator limit
    float swingAmplitude;     // +0x20 swing amplitude
    float swingWidth;         // +0x24 swing width
    float holdInTime;         // +0x28 hold-in time
    float duration;           // +0x2c duration
    float leadInFadeLength;   // +0x30 lead-in fade length
    float tailFadeLength;     // +0x34 tail fade length
    float endScale;           // +0x38 end-scale factor
};

// One shake entry (0x188): six channels feeding the position offset (+0x170)
// and the aim offset (+0x17C).
struct MenuFxObj {
    MenuFxObj();
    void update();

    void start(const FxParams* params);
    void clear() {
        flag = 0;
        id = 0;
    }

    // Channels 0-2 move the camera, 3-5 turn it.
    ml::CVec3& getShift() { return *reinterpret_cast<ml::CVec3*>(&offsets[0]); }
    ml::CVec3& getTurn() { return *reinterpret_cast<ml::CVec3*>(&offsets[3]); }

    // Holds the running channels before their tail fade, or lets them end.
    void setClamp(bool enable) {
        for (int i = 0; i < 6; i++) {
            MapFxChannel* channel = &fx[i];
            if (!channel->isFinished()) {
                channel->clampEnable = enable;
            }
        }
    }

    u8 flag;             // +0x00 active flag
    u8 _01[3];
    u32 id;              // +0x04 entry id (live counter from sMapFxAllocCounter)
    MapFxChannel fx[6];  // +0x08 positional 0-2 (8/0x44/0x80), rotational 3-5 (0xBC/0xF8/0x134)
    float offsets[6];    // +0x170 the channels' current offsets
};

// The eight shake entries owned by CfCamEventManager (+0x38), built in one
// 0xC40 allocation.
struct MenuFxList {
    MenuFxList() { clear(); }
    void clear();
    void update();
    void apply(CScnItemCamera* camera);
    s32 alloc(const FxParams* params, bool clampEnable);
    void clearClampFlags(u32 id);
    void reset(u32 id);

    MenuFxObj& getEntry(int index) { return entries[index]; }

    MenuFxObj entries[8];
};
