// Frames skipped up to the target of a seek.
// libs/CriWare/src/sofdec/sfdcore/sfd/sfd_seeki.c

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

void SFSEEKI_InitHn(SfdSeeki* seeki) {
    seeki->skipCount = 0;
    seeki->targetEnd = 0;
    seeki->field_0x04 = 0;
    seeki->targetTime = 0;
    seeki->field_0x0c = 0;
    seeki->field_0x10 = 0;
    seeki->field_0x14 = 0;
}

/* Whether to drop the frame; skipCount receives the count of the control block */
s32 SFSEEKI_IsSkip(SfdHandle* self, u32* skipCount) {
    *skipCount = self->seeki.skipCount;
    if (self->seeki.skipCount == 0) {
        return 0;
    }
    if (self->plyInf.skipPic < self->seeki.targetEnd) {
        if (gpSfdCoreTraceCb != NULL) {
            sTraceSfdIsSkip.entry.args[0].value = self;
            sTraceSfdIsSkip.entry.args[1].value = "before seeki";
            gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdIsSkip.entry);
        }
        return 1;
    }
    if (self->plyInf.decPic >= self->seeki.targetTime) {
        if (gpSfdCoreTraceCb != NULL) {
            sTraceSfdIsSkip.entry.args[0].value = self;
            sTraceSfdIsSkip.entry.args[1].value = "after seeki";
            gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdIsSkip.entry);
        }
        return 1;
    }
    return 0;
}
