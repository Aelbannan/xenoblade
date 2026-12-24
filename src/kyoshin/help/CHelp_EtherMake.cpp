#include "kyoshin/help/CHelp_EtherMake.hpp"
#include "kyoshin/makecrystal/CMenuMakeCrystal.hpp"

namespace cf {
UNKWORD CHelp_EtherMake::isTriggered() {
    u32 result = 0;
    if (CMenuMakeCrystal::isCreated() != 0) {
        if (MakeCrystalGetWinData() != 0) {
            result = 1;
        }
    }
    return result != 0;
}

UNKWORD CHelp_EtherMake::getMenuArg() {
    return (UNKWORD)MakeCrystalGetWinData();
}
} // namespace cf
