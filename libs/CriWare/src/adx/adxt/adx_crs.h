#ifndef CRIWARE_ADX_CRS_H
#define CRIWARE_ADX_CRS_H

/* adx_crs.c: critical sections of the ADXT library.  Enter/Leave guard the
 * API, Lock/Unlock keep the interrupt server out. */
void ADXCRS_Init(void);
void ADXCRS_Finish(void);
void ADXCRS_Enter(void);
void ADXCRS_Leave(void);
void ADXCRS_Lock(void);
void ADXCRS_Unlock(void);

#endif
