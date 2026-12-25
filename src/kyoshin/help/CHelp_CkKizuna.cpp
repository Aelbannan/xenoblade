#include "kyoshin/help/CHelp_CkKizuna.hpp"
#include "kyoshin/menu/CMenuKizunaTalk.hpp"

namespace cf {

// Sets the CHelpSwitch flag while the kizuna-talk menu (CMenuKizunaTalk
// singleton via CMenuKizunaTalk::isCreated) is absent -- i.e. closes this help once the
// talk ends.
int CHelp_CkKizuna::isTriggered() {
    return setSwitch(CMenuKizunaTalk::isCreated() == 0);
}

} // namespace cf
