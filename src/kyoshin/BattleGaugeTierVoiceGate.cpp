#include <types.h>
#include "kyoshin/BattleGaugeTierVoiceGate.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

cf::CVS_THREAD* BattleGaugeTierVoiceGate(cf::CfObjectActor* actor, f32 curVal, f32 prevVal) {
    // Gauge must be enabled (flag bit 1) and the value currently rising.
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC)) {
        return nullptr;
    }
    if (curVal <= prevVal) {
        return nullptr;
    }
    // A related gauge action is already in flight -- don't double-trigger.
    if (actor->isDead()) {
        return nullptr;
    }

    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mVisionTell.mState != cf::CVisionTell::STATE_IDLE) {
        return nullptr;
    }

    // Normalise the rising gauge value to [0,1] against the object's scale.
    f32 curNorm = curVal / actor->getMaxTp();
    f32 prevNorm = prevVal / actor->getMaxTp();

    // Play the matching tier-crossing voice cue the moment a tier is reached.
    int voiceID;
    if (prevNorm < 1.0f && 1.0f <= curNorm) {
        voiceID = 0xA2A;   // crossing full gauge  (>= 1.0)
    } else if (prevNorm < 0.5f && 0.5f <= curNorm) {
        voiceID = 0xA29;   // crossing half gauge   (>= 0.5)
    } else {
        return nullptr;
    }

    // Request the voice-subsystem resources first; bail if unavailable.
    if (!cf::CCharVoiceMan::dispatchById(0x7D, 1)) {
        return nullptr;
    }
    if (!cf::CCharVoiceMan::allocVoiceArena(0x20)) {
        return nullptr;
    }

    // Play the cue through the actor's own voice-position base.
    RequestVoicePlayback(actor, voiceID, 0x7D);
    return nullptr;
}
