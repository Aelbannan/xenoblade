#include "kyoshin/help/CHelp_Exchange.hpp"

namespace cf {
UNKWORD CHelp_Exchange::isTriggered() {
    return ItemEx_HasInstance();
}
} // namespace cf
