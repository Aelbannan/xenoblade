#pragma once

#include <types.h>

// Halfword of the effect resource tables. The alignment is inferred: exactly the
// functions that read these tables are compiled without the IR optimizer in retail
// (CEffectObj::update and init, EffectScene::init, updateNodeToneLight
// and updateSceneAim, EffectRoot::addSchedReq), which an aligned type in the expression causes.
typedef u16 EffResU16 ALIGN(2);
