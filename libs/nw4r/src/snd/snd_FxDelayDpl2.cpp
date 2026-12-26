#include <nw4r/snd.h>
#include <nw4r/ut.h>
#include <nw4r/snd/snd_FxDelayDpl2.h>

namespace nw4r {
namespace snd {

FxDelayDpl2::FxDelayDpl2() : mIsActive(false) {
    detail::FxDelayParam param;
    SetParam(param);
}

u32 FxDelayDpl2::GetRequiredMemSize() {
    u32 memSize = ut::RoundUp(AXFXDelayExpGetMemSize(&mDelayExp) +
                                  detail::AxfxImpl::HEAP_SIZE_MIN,
                              32);
    u32 required = ut::RoundUp(AXFXDelayExpGetMemSizeDpl2(&mDelayExpDpl2) +
                                  detail::AxfxImpl::HEAP_SIZE_MIN,
                              32);
    if (required < memSize) {
        required = memSize;
    }
    return required;
}

bool FxDelayDpl2::AssignWorkBuffer(void* pBuffer, u32 size) {
    return mImpl.CreateHeap(pBuffer, size);
}

void FxDelayDpl2::ReleaseWorkBuffer() {
    mImpl.DestroyHeap();
}

bool FxDelayDpl2::StartUp() {
    if (GetRequiredMemSize() > mImpl.GetHeapTotalSize()) {
        return false;
    }

    AXFXAllocHook allocHook;
    AXFXFreeHook freeHook;

    BOOL success;
    if (detail::AxManager::GetInstance().GetOutputMode() == OUTPUT_MODE_DPL2) {
        mOutputMode = 1;
        mImpl.HookAlloc(&allocHook, &freeHook);
        success = AXFXDelayExpInitDpl2(&mDelayExpDpl2);
        mImpl.RestoreAlloc(allocHook, freeHook);
        (void)AXFXDelayExpGetMemSizeDpl2(&mDelayExpDpl2); // debug leftover
    } else {
        mOutputMode = 0;
        mImpl.HookAlloc(&allocHook, &freeHook);
        success = AXFXDelayExpInit(&mDelayExp);
        mImpl.RestoreAlloc(allocHook, freeHook);
        (void)AXFXDelayExpGetMemSize(&mDelayExp); // debug leftover
    }

    mIsActive = true;
    return success;
}

void FxDelayDpl2::Shutdown() {
    if (!mIsActive) {
        return;
    }

    mIsActive = false;

    AXFXAllocHook allocHook;
    AXFXFreeHook freeHook;
    mImpl.HookAlloc(&allocHook, &freeHook);

    if (mOutputMode == 1) {
        AXFXDelayExpShutdownDpl2(&mDelayExpDpl2);
    } else {
        AXFXDelayExpShutdown(&mDelayExp);
    }

    mImpl.RestoreAlloc(allocHook, freeHook);
}

bool FxDelayDpl2::SetParam(const detail::FxDelayParam& rParam) {
    mParam.delay = rParam.delay;
    mParam.feedback = rParam.feedback;
    mParam.outGain = rParam.outGain;
    mParam.delayTimeMax = rParam.delayTimeMax;
    mParam.iir = rParam.iir;

    // Clamp delayTimeMax: max(x, minDelay)
    f32 clampedMax = ut::Max(rParam.delayTimeMax, 0.04f);
    bool changed = (clampedMax != mDelayExp.delayTimeMax);
    mDelayExpDpl2.delayTimeMax = clampedMax;
    mDelayExp.delayTimeMax = clampedMax;

    // Clamp delayTime into [minDelay, delayTimeMax]
    f32 clampedDelay = ut::Clamp(rParam.delay, 0.04f, rParam.delayTimeMax);
    mDelayExpDpl2.delayTime = clampedDelay;
    mDelayExp.delayTime = clampedDelay;

    // Clamp feedback to [maxFeedback]
    f32 clampedFeedback = ut::Clamp(rParam.feedback, 0.0f, 0.99f);
    mDelayExpDpl2.feedback = clampedFeedback;
    mDelayExp.feedback = clampedFeedback;

    // Clamp iir to [1, max]
    f32 clampedIir = ut::Clamp(rParam.iir, 0.0f, 1.0f);
    mDelayExpDpl2.iir = clampedIir;
    mDelayExp.iir = clampedIir;

    // Clamp outGain to [1, max]
    f32 clampedOutGain = ut::Clamp(rParam.outGain, 0.0f, 1.0f);
    mDelayExpDpl2.outGain = clampedOutGain;
    mDelayExp.outGain = clampedOutGain;

    mDelayExp.busIn = NULL;
    mDelayExp.busOut = NULL;
    mDelayExp.sendGain = 0.0f;
    mDelayExpDpl2.busIn = NULL;
    mDelayExpDpl2.busOut = NULL;
    mDelayExpDpl2.sendGain = 0.0f;

    if (!mIsActive) {
        return true;
    }

    if (GetRequiredMemSize() > mImpl.GetHeapTotalSize()) {
        return false;
    }

    BOOL success;
    if (changed) {
        AXFXAllocHook allocHook;
        AXFXFreeHook freeHook;
        mImpl.HookAlloc(&allocHook, &freeHook);

        if (mOutputMode == 1) {
            success = AXFXDelayExpSettingsDpl2(&mDelayExpDpl2);
        } else {
            success = AXFXDelayExpSettings(&mDelayExp);
        }

        mImpl.RestoreAlloc(allocHook, freeHook);
    } else if (mOutputMode == 1) {
        success = AXFXDelayExpSettingsUpdateDpl2(&mDelayExpDpl2);
    } else {
        success = AXFXDelayExpSettingsUpdate(&mDelayExp);
    }

    return success;
}

void FxDelayDpl2::UpdateBuffer(int channels, void** ppBuffer, u32 size,
                               SampleFormat format, f32 sampleRate,
                               OutputMode mode) {
#pragma unused(channels)
#pragma unused(size)
#pragma unused(format)
#pragma unused(sampleRate)

    if (!mIsActive) {
        return;
    }

    bool isDpl2 = (mode == OUTPUT_MODE_DPL2);
    if (isDpl2 != mOutputMode) {
        return;
    }

    if (mOutputMode == 1) {
        AXFX_BUFFERUPDATE_DPL2 buf;
        buf.left = static_cast<s32*>(ppBuffer[AX_DPL2_L]);
        buf.right = static_cast<s32*>(ppBuffer[AX_DPL2_R]);
        buf.left_surround = static_cast<s32*>(ppBuffer[AX_DPL2_LS]);
        buf.right_surround = static_cast<s32*>(ppBuffer[AX_DPL2_RS]);
        AXFXDelayExpCallbackDpl2(&buf, &mDelayExpDpl2);
    } else {
        AXFX_BUFFERUPDATE buf;
        buf.left = static_cast<s32*>(ppBuffer[AX_STEREO_L]);
        buf.right = static_cast<s32*>(ppBuffer[AX_STEREO_R]);
        buf.surround = static_cast<s32*>(ppBuffer[AX_STEREO_S]);
        AXFXDelayExpCallback(&buf, &mDelayExp);
    }
}

void FxDelayDpl2::OnChangeOutputMode() {
    int isDpl2 =
        detail::AxManager::GetInstance().GetOutputMode() == OUTPUT_MODE_DPL2;
    if (mOutputMode == isDpl2) {
        return;
    }

    Shutdown();
    StartUp();
}

} // namespace snd
} // namespace nw4r