#ifndef NW4R_SND_SOUND_PLAYER_H
#define NW4R_SND_SOUND_PLAYER_H
#include <nw4r/types_nw4r.h>

#include <nw4r/snd/snd_BasicSound.h>
#include <nw4r/snd/snd_PlayerHeap.h>
#include <nw4r/snd/snd_SoundHandle.h>

#include <revolution/WPAD.h>

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

// Retail .sdata2 constants used by the ctor pool (lbl_eu_8066A058 = 1.0f,
// lbl_eu_8066A05C = 0.0f). Declaration only - MWCC emits sda21 relocs with
// the retail names instead of TU-local @N pool cookies (MWCC_CASES §1b).

namespace nw4r {
namespace snd {

// Forward declarations
class SoundActor;
namespace detail {
class ExternalSoundPlayer;
class SeqSound;
template <typename T> class SoundInstanceManager;
class StrmSound;
class WaveSound;
} // namespace detail

class SoundPlayer {
    // BasicSound::UpdateParam reads the player's biquad/send fields directly.
    friend class detail::BasicSound;

public:
    SoundPlayer();
    ~SoundPlayer();

    void InitParam();
    void Update();

    void StopAllSound(int frames);
    void PauseAllSound(bool flag, int frames);

    void SetVolume(f32 volume);

    int detail_GetOutputLine() const {
        return mOutputLineFlag;
    }
    f32 GetLpfFreq() const {
        return mLpfFreq;
    }
    int GetBiquadFilterType() const {
        return mBiquadType;
    }
    f32 GetBiquadFilterValue() const {
        return mBiquadValue;
    }
    f32 GetMainSend() const {
        return mMainSend;
    }
    f32 GetFxSend(int idx) const {
        return mFxSend[idx];
    }

    f32 GetRemoteOutVolume(int idx) const;

    void detail_InsertSoundList(detail::BasicSound* pSound);
    void detail_RemoveSoundList(detail::BasicSound* pSound);

    void detail_InsertPriorityList(detail::BasicSound* pSound);
    void detail_RemovePriorityList(detail::BasicSound* pSound);

    void detail_SortPriorityList(detail::BasicSound* pSound);
    void detail_SortPriorityList();

    bool detail_AppendSound(detail::BasicSound* pSound);
    void detail_RemoveSound(detail::BasicSound* pSound);
    bool detail_CanPlaySound(int priority);

    void SetFxSend(AuxBus bus, f32 send);

    detail::SeqSound* detail_AllocSeqSound(
        int priority, int startPriority,
        detail::BasicSound::AmbientInfo* pArgInfo,
        SoundActor* pActor, u32 id,
        detail::SoundInstanceManager<detail::SeqSound>* pManager);

    detail::StrmSound* detail_AllocStrmSound(
        int priority, int startPriority,
        detail::BasicSound::AmbientInfo* pArgInfo,
        SoundActor* pActor, u32 id,
        detail::SoundInstanceManager<detail::StrmSound>* pManager);

    detail::WaveSound* detail_AllocWaveSound(
        int priority, int startPriority,
        detail::BasicSound::AmbientInfo* pArgInfo,
        SoundActor* pActor, u32 id,
        detail::SoundInstanceManager<detail::WaveSound>* pManager);

    int CalcPriorityReduction(detail::BasicSound::AmbientArgInfo* pArgInfo,
                              u32 id);

    void InitAmbientArg(detail::BasicSound* pSound,
                        detail::BasicSound::AmbientArgInfo* pArgInfo);

    void SetPlayableSoundCount(int count);
    void detail_SetPlayableSoundLimit(int limit);

    bool CheckPlayableSoundCount(int startPriority,
                                 detail::ExternalSoundPlayer* pExtPlayer);

    void detail_AppendPlayerHeap(detail::PlayerHeap* pHeap);
    detail::PlayerHeap* detail_AllocPlayerHeap(detail::BasicSound* pSound);
    void detail_FreePlayerHeap(detail::BasicSound* pSound);

    int GetPlayingSoundCount() const {
        return mSoundList.GetSize();
    }
    int GetPlayableSoundCount() const {
        return mPlayableCount;
    }

    f32 GetVolume() const {
        return mVolume;
    }

    template <typename TForEachFunc>
    TForEachFunc ForEachSound(TForEachFunc pFunc, bool reverse) {
        if (reverse) {
            detail::BasicSoundPlayerPlayList::RevIterator it =
                mSoundList.GetBeginReverseIter();

            while (it != mSoundList.GetEndReverseIter()) {
                detail::BasicSoundPlayerPlayList::RevIterator curr = it;

                SoundHandle handle;
                handle.detail_AttachSoundAsTempHandle(&*curr);
                pFunc(handle);

                if (handle.IsAttachedSound()) {
                    ++it;
                }
            }
        } else {
            NW4R_UT_LINKLIST_FOREACH_SAFE(it, mSoundList, {
                SoundHandle handle;
                handle.detail_AttachSoundAsTempHandle(&*it);
                pFunc(handle);
            });
        }

        return pFunc;
    }

    detail::BasicSound* detail_GetLowestPrioritySound() {
        // @bug UB when the list is empty
        return &mPriorityList.GetFront();
    }

    f32 detail_GetMainOutVolume() const {
        return mMainOutVolume;
    }

private:
    detail::BasicSoundPlayerPlayList mSoundList;    // at 0x0
    detail::BasicSoundPlayerPrioList mPriorityList; // at 0xC
    detail::PlayerHeapList mHeapList;               // at 0x18

    u32 mPlayableCount; // at 0x24
    u32 mPlayableLimit; // at 0x28

    f32 mVolume;                                // at 0x2C
    f32 mLpfFreq;                               // at 0x30
    int mOutputLineFlag;                        // at 0x34
    f32 mMainOutVolume;                         // at 0x38
    int mBiquadType;                            // at 0x3C
    f32 mBiquadValue;                           // at 0x40
    f32 mRemoteOutVolume[WPAD_MAX_CONTROLLERS]; // at 0x44
    f32 mMainSend;                              // at 0x54
    f32 mFxSend[AUX_BUS_NUM];                   // at 0x58
};

} // namespace snd
} // namespace nw4r

#endif
