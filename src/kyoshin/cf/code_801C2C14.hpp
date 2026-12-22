#pragma once

#include <types.h>

#include <nw4r/snd/snd_FxChorusDpl2.h>
#include <nw4r/snd/snd_FxDelayDpl2.h>
#include <nw4r/snd/snd_FxReverbStdDpl2.h>

// One FX slot (0x4FC bytes): bus id, the active work buffer, the FX type and
// one parameter block + DPL2 effect object per type. The parameter blocks are
// default-constructed (nw4r defaults) before the effects; the ctor body then
// writes the game's tuned values.
struct FxSoundSlot {
    FxSoundSlot();
    ~FxSoundSlot();

    u32 mBusId;   // 0x00
    u32 mActive;  // 0x04 - work buffer handed to AssignWorkBuffer (0 = idle)
    u32 mWorkBufferSize; // 0x08 - work buffer size
    u32 mFxType;  // 0x0C - 0 reverb, 1 chorus, 2 delay
    nw4r::snd::detail::FxReverbStdParam mReverbParam; // 0x10
    nw4r::snd::detail::FxChorusParam mChorusParam;    // 0x38
    nw4r::snd::detail::FxDelayParam mDelayParam;      // 0x4C
    nw4r::snd::FxReverbStdDpl2 mReverb;               // 0x60
    nw4r::snd::FxChorusDpl2 mChorus;                  // 0x290
    nw4r::snd::FxDelayDpl2 mDelay;                    // 0x414
    bool applyEffect(u32 fxType, u32 memSize, u32 size);
};

// The sound manager's two FX slots (aux buses A and B).
struct FxSoundPair {
    FxSoundPair();
    ~FxSoundPair();

    FxSoundSlot mSlot[2];
};

// C++-linkage helpers owned by kyoshin/cf/code_801C2C14.
int clearFxSlotEffect(FxSoundSlot* slots, int index, int frame);
bool func_801C358C(FxSoundSlot* slots, int idx, int fxType, u32 memSize, u32 size);
