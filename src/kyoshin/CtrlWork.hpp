#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/util/fixed_array.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

// A sound of the map, one row of its table.
struct CtrlState {
    CtrlState();

    bool isPlaying() const { return mSoundHandle != 0xFFFF; }
    // Fades the sound out and forgets its handle.
    void stop(u32 fadeFrames) {
        if (isPlaying()) {
            cf::CfSoundMan::applySlotStop(1, mSoundHandle, fadeFrames);
        }
        mSoundHandle = 0xFFFF;
    }

    void clearHandle();
    void tick(ml::CVec3* listenerPos, int fullVolume);

    ml::CVec3 mPos;     // +0x00 posX/posY/posZ (current position)
    ml::CVec3 mPrevPos; // +0x0C previous/best position
    f32 mRadius;        // +0x18 Radius (distance gate)
    f32 mWeight;        // +0x1C 1 near the listener, 0 out of reach (computeSoundAim); name-guess
    f32 mPan;           // +0x20 how far to the side (computeSoundAim); name-guess
    f32 mVolume;        // +0x24 volume (base)
    f32 mEventScale;    // +0x28 volume scale during an event (applyVolumeStore); name-guess
    u16 mSoundHandle;   // +0x2C name-guess: sound handle, 0xFFFF = stopped
    u16 mSeId;          // +0x2E column se_id
    u16 mRow;           // +0x30 bdat row; name-guess
    u8 mFadeWait;       // +0x32 frames of the fade to mEventScale that are left; name-guess
    u8 mFixed;          // +0x33 fixed (0 = volume path, 2 = nearest search)
    u8 mInOut;          // +0x34 in_out
    u8 mCaster;         // +0x35 caster (map-object id for position sync)
    u8 mLoop;           // +0x36 loop
    u8 mSeType;         // +0x37 se_TYPE (bit0: far-volume attenuation)
};

// The sounds of the map.
class CtrlWork {
public:
    CtrlWork();
    ~CtrlWork();

    void clear();
    void reset();
    void fill();
    void tick();
    int testModePhase(int phase, int area, int mode);

    static bool checkEffectTableReady(u32 id);
    static void applyVolume(u32 id, u32 fadeFrames, int store, float scale);
    static void applyVolumeStore(u32 id, u32 fadeFrames, float scale);
    static void setDisabled(u8 v);
    static void setRestrict(u8 v);
    static void setPair(const ml::CVec3& pos, const ml::CVec3& target);
    static void clearPair();

    static CtrlWork* spInstance;

    ml::CVec3 mPos;           // +0x00 listener override position
    ml::CVec3 mTarget;        // +0x0C listener override target
    u8 mPairValid;            // +0x18 mPos/mTarget valid
    u8 mGate;                 // +0x19 presentation/camera gate mirror
    u8 mDisabled;             // +0x1A update-disable flag
    u8 mRestrict;             // +0x1B restrict-to-ids-1..6 flag
    s16 mCursor;              // +0x1C iteration cursor
    u8 pad1E[2];
    mtl::fixed_array<CtrlState, 128> mEntries;  // +0x20 .. +0x1C20
};
