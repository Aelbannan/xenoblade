#ifndef RVL_SDK_OS_PLAY_TIME_H
#define RVL_SDK_OS_PLAY_TIME_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

struct ESTicketView;

BOOL OSPlayTimeIsLimited(void);
s32 __OSWriteExpiredFlag(void);
s32 __OSWriteExpiredFlagIfSet(void);
s32 __OSGetPlayTime(struct ESTicketView* ticket, s32* outType, u32* outRemaining);
void __OSInitPlayTime(void);

#ifdef __cplusplus
}
#endif
#endif
