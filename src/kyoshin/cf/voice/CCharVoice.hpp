#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "monolib/math/CVec3.hpp"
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
    ml::CVec3 getSoundPos();
    void stopCurrent();
    void stopVoiceA();
    bool playGated(float volume, int voiceId, int priority);
    void stopVoiceB();
};

} // namespace cf

// Writes the path of a voice file: character index, voice number. False when there is no such file.
bool formatVoiceFilePath(ml::FixStr<32>& path, int index, int value);

extern char* sVoicePathTemplates[2]; // voice path template pair (path, null)
