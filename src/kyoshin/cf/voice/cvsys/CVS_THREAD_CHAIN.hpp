#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * CVS_THREAD_CHAIN - voice thread chain node.
 *
 * Inherits from CVS_THREAD and adds a voice-handle slot (mVoiceHandle)
 * for the chain voice currently playing.
 * Object size: 0x24 (36 bytes).
 *
 * Retail __vt__Q22cf16CVS_THREAD_CHAIN = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice, GetPriority, IsReleasable, PlayVoice}; the three
 * overrides are defined in CVS_THREAD_CHAIN.cpp.
 */
class CVS_THREAD_CHAIN : public CVS_THREAD {
public:
    CVS_THREAD_CHAIN() : mVoiceHandle(NULL) {}

    static CVS_THREAD_CHAIN* create();

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int PlayVoice(cf::CfObjectMove* voice, int voiceId);
    virtual int GetPriority();

    void clearIdleSlot();

    cf::CfObjectActor* mVoiceHandle;  // 0x20: voice handle (actor whose voice plays; cleared on detach)
};

} // namespace cf

// Direct-play request (defined after the thread class in this TU): plays a
// line without creating a thread node, so it always returns NULL.
cf::CVS_THREAD* chainVoiceLifetimeHandler(cf::CfObjectActor* handle, int flag);
cf::CVS_THREAD* chainVoiceActorTrigger(cf::CfObjectActor* handle, int flag);

// C-linkage imports from sibling voice modules (retail-unmangled names).
extern "C" {
    int           RequestVoicePlayback(cf::CfObjectMove* voicePtr, int voiceId, int arg);
    int           func_800BE8F4(cf::CfObjectMove* voicePtr);
}
