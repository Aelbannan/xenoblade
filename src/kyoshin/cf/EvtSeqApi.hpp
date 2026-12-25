#pragma once

#include <types.h>

class CScnItemAnim;
class CProcess;
namespace cf { class CTaskREvtSequence; }
struct EvtSeqData;

// Defined in kyoshin/cf/CTaskREvtSequence.cpp. C++ linkage: these signatures
// produce the retail mangled symbol names.
void EvtSeqPublishIdHalfwords();
u32 EvtSeqGetStateBit10();
u32 EvtSeqGetEntryLimit();
int EvtSeqGetCounter104();
int EvtSeqGetWalkIndex();
void EvtSeqSetStateBit9();
void EvtSeqClearStateBit9();
u32 EvtSeqGetC4FlagBit1();
void EvtSeqSetStateBit18(bool flag);
u32 EvtSeqGetStateBit19();
cf::CTaskREvtSequence* EvtSeqCreateTask(CProcess* parent, const char* name);
int EvtSeqCheckWalkGate(cf::CTaskREvtSequence* seq);

int EvtSeqCheckRegionStatus(CScnItemAnim* anim);
int EvtSeqFindResAddr(CScnItemAnim* anim, const char* name, const char** out);
int EvtSeqFindResFloat(CScnItemAnim* anim, const char* name, f32* out);
// Retail callers compare the counter signed (cmpw), so it returns int.
int EvtSeqGetCounter100();
u32 EvtSeqIsSlotIndexFour();
int EvtSeqResolveAnmChr(CScnItemAnim* anim, const char* name, s32* out);
int EvtSeqResolveAnmChr2(CScnItemAnim* anim, const char* name, const s32** out, s32* count);
void* EvtSeqResolveListEntryAddr(int idx);
u32 EvtSeqResolvePackedResId(u32 resId);
void EvtSeqXorSeqBuffer(const char* path, EvtSeqData* buf, s32 limit);
