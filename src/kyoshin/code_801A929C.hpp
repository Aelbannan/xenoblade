#pragma once

#include <types.h>
#include <algorithm>
#include <functional>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

// One 0x38-byte ambient-sound control entry, filled from one bdat row by
// CtrlWork::fill and advanced per frame by CtrlState::tick.
struct CtrlState {
    CtrlState();

    bool isPlaying() const { return m2C != 0xFFFF; }
    // Fades the sound out and forgets its handle.
    void stop(u32 fadeFrames) {
        if (isPlaying()) {
            CfSoundMan_ApplySlotStop(1, m2C, fadeFrames);
        }
        m2C = 0xFFFF;
    }

    void clearHandle();
    void tick(ml::CVec3* listenerPos, int farArg);

    ml::CVec3 mPos;     // +0x00 posX/posY/posZ (current position)
    ml::CVec3 mPrevPos; // +0x0C previous/best position
    f32 mRadius;        // +0x18 Radius (distance gate)
    f32 m1C;            // +0x1C blend weight / volume factor
    f32 m20;            // +0x20 direction (written through BattleWork_ComputeAim)
    f32 mVolume;        // +0x24 volume (base)
    f32 m28;            // +0x28 stored volume scale
    u16 m2C;            // +0x2C sound handle, 0xFFFF = stopped
    u16 m2E;            // +0x2E se_id
    u16 m30;            // +0x30 bdat row
    u8 m32;             // +0x32 fade counter / stored kind
    u8 mFixed;          // +0x33 fixed (0 = volume path, 2 = nearest search)
    u8 mInOut;          // +0x34 in_out
    u8 mCaster;         // +0x35 caster (map-object id for position sync)
    u8 mLoop;           // +0x36 loop
    u8 mSeType;         // +0x37 se_TYPE (bit0: far-volume attenuation)
};

// The work entries (name-guess). Retail runs the element constructors and the clear loop of
// CtrlWork's constructor one inline level below it, and shares the loop with CtrlWork::reset.
struct CtrlStateTable {
    CtrlState* begin() { return mStates; }
    CtrlState* end() { return &mStates[128]; }
    void clear() { std::for_each(begin(), end(), std::mem_fun_ref(&CtrlState::clearHandle)); }

    CtrlState mStates[128];
};

// The 0x1C20 ambient-sound control work owned by CfGameManager (+0xA8).
// The constructor publishes it as spInstance; the destructor clears it.
class CtrlWork {
public:
    CtrlWork();
    ~CtrlWork();

    void reset();
    void fill();
    void tick();
    int testModePhase(int phase, int area, int mode);

    static bool checkEffectTableReady(u32 id);
    static void applyVolume(u32 id, u32 kind, int store, float scale);
    static void applyVolumeStore(u32 id, u32 kind, float scale);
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
    CtrlStateTable mEntries;  // +0x20 .. +0x1C20
};
