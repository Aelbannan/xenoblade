#pragma once

#include <types.h>
#include <cstring>

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"

namespace cf { struct CActorMove; }

// Scheduler queue descriptor filled by CVSPlayQueue::fillSchedDesc in create().
// 0x0/0x4 are the destination arrays (handles and IDs), 0x8 the running count.
struct CVSPlayQueue {

    // Fills the queue with up to three (handle, voice id) pairs for the two
    // owners and the move; returns the queued count.
    int fillSchedDesc(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2, cf::CActorMove* move);
    bool push(cf::CfObjectActor* handle, int voiceId);
    cf::CfObjectActor** handleArr;  // 0x0
    int*           idArr;      // 0x4
    int            count;      // 0x8
};


namespace cf {

// Voice thread that plays a queue of up to three lines, each with its own speaker.
class CVS_THREAD_BUF : public CVS_THREAD {
public:
    CVS_THREAD_BUF(cf::CfObjectActor** handles, int* ids, int count) : currentSlotIndex(0) {
        memcpy(slotHandles, handles, sizeof(slotHandles));
        memcpy(slotIds, ids, sizeof(slotIds));
        voiceCount = count;
    }

    // The arguments are forwarded unchanged to CVSPlayQueue::fillSchedDesc.
    static CVS_THREAD_BUF* create(cf::CfObjectActor* owner1, cf::CfObjectActor* owner2, cf::CActorMove* move);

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
