#include "kyoshin/action/CActParamAnim.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "monolib/math/Random.hpp"

// name-guess: no recovered name at 0x80662A20/24/28/30/38 or 0x805381C8 in config/*/symbols.txt; roles inferred
// from pickChainVoiceId and the voice-reset helpers.
// Chain-voice state owned by this TU (retail .sdata/.data objects): the -1
// sentinel, per-chain-type id tables and default table are written/read by
// the functions below.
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
int pickChainVoiceId(int mode, cf::CfObjectActor* p1, cf::CfObjectActor* p2) {
    switch (mode) {
    case 0:
        return ml::math::mtRand(2) + 0x7d1;
    case 1: {
        // Declared in this order so MWCC maps them to r4/r5/r6 like retail.
        int m1;
        int t2;
        bool cont;
        cont = ml::math::mtRand(2) != 0;
        int v1 = p1->mDataIndex;
        if (v1 == 8) m1 = 3;
        else if (v1 == 9) m1 = 8;
        else if (v1 == 0xa) m1 = 9;
        else if (v1 == 0xb) m1 = 0xa;
        else if (v1 == 0xc) m1 = 0xb;
        else if (v1 == 0xd) m1 = 0xc;
        else m1 = v1;
        int v2 = p2->mDataIndex;
        if (v2 == 8) t2 = 3;
        else if (v2 == 9) t2 = 8;
        else if (v2 == 0xa) t2 = 9;
        else if (v2 == 0xb) t2 = 0xa;
        else if (v2 == 0xc) t2 = 0xb;
        else if (v2 == 0xd) t2 = 0xc;
        else t2 = v2;
        // flag precedes result so MWCC pins flag->r31, result->r30.
        int flag;
        int result = -1;
        if (m1 == 8 || m1 == 0xa) cont = 1;
        switch (t2) {
        case 1: result = cont != 0 ? 0x7d3 : 0x1f5; break;
        case 2: result = cont != 0 ? 0x7d4 : 0x1f6; break;
        case 3: result = cont != 0 ? 0x7d5 : 0x1f7; break;
        case 4: result = cont != 0 ? 0x7d6 : 0x1f8; break;
        case 5: result = cont != 0 ? 0x7d7 : 0x1f9; break;
        case 6: result = cont != 0 ? 0x7d8 : 0x1fa; break;
        case 7: result = cont != 0 ? 0x7d9 : 0x1fb; break;
        case 8: result = 0x7de; break;
        case 0xa: result = 0x7da; break;
        default: break;
        }
        if (result == 0x7d8) {
            flag = 0;
            if (m1 == 2 && t2 == 6 &&
                cf::CfGameManager::getStoryProgress() < 0x91) {
                flag = 1;
            }
            if (flag != 0) result = 0xc25;
        }
        return result;
    }
    case 2: {
        int m;
        int v = p1->mDataIndex;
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
        int v = p1->mDataIndex;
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
