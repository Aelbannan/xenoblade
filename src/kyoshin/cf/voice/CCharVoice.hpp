#pragma once

#include <types.h>
#include <nw4r/math/math_types.h>

// Opaque sound-system / scene types referenced through pointers only.
struct CVoiceSndMgr;        // sound-manager singleton (gmScene)
struct CVoicePoseBlock;     // scene pose/xform block (CScn::findCamera result)
struct CVoiceBattleSndMgr;  // battle sound manager (CfObjectMove_relaySubB0Slot60 result)

namespace cf {

class CfObjectModel;  // voice owner: an actor's CfObjectMove base / an NPC or enemy driver

/**
 * cf::CCharVoice -- single character voice playback instance.
 *
 * Each instance manages a voice file path and interacts with the sound
 * system to play/stop/update character voices.  The owner object decides
 * which voice profile (normal vs battle) is used.
 *
 * Retail: __vt__Q22cf10CCharVoice = {RTTI, 0, __dt__Q22cf10CCharVoiceFv, pad}
 * (one virtual, the dtor) and __RTTI__Q22cf10CCharVoice has no base list.
 * The dtor is inline: its only out-of-line copy is the weak one at
 * 0x80080EA0 in CfGameManager's weak-dtor cluster. The vptr follows the
 * data members (0x3C), as in retail.
 *
 * Field layout (total size 0x40 = 64 bytes):
 *   0x00  mOwner            owning object (its CfObjectMove base)
 *   0x04  mVoiceId          current voice ID
 *   0x08  mPriorityCheck    priority value for play-through gate
 *   0x0C  mSoundHandle      handle from archive-voice sound system
 *   0x10  mFileName[0x20]   voice file path buffer (32 bytes)
 *   0x30  mFileNameLen      strlen of mFileName
 *   0x34  mField34          offset into mFileName for digit formatting
 *   0x38  mBattleSndHandle  sound handle for battle-voice path
 *   0x3C  vptr              __vt__Q22cf10CCharVoice
 */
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
};

} // namespace cf

// Stop the voice playing on `voice` (retail unmangled name; defined in CCharVoice.cpp).
extern "C" void stopVoiceB(cf::CCharVoice* voice);
extern "C" bool playGated(cf::CCharVoice* voice, float volume, int voiceId, int priority);

// 4-byte zero blob at .rodata:0x805106D4 (empty default voice name).
// Declared as a struct so a struct-pointer local makes MWCC materialize
// the base address once (lis/addi) instead of rematerializing per use.
// The pad keeps the declared size > 8 bytes so MWCC does not treat it
// as an sbss-eligible small extern (which would force sda21 addressing).
struct CVoiceName {
    char str[4];
    char pad[12];
};

// Raw 3-float position block copied as raw bytes by updatePosition's
// fallback branch (retail copies it with lwz/stw, i.e. a struct copy).
// The union's u32 member keeps the copy integer-typed.
union CVoicePos {
    float f[3];  // 0x00-0x0B
    u32   u[3];
};

