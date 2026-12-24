// CHelp_ShopBuy and CHelp_ShopSel share one TU: retail emits ShopBuy's
// isTriggered first in .text but ShopSel's vtable, RTTI and name first in
// .data/.sdata/.rodata (key-function vtables come out in reverse class
// declaration order), which only a single TU produces.
#include "kyoshin/help/CHelp_ShopBuy.hpp"
#include "kyoshin/help/CHelp_ShopSel.hpp"
#include "kyoshin/menu/CMenuShopBuy.hpp"
#include "kyoshin/menu/CMenuShopSell.hpp"

namespace cf {
UNKWORD CHelp_ShopBuy::isTriggered() {
    return CMenuShopBuy::isCreated();
}

UNKWORD CHelp_ShopSel::isTriggered() {
    return CMenuShopSell::isCreated();
}
} // namespace cf
