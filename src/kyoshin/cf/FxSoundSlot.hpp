#pragma once

#include <types.h>

#include <nw4r/snd/snd_FxChorusDpl2.h>
#include <nw4r/snd/snd_FxDelayDpl2.h>
#include <nw4r/snd/snd_FxReverbStdDpl2.h>

// One FX slot (0x4FC bytes): bus id, the work buffer in use, the FX type and
// one parameter block + DPL2 effect object per type. The parameter blocks are
// default-constructed (nw4r defaults) before the effects; the ctor body then
// writes the game's tuned values.
struct FxSoundSlot {
    // name-guess
    enum FxType {
        FX_REVERB,
        FX_CHORUS,
        FX_DELAY
    };

    FxSoundSlot();
    ~FxSoundSlot();

    u32 mBusId;   // 0x00
    void* mWorkBuffer;   // 0x04 - null while no effect runs
    u32 mWorkBufferSize; // 0x08
    u32 mFxType;  // 0x0C - an FxType
    nw4r::snd::detail::FxReverbStdParam mReverbParam; // 0x10
    nw4r::snd::detail::FxChorusParam mChorusParam;    // 0x38
    nw4r::snd::detail::FxDelayParam mDelayParam;      // 0x4C
    nw4r::snd::FxReverbStdDpl2 mReverb;               // 0x60
    nw4r::snd::FxChorusDpl2 mChorus;                  // 0x290
    nw4r::snd::FxDelayDpl2 mDelay;                    // 0x414
    bool applyEffect(u32 fxType, void* buffer, u32 size);
    void clearEffect();
};

// The sound manager's two FX slots (aux buses A and B).
struct FxSoundPair {
    FxSoundPair();
    ~FxSoundPair();

    // Clears the effect on one slot; returns whether one was running. With a fade the slot
    // keeps its buffer.
    int clearEffect(int slot, int frame);
    bool applyEffect(int slot, int fxType, void* buffer, u32 size);

    FxSoundSlot mSlot[2];
};
