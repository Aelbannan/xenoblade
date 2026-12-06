#include "kyoshin/help/CHelp_CkKizuna.hpp"

namespace cf {

// Sets the CHelpSwitch flag while the kizuna-talk menu (CMenuKizunaTalk
// singleton via isKizunaTalkActive) is absent -- i.e. closes this help once the
// talk ends.
UNKWORD CHelp_CkKizuna::isTriggered() {
    // Inline the comparison so MWCC keeps isKizunaTalkActive's return in r3 for the
    // cntlzw/srwi boolean conversion (matching retail's scheduling exactly).
    return setSwitch(isKizunaTalkActive() == 0);
}

} // namespace cf
