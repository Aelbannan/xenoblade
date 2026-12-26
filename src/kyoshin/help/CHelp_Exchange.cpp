#include "kyoshin/help/CHelp_Exchange.hpp"
#include "kyoshin/menu/CMenuItemExchange.hpp"

namespace cf {
bool CHelp_Exchange::isTriggered() {
    return CMenuItemExchange::isCreated();
}
} // namespace cf
