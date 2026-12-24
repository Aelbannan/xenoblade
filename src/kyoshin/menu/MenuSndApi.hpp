#pragma once

#include <types.h>
#include "monolib/lib/CLibCri.hpp"
#include "monolib/util/FixStr.hpp"

// One menu/BGM voice record (0x5C): the CRI stream handle, the sound name and
// its volume/fade state. Copying one copies the name through FixStr.
struct SoundEntry {
    void reset() {
        handle = -1;
        field_0x54 = 0;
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
    float x;                  // 0x4C
    float y;                  // 0x50
    u16 field_0x54;           // 0x54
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
    void rampMasterVol();

    static SoundSlot* getSlot(s32 index) {
        MenuSndManager* mgr = gmSubManager60;
        return mgr != NULL ? &mgr->mSlots[index] : NULL;
    }

    SoundSlot mSlots[5];      // 0x000
    u32 field_0x398;
};


// Defined in kyoshin/menu/code_80187F14.cpp. C++ linkage: these signatures
// produce the retail mangled symbol names.
void MenuSnd_SetSlotsPause_8890(s32 active);
s32 MenuSnd_IsSlotLive_892C(s32 index);
void MenuSnd_PushSlotVolume_896C(s32 index, u32 type, float f1, float f2);
void MenuSnd_StopSlot0Clear_9318(s32 clearName, float vol);
void MenuSnd_StopSlot0Store_9390(const char* name);
void MenuSnd_StopSlot1_9424(float vol);
float MenuSnd_GetMasterVol_95EC();
float MenuSnd_GetSeVol_96A0();
const char* MenuSnd_GetNameBufB_9C34(); // name of the BGM slot 1 plays
void MenuSnd_SetBalancePush_96A8(s32 index, float f1, float f2);
void MenuSnd_SetSlotPan_9C40(s32 index, const ml::CVec3* pos, const CScnItemCamera* camera,
                             float minDist, float maxDist, float minVolume);
void MenuSnd_ResetFadeTargetA_9C70();
void MenuSnd_ResetFadeTargetB_9C7C();
extern "C" void MenuSnd_SetMasterAndPush_9510(float value);
extern "C" void MenuSnd_SetSeVolPush_95F4(float value);
// C linkage (retail unmangled names).
extern "C" s32 MenuSnd_SetBGM_89034(const char* name, s32 flag, float f1, float f2);
extern "C" s32 MenuSnd_RestartBGM_88D34(const char* name, float f1, float f2, s32 flag);
extern "C" void MenuSnd_SilenceByName_8986C(const char* name, float vol);
// 1 when the named sound is not playing (name == NULL: no SE slot 2..4 is live).
extern "C" s32 MenuSnd_QuerySlotLive_89A04(const char* name);
// Play the named sound in a free SE slot unless a scene or the flag gate
// refuses; returns the slot, 0 when refused, -1 when the play failed.
extern "C" s32 MenuSnd_TryPlayGated_97A0(const char* name, s32 type, float vol);
