#include <nw4r/snd.h>

namespace nw4r {
namespace snd {
namespace detail {

MmlSeqTrack::MmlSeqTrack() {}

ParseResult MmlSeqTrack::Parse(bool doNoteOn) {
    return mParser->Parse(this, doNoteOn);
}

MmlSeqTrack::~MmlSeqTrack() {}

} // namespace detail
} // namespace snd
} // namespace nw4r
