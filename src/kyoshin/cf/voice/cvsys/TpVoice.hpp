#pragma once

#include <types.h>

namespace cf { class CfObjectActor; class CVS_THREAD; }

// Plays a line without a thread; always returns nullptr. name-guess
cf::CVS_THREAD* playTpVoice(cf::CfObjectActor* actor, f32 tp, f32 oldTp);
