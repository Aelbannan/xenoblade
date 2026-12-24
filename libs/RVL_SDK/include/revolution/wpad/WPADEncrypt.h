#ifndef RVL_SDK_WPAD_ENCRYPT_H
#define RVL_SDK_WPAD_ENCRYPT_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Encryption of the extension data
void WPADiCreateKey(s32 chan);
void WPADiCreateKeyFor3rd(s32 chan);
void WPADiDecode(s32 chan, u8* buf, u16 len, s32 offset);

#ifdef __cplusplus
}
#endif
#endif
