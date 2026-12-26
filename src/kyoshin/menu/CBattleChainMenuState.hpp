#pragma once

#include <types.h>

namespace cf {
class CfObjectMove;
}

// What cf::CChain and its helpers pass to the arts palette: the player whose turn it is and two pending requests.
struct CBattleChainMenuState {
    cf::CfObjectMove* mPlayer; // +0x00 current player (cf::CfGameManager::getPlayer(0))
    u8 mGaugeEffectAsked;      // +0x04 the effect of the full party gauge is to start. name-guess
    u8 mGlowAsked;             // +0x05 the slots are to glow. name-guess

    void trackChainPlayer();
    void runRequests();
    void reinitChainPlayer();
    void updateChainPlayer();
    bool isArtSelected(u8* isTalentArt);
    void requestGaugeEffect();
    bool isGaugeEffectOver();
    void requestGlow();
};
