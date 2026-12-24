// Built for speed, unlike CTutorial.cpp before it and CMenuOption.cpp after it, so it is a file of its own.

#include "kyoshin/CTutorial.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Set or clear the tutorial-seen flag block (0x3340..0x33BE) and the 0x270
// entry's 0xFE mask.
void CTutorial::Tutorial_ResetSharedFlags(bool enable) {
    for (s16 i = 0x3340; i < 0x33bf; i++) {
        CtrlRemote_SetSharedBit(i, enable);
    }
    CtrlRemote_SetSharedBit(0x270, enable ? 0xfe : 0);
}
