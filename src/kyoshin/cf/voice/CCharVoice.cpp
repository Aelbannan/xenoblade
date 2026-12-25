#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/menu/MenuSnd.hpp"
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"

cf::CCharVoice::CCharVoice()
    : mOwner(nullptr), mVoiceId(-1), mPriorityCheck(-1), mSoundHandle(-1), mFileName(""), mVoiceNoPos(0),
      mBattleSndHandle(0xFFFF) {}

void cf::CCharVoice::attachOwner(cf::CfObjectModel* owner)
{
    if (owner == nullptr) return;

    u32 flags = owner->mKindFlags;

    // Characters have voice files, enemies battle sounds.
    if ((flags & cf::CfObject::KIND_PC) || (flags & cf::CfObject::KIND_HUMAN_NPC)) {
        mOwner = owner;

        u32 py;
        u32 px;
        u32 posType;
        u32 pz;
        unpackToken(owner->mResToken,
                      &pz, &posType, &px, &py);

        if (posType == 8) posType = 3;

        char* vp = sVoicePathTemplates[0];
        mFileName = vp;

        mFileName.mString[0x0A] = '0' + (posType / 10);
        mFileName.mString[0x0B] = '0' + (posType % 10);
        mFileName.mString[0x0F] = '0' + (posType / 10);
        mFileName.mString[0x10] = '0' + (posType % 10);

        mVoiceNoPos     = 0x12;
        mSoundHandle = -1;

    } else if (flags & cf::CfObject::KIND_ENE) {
        mOwner           = owner;
        mBattleSndHandle = 0xFFFF;
    }
}

bool formatVoiceFilePath(ml::FixStr<32>& path, int index, int value)
{
    if (index < 1 || index > 13) return false;
    if (value < 0 || value > 9999) return false;

    // Index 8 (battle-end) maps to category 3.
    if (index == 8) {
        index = 3;
    }

    // Copy the template and store its length.
    char* src = sVoicePathTemplates[0];
    path = src;

    // index digit pair (written at two pc slots), then value 4-wide.
    int idxTens = index / 10;
    path.mString[0x0A] = '0' + idxTens;
    path.mString[0x0F] = '0' + idxTens;
    int idxOnes = index % 10;
    path.mString[0x0B] = '0' + idxOnes;
    path.mString[0x10] = '0' + idxOnes;

    int hi = value / 100;
    int lo = value % 100;
    int hiTens = (u32)hi / 10;
    int hiOnes = (u32)hi % 10;
    int loTens = (u32)lo / 10;
    int loOnes = (u32)lo % 10;
    path.mString[0x12] = '0' + hiTens;
    path.mString[0x13] = '0' + hiOnes;
    path.mString[0x15] = '0' + loTens;
    path.mString[0x16] = '0' + loOnes;

    return true;
}

// Where the voice comes from: the movement node of the owner, or the owner itself.
inline ml::CVec3 cf::CCharVoice::getSoundPos() { // name-guess
    ml::CVec3 pos;
    if (mOwner->getMoveNodeMatrix() != nullptr) {
        mOwner->getMoveNodeMatrix()->getTranslation(pos);
    } else {
        pos = *mOwner->getPosVector();
    }
    return pos;
}

void cf::CCharVoice::updatePosition()
{
    if (mOwner == nullptr) return;

    u32 flags = mOwner->mKindFlags;

    if ((flags & cf::CfObject::KIND_PC) || (flags & cf::CfObject::KIND_HUMAN_NPC)) {
        if (mSoundHandle == -1) return;

        if (MenuSndManager::isSeStopped(mFileName.c_str()) != 0) {
            mVoiceId     = -1;
            mSoundHandle = -1;
            return;
        }

        CScnItemCamera* camera = gmScene->findCamera(-1);

        ml::CVec3 pos = getSoundPos();

        MenuSndManager::setSlotPan(mSoundHandle, &pos, camera,
                      10.0f, 40.0f, 0.5f);

    } else if (flags & cf::CfObject::KIND_ENE) {
        if (mBattleSndHandle == 0xFFFF) return;

        if (CfSoundMan::touchSlotById(mBattleSndHandle) == nullptr) {
            mVoiceId          = -1;
            mBattleSndHandle  = 0xFFFF;
            return;
        }

        ml::CVec3 pos = getSoundPos();

        CfSoundMan::writeSlotParam(mBattleSndHandle, &pos);
    }
}

// Ends the voice line or battle sound that is playing.
inline void cf::CCharVoice::stopCurrent()  // name-guess
{
    if (mOwner == nullptr) return;

    if ((mOwner->mKindFlags & cf::CfObject::KIND_PC) || (mOwner->mKindFlags & cf::CfObject::KIND_HUMAN_NPC)) {
        if (mSoundHandle != -1) {
            MenuSndManager::stopSe(mFileName.c_str(), 0.0f);
            mVoiceId     = -1;
            mSoundHandle = -1;
        }
    } else if (mOwner->mKindFlags & cf::CfObject::KIND_ENE) {
        u16 bh = mBattleSndHandle;
        if (bh != 0xFFFF) {
            int slot = static_cast<cf::CfObjectMove*>(mOwner)->getSoundRecord();
            CfSoundMan::applySlotStop(slot, bh, 0);
            mVoiceId          = -1;
            mBattleSndHandle  = 0xFFFF;
        }
    }
}

void cf::CCharVoice::stopVoiceA()
{
    stopCurrent();
}

// One character of the file name, for writing a digit.
static inline char& digitAt(ml::FixStr<32>& name, int i) {
    return name.mString[i];
}

bool cf::CCharVoice::playGated(float volume,
                                int voiceId, int priority)
{
    if (mOwner == nullptr) return false;
    if (mVoiceId < 0) mPriorityCheck = -1;
    // Reject a line with a lower priority (a larger number) than the one being played.
    if (priority >= 0 && mPriorityCheck >= 0
        && mPriorityCheck <= priority)
        return false;

    mPriorityCheck = priority;

    stopCurrent();

    u32 flags2 = mOwner->mKindFlags;

    if ((flags2 & cf::CfObject::KIND_PC) || (flags2 & cf::CfObject::KIND_HUMAN_NPC)) {
        // Write the voice id (0..9999) as four digits into the file name, around the
        // separator at index 2.
        float fadeTime = 0.0f;
        int high = voiceId / 100;
        int rem  = voiceId % 100;
        int a    = (u32)high / 10;                       // thousands
        int b    = (u32)high % 10;                       // hundreds
        int c    = (u32)rem / 10;                        // tens
        int d    = (u32)rem % 10;                        // ones
        digitAt(mFileName, mVoiceNoPos + 0) = '0' + a;
        digitAt(mFileName, mVoiceNoPos + 1) = '0' + b;
        digitAt(mFileName, mVoiceNoPos + 3) = '0' + c;
        digitAt(mFileName, mVoiceNoPos + 4) = '0' + d;

        s32 h = MenuSndManager::playSe(mFileName.c_str(), 1, fadeTime);
        mSoundHandle = h;

        if (h != -1) {
            mVoiceId = voiceId;
            return true;
        }
        mVoiceId = -1;
        return false;
    }
    else if (flags2 & cf::CfObject::KIND_ENE) {
        int slot = static_cast<cf::CfObjectMove*>(mOwner)->getSoundRecord();
        if (slot < 0) return false;

        u16 h = cf::CfSoundMan::playActorSound(slot, voiceId, 0, 0, volume);
        mBattleSndHandle = h;

        if (h != 0xFFFF) {
            mVoiceId = voiceId;
            return true;
        }
        mVoiceId = -1;
        return false;
    }

    return false;
}

void cf::CCharVoice::stopVoiceB()
{
    stopCurrent();
}

// The voice threads' idle state handler
void cf::CVS_THREAD::voiceNoop()
{
}


// Path template of the first line, and a second entry that nothing reads.
char* sVoicePathTemplates[2] = { "snd/ahx/pc01/pc01_01_01.ahx", nullptr };
