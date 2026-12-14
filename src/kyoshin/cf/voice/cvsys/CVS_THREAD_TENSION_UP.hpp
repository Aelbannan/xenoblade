#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

#include "kyoshin/cf/object/CActorParam.hpp"
namespace cf {

/**
 * cf::CVS_THREAD_TENSION_UP - voice thread for tension-up audio events.
 *
 * Retail __vt__Q22cf21CVS_THREAD_TENSION_UP = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 * Object size: 0x2C.
 */
class CVS_THREAD_TENSION_UP : public CVS_THREAD {
public:
    CVS_THREAD_TENSION_UP(cf::CfObjectActor* owner, int index)
        : voiceHandle(owner), threadIndex(index), reversedFlag(0) {}

    // The owner is the voice handle itself: create() tests its
    // factory-active flag (+0x3F00 bit 1) and stores it in voiceHandle.
    static CVS_THREAD_TENSION_UP* create(cf::CfObjectActor* owner, int index);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void update();
    void selectAndPlay();
    void tryRunSlotAction();

    cf::CfObjectActor* voiceHandle;  // 0x20: owning voice handle
    s32 threadIndex;                 // 0x24: thread index
    u8 reversedFlag;                 // 0x28: flag (0 = normal, 1 = reversed)
};

} // namespace cf
