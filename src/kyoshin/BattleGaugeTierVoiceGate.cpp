#include <types.h>
#include "kyoshin/BattleGaugeTierVoiceGate.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

// The TP of a party member reached the half or the maximum. Always returns nullptr.
cf::CVS_THREAD* playTpVoice(cf::CfObjectActor* actor, f32 tp, f32 oldTp) {
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC)) {
        return nullptr;
    }
    if (tp <= oldTp) {
        return nullptr;
    }
    if (actor->isDead()) {
        return nullptr;
    }

    cf::CBattleManager* battle = cf::CBattleManager::getInstance();
    if (battle->mVisionTell.mState != cf::CVisionTell::STATE_IDLE) {
        return nullptr;
    }

    f32 ratio = tp / actor->getMaxTp();
    f32 oldRatio = oldTp / actor->getMaxTp();

    int voiceId;
    if (oldRatio < 1.0f && 1.0f <= ratio) {
        voiceId = 0xA2A;
    } else if (oldRatio < 0.5f && 0.5f <= ratio) {
        voiceId = 0xA29;
    } else {
        return nullptr;
    }

    if (!cf::CCharVoiceMan::claimChannel(0x7D, 1)) {
        return nullptr;
    }
    if (!cf::CCharVoiceMan::allocVoiceArena(0x20)) {
        return nullptr;
    }

    RequestVoicePlayback(actor, voiceId, 0x7D);
    return nullptr;
}
