#include "kyoshin/help/CHelp_Sp.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/CEquipItemBox.hpp"



namespace cf {
int CHelp_Sp::isTriggered() {
    CfObjectPc* objPc = getCfObjectPc(CfGameManager::getPlayer(0));
    if (objPc != nullptr) {
        // Retail CfObjectPc vtable +0x160 is getTpRatio
        // (float ratio: field 0x17F0 / 0x17FC). Call the owning-class virtual
        // directly; no TU-local pad.
        f32 value = objPc->getTpRatio();
        return mThreshold <= value;
    }
    return false;
}
} // namespace cf
