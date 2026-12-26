#include "kyoshin/help/CHelp_EndEvent.hpp"
#include <cstring>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

namespace cf {

bool CHelp_EndEvent::isTriggered() {
    u32 v;

    if (mEventName != nullptr) {
        v = 0;
        if (gmGameFlags & GAME_FLAG_EVENT) {
            bool eq = strcmp(gmEventName.c_str(), mEventName) == 0;
            if (eq) {
                v = 1;
            }
        }
    } else {
        v = (gmGameFlags >> 22) & 1;
    }

    return setSwitch(v == 0);
}

} // namespace cf
