#include "kyoshin/action/CActParamAnim.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/chain/CChainVoice.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "monolib/math/Random.hpp"

// name-guess: state of the voices of the chain, -1 for none, and the lines by kind of chain. The names come from their
// use in pickChainVoiceId and the functions that reset them.
u32 sChainVoiceId = -1;
int sChainVoiceIdMode2Type8[1] = { 0x7DB };
int sChainVoiceIdMode2TypeA[2] = { 0x7DB, 0x7DC };
int sChainVoiceIdMode3Types[2] = { 0x7DD, 0 };
int sChainVoiceIdMode3Default[2] = { 0x7DD, 0x7E0 };
int sChainVoiceIdMode2Default[3] = { 0x7DB, 0x7DC, 0x7DF };

void resetChainVoice() {
    cf::CCharVoiceMan::flushAll();
    sChainVoiceId = -1;
}
// name-guess
static inline void releaseChainVoice() {
    if (sChainVoiceId != -1) {
        cf::CCharVoiceMan::endVoice(sChainVoiceId);
        sChainVoiceId = -1;
    }
}

// Lets the voice go once it has ended.
void updateChainVoice() {
    if (sChainVoiceId != -1) {
        if (!cf::CCharVoiceMan::isVoiceActive(sChainVoiceId)) {
            releaseChainVoice();
        }
    }
}
// Lets the last voice go and picks the next one for the speaker.
void playChainVoice(int mode, cf::CfObjectActor* speaker, cf::CfObjectActor* other) {
    int ret = pickChainVoiceId(mode, speaker, other);
    releaseChainVoice();
    u32 id = cf::CCharVoiceMan::startChainVoice();
    sChainVoiceId = id;
    if (id != -1) {
        cf::CCharVoiceMan::playVoice(id, static_cast<cf::CfObjectMove*>(speaker), ret);
    }
}
// Fiora in her second form speaks as Fiora, the ones behind her move up by one. name-guess
static inline int getVoiceChara(int chara) {
    int voice;
    if (chara == cf::CHARA_FIORA_MECHON) voice = cf::CHARA_FIORA;
    else if (chara == 9) voice = 8;
    else if (chara == 0xa) voice = 9;
    else if (chara == 0xb) voice = 0xa;
    else if (chara == 0xc) voice = 0xb;
    else if (chara == 0xd) voice = 0xc;
    else voice = chara;
    return voice;
}

// Voice id by mode. The call from one character to the next has a line for each of the called ones; Reyn calls Riki by
// another one early in the story. The voice numbers 8 and 0xA (getVoiceChara) are the characters 9 and 0xB.
int pickChainVoiceId(int mode, cf::CfObjectActor* from, cf::CfObjectActor* to) {
    switch (mode) {
    case CHAIN_VOICE_START:
        return ml::math::mtRand(2) + 0x7d1;
    case CHAIN_VOICE_CALL_NEXT: {
        int fromVoice;
        int toVoice;
        bool cont = ml::math::mtRand(2) != 0;
        int fromChara = from->mDataIndex;
        fromVoice = getVoiceChara(fromChara);
        int toChara = to->mDataIndex;
        toVoice = getVoiceChara(toChara);
        // `flag` is declared here: at its first use it changes the code.
        int flag;
        int result = -1;
        if (fromVoice == 8 || fromVoice == 0xa) cont = 1;
        switch (toVoice) {
        case cf::CHARA_SHULK: result = cont != 0 ? 0x7d3 : 0x1f5; break;
        case cf::CHARA_REYN: result = cont != 0 ? 0x7d4 : 0x1f6; break;
        case cf::CHARA_FIORA: result = cont != 0 ? 0x7d5 : 0x1f7; break;
        case cf::CHARA_DUNBAN: result = cont != 0 ? 0x7d6 : 0x1f8; break;
        case cf::CHARA_SHARLA: result = cont != 0 ? 0x7d7 : 0x1f9; break;
        case cf::CHARA_RIKI: result = cont != 0 ? 0x7d8 : 0x1fa; break;
        case cf::CHARA_MELIA: result = cont != 0 ? 0x7d9 : 0x1fb; break;
        case 8: result = 0x7de; break;
        case 0xa: result = 0x7da; break;
        default: break;
        }
        if (result == 0x7d8) {
            flag = 0;
            if (fromVoice == cf::CHARA_REYN && toVoice == cf::CHARA_RIKI &&
                cf::CfGameManager::getStoryProgress() < 0x91) {
                flag = 1;
            }
            if (flag != 0) result = 0xc25;
        }
        return result;
    }
    case CHAIN_VOICE_TURN: {
        int m;
        int v = from->mDataIndex;
        m = getVoiceChara(v);
        if (m == 8) return sChainVoiceIdMode2Type8[ml::math::mtRand(1)];
        if (m == 0xa) return sChainVoiceIdMode2TypeA[ml::math::mtRand(2)];
        return sChainVoiceIdMode2Default[ml::math::mtRand(3)];
    }
    case CHAIN_VOICE_CALL_ON: {
        int m;
        int v = from->mDataIndex;
        m = getVoiceChara(v);
        if (m == 8 || m == 0xa) return sChainVoiceIdMode3Types[ml::math::mtRand(1)];
        return sChainVoiceIdMode3Default[ml::math::mtRand(2)];
    }
    case CHAIN_VOICE_END:
        return ml::math::mtRand(2) + 0x835;
    case CHAIN_VOICE_END_OTHERS:
        return ml::math::mtRand(2) + 0x837;
    default:
        return -1;
    }
}
// Lets the voice go.
void discardChainVoice() {
    releaseChainVoice();
}

// Whether a voice is still running.
int isChainVoiceActive() {
    if (sChainVoiceId == -1) return 0;
    return cf::CCharVoiceMan::isVoiceActive(sChainVoiceId);
}
