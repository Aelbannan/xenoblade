#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "monolib/math/CVec3.hpp"
#include <nw4r/math/math_types.h>

// Opaque sound-system / scene types referenced through pointers only.
struct CVoiceSndMgr;        // sound-manager singleton (gmScene)

namespace cf {

class CfObjectModel;  // voice owner: an actor's CfObjectMove base / an NPC or enemy driver

// The voice of a character. The voice of a party member or a townsperson is an audio file per line, which the menu
// sound manager plays; the voice of an enemy is a sound of its battle sound file.
class CCharVoice {
public:
    CfObjectModel* mOwner;     // 0x00
    s32   mVoiceId;          // 0x04
    s32   mPriority;    // 0x08
    s32   mSoundHandle;      // 0x0C
    ml::FixStr<32> mFileName;  // 0x10
    s32   mVoiceNoPos; // 0x34 place of the digits of the voice number in mFileName
    u16   mEnemySoundHandle;  // 0x38
    // 2 bytes padding to 0x3C

    CCharVoice();
    virtual ~CCharVoice() {}  // vptr at 0x3C
    void attachOwner(CfObjectModel* owner);
    void updatePosition();
    ml::CVec3 getSoundPos();
    void stopCurrent();
    // Stops the voice before the owner goes away. name-guess
    void release();
    bool playGated(float volume, int voiceId, int priority);
    void stop();
};

} // namespace cf

// Writes the path of a voice file: character index, voice number. False when there is no such file.
bool formatVoiceFilePath(ml::FixStr<32>& path, int index, int value);

extern char* sVoicePathTemplates[2]; // voice path template pair (path, null)
