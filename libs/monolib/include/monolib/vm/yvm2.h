#pragma once

#include <types.h>
#include "monolib/vm/yvm_types.h"


#ifdef __cplusplus
extern "C" {
#endif

void vmInit();
BOOL vmLink(u8* pData);
BOOL vmUnlink(u8* pData);
void vmExec();
BOOL vmPluginRegist(const char* name, PluginFuncData* plugin_funcs);
BOOL vmOCRegist(OCData* pOC);
void vmBuiltinOCRegist(OCData* pOC);
void vmStart(u8* pData);

VMThread* vmThreadCreate(SBHeader* pData, u32 funcIndex);
void vmThreadStart(VMThread* pThread, u32 threadId);
BOOL vmThreadEnd(u32 threadId);
BOOL vmThreadIsAlive(u32 threadId);
BOOL vmThreadSleep(u32 threadId);
BOOL vmThreadWakeup(u32 threadId);
void vmThreadSleepAll(u8* pScriptData);
void vmThreadWakeupAll(u8* pScriptData);
BOOL vmThreadIsFinish(u8* pScriptData);
BOOL vmThreadGetOC(VMThread* pThread, int funcRef, u32* outId);

VMArg* vmArgPtrGet(VMThread* pThread, int index);
BOOL vmArgOmitChk(VMThread* pThread, int index);
BOOL vmArgBoolGet(u32 index, VMArg* pArg);
int vmArgIntGet(u32 index, VMArg* pArg);
int vmArgFixedGet(u32 index, VMArg* pArg);
const char* vmArgStringGet(u32 index, VMArg* pArg);
u32 vmArgFunctionGet(u32 index, VMArg* pArg);
VMArg* vmArgArrayGet(u32 index, VMArg* pArg);
VMArg* vmArrayGet(VMThread* pThread, VMArg* pArg, int index);
VMArg* vmArgOCGet(u32 index, VMArg* pArg);
u32 vmDataGet(VMThread* pThread, int startIndex, int length);

void vmRetValSet(VMThread* pThread, VMArg* pArg);
VMArg* vmOCPropertyGet(VMThread* pThread);
void vmWaitModeSet(VMThread* pThread);
u32 vmWkIdxGet(VMThread* pThread);
void vmWkIdxSet(VMThread* pThread, u32 index);
u32* vmWkGet(VMThread* pThread, u32 index);

void vmPluginExceptionThrow(VMThread* pThread);
void vmOCExceptionThrow(VMThread* pThread);
DECOMP_DONT_INLINE void vmExceptionProc(VMThread* pThread);  // noinline-ok: retail vmc_* handlers keep a real `bl`; removing it inlines it into 20+ opcode handlers
void vmExceptionThrow(VMThread* pThread, u32 exception);

const char* vmIdPoolGet(SBHeader* data, u32 no);
int vmIntPoolGet(SBHeader* data, u32 no);
int vmFixedPoolGet(SBHeader* data, u32 no);
void* vmStringPoolGet(SBHeader* data, u32 no);
void* vmLocalPoolGet(SBHeader* data, u32 no);
void* vmFunctionPoolGet(SBHeader* data, u32 no);
u16* vmSysAtrPoolGet(SBHeader* data, u32 no);
u16* vmUsrAtrPoolGet(SBHeader* data, u32 no);

u32 vmSysAtrSearch(SBHeader* data, u32 no);
u32 vmPluginSearch(const char* pPluginName, const char* pFuncName);
u32 vmOCSearch(const char* pName);
u32 vmPropertySearch(OCData* pOC, const char* pName);
u32 vmSelectorSearch(OCData* pOC, const char* pName);
u32 vmFuncFarSearch(const char* pPackageName, const char* pFuncName);

void encodeScramble(u8* data);
int vmc_call_entry(VMThread* pThread, u32 funcIndex, s16 retPackage, u32 retPc);

void vmArgErr();
void vmHalt();

#ifdef __cplusplus
}
#endif
