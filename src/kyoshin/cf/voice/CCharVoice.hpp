#pragma once

#include <types.h>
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
    char  mFileName[0x20];  // 0x10
    u32   mFileNameLen;      // 0x30
    s32   mField34;          // 0x34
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


// 4-byte zero blob at .rodata:0x805106D4 (empty default voice name).
// Declared as a struct so a struct-pointer local makes MWCC materialize
// the base address once (lis/addi) instead of rematerializing per use.
// The pad keeps the declared size > 8 bytes so MWCC does not treat it
// as an sbss-eligible small extern (which would force sda21 addressing).
struct CVoiceName {
    char str[4];
    char pad[12];
};

