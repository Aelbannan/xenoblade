#pragma once

#include <types.h>

class CScnItemAnim;
class CProcess;
namespace cf { class CTaskREvtSequence; }
struct EvtSeqData;

int EvtSeqCheckRegionStatus(CScnItemAnim* anim);
int EvtSeqFindResAddr(CScnItemAnim* anim, const char* name, const char** out);
int EvtSeqFindResFloat(CScnItemAnim* anim, const char* name, f32* out);
// Retail callers compare the counter signed (cmpw), so it returns int.
int EvtSeqResolveAnmChr(CScnItemAnim* anim, const char* name, s32* out);
int EvtSeqResolveAnmChr2(CScnItemAnim* anim, const char* name, const s32** out, s32* count);
u32 EvtSeqResolvePackedResId(u32 resId);
void EvtSeqDecode(const char* path, EvtSeqData* buf, s32 limit);
