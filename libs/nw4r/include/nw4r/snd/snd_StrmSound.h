#ifndef NW4R_SND_STRM_SOUND_H
#define NW4R_SND_STRM_SOUND_H
#include <nw4r/types_nw4r.h>

#include <nw4r/snd/snd_BasicSound.h>
#include <nw4r/snd/snd_StrmPlayer.h>

#include <nw4r/ut.h>

namespace nw4r {
namespace snd {

// Forward declarations
class StrmSoundHandle;

namespace detail {
template <typename T> class SoundInstanceManager;
class StrmBufferPool;
} // namespace detail

namespace detail {

class StrmSound : public BasicSound {
    friend class nw4r::snd::StrmSoundHandle;

public:
    NW4R_UT_RTTI_DECL(StrmSound);

public:
    StrmSound(SoundInstanceManager<StrmSound>* pManager, int priority,
              int ambientPriority);
    virtual ~StrmSound();

    virtual void Shutdown(); // at 0x28
    virtual bool IsPrepared() const; // at 0x2C

    // Hides BasicSound's.
    virtual bool IsAttachedTempSpecialHandle();   // at 0x5C
    virtual void DetachTempSpecialHandle();       // at 0x60

    virtual BasicPlayer& GetBasicPlayer(); // at 0x68
    virtual const BasicPlayer& GetBasicPlayer() const; // at 0x6C

    int Setup(StrmBufferPool* pPool, int channels, u16 trackMask);
    bool Prepare(StrmPlayer::StartOffsetType offsetType, s32 offset,
                 ut::FileStream* pStream);
    void InitParam();
    void UpdateMoveValue();

    // Overrides of BasicSound
    virtual void OnUpdatePlayerPriority();
    virtual void UpdateParam();

    void* GetFileStreamBuffer() {
        return mFileStreamBuffer;
    }
    s32 GetFileStreamBufferSize() {
        return sizeof(mFileStreamBuffer);
    }

private:
    static const int FILE_STREAM_BUFFER_SIZE = 512;

private:
    StrmPlayer mStrmPlayer;                    // at 0x10C
    StrmSoundHandle* mTempSpecialHandle;       // at 0xE44
    SoundInstanceManager<StrmSound>* mManager; // at 0xE48
    MoveValue<f32, int> mMoveValue[8];         // at 0xE4C
    char mFileStreamBuffer[FILE_STREAM_BUFFER_SIZE]; // at 0xECC
    u8 field_0x10CC[4]; // at 0x10CC (retail allocates 0x10D0 bytes per sound)
};

} // namespace detail
} // namespace snd
} // namespace nw4r

#endif
