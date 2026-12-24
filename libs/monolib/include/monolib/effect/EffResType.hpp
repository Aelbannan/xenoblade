#pragma once

#include <types.h>

// Halfword of the effect resource tables. The alignment is inferred: exactly the
// functions that read these tables are compiled without the IR optimizer in retail
// (EffObj_Update, Obj_Construct, EffFxUpdateNodeToneLight, EffFxInitSceneFromSrc,
// EffFxUpdateSceneAim, EffRoot_AddSchedReq), which an aligned type in the expression causes.
typedef u16 EffResU16 ALIGN(2);
