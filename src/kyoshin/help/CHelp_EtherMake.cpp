#include "kyoshin/help/CHelp_EtherMake.hpp"
#include "kyoshin/makecrystal/CMenuMakeCrystal.hpp"

namespace cf {
int CHelp_EtherMake::isTriggered() {
    u32 result = 0;
    if (CMenuMakeCrystal::isCreated() != 0) {
        if (CMenuMakeCrystal::getScene() != nullptr) {
            result = 1;
        }
    }
    return result != 0;
}

CScn* CHelp_EtherMake::getScene() {
    return CMenuMakeCrystal::getScene();
}
} // namespace cf
