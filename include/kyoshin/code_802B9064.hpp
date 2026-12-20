#pragma once

#include <types.h>
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"  // CCharVoiceMan_AllocVoiceArena

namespace cf { class CCharVoice; }
namespace cf { class CfObjectActor; class CfObjectMove; }

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// Retail voice-hook symbols are unmangled C globals (defined in the
// NonMatching retail CVS_* objects); extern "C" keeps the refs linkable
// since MWCC would otherwise mangle C++ free functions.
extern "C" cf::CfObjectActor* func_802A330C(int size, int align);
extern "C" int func_802A3D54(cf::CfObjectMove* voicePtr, int voiceId, int arg);
