#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"

// ---------------------------------------------------------------------
// Imported linker symbols (data).  At global scope MWCC does not mangle
// variable names, so plain extern declarations emit the retail symbol.
// ---------------------------------------------------------------------
extern char*       lbl_eu_80662C98[2]; // voice path template pair (path, null)

// ---------------------------------------------------------------
// Imported functions from other TUs.  The retail symbol names are
// unrecovered placeholders without C++ mangling, so these keep C
// linkage to resolve against the existing objects.
// ---------------------------------------------------------------
extern "C" {

    s32   MenuSnd_QuerySlotLive_89A04(const char*);                        // archive-voice busy check
    CVoicePoseBlock* Scn_FindCamItem(CScn*, s32);      // scene pose/xform block lookup
    s32   MenuSnd_TryPlayGated_97A0(const char*, float, s32);            // start archive voice
    void  MenuSnd_SilenceByName_8986C(const char*, float);                 // stop archive voice
    s32   CfSoundMan_TouchSlotById(u16);                                // battle sound busy check
    void  CfSoundMan_WriteSlotParam(u16, CVoicePos*);                    // update battle sound position

    // cf::CfSoundMan::playActorSound(unsigned long, unsigned long,
    //                               unsigned long, unsigned long, float)
    u16 playActorSound__Q22cf10CfSoundManFUlUlUlUlf(
        CVoiceBattleSndMgr*, u32, u32, u32, float);
}

// cf::CCharVoice::CCharVoice (0x802A3230)
// NOTE: the name pointer must live in a named `char*` local so MWCC fully
// materializes it once (`lis r30,@ha; addi r30,r30,@l`, then `or`/mr copies);
// inline uses at each call site keep only `lis @ha` in the reg with per-use
// `addi rX,@l`. The zero likewise needs a named `int` local (used for both
// mOwner and mField34) so it survives the calls in a saved reg. Decl order
// zero-first/name-second gives zero->r31, name->r30 per Rule A
// (first-declared -> highest saved reg). The named pointer local also flips
// the strcpy arg order to retail's src-first (or r4 before addi r3).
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

// attachOwner (0x802A32C0)
extern "C" void attachOwner(cf::CCharVoice* voice, cf::CfObjectModel* owner)
{
    if (owner == nullptr) return;

    u32 flags = owner->unk64;

    // Normal/battle profile selector: bit0(MSB)=0x80000000, bit30=2, bit29=4.
    if ((flags & 2) || (flags & 0x80000000)) {
        voice->mOwner = owner;

        float py;
        float px;
        u32   posType;
        float pz;
        Tok_Unpack((u32)owner->mTarget70,
                      (u32*)&pz, &posType, (u32*)&px, (u32*)&py);

        if (posType == 8) posType = 3;

        char* vp = lbl_eu_80662C98[0];
        voice->mFileNameLen = strlen(vp);
        strcpy(voice->mFileName, vp);

        voice->mFileName[0x0A] = '0' + (posType / 10);
        voice->mFileName[0x0B] = '0' + (posType % 10);
        voice->mFileName[0x0F] = '0' + (posType / 10);
        voice->mFileName[0x10] = '0' + (posType % 10);

        voice->mField34     = 0x12;
        voice->mSoundHandle = -1;

    } else if (flags & 4) {
        voice->mOwner           = owner;
        voice->mBattleSndHandle = 0xFFFF;
    }
}

// formatVoiceFilePath (0x802A33EC) -- format voice file path into buffer
bool formatVoiceFilePath(char* buffer, int index, int value)
{
    if (index < 1 || index > 13) return false;
    if (value < 0 || value > 9999) return false;

    // Index 8 (battle-end) maps to category 3.
    if (index == 8) {
        index = 3;
    }

    // Copy the template and store its length.
    char* src = lbl_eu_80662C98[0];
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

// updatePosition (0x802A353C)
extern "C" void updatePosition(cf::CCharVoice* voice)
{
    if (voice->mOwner == nullptr) return;

    u32 flags = voice->mOwner->unk64;

    if ((flags & 2) || (flags & 0x80000000)) {
        if (voice->mSoundHandle == -1) return;

        if (MenuSnd_QuerySlotLive_89A04(voice->mFileName) != 0) {
            voice->mVoiceId     = -1;
            voice->mSoundHandle = -1;
            return;
        }

        CVoicePoseBlock* ch = Scn_FindCamItem(gmScene, -1);

        // Model position fetch: the sub-object word (+0x128) is read twice by retail
        // (once for the null test, once in the body) -- mirror that.
        CVoicePos pos;
        if (voice->mOwner->CfObject_getSubPosWord() != 0) {
            CVoiceModelPos* mp = reinterpret_cast<CVoiceModelPos*>(voice->mOwner->CfObject_getSubPosWord());
            float x, y, z;   // decl order fixes FPR homes (x=f0, y=f1, z=f2)
            z = mp->z;       // retail loads z, y, x but stores x, y, z
            y = mp->y;
            x = mp->x;
            pos.f[0] = x;
            pos.f[1] = y;
            pos.f[2] = z;
        } else {
            pos = *reinterpret_cast<CVoicePos*>(voice->mOwner->CfObject_getPosVector());
        }

        MenuSnd_SetSlotPan_9C40(voice->mSoundHandle, (f32*)&pos, (s32)ch,
                      10.0f, 40.0f, 0.5f);

    } else if (flags & 4) {
        if (voice->mBattleSndHandle == 0xFFFF) return;

        if (CfSoundMan_TouchSlotById(voice->mBattleSndHandle) == 0) {
            voice->mVoiceId          = -1;
            voice->mBattleSndHandle  = 0xFFFF;
            return;
        }

        CVoicePos pos;
        if (voice->mOwner->CfObject_getSubPosWord() != 0) {
            CVoiceModelPos* mp = reinterpret_cast<CVoiceModelPos*>(voice->mOwner->CfObject_getSubPosWord());
            float x, y, z;   // decl order fixes FPR homes (x=f0, y=f1, z=f2)
            z = mp->z;       // retail loads z, y, x but stores x, y, z
            y = mp->y;
            x = mp->x;
            pos.f[0] = x;
            pos.f[1] = y;
            pos.f[2] = z;
        } else {
            pos = *reinterpret_cast<CVoicePos*>(voice->mOwner->CfObject_getPosVector());
        }

        CfSoundMan_WriteSlotParam(voice->mBattleSndHandle, &pos);
    }
}

// stopVoiceA (0x802A371C)
extern "C" void stopVoiceA(cf::CCharVoice* voice)
{
    if (voice->mOwner == nullptr) return;

    u32 flags = voice->mOwner->unk64;

    if ((flags & 2) || (flags & 0x80000000)) {
        if (voice->mSoundHandle != -1) {
            MenuSnd_SilenceByName_8986C(voice->mFileName, 0.0f);
            voice->mVoiceId     = -1;
            voice->mSoundHandle = -1;
        }
    } else if (flags & 4) {
        u16 bh = voice->mBattleSndHandle;
        if (bh != 0xFFFF) {
            CVoiceBattleSndMgr* obj = (CVoiceBattleSndMgr*)static_cast<cf::CfObjectMove*>(voice->mOwner)->relaySubB0Slot60();
            CfSoundMan_ApplySlotStop((s32)(uintptr_t)obj, bh, 0);
            voice->mVoiceId          = -1;
            voice->mBattleSndHandle  = 0xFFFF;
        }
    }
}

// playGated (0x802A37D0)
extern "C" bool playGated(cf::CCharVoice* voice, float volume,
                                int voiceId, int priority)
{
    if (voice->mOwner == nullptr) return false;
    if (voice->mVoiceId < 0) voice->mPriorityCheck = -1;
    // Gate: reject if the stored check priority is <= the new one (higher
    // priority = smaller number in this system).  Retail tests the > case
    // and branches past the reject.
    if (priority >= 0 && voice->mPriorityCheck >= 0
        && voice->mPriorityCheck <= priority)
        return false;

    voice->mPriorityCheck = priority;

    if (voice->mOwner != 0) {
        u32 flags = voice->mOwner->unk64;

        if ((flags & 2) || (flags & 0x80000000)) {
            if (voice->mSoundHandle != -1) {
                MenuSnd_SilenceByName_8986C(voice->mFileName, 0.0f);
                voice->mVoiceId     = -1;
                voice->mSoundHandle = -1;
            }
        } else if (flags & 4) {
            u16 bh = voice->mBattleSndHandle;
            if (bh != 0xFFFF) {
                CVoiceBattleSndMgr* obj = (CVoiceBattleSndMgr*)static_cast<cf::CfObjectMove*>(voice->mOwner)->relaySubB0Slot60();
                CfSoundMan_ApplySlotStop((s32)(uintptr_t)obj, bh, 0);
                voice->mVoiceId          = -1;
                voice->mBattleSndHandle  = 0xFFFF;
            }
        }
    }

    u32 flags2 = voice->mOwner->unk64;

    if ((flags2 & 2) || (flags2 & 0x80000000)) {
        // Format the voice id (0..9999) into the file name as four digits at
        // indices voice->mField34+{0,1,3,4} (skipping the separator at +2).  Retail
        // reloads voice->mField34 for each store, so reference the member raw, and
        // hoists the MenuSnd_TryPlayGated_97A0 volume arg load to the top of the block.
        float sndLevel = 0.0f;
        int v100 = voiceId / 100;
        int rem  = voiceId % 100;
        int a    = (u32)v100 / 10;                       // thousands
        int b    = (u32)v100 % 10;                       // hundreds
        int c    = (u32)rem / 10;                        // tens
        int d    = (u32)rem % 10;                        // ones
        voice->mFileName[voice->mField34 + 0] = '0' + a;
        // Stores b/c/d use integer-domain addressing: adding the loaded
        // voice->mField34 value to `this` as u32 (not pointer arithmetic) makes
        // MWCC emit `add rD, r0, r30` (loaded value in rA) exactly like
        // retail; the pointer+subscript form would emit `add rD, r30, r0`.
        // The +0x11/+0x13/+0x14 constant is folded into the stb displacement
        // (= voice->mFileName offset 0x10 + index {1,3,4}).
        *((char*)((u32)voice->mField34 + (u32)voice) + 0x11) = '0' + b;
        *((char*)((u32)voice->mField34 + (u32)voice) + 0x13) = '0' + c;
        *((char*)((u32)voice->mField34 + (u32)voice) + 0x14) = '0' + d;

        s32 h = MenuSnd_TryPlayGated_97A0(voice->mFileName, sndLevel, 1);
        voice->mSoundHandle = h;

        if (h != -1) {
            voice->mVoiceId = voiceId;
            return true;
        }
        voice->mVoiceId = -1;
        return false;
    }
    else if (flags2 & 4) {
        CVoiceBattleSndMgr* man = (CVoiceBattleSndMgr*)static_cast<cf::CfObjectMove*>(voice->mOwner)->relaySubB0Slot60();
        if ((s32)man < 0) return false;

        u16 h = playActorSound__Q22cf10CfSoundManFUlUlUlUlf(
            man, voiceId, 0, 0, volume);
        voice->mBattleSndHandle = h;

        if (h != 0xFFFF) {
            voice->mVoiceId = voiceId;
            return true;
        }
        voice->mVoiceId = -1;
        return false;
    }

    return false;
}

// stopVoiceB (0x802A3A38)
extern "C" void stopVoiceB(cf::CCharVoice* voice)
{
    if (voice->mOwner == nullptr) return;

    u32 flags = voice->mOwner->unk64;

    if ((flags & 2) || (flags & 0x80000000)) {
        if (voice->mSoundHandle != -1) {
            MenuSnd_SilenceByName_8986C(voice->mFileName, 0.0f);
            voice->mVoiceId     = -1;
            voice->mSoundHandle = -1;
        }
    } else if (flags & 4) {
        u16 bh = voice->mBattleSndHandle;
        if (bh != 0xFFFF) {
            CVoiceBattleSndMgr* obj = (CVoiceBattleSndMgr*)static_cast<cf::CfObjectMove*>(voice->mOwner)->relaySubB0Slot60();
            CfSoundMan_ApplySlotStop((s32)(uintptr_t)obj, bh, 0);
            voice->mVoiceId          = -1;
            voice->mBattleSndHandle  = 0xFFFF;
        }
    }
}

// voiceNoop (0x802A3AEC) -- the voice threads' idle state handler
void cf::CVS_THREAD::voiceNoop()
{
}


// Retail tables owned by this unit.
// .rodata: the default voice path, the "cf::CCharVoice" RTTI typestr and the
// ctor's "" literal (both compiler-emitted).
// .data/.sdata: the weak cf::CCharVoice vtable and RTTI, then the voice path
// template pair {path, null} (no code reads the second word; retail emits a
// zero).
// .sdata2 (0x10): archive-voice coefficients (10.0, 40.0, 0.5) and the 0.0
// silence level. Non-const decls (above) keep them as loads.
__attribute__((aligned(8))) extern const char lbl_eu_805106A8[0x1C] = "snd/ahx/pc01/pc01_01_01.ahx";
char* lbl_eu_80662C98[2] = { (char*)lbl_eu_805106A8, 0 };
