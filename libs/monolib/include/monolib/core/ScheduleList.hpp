#pragma once

#include <types.h>

class CScn;
struct CResEntry;
struct CSchedule;
struct ScheduleEntry;

// The two lists of running schedules: the main one, and the one for effects started while
// EffRootFlags::mAlternate is set, unless `mainList` asks for the main one.
void SchedList_CreateList(int alternate);
// Deletes the main list, and the other one too when `both` is set.
void SchedList_TeardownAll(u32 both);
void SchedList_ResetBoth();
void SchedList_StepBoth(f32 dt);
void SchedList_UpdateNodesBoth(); // name-guess
// Adds the schedules of `scene` to the draw list.
void SchedList_AddToDrawListBoth(CScn* scene); // name-guess
CSchedule* SchedList_RouteAddReq(ScheduleEntry* entries, u8* data, CResEntry* resource, u32 autoDelete, u32 mainList, CScn* scene);
void SchedList_DropBoth(CSchedule* sched);
u32 SchedList_TallyBoth();
