// What a chain asks of the arts palette. A file of its own in the original: the code of CMenuBattleChain.cpp ends
// before it.

#include <types.h>

#include "kyoshin/menu/CMenuBattleChain.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"

// Follow the current player and drop both requests.
void CBattleChainMenuState::trackChainPlayer() {
    mPlayer = cf::CfGameManager::getPlayer(0);
    mGaugeEffectAsked = 0;
    mGlowAsked = 0;
}

// Carries the requests out once the arts palette takes input.
void CBattleChainMenuState::runRequests() {
    if (CMenuArtsSelect::isInteractable()) {
        if (mGaugeEffectAsked != 0) {
            CMenuArtsSelect::createGaugeEffect();
            mGaugeEffectAsked = 0;
        }
        if (mGlowAsked != 0) {
            CMenuArtsSelect::playGlow();
            mGlowAsked = 0;
        }
    }
}

// Disable the arts-select menu, then (re)track the current player.
void CBattleChainMenuState::reinitChainPlayer() {
    CMenuArtsSelect::setDisabled();
    mPlayer = cf::CfGameManager::getPlayer(0);
    mGaugeEffectAsked = 0;
    mGlowAsked = 0;
}

// Disable the arts-select menu only when the tracked player changed, then
// (re)track the current player.
void CBattleChainMenuState::updateChainPlayer() {
    if (mPlayer != cf::CfGameManager::getPlayer(0)) {
        CMenuArtsSelect::setDisabled();
    }
    mPlayer = cf::CfGameManager::getPlayer(0);
    mGaugeEffectAsked = 0;
    mGlowAsked = 0;
}

// Whether an art is selected, and whether it is the talent art.
bool CBattleChainMenuState::isArtSelected(u8* isTalentArt) {
    CArtsSelectState* sel = CMenuArtsSelect::getSelectState();
    if (sel == nullptr)
        return false;
    s8 sub = sel->mIndex;
    if (sub == -1)
        return false;
    if (sel->mKind == CArtsSelectState::KIND_COMMAND && sub == CArtsSelectState::COMMAND_TALENT_ART)
        *isTalentArt = 1;
    else
        *isTalentArt = 0;
    return true;
}

void CBattleChainMenuState::requestGaugeEffect() { mGaugeEffectAsked = 1; }

// True while the gauge effect has not started yet, and again once it is gone. The chain waits for it.
bool CBattleChainMenuState::isGaugeEffectOver() {
    return mGaugeEffectAsked != 0 || CMenuArtsSelect::isGaugeEffectGone();
}

void CBattleChainMenuState::requestGlow() { mGlowAsked = 1; }
