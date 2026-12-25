#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

// Voice thread for the lines when a vision is told to another member.
class CVS_THREAD_VISION_TELL : public CVS_THREAD {
public:
    CVS_THREAD_VISION_TELL(cf::CfObjectActor* teller, cf::CfObjectActor* target)
        : slot1(teller), slot2(target) {}

    static CVS_THREAD_VISION_TELL* create(cf::CfObjectActor* teller, cf::CfObjectActor* target);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void playSlot1();
    void playSlot2();
    void notifyComplete();

    cf::CfObjectActor* slot1;  // 0x20: owner-1 voice handle (slot 1)
    cf::CfObjectActor* slot2;  // 0x24: owner-2 voice handle (slot 2)
};

} // namespace cf

// Voice-ID tables indexed by mtRand(4)/mtRand(3).
extern s16 visionTellActiveVoiceIds[4];
extern s16 visionTellInactiveVoiceIds[4];
