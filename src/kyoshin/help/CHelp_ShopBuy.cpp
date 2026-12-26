// CHelp_ShopBuy and CHelp_ShopSel share one file: the order of their data in retail shows it.
#include "kyoshin/help/CHelp_ShopBuy.hpp"
#include "kyoshin/help/CHelp_ShopSel.hpp"
#include "kyoshin/menu/CMenuShopBuy.hpp"
#include "kyoshin/menu/CMenuShopSell.hpp"

namespace cf {
bool CHelp_ShopBuy::isTriggered() {
    return CMenuShopBuy::isCreated();
}

bool CHelp_ShopSel::isTriggered() {
    return CMenuShopSell::isCreated();
}
} // namespace cf
