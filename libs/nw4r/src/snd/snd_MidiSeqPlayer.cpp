#include <nw4r/snd.h>

namespace nw4r {
namespace snd {
namespace detail {

// dead-stripped: retail keeps only the SeqPlayer inline virtuals and thunks that
// this class's vtable instantiates. The class is named after the file. Retail
// emits SeqPlayer::ChannelCallback from snd_SeqPlayer.cpp instead of here, so
// this class overrides it.
class MidiSeqPlayer : public SeqPlayer {
public:
    virtual ~MidiSeqPlayer(); // at 0x8

    virtual void ChannelCallback(Channel* pChannel); // at 0x58
};

MidiSeqPlayer::~MidiSeqPlayer() {}

void MidiSeqPlayer::ChannelCallback(Channel* /* pChannel */) {}

} // namespace detail
} // namespace snd
} // namespace nw4r
