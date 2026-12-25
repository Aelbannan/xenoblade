#pragma once

#include <types.h>

// Halfword of the effect resource tables. The alignment is inferred from the functions that read them
// (CEffectObj::update and init, EffectScene::init, updateNodeToneLight and updateSceneAim, EffectRoot::addSchedReq).
typedef u16 EffResU16 ALIGN(2);
