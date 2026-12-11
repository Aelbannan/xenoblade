#include <nw4r/snd.h>
#include <nw4r/ut.h>

using nw4r::snd::detail::SeqPlayer;

void SeqPlayer::OnUpdateFrameSoundThread() {
    Update();
}
void SeqPlayer::OnShutdownSoundThread() { Stop(); }
void SeqPlayer::InvalidateWaveData(const void*, const void*) {}
bool SeqPlayer::IsPause() const {
    return mPauseFlag;
}
bool SeqPlayer::IsStarted() const {
    return mStartedFlag;
}
bool SeqPlayer::IsActive() const {
    return mActiveFlag;
}

namespace nw4r {
namespace snd {
namespace detail {

class MidiSeqPlayer : public SeqPlayer {
public:
    virtual ~MidiSeqPlayer();
};

MidiSeqPlayer::~MidiSeqPlayer() {}

} // namespace detail
} // namespace snd
} // namespace nw4r
