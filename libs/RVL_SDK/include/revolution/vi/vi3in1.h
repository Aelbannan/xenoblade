#ifndef RVL_SDK_VI_VI3IN1_H
#define RVL_SDK_VI_VI3IN1_H
#include <types.h>
#include <revolution/vi/vitypes.h>
#ifdef __cplusplus
extern "C" {
#endif

extern volatile u32 Vdac_Flag_Changed; // volatile-ok: set by the VISet calls, cleared in the retrace interrupt

void __VISetYUVSEL(u32 sel);
void __VISetFilter4EURGB60(u8 sel);
void VISetCGMS(void);
void __VISetCGMS(void);
void __VISetWSS(void);
void __VISetClosedCaption(void);
void __VISetMacrovision(void);
void __VISetGamma1_0(void);
void __VISetGamma(void);
void __VISetTrapFilter(void);
void __VISetRGBOverDrive(void);
void VISetRGBModeImm(void);
void __VISetRGBModeImm(void);

void __VISetRevolutionModeSimple(void);

void VISetGamma(VIGamma gamma);
void VISetTrapFilter(VIBool filter);

#ifdef __cplusplus
}
#endif
#endif
