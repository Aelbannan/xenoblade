#include "kyoshin/help/CHelp_EndEvent.hpp"
#include <cstring>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

extern char gmBdatNameText[0x24];

namespace cf {

UNKWORD CHelp_EndEvent::isTriggered() {
    u32 v;

    if (mEventName != NULL) {
        v = 0;
        if (gmGameFlags & 0x00400000) {
            bool eq = strcmp(gmBdatNameText, mEventName) == 0;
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
