#pragma once

#include "kyoshin/CErrMes.hpp"

#include <types.h>

// The settings of the option menu, in the byte order in which the save file keeps them (block
// "OPTD"). A field holds the number of the chosen entry of its row; COption lists the rows.
// The class and field names are guesses from what each setting changes.
class CGameOption {
public:
    CGameOption();

    void init();
    static CGameOption* getInstance();

    u8 mCameraDirY;       // 0x00 turning direction for up and down
    u8 mCameraDirX;       // 0x01 turning direction for left and right
    u8 mCameraSpeedY;     // 0x02 0 (fast) to 4
    u8 mCameraSpeedX;     // 0x03
    u8 mCameraZoomSpeed;  // 0x04
    u8 mCameraHeight;     // 0x05 columns "High", "Normal", "Low" of opt_camlist
    u8 mCameraSlope;      // 0x06 the camera tilts with the ground
    u8 mCameraTarget;     // 0x07 the camera turns to the target
    u8 field_0x08[0x7];
    u8 mBrightness;       // 0x0F gamma value plus one, 8 to 16
    u8 mShowMiniMap;      // 0x10
    u8 mRotateMiniMap;    // 0x11 the map turns instead of the arrow
    u8 field_0x12[0xA];
    u8 mVoiceLanguage;    // 0x1C 1 is Japanese
    u8 field_0x1D[0x3];
    u8 mShowKeyAssign;    // 0x20
    u8 mShowArtsHelp;     // 0x21
    u8 mBuffHelpOnce;     // 0x22 the help for a buff appears only the first time
    u8 mShowEnemyIcon;    // 0x23
    u8 mShowBattleTelop;  // 0x24
    u8 mShowSymbolMark;   // 0x25
    u8 field_0x26[0xA];
    u8 mTalkVoiceWait;    // 0x30 event talk goes on by itself when the voice ends
    u8 mInstantTalkText;  // 0x31 a page of talk appears at once
    u8 mShowSubtitle;     // 0x32
    u8 field_0x33[0x5];
    u8 field_0x38;        // set to 3, not read
    u8 field_0x39;        // set to 3, not read
    u8 field_0x3A;        // set to 5, not read
    u8 field_0x3B[0x5];
}; // size: 0x40

void updateConfig(const void* src, bool notify);
