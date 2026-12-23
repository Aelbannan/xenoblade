#ifndef CRIWARE_ADX_RNA_ERR_H
#define CRIWARE_ADX_RNA_ERR_H

/* Error reporting of the RNA (audio renderer) library */
typedef void (*RnaErrFunc)(void* obj, const char* msg);

void RNAERR_EntryErrFunc(RnaErrFunc func, void* obj);
void RNAERR_CallErrFunc(const char* msg);

#endif
