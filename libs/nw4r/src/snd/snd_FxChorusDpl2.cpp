#include <nw4r/snd.h>
#include <nw4r/ut.h>
#include <nw4r/snd/snd_FxChorusDpl2.h>

namespace nw4r {
namespace snd {

FxChorusDpl2::FxChorusDpl2() : mIsActive(false) {
    detail::FxChorusParam param;
    SetParam(param);
}

u32 FxChorusDpl2::GetRequiredMemSize() {
    u32 memSize = ut::RoundUp(AXFXChorusExpGetMemSize(&mMono) +
                                  detail::AxfxImpl::HEAP_SIZE_MIN,
                              32);
    u32 required = ut::RoundUp(AXFXChorusExpGetMemSizeDpl2(&mDpl2) +
                                  detail::AxfxImpl::HEAP_SIZE_MIN,
                              32);
    if (required < memSize) {
        required = memSize;
    }
    return required;
}

bool FxChorusDpl2::AssignWorkBuffer(void* pBuffer, u32 size) {
    return mImpl.CreateHeap(pBuffer, size);
}

void FxChorusDpl2::ReleaseWorkBuffer() {
    mImpl.DestroyHeap();
}

bool FxChorusDpl2::StartUp() {
    if (GetRequiredMemSize() > mImpl.GetHeapTotalSize()) {
        return false;
    }

    AXFXAllocHook allocHook;
    AXFXFreeHook freeHook;

    BOOL success;
    if (detail::AxManager::GetInstance().GetOutputMode() == OUTPUT_MODE_DPL2) {
        mOutputMode = 1;
        mImpl.HookAlloc(&allocHook, &freeHook);

        success = AXFXChorusExpInitDpl2(&mDpl2);
        mImpl.RestoreAlloc(allocHook, freeHook);

        (void)AXFXChorusExpGetMemSizeDpl2(&mDpl2); // debug leftover
    } else {
        mOutputMode = 0;
        mImpl.HookAlloc(&allocHook, &freeHook);

        success = AXFXChorusExpInit(&mMono);
        mImpl.RestoreAlloc(allocHook, freeHook);

        (void)AXFXChorusExpGetMemSize(&mMono); // debug leftover
    }

    mIsActive = true;

    return success;
}

void FxChorusDpl2::Shutdown() {
    if (!mIsActive) {
        return;
    }

    mIsActive = false;

    AXFXAllocHook allocHook;
    AXFXFreeHook freeHook;
    mImpl.HookAlloc(&allocHook, &freeHook);

    if (mOutputMode == 1) {
        AXFXChorusExpShutdownDpl2(&mDpl2);
    } else {
        AXFXChorusExpShutdown(&mMono);
    }

    mImpl.RestoreAlloc(allocHook, freeHook);
}

bool FxChorusDpl2::SetParam(const detail::FxChorusParam& rParam) {
    mParam = rParam;

    f32 v = ut::Clamp(rParam.delayTime, 0.1f, 50.0f);
    mDpl2.delayTime = v;
    mMono.delayTime = v;

    v = ut::Clamp(rParam.depth, 0.0f, 1.0f);
    mDpl2.depth = v;
    mMono.depth = v;

    v = ut::Clamp(rParam.rate, 0.1f, 2.0f);
    mDpl2.rate = v;
    mMono.rate = v;

    v = ut::Clamp(rParam.feedback, 0.0f, 0.99f);
    mDpl2.feedback = v;
    mMono.feedback = v;

    v = ut::Clamp(rParam.outGain, 0.0f, 1.0f);
    mDpl2.outGain = v;
    mMono.outGain = v;

    mMono.busIn = NULL;
    mMono.busOut = NULL;
    mMono.sendGain = 0.0f;
    mDpl2.busIn = NULL;
    mDpl2.busOut = NULL;
    mDpl2.sendGain = 0.0f;

    if (!mIsActive) {
        return true;
    }

    if (GetRequiredMemSize() > mImpl.GetHeapTotalSize()) {
        return false;
    }

    BOOL result;
    if (mOutputMode == 1) {
        result = AXFXChorusExpSettingsUpdateDpl2(&mDpl2);
    } else {
        result = AXFXChorusExpSettingsUpdate(&mMono);
    }
    return result != 0;
}

void FxChorusDpl2::UpdateBuffer(int channels, void** ppBuffer, u32 size,
                                SampleFormat format, f32 sampleRate,
                                OutputMode mode) {
#pragma unused(channels)
#pragma unused(size)
#pragma unused(format)
#pragma unused(sampleRate)

    if (!mIsActive) {
        return;
    }

    if ((mode == OUTPUT_MODE_DPL2) != mOutputMode) {
        return;
    }

    if (mOutputMode == 1) {
        AXFX_BUFFERUPDATE_DPL2 buffer;
        buffer.left = static_cast<s32*>(ppBuffer[AX_DPL2_L]);
        buffer.right = static_cast<s32*>(ppBuffer[AX_DPL2_R]);
        buffer.left_surround = static_cast<s32*>(ppBuffer[AX_DPL2_LS]);
        buffer.right_surround = static_cast<s32*>(ppBuffer[AX_DPL2_RS]);
        AXFXChorusExpCallbackDpl2(&buffer, &mDpl2);
    } else {
        AXFX_BUFFERUPDATE buffer;
        buffer.left = static_cast<s32*>(ppBuffer[AX_STEREO_L]);
        buffer.right = static_cast<s32*>(ppBuffer[AX_STEREO_R]);
        buffer.surround = static_cast<s32*>(ppBuffer[AX_STEREO_S]);
        AXFXChorusExpCallback(&buffer, &mMono);
    }
}

void FxChorusDpl2::OnChangeOutputMode() {
    bool dpl2 =
        (detail::AxManager::GetInstance().GetOutputMode() == OUTPUT_MODE_DPL2);
    if (mOutputMode == dpl2) {
        return;
    }

    Shutdown();
    StartUp();
}

} // namespace snd
} // namespace nw4r
