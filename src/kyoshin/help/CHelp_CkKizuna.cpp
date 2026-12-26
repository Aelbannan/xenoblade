#include "kyoshin/help/CHelp_CkKizuna.hpp"
#include "kyoshin/menu/CMenuKizunaTalk.hpp"

namespace cf {

// A heart-to-heart has ended.
bool CHelp_CkKizuna::isTriggered() {
    return setSwitch(!CMenuKizunaTalk::isCreated());
}

} // namespace cf
