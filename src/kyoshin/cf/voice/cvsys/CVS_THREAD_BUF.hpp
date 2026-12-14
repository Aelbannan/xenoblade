#pragma once

#include <types.h>
#include <cstring>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

// Scheduler queue descriptor filled by BufVxFillSchedDesc in create().
// 0x0/0x4 are the destination arrays (handles and IDs), 0x8 the running count.
struct CVSPlayQueue {
    cf::CfObjectActor** handleArr;  // 0x0
    int*           idArr;      // 0x4
    int            count;      // 0x8
};

// Fills the queue with up to three (handle, voice id) pairs for the two
// owners and the third create() argument; returns the queued count.
int BufVxFillSchedDesc(CVSPlayQueue* queue, cf::CfObjectActor* owner1, cf::CfObjectActor* owner2,
                       void* arg);

namespace cf {

/**
 * cf::CVS_THREAD_BUF - voice thread that plays a short scheduled queue of up
 * to three (handle, voice id) pairs.
 *
 * Retail __vt__Q22cf14CVS_THREAD_BUF = {RTTI, 0, PlayThreadVoice,
 * DetachThreadVoice (override), GetPriority (override, 0x104), IsReleasable,
 * PlayVoice}; base list {__RTTI__Q22cf10CVS_THREAD, 0}.
 *
 * Layout (object size 0x40):
 *   0x00-0x18  base CVS_THREAD fields, vptr at 0x1C
 *   0x20-0x2B  3 voice-handle slots (slotHandles[3])
 *   0x2C-0x37  3 voice-ID slots    (slotIds[3])
 *   0x38       voiceCount: number of scheduled voices (limit / count)
 *   0x3C       currentSlotIndex: current slot index
 */
class CVS_THREAD_BUF : public CVS_THREAD {
public:
    CVS_THREAD_BUF(cf::CfObjectActor** handles, int* ids, int count) : currentSlotIndex(0) {
        memcpy(slotHandles, handles, sizeof(slotHandles));
        memcpy(slotIds, ids, sizeof(slotIds));
        voiceCount = count;
    }

    // owner1/owner2/arg are forwarded unchanged to BufVxFillSchedDesc.
    static CVS_THREAD_BUF* create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2, void* arg);

    virtual void DetachThreadVoice(cf::CfObjectMove* voice);
    virtual int GetPriority();

    // Voice-event state handlers installed into the inherited state member.
    void advanceSlot();
    void advanceIndex();

    cf::CfObjectActor* slotHandles[3];  // 0x20-0x2B: per-slot voice handles
    int           slotIds[3];      // 0x2C-0x37: per-slot voice IDs
    int           voiceCount;        // 0x38: scheduled voice count (limit)
    int           currentSlotIndex;  // 0x3C: current slot index
};

} // namespace cf
