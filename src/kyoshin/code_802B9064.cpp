#include <types.h>
#include "kyoshin/code_802B9064.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"

// C-ABI import from the CVS voice-thread family (retail .text:0x802A6488,
// unmangled name; the CVS_THREAD_* classes declare the same parameter list).
extern "C" int RequestVoicePlayback(cf::CfObjectMove* voicePtr, int voiceId, int arg);
// C-ABI voice-event dispatch defined in CCharVoiceMan.cpp.
int CCharVoiceMan_DispatchById(int a, int b);

extern "C" cf::CVS_THREAD* BattleGaugeTierVoiceGate(cf::CfObjectActor* actor, f32 curVal, f32 prevVal) {
    // Gauge must be enabled (flag bit 1) and the value currently rising.
    if (!(actor->unk64 & 2)) {
        return 0;
    }
    if (curVal <= prevVal) {
        return 0;
    }
    // A related gauge action is already in flight -- don't double-trigger.
    if (actor->CActorParam_isBattleLocked()) {
        return 0;
    }

    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->unk20C8.field_0 != 0) {
        return 0;
    }

    // Normalise the rising gauge value to [0,1] against the object's scale.
    f32 curNorm = curVal / actor->CActorParam_getArtsScale();
    f32 prevNorm = prevVal / actor->CActorParam_getArtsScale();

    // Play the matching tier-crossing voice cue the moment a tier is reached.
    int voiceID;
    if (prevNorm < 1.0f && 1.0f <= curNorm) {
        voiceID = 0xA2A;   // crossing full gauge  (>= 1.0)
    } else if (prevNorm < 0.5f && 0.5f <= curNorm) {
        voiceID = 0xA29;   // crossing half gauge   (>= 0.5)
    } else {
        return 0;
    }

    // Request the voice-subsystem resources first; bail if unavailable.
    if (!CCharVoiceMan_DispatchById(0x7D, 1)) {
        return 0;
    }
    if (!CCharVoiceMan_AllocVoiceArena(0x20)) {
        return 0;
    }

    // Play the cue through the actor's own voice-position base.
    cf::CfObjectMove* voice = actor;
    RequestVoicePlayback(voice, voiceID, 0x7D);
    return 0;
}
