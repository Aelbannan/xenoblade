#include <nw4r/snd/snd_PlayerHeap.h>

#include <nw4r/snd/snd_DisposeCallbackManager.h>
#include <nw4r/snd/snd_SoundThread.h>

namespace nw4r {
namespace snd {
namespace detail {

PlayerHeap::PlayerHeap() {
    mSound = NULL;
    mPlayer = NULL;
    mStart = NULL;
    mEnd = NULL;
    mCurrent = NULL;
    node.Init();
}

PlayerHeap::~PlayerHeap() {
    {
        SoundThread::AutoLock lock;

        DisposeCallbackManager::GetInstance().Dispose(
            mStart,
            ut::GetOffsetFromPtr(mStart, mCurrent),
            NULL);
        DisposeCallbackManager::GetInstance().DisposeWave(
            mStart,
            ut::GetOffsetFromPtr(mStart, mCurrent),
            NULL);
        mCurrent = mStart;
    }
    mCurrent = NULL;
}

bool PlayerHeap::Create(void* pBase, u32 size) {
    void* pEnd = ut::AddOffsetToPtr(pBase, size);
    void* pStart = ut::RoundUp(pBase, 32);

    if (pStart > pEnd) {
        return false;
    }

    mStart = pStart;
    mEnd = pEnd;
    mCurrent = pStart;
    return true;
}

void* PlayerHeap::Alloc(u32 size) {
    void* pBlock = mCurrent;
    void* pNext = ut::AddOffsetToPtr(pBlock, size);

    if (pNext > mEnd) {
        return NULL;
    }

    mCurrent = ut::RoundUp(pNext, 32);
    return pBlock;
}

void PlayerHeap::Clear() {
    SoundThread::AutoLock lock;

    DisposeCallbackManager::GetInstance().Dispose(
        mStart, ut::GetOffsetFromPtr(mStart, mCurrent),
        NULL);
    DisposeCallbackManager::GetInstance().DisposeWave(
        mStart, ut::GetOffsetFromPtr(mStart, mCurrent),
        NULL);
    mCurrent = mStart;
}

u32 PlayerHeap::GetFreeSize() const {
    return ut::GetOffsetFromPtr(mCurrent, mEnd);
}

void PlayerHeap::AttachSound(BasicSound* pSound) {
    mSound = pSound;
}

void PlayerHeap::DetachSound(BasicSound* pSound) {
    (void)pSound;
    mSound = NULL;
}

} // namespace detail
} // namespace snd
} // namespace nw4r
