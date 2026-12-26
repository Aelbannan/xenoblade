#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

class CScnItemCamera;

// What a shake is like. posWidth is for the channels 0-2, rotWidth (in degrees) for 3-5.
struct CamShakeParams {
    float swingLength;        // +0x00 shortest swing in frames, up to a quarter is added at random
    ml::CVec3 posWidth;        // +0x04 swing widths, channels 0-2
    ml::CVec3 rotWidth;        // +0x10 swing widths in degrees, channels 3-5
    float holdInTime;         // +0x1c hold-in time (x30 -> channel holdInTime)
    float durationAfterHoldIn;// +0x20 duration after hold-in (x30; gate for init)
    float leadInFadeTime;     // +0x24 lead-in fade time (x30 -> leadInFadeLength)
    float tailFadeTime;       // +0x28 tail fade time (x30 -> tailFadeLength)
    float endScalePrimary;    // +0x2c end-scale (channels 0-2)
    float endScaleSecondary;  // +0x30 end-scale (channels 3-5)
};

// One shake channel (0x3C bytes): a sine wobble with fades at both ends.
struct CamShakeChannel {
    CamShakeChannel() {
        playbackTime = 0.0f;
        clampEnable = 0;
        duration = 0.0f;
    }
    void reset() {
        playbackTime = 0.0f;
        duration = 0.0f;
        swingTime = 0.0f;
        swingGoal = 0.0f;
        swingStart = 0.0f;
        offset = 0.0f;
        phaseBase = 0.0f;
        clampEnable = 0;
    }

    bool isFinished() const {
        return duration <= ml::epsilon;
    }

    void init(float length, float width, float holdIn, float time, float leadIn,
              float tail, float scale);
    bool update(float delta);

    float playbackTime;       // +0x00 playback time
    float swingTime;          // +0x04 frames since the swing began
    float swingGoal;          // +0x08 offset at the end of the swing
    float swingStart;         // +0x0c offset at its start
    float offset;             // +0x10 current offset (output)
    float phaseBase;          // +0x14 added to every phase, random up to 0.5
    u8 clampEnable;           // +0x18 the channel stops before its tail fade
    u8 _pad19[3];
    float swingEnd;           // +0x1c length of this swing in frames
    float swingLength;        // +0x20 shortest length of a swing in frames
    float swingWidth;         // +0x24 swing width
    float holdInTime;         // +0x28 hold-in time
    float duration;           // +0x2c duration
    float leadInFadeLength;   // +0x30 lead-in fade length
    float tailFadeLength;     // +0x34 tail fade length
    float endScale;           // +0x38 end-scale factor
};

// One shake: six channels that move the position and the aim of the camera.
struct CamShake {
    CamShake();
    void update();

    void start(const CamShakeParams* params);
    void clear() {
        isActive = 0;
        id = 0;
    }

    // Channels 0-2 move the camera, 3-5 turn it.
    ml::CVec3& getShift() { return *reinterpret_cast<ml::CVec3*>(&offsets[0]); }
    ml::CVec3& getTurn() { return *reinterpret_cast<ml::CVec3*>(&offsets[3]); }

    // Holds the running channels before their tail fade, or lets them end.
    void setClamp(bool enable) {
        for (int i = 0; i < 6; i++) {
            CamShakeChannel* channel = &channels[i];
            if (!channel->isFinished()) {
                channel->clampEnable = enable;
            }
        }
    }

    u8 isActive;              // +0x00 the shake runs
    u8 pad_01[3];
    u32 id;              // +0x04 entry id (live counter from sCamShakeId)
    CamShakeChannel channels[6]; // +0x08 positional 0-2 (8/0x44/0x80), rotational 3-5 (0xBC/0xF8/0x134)
    float offsets[6];    // +0x170 the channels' current offsets
};

// The eight shakes of CfCamEventManager.
struct CamShakeList {
    CamShakeList() { clear(); }
    void clear();
    void update();
    void apply(CScnItemCamera* camera);
    s32 alloc(const CamShakeParams* params, bool clampEnable);
    void clearClampFlags(u32 id);
    void reset(u32 id);

    CamShake& getEntry(int index) { return entries[index]; }

    CamShake entries[8];
};
