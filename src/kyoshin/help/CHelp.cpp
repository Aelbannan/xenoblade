#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CUICfManager.hpp"

namespace cf {

CHelp::CHelp(u32 seenFlag, u32 tutorialId) {
    mSeenFlag = seenFlag;
    mTutorialId = tutorialId;
}

void CHelp::dispatchHelp() {
    bool force = isForced();
    CScn* scene = getScene();
    CUICfManager::createTutorialMenu(static_cast<u8>(mTutorialId), scene, force);
    setGameFlag(mSeenFlag, 1);
}

bool CHelp::isTutorialOpen() {
    return CMenuTutorial::isCreated();
}

void CHelp::showTips() {
    CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_TUTORIAL, mTutorialId, 0, 0);
    setGameFlag(mSeenFlag, 1);
}

void CHelpSwitch::reset() {
    mIsOn = 1;
}

bool CHelpSwitch::setSwitch(u32 flag) {
    bool result = false;
    u32 prev = mIsOn;
    mIsOn = static_cast<u8>(flag);
    if (prev == 0) {
        if (flag != 0) {
            result = true;
        }
    }
    return result;
}

bool CHelpSwitch::changeSwitch(u8 flag) {
    u8 prev = mIsOn;
    mIsOn = flag;
    return prev != flag;
}

} // namespace cf
