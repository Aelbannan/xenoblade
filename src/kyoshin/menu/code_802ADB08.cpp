// What a chain asks of the arts palette. A file of its own in the original: the code of CMenuBattleChain.cpp ends
// before it.

#include <types.h>

#include "kyoshin/menu/CMenuBattleChain.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"

// Track the current player and clear both pending toggle flags.
void CBattleChainMenuState::trackChainPlayer() {
    mPlayer = cf::CfGameManager::getPlayer(0);
    mFlag4 = 0;
    mFlag5 = 0;
}

// Consume the pending toggle flags once the arts-select menu is interactable.
void CBattleChainMenuState::consumeChainToggles() {
    if (CMenuArtsSelect::isInteractable()) {
        if (mFlag4 != 0) {
            CMenuArtsSelect::createArtsRef();
            mFlag4 = 0;
        }
        if (mFlag5 != 0) {
            CMenuArtsSelect::resetSlotAnims();
            mFlag5 = 0;
        }
    }
}

// Disable the arts-select menu, then (re)track the current player.
void CBattleChainMenuState::reinitChainPlayer() {
    CMenuArtsSelect::setDisabled();
    mPlayer = cf::CfGameManager::getPlayer(0);
    mFlag4 = 0;
    mFlag5 = 0;
}

// Disable the arts-select menu only when the tracked player changed, then
// (re)track the current player.
void CBattleChainMenuState::updateChainPlayer() {
    if (mPlayer != cf::CfGameManager::getPlayer(0)) {
        CMenuArtsSelect::setDisabled();
    }
    mPlayer = cf::CfGameManager::getPlayer(0);
    mFlag4 = 0;
    mFlag5 = 0;
}

// Whether an art is selected; *outFlag tells whether it is the chain command (kind 0, index 5).
bool CBattleChainMenuState::isChainReady(u8* outFlag) {
    CArtsSelectState* sel = CMenuArtsSelect::getSelectState();
    if (sel == NULL)
        return false;
    s8 sub = sel->mIndex;
    if (sub == -1)
        return false;
    s8 state = sel->mKind;
    if (state == 0 && sub == 5)
        *outFlag = 1;
    else
        *outFlag = 0;
    return true;
}

void CBattleChainMenuState::requestArtsRef() { mFlag4 = 1; }

// Whether the chain menu is busy (pending flag or arts-select not ready).
bool CBattleChainMenuState::isChainMenuBusy() {
    return mFlag4 != 0 || CMenuArtsSelect::isNotReady();
}

void CBattleChainMenuState::requestAnimReset() { mFlag5 = 1; }
