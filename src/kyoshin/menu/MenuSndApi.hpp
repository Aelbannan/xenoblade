#pragma once

#include <types.h>
#include "monolib/lib/CLibCri.hpp"
#include "monolib/util/FixStr.hpp"

// One menu/BGM voice record (0x5C): the CRI stream handle, the sound name and
// its volume/fade state. Copying one copies the name through FixStr.
struct SoundEntry {
    void reset() {
        handle = -1;
        priority = 0;
        field_0x56 = 0;
        status = 0;
        field_0x48 = 0.0f;
    }

    bool isValid() const { return handle != -1; }
    // Stop the voice, if any, and clear the record.
    void stop() {
        if (handle != -1) {
            CLibCri::stopStream(handle);
            reset();
        }
    }
    void resume() {
        if (handle != -1) {
            CLibCri::getInstance();
            CLibCri::setStreamPause(handle, 0);
            status = 2;
        }
    }
    // Retail asks for the volume and drops the answer.
    void touch() {
        if (handle != -1) {
            CLibCri::getInstance();
            CLibCri::getStreamVolume(handle);
        }
    }

    u32 handle;               // 0x00
    ml::FixStr<64> name;      // 0x04
    float field_0x48;         // 0x48
    float volume;             // 0x4C
    float groupVolume;        // 0x50: volume of the BGM or SE slots
    u16 priority;             // 0x54
    u16 field_0x56;           // 0x56
    u16 status;               // 0x58
};

// One menu/BGM sound slot (0xB8): the live voice and the backed-up voice it
// can be restored from.
struct SoundSlot {
    void reset() {
        live.reset();
        backup.reset();
    }

    SoundEntry live;          // 0x00
    SoundEntry backup;        // 0x5C
};

// Flag word of the sound manager. Retail clears it in the static initialiser of
// code_80187F14.cpp, so it has a constructor. The names are guesses.
class MenuSndFlags {
public:
    // A BGM started by an event is playing: hold the field BGM back.
    enum { EVENT_BGM = 1 };

    MenuSndFlags() : mBits(0) {}
    bool test(u16 bits) const { return (mBits & bits) != 0; }
    void set(u16 bits) { mBits |= bits; }
    void clear(u16 bits) { mBits &= ~bits; }
    void clearAll() { mBits = 0; }

private:
    u16 mBits; // 0x0
};
extern MenuSndFlags gEventWindowFlags;

class MenuSndManager;
extern MenuSndManager* gmSubManager60;

// The 0x39C menu/BGM sound manager CfGameManager allocates into
// gmSubManager60: five sound slots. Defined in kyoshin/menu/code_80187F14.cpp.
class MenuSndManager {
public:
    MenuSndManager();
    ~MenuSndManager();

    void stopAllSlots();
    void update();

    static SoundSlot* getSlot(s32 index) {
        MenuSndManager* mgr = gmSubManager60;
        return mgr != NULL ? &mgr->mSlots[index] : NULL;
    }

    SoundSlot mSlots[5];      // 0x000
    u32 field_0x398;
};


// Defined in kyoshin/menu/code_80187F14.cpp. C++ linkage: these signatures
// produce the retail mangled symbol names.
void MenuSnd_PauseAll(s32 pause);
s32 MenuSnd_IsSlotLive(s32 index);
s32 MenuSnd_IsSlotFree(s32 index);
s32 MenuSnd_CheckEventBgmEnd();
// Actions at the end of a fade are those of CLibCri::fadeStreamVolume.
void MenuSnd_SetVolume(s32 index, u32 action, float volume, float fadeTime);
void MenuSnd_StopBgm(s32 clearName, float fadeTime);
void MenuSnd_StopBgmAndKeepName(const char* name);
void MenuSnd_StopSubBgm(float fadeTime);
float MenuSnd_GetBgmOptionVolume();
float MenuSnd_GetSeOptionVolume();
const char* MenuSnd_GetSubBgmName(); // name of the BGM slot 1 plays
void MenuSnd_SetBgmVolume(s32 index, float volume, float fadeTime);
void MenuSnd_SetSlotPan(s32 index, const ml::CVec3* pos, const CScnItemCamera* camera,
                             float minDist, float maxDist, float minVolume);
void MenuSnd_StartDuck();
void MenuSnd_EndDuck();
void MenuSnd_StopAll();
void MenuSnd_SetBgmOptionVolume(float value);
void MenuSnd_SetSeOptionVolume(float value);
// fadeOld: also fade the sound that played in the slot, instead of cutting it off.
s32 MenuSnd_PlaySubBgm(const char* name, s32 fadeOld, float fadeTime, float volume);
s32 MenuSnd_PlayBgm(const char* name, float fadeTime, float volume, s32 fadeOld);
void MenuSnd_StopSe(const char* name, float fadeTime);
// 1 when the named sound is not playing (name == NULL: no SE slot 2..4 is live).
s32 MenuSnd_IsSeStopped(const char* name);
// Play the named sound in a free SE slot unless a scene or the flag gate
// refuses; returns the slot, 0 when refused, -1 when the play failed.
s32 MenuSnd_PlaySe(const char* name, s32 priority, float fadeTime);
