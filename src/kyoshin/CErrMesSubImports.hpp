#pragma once

#include <types.h>

namespace cf {
class CfObjectMove;
class CfObjectActor;
}

int RequestVoicePlayback(cf::CfObjectMove* voice, int voiceId, int priority);

class CScn;
namespace cf { class CVS_THREAD; }
int pickErrMesVoiceId(cf::CfObjectActor* a, cf::CfObjectActor* b, cf::CfObjectActor* c);
