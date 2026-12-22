#pragma once

#include <types.h>

namespace cf {
class CfObjectMove;
}

// Battle-chain menu state shared by cf::CChain (+0x1F0C) and its helpers:
// the current player reference plus two pending toggle flags consumed when the
// arts-select menu becomes interactable.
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
