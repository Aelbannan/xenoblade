#include "kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/cf/voice/cvsys/EncounterVoice.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {
CVS_THREAD_ORDER* CVS_THREAD_ORDER::create(int order) {
    if (CCharVoiceMan::claimChannel(0x78, 0) == 0) {
        return nullptr;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_ORDER));
    if (mem == nullptr) {
        return nullptr;
    }

    CVS_THREAD_ORDER* thread = new (mem) CVS_THREAD_ORDER(order);
    thread->mState = static_cast<State>(
        &CVS_THREAD_ORDER::speak);
    return thread;
}

} // namespace cf

// By CVS_THREAD_ORDER::Order; the order to return has no line. name-guess
s32 sOrderVoiceIds[3] = { 0x9C5, 0x9C6, -1 };

namespace cf {
// The player character gives the order, unless a vision is being told.
void CVS_THREAD_ORDER::speak() {
    mState = static_cast<State>(
        &CVS_THREAD_ORDER::answer);

    if (cf::CBattleManager::getInstance()->mVisionTell.mState != cf::CVisionTell::STATE_IDLE) {
        EndThread();
        return;
    }

    cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
    if (player == nullptr) {
        return;
    }
    if (player->isDead()) {
        return;
    }

    s32 voiceId = sOrderVoiceIds[mOrder];
    if (voiceId <= 0) {
        return;
    }

    if (tryRequestVoice(player, voiceId) == 0) {
        EndThread();
    }
}

// The other members answer.
void CVS_THREAD_ORDER::answer() {
    if (isThreadVoiceActive()) {
        return;
    }
    if (cf::CBattleManager::getInstance()->mVisionTell.mState != cf::CVisionTell::STATE_IDLE) {
        EndThread();
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_ORDER::waitEnd);

    cf::CfObjectActor* actors[3];
    int count = collectLivingMembers(actors, 3, getObjectActor(cf::CfGameManager::getPlayer(0)));

    for (int i = 0; i < count; i++) {
        if (tryRequestVoice(actors[i], ml::math::mtRand(2) + 0x9C9) == 0) {
            EndThread();
        }
    }
}

// Ends the thread when the last line is over.
void CVS_THREAD_ORDER::waitEnd() {
    if (!isThreadVoiceActive()) {
        EndThread();
    }
}

int CVS_THREAD_ORDER::GetPriority() {
    return 0x78;
}

} // namespace cf
