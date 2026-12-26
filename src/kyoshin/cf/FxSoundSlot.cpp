#include "kyoshin/cf/FxSoundSlot.hpp"

#include <new>

#include <nw4r/snd/snd_AxManager.h>

// Takes the effect of a slot off its bus, frees its work buffer and marks the slot as unused.
inline void FxSoundSlot::clearEffect() {
    if (!mWorkBuffer)
        return;
    nw4r::snd::detail::AxManager::GetInstance()
        .ClearEffect((nw4r::snd::AuxBus)mBusId, 0);
    if (mFxType == FX_REVERB)
        mReverb.ReleaseWorkBuffer();
    else if (mFxType == FX_CHORUS)
        mChorus.ReleaseWorkBuffer();
    else if (mFxType == FX_DELAY)
        mDelay.ReleaseWorkBuffer();
    mWorkBuffer = nullptr;
}

// FX-slot constructor: the parameter blocks take the nw4r defaults and the
// three DPL2 effects are constructed (member order), then the slot header is
// cleared and the game's tuned parameters are written.
FxSoundSlot::FxSoundSlot() {
    memset(&mWorkBuffer, 0, 0xC);

    mReverbParam.iirType = 5;
    mReverbParam.preDelayTimeMax = 0.06f;
    mReverbParam.preDelayTime = 0.02f;
    mReverbParam.fusedMode = 3;
    mReverbParam.fusedTime = 4.0f;
    mReverbParam.coloration = 0.6f;
    mReverbParam.damping = 0.6f;
    mReverbParam.earlyGain = 0.2f;
    mReverbParam.fusedGain = 0.8f;
    mReverbParam.outGain = 0.9f;
    mChorusParam.delayTime = 25.0f;
    mChorusParam.depth = 0.5f;
    mChorusParam.rate = 1.0f;
    mChorusParam.feedback = 0.0f;
    mChorusParam.outGain = 1.0f;
    mDelayParam.delayTimeMax = 250.0f;
    mDelayParam.delay = 200.0f;
    mDelayParam.feedback = 0.6f;
    mDelayParam.outGain = 0.7f;
    mDelayParam.iir = 1.0f;
}

FxSoundSlot::~FxSoundSlot() {
    clearEffect();
}

// Puts an effect on a slot: ends the one it has, passes the stored parameters on, starts the new one with the buffer
// and appends it to the bus. Returns false while the volume of the bus is still fading.
bool FxSoundSlot::applyEffect(u32 fxType, void* buffer, u32 size) {
    // A chain of ifs in place of the array changes the code.
    nw4r::snd::FxBase* pFxList[3] = { &mReverb, &mChorus, &mDelay };
    u32 busId;
    nw4r::snd::FxBase* pFx = pFxList[fxType];

    if (mWorkBuffer) {
        nw4r::snd::detail::AxManager::GetInstance()
            .ClearEffect((nw4r::snd::AuxBus)mBusId, 0);
        if (mFxType == FX_REVERB) {
            mReverb.ReleaseWorkBuffer();
        } else if (mFxType == FX_CHORUS) {
            mChorus.ReleaseWorkBuffer();
        } else if (mFxType == FX_DELAY) {
            mDelay.ReleaseWorkBuffer();
        }
        mWorkBuffer = nullptr;
    }

    busId = mBusId;
    if (!nw4r::snd::detail::AxManager::GetInstance().IsAuxFadeFinished(busId)) {
        return 0;
    }

    if (fxType == FX_REVERB) {
        mReverb.SetParam(mReverbParam);
        mReverb.GetRequiredMemSize();
        mWorkBuffer = buffer;
        mWorkBufferSize = size;
        mFxType = fxType;
        mReverb.AssignWorkBuffer(buffer, size);
    } else if (fxType == FX_CHORUS) {
        mChorus.SetParam(mChorusParam);
        mChorus.GetRequiredMemSize();
        mWorkBuffer = buffer;
        mWorkBufferSize = size;
        mFxType = fxType;
        mChorus.AssignWorkBuffer(buffer, size);
    } else if (fxType == FX_DELAY) {
        mDelay.SetParam(mDelayParam);
        mDelay.GetRequiredMemSize();
        mWorkBuffer = buffer;
        mWorkBufferSize = size;
        mFxType = fxType;
        mDelay.AssignWorkBuffer(buffer, size);
    }

    return nw4r::snd::detail::AxManager::GetInstance()
        .AppendEffect((nw4r::snd::AuxBus)mBusId, pFx);
}

// Two-slot holder: the slots drive aux buses A (0) and B (1).
FxSoundPair::FxSoundPair() {
    mSlot[0].mBusId = 0;
    mSlot[1].mBusId = 1;
}

// Clears both slots' active effects before the slot array is destroyed.
FxSoundPair::~FxSoundPair() {
    mSlot[0].clearEffect();
    mSlot[1].clearEffect();
}

int FxSoundPair::clearEffect(int index, int frame) {
    int result;
    FxSoundSlot* slot = &mSlot[index];
    result = (slot->mWorkBuffer != nullptr);
    if (slot->mWorkBuffer) {
        nw4r::snd::detail::AxManager::GetInstance()
            .ClearEffect((nw4r::snd::AuxBus)slot->mBusId, frame);
        if (frame == 0) {
            if (slot->mFxType == FxSoundSlot::FX_REVERB)
                slot->mReverb.ReleaseWorkBuffer();
            else if (slot->mFxType == FxSoundSlot::FX_CHORUS)
                slot->mChorus.ReleaseWorkBuffer();
            else if (slot->mFxType == FxSoundSlot::FX_DELAY)
                slot->mDelay.ReleaseWorkBuffer();
            slot->mWorkBuffer = nullptr;
        }
    }
    return result;
}

bool FxSoundPair::applyEffect(int index, int fxType, void* buffer, u32 size) {
    return mSlot[index].applyEffect(fxType, buffer, size);
}
