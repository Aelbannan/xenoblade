#pragma once

#include <types.h>

class CScnItemAnim;
struct EvtSeqData;

// Values that an event sequence reads from the resource of an animation, by name.
int EvtSeqCheckRegionStatus(CScnItemAnim* anim);
int EvtSeqFindResAddr(CScnItemAnim* anim, const char* name, const char** out);
int EvtSeqFindResFloat(CScnItemAnim* anim, const char* name, f32* out);
int EvtSeqResolveAnmChr(CScnItemAnim* anim, const char* name, s32* out);
int EvtSeqResolveAnmChr2(CScnItemAnim* anim, const char* name, const s32** out, s32* count);
u32 EvtSeqGetWeaponToken(u32 token);
void EvtSeqDecode(const char* path, EvtSeqData* buf, s32 limit);
