#include "kyoshin/help/CHelp_CkKizuna.hpp"
#include "kyoshin/menu/CMenuKizunaTalk.hpp"

namespace cf {

// Sets the CHelpSwitch flag while the kizuna-talk menu (CMenuKizunaTalk
// singleton via CMenuKizunaTalk::isCreated) is absent -- i.e. closes this help once the
// talk ends.
UNKWORD CHelp_CkKizuna::isTriggered() {
    // Inline the comparison so MWCC keeps CMenuKizunaTalk::isCreated's return in r3 for the
    // cntlzw/srwi boolean conversion (matching retail's scheduling exactly).
    return setSwitch(CMenuKizunaTalk::isCreated() == 0);
}

} // namespace cf
