#include "kyoshin/action/CActParamAnim.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "monolib/math/Random.hpp"

// name-guess: state of the voices of the chain, -1 for none, and the lines by kind of chain. The names come from their
// use in pickChainVoiceId and the functions that reset them.
s32 sChainVoiceId = -1;
int sChainVoiceIdMode2Type8[1] = { 0x7DB };
int sChainVoiceIdMode2TypeA[2] = { 0x7DB, 0x7DC };
int sChainVoiceIdMode3Types[2] = { 0x7DD, 0 };
int sChainVoiceIdMode3Default[2] = { 0x7DD, 0x7E0 };
int sChainVoiceIdMode2Default[3] = { 0x7DB, 0x7DC, 0x7DF };

void resetChainVoice() {
    cf::CCharVoiceMan::flushAll();
    sChainVoiceId = -1;
}
// Lets the voice go once it has ended.
void retireChainVoice() {
    if ((u32)sChainVoiceId + 0x10000 != 0xffff) {
        if (cf::CCharVoiceMan::isNodeActive((u32)sChainVoiceId) == 0) {
            if ((u32)sChainVoiceId + 0x10000 != 0xffff) {
                cf::CCharVoiceMan::playNodeById((u32)sChainVoiceId);
                sChainVoiceId = -1;
            }
        }
    }
}
// Lets the last voice go and picks the next one for the speaker.
void reloadChainVoice(int mode, cf::CfObjectActor* speaker, cf::CfObjectActor* other) {
    int ret = pickChainVoiceId(mode, speaker, other);
    if ((u32)sChainVoiceId + 0x10000 != 0xffff) {
        cf::CCharVoiceMan::playNodeById((u32)sChainVoiceId);
        sChainVoiceId = -1;
    }
    int id = cf::CCharVoiceMan::allocChainVoiceId();
    sChainVoiceId = id;
    if ((u32)id + 0x10000 != 0xffff) {
        cf::CCharVoiceMan::forwardNodeCall(id, static_cast<cf::CfObjectMove*>(speaker), ret);
    }
}
// Voice id by mode. Mode 1 is the call from one character to the next: some pairs have lines of their own.
int pickChainVoiceId(int mode, cf::CfObjectActor* from, cf::CfObjectActor* to) {
    switch (mode) {
    case 0:
        return ml::math::mtRand(2) + 0x7d1;
    case 1: {
        int fromVoice;
        int toVoice;
        bool cont = ml::math::mtRand(2) != 0;
        int fromChara = from->mDataIndex;
        if (fromChara == 8) fromVoice = 3;
        else if (fromChara == 9) fromVoice = 8;
        else if (fromChara == 0xa) fromVoice = 9;
        else if (fromChara == 0xb) fromVoice = 0xa;
        else if (fromChara == 0xc) fromVoice = 0xb;
        else if (fromChara == 0xd) fromVoice = 0xc;
        else fromVoice = fromChara;
        int toChara = to->mDataIndex;
        if (toChara == 8) toVoice = 3;
        else if (toChara == 9) toVoice = 8;
        else if (toChara == 0xa) toVoice = 9;
        else if (toChara == 0xb) toVoice = 0xa;
        else if (toChara == 0xc) toVoice = 0xb;
        else if (toChara == 0xd) toVoice = 0xc;
        else toVoice = toChara;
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
            if (fromVoice == 2 && toVoice == 6 &&
                cf::CfGameManager::getStoryProgress() < 0x91) {
                flag = 1;
            }
            if (flag != 0) result = 0xc25;
        }
        return result;
    }
    case 2: {
        int m;
        int v = from->mDataIndex;
        if (v == 8) m = 3;
        else if (v == 9) m = 8;
        else if (v == 0xa) m = 9;
        else if (v == 0xb) m = 0xa;
        else if (v == 0xc) m = 0xb;
        else if (v == 0xd) m = 0xc;
        else m = v;
        if (m == 8) return sChainVoiceIdMode2Type8[ml::math::mtRand(1)];
        if (m == 0xa) return sChainVoiceIdMode2TypeA[ml::math::mtRand(2)];
        return sChainVoiceIdMode2Default[ml::math::mtRand(3)];
    }
    case 3: {
        int m;
        int v = from->mDataIndex;
        if (v == 8) m = 3;
        else if (v == 9) m = 8;
        else if (v == 0xa) m = 9;
        else if (v == 0xb) m = 0xa;
        else if (v == 0xc) m = 0xb;
        else if (v == 0xd) m = 0xc;
        else m = v;
        if (m == 8 || m == 0xa) return sChainVoiceIdMode3Types[ml::math::mtRand(1)];
        return sChainVoiceIdMode3Default[ml::math::mtRand(2)];
    }
    case 4:
        return ml::math::mtRand(2) + 0x835;
    case 5:
        return ml::math::mtRand(2) + 0x837;
    default:
        return -1;
    }
}
// Lets the voice go.
void discardChainVoice() {
    if ((u32)sChainVoiceId + 0x10000 != 0xffff) {
        cf::CCharVoiceMan::playNodeById((u32)sChainVoiceId);
        sChainVoiceId = -1;
    }
}

// Whether a voice is still running.
int queryChainVoice() {
    if ((u32)sChainVoiceId + 0x10000 == 0xffff) return 0;
    return cf::CCharVoiceMan::isNodeActive((u32)sChainVoiceId);
}
