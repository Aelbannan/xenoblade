#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"

extern char*       sVoicePathTemplates[2]; // voice path template pair (path, null)

extern "C" {

}

cf::CCharVoice::CCharVoice()
{
    int zero = 0;
    char* name = "";
    mOwner          = (cf::CfObjectModel*)zero;
    mVoiceId        = -1;
    mPriorityCheck  = -1;
    mSoundHandle    = -1;
    mFileNameLen    = strlen(name);
    strcpy(mFileName, name);
    mField34        = zero;
    mBattleSndHandle = 0xFFFF;
}

void cf::CCharVoice::attachOwner(cf::CfObjectModel* owner)
{
    if (owner == nullptr) return;

    u32 flags = owner->unk64;

    // Normal/battle profile selector: bit0(MSB)=0x80000000, bit30=2, bit29=4.
    if ((flags & 2) || (flags & 0x80000000)) {
        mOwner = owner;

        float py;
        float px;
        u32   posType;
        float pz;
        Tok_Unpack(owner->mTarget70,
                      (u32*)&pz, &posType, (u32*)&px, (u32*)&py);

        if (posType == 8) posType = 3;

        char* vp = sVoicePathTemplates[0];
        mFileNameLen = strlen(vp);
        strcpy(mFileName, vp);

        mFileName[0x0A] = '0' + (posType / 10);
        mFileName[0x0B] = '0' + (posType % 10);
        mFileName[0x0F] = '0' + (posType / 10);
        mFileName[0x10] = '0' + (posType % 10);

        mField34     = 0x12;
        mSoundHandle = -1;

    } else if (flags & 4) {
        mOwner           = owner;
        mBattleSndHandle = 0xFFFF;
    }
}

// Format voice file path into buffer
bool formatVoiceFilePath(char* buffer, int index, int value)
{
    if (index < 1 || index > 13) return false;
    if (value < 0 || value > 9999) return false;

    // Index 8 (battle-end) maps to category 3.
    if (index == 8) {
        index = 3;
    }

    // Copy the template and store its length.
    char* src = sVoicePathTemplates[0];
    *(u32*)(buffer + 0x20) = strlen(src);
    strcpy(buffer, src);

    // index digit pair (written at two pc slots), then value 4-wide.
    int idxTens = index / 10;
    buffer[0x0A] = '0' + idxTens;
    buffer[0x0F] = '0' + idxTens;
    int idxOnes = index % 10;
    buffer[0x0B] = '0' + idxOnes;
    buffer[0x10] = '0' + idxOnes;

    int hi = value / 100;
    int lo = value % 100;
    int hiTens = (u32)hi / 10;
    int hiOnes = (u32)hi % 10;
    int loTens = (u32)lo / 10;
    int loOnes = (u32)lo % 10;
    buffer[0x12] = '0' + hiTens;
    buffer[0x13] = '0' + hiOnes;
    buffer[0x15] = '0' + loTens;
    buffer[0x16] = '0' + loOnes;

    return true;
}

void cf::CCharVoice::updatePosition()
{
    if (mOwner == nullptr) return;

    u32 flags = mOwner->unk64;

    if ((flags & 2) || (flags & 0x80000000)) {
        if (mSoundHandle == -1) return;

        if (MenuSnd_QuerySlotLive_89A04(mFileName) != 0) {
            mVoiceId     = -1;
            mSoundHandle = -1;
            return;
        }

        CScnItemCamera* camera = gmScene->findCamera(-1);

        ml::CVec3 pos;
        if (mOwner->CfObject_getSubPosWord() != 0) {
            ml::CMat34* mp = mOwner->CfObject_getSubPosWord();
            float x, y, z;   // decl order fixes FPR homes (x=f0, y=f1, z=f2)
            z = mp->m[2][3];     // retail loads z, y, x but stores x, y, z
            y = mp->m[1][3];
            x = mp->m[0][3];
            pos.x = x;
            pos.y = y;
            pos.z = z;
        } else {
            pos = *mOwner->CfObject_getPosVector();
        }

        MenuSnd_SetSlotPan_9C40(mSoundHandle, &pos, camera,
                      10.0f, 40.0f, 0.5f);

    } else if (flags & 4) {
        if (mBattleSndHandle == 0xFFFF) return;

        if (CfSoundMan_TouchSlotById(mBattleSndHandle) == 0) {
            mVoiceId          = -1;
            mBattleSndHandle  = 0xFFFF;
            return;
        }

        ml::CVec3 pos;
        if (mOwner->CfObject_getSubPosWord() != 0) {
            ml::CMat34* mp = mOwner->CfObject_getSubPosWord();
            float x, y, z;   // decl order fixes FPR homes (x=f0, y=f1, z=f2)
            z = mp->m[2][3];     // retail loads z, y, x but stores x, y, z
            y = mp->m[1][3];
            x = mp->m[0][3];
            pos.x = x;
            pos.y = y;
            pos.z = z;
        } else {
            pos = *mOwner->CfObject_getPosVector();
        }

        CfSoundMan_WriteSlotParam(mBattleSndHandle, &pos);
    }
}

void cf::CCharVoice::stopVoiceA()
{
    if (mOwner == nullptr) return;

    u32 flags = mOwner->unk64;

    if ((flags & 2) || (flags & 0x80000000)) {
        if (mSoundHandle != -1) {
            MenuSnd_SilenceByName_8986C(mFileName, 0.0f);
            mVoiceId     = -1;
            mSoundHandle = -1;
        }
    } else if (flags & 4) {
        u16 bh = mBattleSndHandle;
        if (bh != 0xFFFF) {
            int slot = static_cast<cf::CfObjectMove*>(mOwner)->relaySubB0Slot60();
            CfSoundMan_ApplySlotStop(slot, bh, 0);
            mVoiceId          = -1;
            mBattleSndHandle  = 0xFFFF;
        }
    }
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

    if (mOwner != 0) {
        u32 flags = mOwner->unk64;

        if ((flags & 2) || (flags & 0x80000000)) {
            if (mSoundHandle != -1) {
                MenuSnd_SilenceByName_8986C(mFileName, 0.0f);
                mVoiceId     = -1;
                mSoundHandle = -1;
            }
        } else if (flags & 4) {
            u16 bh = mBattleSndHandle;
            if (bh != 0xFFFF) {
                int slot = static_cast<cf::CfObjectMove*>(mOwner)->relaySubB0Slot60();
                CfSoundMan_ApplySlotStop(slot, bh, 0);
                mVoiceId          = -1;
                mBattleSndHandle  = 0xFFFF;
            }
        }
    }

    u32 flags2 = mOwner->unk64;

    if ((flags2 & 2) || (flags2 & 0x80000000)) {
        // Write the voice id (0..9999) as four digits into the file name, around the
        // separator at index 2.
        float sndLevel = 0.0f;
        int v100 = voiceId / 100;
        int rem  = voiceId % 100;
        int a    = (u32)v100 / 10;                       // thousands
        int b    = (u32)v100 % 10;                       // hundreds
        int c    = (u32)rem / 10;                        // tens
        int d    = (u32)rem % 10;                        // ones
        mFileName[mField34 + 0] = '0' + a;
        *((char*)((u32)mField34 + (u32)this) + 0x11) = '0' + b;
        *((char*)((u32)mField34 + (u32)this) + 0x13) = '0' + c;
        *((char*)((u32)mField34 + (u32)this) + 0x14) = '0' + d;

        s32 h = MenuSnd_TryPlayGated_97A0(mFileName, 1, sndLevel);
        mSoundHandle = h;

        if (h != -1) {
            mVoiceId = voiceId;
            return true;
        }
        mVoiceId = -1;
        return false;
    }
    else if (flags2 & 4) {
        int slot = static_cast<cf::CfObjectMove*>(mOwner)->relaySubB0Slot60();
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
    if (mOwner == nullptr) return;

    u32 flags = mOwner->unk64;

    if ((flags & 2) || (flags & 0x80000000)) {
        if (mSoundHandle != -1) {
            MenuSnd_SilenceByName_8986C(mFileName, 0.0f);
            mVoiceId     = -1;
            mSoundHandle = -1;
        }
    } else if (flags & 4) {
        u16 bh = mBattleSndHandle;
        if (bh != 0xFFFF) {
            int slot = static_cast<cf::CfObjectMove*>(mOwner)->relaySubB0Slot60();
            CfSoundMan_ApplySlotStop(slot, bh, 0);
            mVoiceId          = -1;
            mBattleSndHandle  = 0xFFFF;
        }
    }
}

// The voice threads' idle state handler
void cf::CVS_THREAD::voiceNoop()
{
}


// Path template of the first line, and a second entry that nothing reads.
char* sVoicePathTemplates[2] = { "snd/ahx/pc01/pc01_01_01.ahx", 0 };
