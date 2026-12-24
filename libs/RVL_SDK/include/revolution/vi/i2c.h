#ifndef RVL_SDK_VI_I2C_H
#define RVL_SDK_VI_I2C_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Access to the AV encoder
void WaitMicroTime(s32 usec);
BOOL __VISendI2CData(u8 slaveAddr, u8* pData, s32 nBytes);

#ifdef __cplusplus
}
#endif
#endif
