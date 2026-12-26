#pragma once

namespace cf { class CfObjectActor; }

// The spoken lines of a chain attack.

// name-guess: which line, by the state of the chain (CChain::tick) that asks for it.
enum ChainVoiceMode {
    CHAIN_VOICE_START = 0,     // the starter, when the chain begins
    CHAIN_VOICE_CALL_NEXT = 1, // calls the next member, in the first round
    CHAIN_VOICE_TURN = 2,      // the member whose turn begins
    CHAIN_VOICE_CALL_ON = 3,   // instead of CHAIN_VOICE_CALL_NEXT in the later rounds
    CHAIN_VOICE_END = 4,       // the last member, when the chain has ended
    CHAIN_VOICE_END_OTHERS = 5 // the others after that
};

int pickChainVoiceId(int mode, cf::CfObjectActor* from, cf::CfObjectActor* to);
void playChainVoice(int mode, cf::CfObjectActor* speaker, cf::CfObjectActor* other);
int isChainVoiceActive();
void updateChainVoice();
void resetChainVoice();
void discardChainVoice();
