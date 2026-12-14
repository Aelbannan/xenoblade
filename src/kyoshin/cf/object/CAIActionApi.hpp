#pragma once

namespace cf {
    class CAIAction;
    struct CAIActionSlot;
}

// C++-linkage helpers owned by kyoshin/cf/object/CAIAction.
void aiActionClearBits0006(void* self);

// C-linkage helpers owned by kyoshin/cf/object/CAIAction.
extern "C" int aiAppendToRing(cf::CAIAction* self, const cf::CAIActionSlot* in);
