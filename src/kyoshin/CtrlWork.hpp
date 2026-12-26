#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/util/fixed_array.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

// A sound of the map, one row of its table.
struct CMapSound {
    // name-guess: values of mFixed; every other one is a single place.
    enum Fixed {
        FIXED_NOWHERE = 0, // no place, the same everywhere
        FIXED_LINE = 2     // a line through the points PosX_L1.. of the table
    };

    CMapSound();

    bool isPlaying() const { return mSoundHandle != 0xFFFF; }
    // Fades the sound out and forgets its handle.
    void stop(u32 fadeFrames) {
        if (isPlaying()) {
            cf::CfSoundMan::stopSlot(cf::CfSoundMan::RECORD_MAP, mSoundHandle, fadeFrames);
        }
        mSoundHandle = 0xFFFF;
    }

    void clearHandle();
    // Starts the sound or updates its place, volume and pan. playerPos is not used.
    void tick(ml::CVec3* playerPos, int fullVolume);

    ml::CVec3 mPos;     // +0x00 posX/posY/posZ, or the place of the caster
    ml::CVec3 mHeardPos; // +0x0C where the sound comes from: mPos or, with FIXED_LINE, the nearest point; name-guess
    f32 mRadius;        // +0x18 Radius: farther away the sound is stopped
    f32 mWeight;        // +0x1C 1 near the listener, 0 out of reach (computeSoundAim); name-guess
    f32 mPan;           // +0x20 how far to the side (computeSoundAim); name-guess
    f32 mVolume;        // +0x24 volume (base)
    f32 mEventScale;    // +0x28 volume scale during an event (setEventVolume); name-guess
    u16 mSoundHandle;   // +0x2C name-guess: sound handle, 0xFFFF = stopped
    u16 mSeId;          // +0x2E column se_id
    u16 mRow;           // +0x30 bdat row; name-guess
    u8 mFadeWait;       // +0x32 frames of the fade to mEventScale that are left; name-guess
    u8 mFixed;          // +0x33 fixed: Fixed
    u8 mInOut;          // +0x34 in_out
    u8 mCaster;         // +0x35 caster: map object that the sound moves with, 0 for none
    u8 mLoop;           // +0x36 loop
    u8 mSeType;         // +0x37 se_TYPE (bit 0: at half volume when tick is not told to play it in full)
};

// The sounds of the map (table of the current map's sounds). name-guess
class CMapSounds {
public:
    CMapSounds();
    ~CMapSounds();

    void clear();
    void reset();
    void fill();
    void tick();
    int isInPlayTime(int timeOfDay, int hour, int playTime);

    static bool hasSound(u32 seId);
    static void setVolume(u32 row, u32 fadeFrames, int forEvent, float scale);
    static void setEventVolume(u32 row, u32 fadeFrames, float scale);
    static void setDisabled(u8 disabled);
    static void setKeepWeather(u8 keep);
    static void setListener(const ml::CVec3& pos, const ml::CVec3& target);
    static void clearListener();

    static CMapSounds* spInstance;

    ml::CVec3 mPos;           // +0x00 where an event puts the listener
    ml::CVec3 mTarget;        // +0x0C what the listener looks at
    u8 mHasListener;          // +0x18 mPos and mTarget are set
    u8 mMuted;                // +0x19 an event is loading or the screen is black: nothing plays
    u8 mDisabled;             // +0x1A nothing plays
    u8 mKeepWeather;          // +0x1B the sounds 1 to 6 play although mMuted is set. name-guess
    s16 mCursor;              // +0x1C the row that tick looks at next
    u8 pad1E[2];
    mtl::fixed_array<CMapSound, 128> mEntries;  // +0x20 .. +0x1C20
};
