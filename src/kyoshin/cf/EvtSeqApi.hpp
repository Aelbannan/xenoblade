#pragma once

#include <types.h>

class CScnItemAnim;
class CProcess;
namespace cf { class CTaskREvtSequence; }
struct EvtSeqData;

// Defined in kyoshin/cf/CTaskREvtSequence.cpp. C++ linkage: these signatures
// produce the retail mangled symbol names.
void EvtSeqRestoreClock();
u32 EvtSeqIsStarted();
u32 EvtSeqGetStepLength();
int EvtSeqGetFrame();
int EvtSeqGetStep();
void EvtSeqHoldStart();
void EvtSeqReleaseStart();
u32 EvtSeqMoviesUseMem2();
u32 EvtSeqUsesOptimalAlloc();
u32 EvtSeqUsesFixedOutfits();
u32 EvtSeqUsesSceneHeap();
void EvtSeqSetWaitForStream(bool flag);
u32 EvtSeqIsWaitingForStep();
cf::CTaskREvtSequence* EvtSeqCreateTask(CProcess* parent, const char* name);
int EvtSeqCanCatchUp(cf::CTaskREvtSequence* seq);

int EvtSeqCheckRegionStatus(CScnItemAnim* anim);
int EvtSeqFindResAddr(CScnItemAnim* anim, const char* name, const char** out);
int EvtSeqFindResFloat(CScnItemAnim* anim, const char* name, f32* out);
// Retail callers compare the counter signed (cmpw), so it returns int.
int EvtSeqGetStepFrame();
u32 EvtSeqIsNight();
int EvtSeqResolveAnmChr(CScnItemAnim* anim, const char* name, s32* out);
int EvtSeqResolveAnmChr2(CScnItemAnim* anim, const char* name, const s32** out, s32* count);
void* EvtSeqGetResource(int idx);
u32 EvtSeqResolvePackedResId(u32 resId);
void EvtSeqDecode(const char* path, EvtSeqData* buf, s32 limit);
