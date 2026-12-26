#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/help/CHelp_LearnArts.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/CQuestWindow.hpp"

namespace cf {


bool CHelp_LearnArts::isTriggered() {
    s16 neededCount;
    cf::CtrlObjectParamArtsTable* arts;
    u8 wpnType;
    int learnedCount;
    int j;

    if (cf::CfGameManager::isSceneStopped()) {
        return false;
    }
    if (cf::CHelpManager::sInstance->mLearnedArts == 0) {
        return false;
    }
    if (hasQuestWindow()) {
        mHasRewards = CQuestWindow::hasRewards();
        return false;
    }
    if (CMenuGetItemMulti::isActive()) {
        mHasRewards = 0;
        return false;
    }
    if (mHasRewards != 0) {
        return false;
    }
    // Whether a character knows enough arts of his weapon. Character 1 has 8 of them, the others 16.
    cf::CHelpManager::sInstance->mLearnedArts = 0;
    neededCount = mNeededCount;
    for (int character = 1; character <= 13; ++character) {
        cf::CtrlObjectParamEntry* charData = CtrlObjectParamWork::getCharEntry((u16)character);
        arts = charData->getArtsTable();
        BdatValue col = getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData, "wpn_type", charData->mItemIds[cf::CtrlObjectParamEquipStats::SLOT_WEAPON]);
        wpnType = col.b;
        int bound = ((s16)character == 1) ? 8 : 16;
        learnedCount = 0;
        for (j = 0; j < bound; ++j) {
            if (arts->isLearned(wpnType, j)) {
                ++learnedCount;
            }
        }
        if (neededCount > learnedCount) {
            continue;
        }
        return true;
    }
    return false;
}
void CHelp_LearnArts::reset() {
    mHasRewards = 0;
}

} // namespace cf
