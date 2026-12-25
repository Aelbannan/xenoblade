#include <nw4r/snd.h>
#include <nw4r/ut.h>

namespace nw4r {
namespace snd {
namespace detail {

NW4R_UT_RTTI_DEF_DERIVED(StrmSound, BasicSound);

StrmSound::StrmSound(SoundInstanceManager<StrmSound>* pManager, int priority,
                     int ambientPriority)
    : BasicSound(priority, ambientPriority), mTempSpecialHandle(NULL),
      mManager(pManager) {}

void StrmSound::InitParam() {
    BasicSound::InitParam();

    // Each track's move value is first settled at 1.0f (InitValue), then a
    // 1-frame move toward 1.0f is started (SetTarget); SetTarget
    // re-derives the origin from GetValue() (1.0f here since
    // counter==frame==0).
    for (int i = 0; i < 8; i++) {
        mMoveValue[i].InitValue(0.0f);
        mMoveValue[i].SetTarget(1.0f, 1);
    }
}

int StrmSound::Setup(StrmBufferPool* pPool, int channels, u16 trackMask) {
    InitParam();
    return mStrmPlayer.Setup(pPool, channels, trackMask, GetVoiceOutCount());
}

bool StrmSound::Prepare(StrmPlayer::StartOffsetType offsetType, s32 offset,
                        ut::FileStream* pStream) {
    if (!mStrmPlayer.Prepare(pStream, offsetType, offset)) {
        mStrmPlayer.Shutdown();
        return false;
    }
    return true;
}

void StrmSound::UpdateMoveValue() {
    BasicSound::UpdateMoveValue();

    for (int i = 0; i < 8; i++) {
        if (mStrmPlayer.GetPlayerTrack(i) == NULL) {
            continue;
        }

        mMoveValue[i].Update();
    }
}

void StrmSound::UpdateParam() {
    BasicSound::UpdateParam();

    for (int i = 0; i < 8; i++) {
        if (mStrmPlayer.GetPlayerTrack(i) == NULL) {
            continue;
        }

        mStrmPlayer.SetTrackVolume(1UL << i, mMoveValue[i].GetValue());
    }
}

void StrmSound::Shutdown() {
    BasicSound::Shutdown();
    mManager->Free(this);
}

StrmSound::~StrmSound() {}

void StrmSound::OnUpdatePlayerPriority() {
    mManager->UpdatePriority(this, CalcCurrentPlayerPriority());
}

bool StrmSound::IsAttachedTempSpecialHandle() {
    return mTempSpecialHandle != NULL;
}

void StrmSound::DetachTempSpecialHandle() {
    mTempSpecialHandle->DetachSound();
}

BasicPlayer& StrmSound::GetBasicPlayer() {
    return mStrmPlayer;
}

const BasicPlayer& StrmSound::GetBasicPlayer() const {
    return mStrmPlayer;
}

bool StrmSound::IsPrepared() const {
    return mStrmPlayer.IsPrepared();
}

} // namespace detail
} // namespace snd
} // namespace nw4r
