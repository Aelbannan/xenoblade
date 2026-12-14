#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"

// One menu/BGM sound slot (0xB8): the live voice and the backed-up voice it
// can be restored from. Both names are ml::FixStr<64> objects, so
// constructing the slot array clears them.
struct SoundSlot {
    s32 handle;               // 0x00
    ml::FixStr<64> name;      // 0x04
    float field_0x48;         // 0x48
    float x;                  // 0x4C
    float y;                  // 0x50
    u16 field_0x54;           // 0x54
    u16 field_0x56;           // 0x56
    u16 status;               // 0x58
    s32 backupHandle;         // 0x5C
    ml::FixStr<64> backupName; // 0x60
    float backupF1;           // 0xA4
    float backupF2;           // 0xA8
    float backupF3;           // 0xAC
    u16 backupU16_1;          // 0xB0
    u16 backupU16_2;          // 0xB2
    u16 backupU16_3;          // 0xB4
};

// The 0x39C menu/BGM sound manager CfGameManager allocates into
// gmSubManager60: five sound slots. Defined in kyoshin/menu/code_80187F14.cpp.
class MenuSndManager {
public:
    MenuSndManager();
    ~MenuSndManager();

    void stopAllSlots();
    void rampMasterVol();

    SoundSlot mSlots[5];      // 0x000
    u32 field_0x398;
};

extern MenuSndManager* gmSubManager60;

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
void MenuSnd_SetBalancePush_96A8(s32 index, float f1, float f2);
s32 MenuSnd_SetSlotPan_9C40(s32 index, f32* pos, s32 val, float f1, float f2, float f3);
void MenuSnd_ResetFadeTargetA_9C70();
void MenuSnd_ResetFadeTargetB_9C7C();
