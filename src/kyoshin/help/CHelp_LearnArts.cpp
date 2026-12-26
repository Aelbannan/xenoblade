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


bool CHelp_LearnArts::isTriggered() {
    s16 threshold;
    cf::CtrlObjectParamArtsTable* arts;
    u8 byteVal;
    int counter;
    int j;

    if (cf::CfGameManager::isSceneStopped()) {
        return false;
    }
    if (cf::CHelpManager::sInstance->mLearnedArts == 0) {
        return false;
    }
    if (hasQuestWindow()) {
        mLearnArtsFlag = CQuestWindow::isOpen();
        return false;
    }
    if (CMenuGetItemMulti::isActive()) {
        mLearnArtsFlag = 0;
        return false;
    }
    if (mLearnArtsFlag != 0) {
        return false;
    }
    // Whether a character knows enough arts of his weapon. Character 1 has 8 of them, the others 16.
    cf::CHelpManager::sInstance->mLearnedArts = 0;
    threshold = mWpnTypeCount;
    for (int character = 1; character <= 13; ++character) {
        cf::CtrlObjectParamEntry* charData = CtrlObjectParamWork::getCharEntry((u16)character);
        arts = charData->getArtsTable();
        BdatValue col = getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData, "wpn_type", charData->mItemIds[5]);
        byteVal = col.b;
        int bound = ((s16)character == 1) ? 8 : 16;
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
