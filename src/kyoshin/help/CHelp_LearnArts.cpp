#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/help/CHelp_LearnArts.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CQuestWindowApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"

namespace cf {

// Trivial flag reset; kept before isTriggered to mirror retail TU order.
void CHelp_LearnArts::reset() {
    mLearnArtsFlag = 0;
}

UNKWORD CHelp_LearnArts::isTriggered() {
    int bound;
    s16 threshold;
    u8* artsBase;
    u8 byteVal;
    int counter;
    int j;
    union {
        u32 v;   // full-word BDAT cell value
        u8 b[4]; // byte view for the low-byte art-id extraction
    } col;

    if (cf::CfGameManager::isSceneLoading()) {
        return false;
    }
    if (cf::CHelpManager::sInstance->mLearnArtsFlag == 0) {
        return false;
    }
    if (hasQuestWindow() != 0) {
        // Arts-state helper; copy its result byte into our flag.
        mLearnArtsFlag = isQuestWindowOpen();
        return false;
    }
    if (GetItemMulti_IsActiveFlag() != 0) {
        mLearnArtsFlag = 0;
        return false;
    }
    if (mLearnArtsFlag != 0) {
        return false;
    }
    // Clear the manager-side flag, then scan every party weapon-type row:
    // character 1 only checks its first 8 art slots, the rest check all 16.
    // Returns true as soon as some character knows >= mWpnTypeCount arts.
    cf::CHelpManager::sInstance->mLearnArtsFlag = 0;
    threshold = mWpnTypeCount;
    for (int character = 1; character <= 13; ++character) {
        cf::CtrlObjectParamArtsSlotOwner* charData = (cf::CtrlObjectParamArtsSlotOwner*)CtrlObjectParam_GetCharEntry((u16)character);
        artsBase = charData->rows;
        col.v = getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData, "wpn_type", charData->field_0C);
        byteVal = col.b[0];
        bound = ((s16)character == 1) ? 8 : 16;
        counter = 0;
        for (j = 0; j < bound; ++j) {
            if (ResTbox_IsCellBitSet(artsBase, byteVal, j)) {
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
} // namespace cf
