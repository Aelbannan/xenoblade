#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf {

/**
 * CVS_THREAD_CHAIN - voice thread chain node.
 *
 * Inherits from CVS_THREAD and adds a link pointer (field_0x20) for chaining
 * multiple voice threads together (e.g. multi-part battle voices).
 * Object size: 0x24 (36 bytes).
 *
 * Retail __vt__Q22cf16CVS_THREAD_CHAIN = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice, GetPriority, IsReleasable, PlayVoice}; the three
 * overrides are defined in CVS_THREAD_CHAIN.cpp.
 */
class CVS_THREAD_CHAIN : public CVS_THREAD {
public:
    CVS_THREAD_CHAIN() : field_0x20(NULL) {}

    static CVS_THREAD_CHAIN* create();

    virtual void DetachThreadVoice(CCharVoice* voice);
    virtual int PlayVoice(CCharVoice* voice, int voiceId);
    virtual int GetPriority();

    void clearIdleSlot();

    CVoiceHandle* field_0x20;  // 0x20: voice handle slot
};

} // namespace cf

// C-linkage imports from sibling voice modules (retail-unmangled names).
extern "C" {
    int           RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);
    int           func_800BE8F4(cf::CCharVoice* voicePtr);
}
