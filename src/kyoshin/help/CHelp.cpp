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
    int force = isForced();
    CScn* scene = getScene();
    CUICfManager::queueTutorialMenu(static_cast<u8>(mTutorialId), scene, force);
    setGameFlag(mSeenFlag, 1);
}

u32 CHelp::isTutorialOpen() {
    return CMenuTutorial::isCreated();
}

void CHelp::showTips() {
    CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_TUTORIAL, mTutorialId, 0, 0);
    setGameFlag(mSeenFlag, 1);
}

void CHelpSwitch::reset() {
    mFlag = 1;
}

u32 CHelpSwitch::setSwitch(u32 flag) {
    u32 result = 0;
    u32 prev = mFlag;
    mFlag = static_cast<u8>(flag);
    if (prev == 0) {
        if (flag != 0) {
            result = 1;
        }
    }
    return result;
}

u32 CHelpSwitch::changeSwitch(u8 flag) {
    u8 prev = mFlag;
    mFlag = flag;
    return prev != flag;
}

} // namespace cf
