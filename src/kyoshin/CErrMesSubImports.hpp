#pragma once

#include <types.h>

namespace cf {
class CfObjectMove;
class CfObjectActor;
}

// C-ABI imports used by the error-window state machine (retail-unmangled
// names; C linkage stops MWCC appending a __F<argtypes> suffix).
extern "C" {

int RequestVoicePlayback(cf::CfObjectMove* voicePtr, int voiceId, int arg);
}
class CScn;
CScn* CfRes_getScene();
int CCharVoiceMan_DispatchById(int priority, int mode);
namespace cf { class CVS_THREAD; }
int ErrWin_PickOwnerRand_5AC8(cf::CfObjectActor* a, cf::CfObjectActor* b, cf::CfObjectActor* c);
