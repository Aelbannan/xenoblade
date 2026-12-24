#include "kyoshin/code_80296898.hpp"

#include <cstring>

CGameOption gGameConfig; // name-guess

CGameOption::CGameOption() {
    init();
}

void CGameOption::init(){
    std::memset(this, 0, sizeof(CGameOption));

    mCameraDirY = 1;
    mCameraDirX = 1;
    mCameraSpeedY = 2;
    mCameraSpeedX = 2;
    mCameraZoomSpeed = 2;
    mCameraHeight = 1;
    mCameraSlope = 1;
    mCameraTarget = 1;

    mBrightness = 10;

    mShowMiniMap = 1;
    mRotateMiniMap = 0;
    mVoiceLanguage = 0;
    mShowKeyAssign = 1;
    mShowArtsHelp = 1;
    mBuffHelpOnce = 0;
    mShowEnemyIcon = 0;
    mShowBattleTelop = 1;
    mShowSymbolMark = 1;
    mTalkVoiceWait = 1;
    mShowSubtitle = 1;
    mInstantTalkText = 0;
    field_0x38 = 3;
    field_0x39 = 3;
    field_0x3A = 5;

    setErrMesLanguage(gGameConfig.mVoiceLanguage != 0);
}

CGameOption* CGameOption::getInstance(void) {
    return &gGameConfig;
}

// Takes over the settings of a save file or of the option menu.
void updateConfig(const void* src, bool notify){
    std::memcpy(&gGameConfig, src, sizeof(CGameOption));

    if(gGameConfig.mBrightness == 0){
        gGameConfig.mBrightness = 0xA;
    }

    setErrMesLanguage(gGameConfig.mVoiceLanguage != 0);
}
