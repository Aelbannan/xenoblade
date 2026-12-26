#pragma once

#include <types.h>

namespace cf { class CfObjectActor; class CVS_THREAD; }

// Plays a line directly; always returns null, so the caller has no thread to add.
cf::CVS_THREAD* BattleGaugeTierVoiceGate(cf::CfObjectActor* actor, f32 cur, f32 prev);
