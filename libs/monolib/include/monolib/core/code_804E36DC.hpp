#pragma once

#include <types.h>
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/effect/code_804DB938.hpp"

// Forward declarations needed for the C-linkage import signatures
struct CSchedule;
struct CScheduleItem;
struct CEffectObj;
struct ScheduleEntry;
struct CItemEntry;

// C-linkage imports
// ---------------------------------------------------------------------------

// Scene/view helpers (other TUs)

// Effect system helpers (monolib/src/core/code_804DEDA8, effect TUs)
CScheduleItem* SchedItem_FetchByHandle(s16 handle);   // item pool lookup
void SchedFx_ReleaseHandle(s16 handle);    // release object handle
CEffectObj* SchedFx_FetchByHandle(s16 handle); // object pool lookup

// ScheduleList callbacks / lookup
extern "C" void SchedList_DropBoth(CSchedule* sched);


// Functions defined in this TU (forward declarations)
// CSchedule::StepEntries is a member now; declared in monolib/core/CSchedule.hpp.
// (schedReleaseItemObjects is now CScheduleItem::ReleaseObjects; stale decl retired.)
