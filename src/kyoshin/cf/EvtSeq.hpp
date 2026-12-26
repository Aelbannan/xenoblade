#pragma once

#include <types.h>

class CScnItemAnim;
struct EvtSeqData;

// Values that an event sequence reads from the resource of an animation, by name.
int EvtSeqIsHiddenNow(CScnItemAnim* anim);
int EvtSeqGetUserString(CScnItemAnim* anim, const char* name, const char** out);
int EvtSeqGetUserFloat(CScnItemAnim* anim, const char* name, f32* out);
int EvtSeqGetUserInt(CScnItemAnim* anim, const char* name, s32* out);
int EvtSeqGetUserInts(CScnItemAnim* anim, const char* name, const s32** out, s32* count);
u32 EvtSeqGetWeaponToken(u32 token);
void EvtSeqDecode(const char* path, EvtSeqData* buf, s32 limit);
