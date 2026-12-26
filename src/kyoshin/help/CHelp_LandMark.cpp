#include "kyoshin/help/CHelp_LandMark.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

namespace cf {

CHelp_LandMark::CHelp_LandMark(u32 seenFlag, u32 tutorialId, s32 landmarkId) : CHelp(seenFlag, tutorialId) {
    mLandmarkId = landmarkId;
    mTimer = 0;
    addFlagEvent(this);
}

CHelp_LandMark::~CHelp_LandMark() {
    removeFlagEvent(this);
}

void CHelp_LandMark::reset() {
    mTimer = 0;
    mSavedFlags = 0;
}

void CHelp_LandMark::FlagEvent1(int id, int value, int oldValue) {
    bool isSeen = getGameFlag(mSeenFlag) != 0;
    if (isSeen) return;
    if (mLandmarkId + FLAG_LANDMARK != id) return;
    if (value == 0) return;

    mSavedFlags = CfGameManager::getEnabledInputFlags();
    CfGameManager::enablePadFlags(-1, false);
    gmGameFlags |= GAME_FLAG_PC_CTRL_OFF;
    mTimer = 75;
}

bool CHelp_LandMark::isTriggered() {
    if (mTimer <= 0) {
        return false;
    }
    if (--mTimer > 0) {
        return false;
    }
    CfGameManager::enablePadFlags(mSavedFlags, true);
    gmGameFlags &= ~GAME_FLAG_PC_CTRL_OFF;
    return true;
}

} // namespace cf
