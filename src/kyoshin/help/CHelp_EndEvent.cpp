#include "kyoshin/help/CHelp_EndEvent.hpp"
#include <cstring>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

namespace cf {

bool CHelp_EndEvent::isTriggered() {
    u32 isRunning;

    if (mEventName != nullptr) {
        isRunning = 0;
        if (gmGameFlags & GAME_FLAG_EVENT) {
            bool isSame = strcmp(gmEventName.c_str(), mEventName) == 0;
            if (isSame) {
                isRunning = 1;
            }
        }
    } else {
        isRunning = (gmGameFlags >> 22) & 1;
    }

    return setSwitch(isRunning == 0);
}

} // namespace cf
