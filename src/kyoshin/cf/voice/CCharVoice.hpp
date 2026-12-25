#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"
#include <nw4r/math/math_types.h>

// Opaque sound-system / scene types referenced through pointers only.
struct CVoiceSndMgr;        // sound-manager singleton (gmScene)

namespace cf {

class CfObjectModel;  // voice owner: an actor's CfObjectMove base / an NPC or enemy driver

// One voice of a character: builds the file name of a line, plays, stops and updates
// it. The owner decides which profile (field or battle) applies.
class CCharVoice {
public:
    CfObjectModel* mOwner;     // 0x00
    s32   mVoiceId;          // 0x04
    s32   mPriorityCheck;    // 0x08
    s32   mSoundHandle;      // 0x0C
    ml::FixStr<32> mFileName;  // 0x10
    s32   mVoiceNoPos; // 0x34 place of the digits of the voice number in mFileName
    u16   mBattleSndHandle;  // 0x38
    // 2 bytes padding to 0x3C

    CCharVoice();
    virtual ~CCharVoice() {}  // vptr at 0x3C
    void attachOwner(CfObjectModel* owner);
    void updatePosition();
    void stopVoiceA();
    bool playGated(float volume, int voiceId, int priority);
    void stopVoiceB();
};

} // namespace cf


// The empty default name. 16 bytes long: retail does not address it as a small object.
struct CVoiceName {
    char str[4];
    char pad[12];
};

