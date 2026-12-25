#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/help/CHelp_LearnArts.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CQuestWindowApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/CQuestWindow.hpp"

namespace cf {


int CHelp_LearnArts::isTriggered() {
    int bound;
    s16 threshold;
    cf::CtrlObjectParamArtsTable* arts;
    u8 byteVal;
    int counter;
    int j;
    BdatValue col;

    if (cf::CfGameManager::isSceneLoading()) {
        return false;
    }
    if (cf::CHelpManager::sInstance->mLearnedArts == 0) {
        return false;
    }
    if (hasQuestWindow() != 0) {
        // Arts-state helper; copy its result byte into our flag.
        mLearnArtsFlag = CQuestWindow::isOpen();
        return false;
    }
    if (CMenuGetItemMulti::isActive() != 0) {
        mLearnArtsFlag = 0;
        return false;
    }
    if (mLearnArtsFlag != 0) {
        return false;
    }
    // Clear the manager-side flag, then scan every party weapon-type row:
    // character 1 only checks its first 8 art slots, the rest check all 16.
    // Returns true as soon as some character knows >= mWpnTypeCount arts.
    cf::CHelpManager::sInstance->mLearnedArts = 0;
    threshold = mWpnTypeCount;
    for (int character = 1; character <= 13; ++character) {
        cf::CtrlObjectParamEntry* charData = CtrlObjectParamWork::getCharEntry((u16)character);
        arts = charData->getArtsTable();
        col = getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData, "wpn_type", charData->mItemIds[5]);
        byteVal = col.b;
        bound = ((s16)character == 1) ? 8 : 16;
        counter = 0;
        for (j = 0; j < bound; ++j) {
            if (arts->isLearned(byteVal, j)) {
                ++counter;
            }
        }
        if (threshold > counter) {
            continue;
        }
        return true;
    }
    return false;
}
void CHelp_LearnArts::reset() {
    mLearnArtsFlag = 0;
}

} // namespace cf
