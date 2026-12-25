
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/code_802B8A3C.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

namespace cf {
CVS_THREAD_ORDER* CVS_THREAD_ORDER::create(int slot) {
    if (CCharVoiceMan::dispatchById(0x78, 0) == NULL) {
        return NULL;
    }
    u8* mem = CCharVoiceMan::allocVoiceArena(sizeof(CVS_THREAD_ORDER));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_ORDER* thread = new (mem) CVS_THREAD_ORDER(slot);
    thread->mState = static_cast<State>(
        &CVS_THREAD_ORDER::startOrderThreadPlayback);
    return thread;
}

} // namespace cf

// name-guess
s32 OrderThreadVoiceIds[3] = { 0x9C5, 0x9C6, -1 };

namespace cf {
// The player character speaks first, unless a chain attack runs.
void CVS_THREAD_ORDER::startOrderThreadPlayback() {
    mState = static_cast<State>(
        &CVS_THREAD_ORDER::dispatchOrderThreadPlayback);

    if (cf::CBattleManager::getInstance()->mChainState.mState != 0) {
        // Battle is active: jump straight to playback.
        PlayThreadVoice();
        return;
    }

    cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
    if (player == NULL) {
        return;
    }
    if (player->isDead() != 0) {
        return;
    }

    s32 tableVal = OrderThreadVoiceIds[mSlot];
    if (tableVal <= 0) {
        return;
    }

    if (tryRequestVoice(player, tableVal) == 0) {
        PlayThreadVoice();
    }
}

// Then up to three party members answer.
void CVS_THREAD_ORDER::dispatchOrderThreadPlayback() {
    if (isThreadVoiceActive() != 0) {
        return;
    }
    if (cf::CBattleManager::getInstance()->mChainState.mState != 0) {
        PlayThreadVoice();
        return;
    }

    mState = static_cast<State>(
        &CVS_THREAD_ORDER::completeOrderThreadVoice);

    cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
    cf::CfObjectActor* arr[3];
    int count = collectIdleVoices(arr, 3, player);

    cf::CfObjectActor** bb = arr;
    int zz = 0;
    while (zz < count) {
        player = *bb;
        cf::CfObjectMove* biased = player;
        int rnd = ml::math::mtRand(2);
        if (tryRequestVoice(biased, rnd + 0x9C9) == 0) {
            PlayThreadVoice();
        }
        bb++;
        zz++;
    }
}

// Completion callback: if no active voice is playing, finish the thread.
void CVS_THREAD_ORDER::completeOrderThreadVoice() {
    if (isThreadVoiceActive() == 0) {
        PlayThreadVoice();
    }
}

int CVS_THREAD_ORDER::GetPriority() {
    return 0x78;
}

} // namespace cf
