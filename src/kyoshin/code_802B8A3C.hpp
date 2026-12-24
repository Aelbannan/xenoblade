#pragma once

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "monolib/math/Random.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

// Voice-config table entry used by requestOrderConfigVoice: {key, subStateIndex, voiceId}.
struct OrderConfigEntry {
    s32 key;           // +0x00 key matched against handle->field_3F28 /* 0x00 */
    s16 subStateIndex; // +0x04 sub-state index passed to HpVoice_FindBySubState /* 0x04 */
    s16 voiceId;       // +0x06 voice id passed to RequestVoicePlayback /* 0x06 */
};

// requestOrderConfigVoice config table (defined in code_802B8A3C.cpp).
extern OrderConfigEntry sOrderConfigTable[];

// C-ABI function imports (retail symbols are unmangled C -> extern "C").
extern "C" {
    int                 RequestVoicePlayback(cf::CfObjectMove* voicePtr, int voiceId, int arg);
}
