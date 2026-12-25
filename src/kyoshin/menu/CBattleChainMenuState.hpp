#pragma once

#include <types.h>

namespace cf {
class CfObjectMove;
}

// What cf::CChain and its helpers pass to the arts palette: the player whose turn it is and two pending requests.
struct CBattleChainMenuState {
    cf::CfObjectMove* mPlayer; // +0x00 current player (cf::CfGameManager::getPlayer(0))
    u8 mFlag4;                 // +0x04 pending flag
    u8 mFlag5;                 // +0x05 pending flag

    void trackChainPlayer();
    void consumeChainToggles();
    void reinitChainPlayer();
    void updateChainPlayer();
    bool isChainReady(u8* outFlag);
    void requestArtsRef();
    bool isChainMenuBusy();
    void requestAnimReset();
};
