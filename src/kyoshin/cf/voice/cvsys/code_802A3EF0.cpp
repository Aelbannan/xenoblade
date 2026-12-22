// Battle-voice selection for the actors CCharVoiceMan polls. SelectBattleVoice's
// jump table follows CVS_THREAD's vtable in retail .data; MWCC emits a TU's
// vtables last, so this is not part of the CVS_THREAD TU. Named after its JP
// address.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"          // gmScene
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"

// Actor handles are cf::CActorParam: idle check = CActorParam_isBattleLocked
// (+0x2BC), target record = CActorParam_getMoveRecord (+0x2A4).

// C++-mangled imports (MWCC emits findObjectById__Fi /
// getCfObjectPc__FPQ22cf12CfObjectMove, matching the retail symbols).
namespace cf { class CfObjectMove; class CfObjectPc; }
cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);

extern cf::CCharVoiceMan* spCharVoiceMan;
extern "C" int PickVoiceTarget(cf::CfObjectActor* actor);
extern "C" int CheckEquipVoiceTarget(cf::CfObjectActor* actor);
extern "C" int SelectBattleVoice(cf::CfObjectActor* actor);

// ── Battle-voice selection (actor-level helpers) ─────────────────────────────

// Sub-state id of the actor's current voice target, or -1 without one.
static inline int voiceTargetSubState(cf::CfObjectActor* actor) {
    return actor->mTarget[0] != NULL ? actor->mTarget[0]->owner08->mField18 : -1;
}

// Mode-3 actors only talk while the file-event queue is short.
static inline bool isQueueVoiceMode(cf::CfObjectActor* actor) {
    return HpVoice_MapSubState(actor) == 3 && cf::CfGameManager::getQueuedFileEventCount() < 42;
}

static inline bool isRowOneMode(cf::CfObjectActor* actor) {
    if (HpVoice_MapSubState(actor) != 4) {
        return false;
    }
    return CtrlObjectParam_GetCharEntry(4)->getCurrentRowKey() == 1;
}

static inline cf::CfObjectMove* actorVoice(cf::CfObjectActor* actor) {
    cf::CfObjectMove* voice = actor;
    return voice;
}

cf::CVS_THREAD* FindThreadVoiceNode(cf::CfObjectActor* actor) {
    if (!(actor->unk64 & 2)) {
        return NULL;
    }
    if (actor->CActorParam_isBattleLocked()) {
        return NULL;
    }
    int voiceId = PickVoiceTarget(actor);
    if (voiceId == -1) {
        voiceId = CheckEquipVoiceTarget(actor);
    }
    if (voiceId == -1) {
        voiceId = SelectBattleVoice(actor);
    }
    if (voiceId <= 0) {
        return NULL;
    }
    if (!CCharVoiceMan_DispatchById(0xA0, 1)) {
        return NULL;
    }
    RequestVoicePlayback(actorVoice(actor), voiceId, 0xA0);
    return NULL;
}

int PickVoiceTarget(cf::CfObjectActor* actor) {
    cf::CfObjectPc* pc = getCfObjectPc((cf::CfObjectMove*)findObjectById(actor->CActorParam_getMoveRecord()->unk4));
    if (pc == NULL) {
        return -1;
    }
    if (!actor->CActorParam_getMoveRecord()->isArtsActive()) {
        return -1;
    }
    if (ml::math::mtRand(100) >= 25) {
        return -1;
    }
    int self = HpVoice_MapSubState(actor);
    int other = HpVoice_MapSubState((cf::CfObjectActor*)pc);
    if (self == 1 && other == 3) {
        return 0x8FD;
    }
    if (self == 1 && other == 2) {
        return 0x8FE;
    }
    if (self == 1 && other == 4) {
        return 0x8FF;
    }
    return -1;
}

int CheckEquipVoiceTarget(cf::CfObjectActor* actor) {
    int sub = voiceTargetSubState(actor);
    if (!(0x10 <= sub && sub <= 0x1F)) {
        return -1;
    }
    if (isQueueVoiceMode(actor)) {
        cf::CAttackParam* equip = actor->CActorParam_getMoveRecord()->unk50;
        if (equip == NULL) {
            return -1;
        }
        sub = equip->unk77 + 0x10;
    }
    if (HpVoice_MapSubState(actor) == 10) {
        cf::CAttackParam* equip = actor->CActorParam_getMoveRecord()->unk50;
        if (equip == NULL) {
            return -1;
        }
        sub = equip->unk77 + 0x10;
    }
    bool loud = true;
    if (actorVoice(actor) == cf::CfGameManager::getPlayer(0) && ml::math::mtRand(2) == 0) {
        loud = false;
    }
    if (HpVoice_MapSubState(actor) == 1) {
        if (sub == 0x11) {
            loud = true;
        }
        if (sub == 0x1C) {
            loud = true;
        }
        if (sub == 0x1D) {
            loud = true;
        }
    }
    if (loud) {
        int voiceId = sub + 0xDB1;
        if (isRowOneMode(actor)) {
            if (voiceId == 0xDC1) {
                voiceId = 0xDD5;
            } else if (voiceId == 0xDC2) {
                voiceId = 0xDD6;
            }
        }
        if (isQueueVoiceMode(actor)) {
            if (voiceId == 0xDC1) {
                voiceId = 0xDD5;
            } else if (voiceId == 0xDC2) {
                voiceId = 0xDD6;
            } else if (voiceId == 0xDC3) {
                voiceId = 0xDD7;
            } else if (voiceId == 0xDC4) {
                voiceId = 0xDD8;
            }
        }
        return voiceId;
    } else {
        int voiceId = sub + 0xD9D;
        if (isRowOneMode(actor)) {
            if (voiceId == 0xDAD) {
                voiceId = 0xDBC;
            } else if (voiceId == 0xDAE) {
                voiceId = 0xDB5;
            }
        }
        if (isQueueVoiceMode(actor)) {
            if (voiceId == 0xDAD) {
                voiceId = 0xDB5;
            } else if (voiceId == 0xDAE) {
                voiceId = 0xDAF;
            } else if (voiceId == 0xDAF) {
                voiceId = 0xDB0;
            } else if (voiceId == 0xDB0) {
                voiceId = 0xDB2;
            }
        }
        return voiceId;
    }
}

extern "C" int SelectBattleVoice(cf::CfObjectActor* actor) {
    bool loud = true;
    if (actorVoice(actor) == cf::CfGameManager::getPlayer(0) && ml::math::mtRand(2) == 0) {
        loud = false;
    }
    int mode = HpVoice_MapSubState(actor);
    int sub = voiceTargetSubState(actor);
    if (!(7 <= sub && sub <= 14)) {
        return -1;
    }
    if (!HpVoice_ValidIter(mode)) {
        return -1;
    }
    switch (mode) {
    case 1:
        if (sub == 7) {
            // One-shot latch on the voice manager: reading it clears it.
            cf::CCharVoiceMan* man = spCharVoiceMan;
            bool latched;
            if (man->mFieldFlag) {
                man->mFieldFlag = 0;
                latched = true;
            } else {
                latched = false;
            }
            if (latched) {
                return 0xBBB;
            }
            return loud ? 0xDBD : 0xDD2;
        } else if (sub == 8) {
            return loud ? 0xDD1 : 0xDB3;
        }
        break;
    case 2:
        if (sub == 7) {
            if (!actor->CBattleState_isStatusActive(0xED)) {
                return loud ? 0xDD1 : 0xDBD;
            }
            return loud ? 0xDD2 : 0xDBD;
        }
        break;
    case 3: {
        if (isQueueVoiceMode(actor)) {
            return loud ? 0xDD9 : 0xDAD;
        }
        cf::CAttackParam* equip = actor->CActorParam_getMoveRecord()->unk50;
        if (equip != NULL) {
            switch (equip->unk28) {
            case 0x77: return loud ? 0xDD1 : 0xDBF;
            case 0x78: return loud ? 0xDD2 : 0xDBD;
            case 0x79: return loud ? 0xDD3 : 0xDAD;
            case 0x7A: return loud ? 0xDD4 : 0xDBE;
            case 0x7B: return loud ? 0xDD1 : 0xDBF;
            case 0x7C: return loud ? 0xDD2 : 0xDBD;
            case 0x7D: return loud ? 0xDD3 : 0xDAD;
            case 0x7E: return loud ? 0xDD4 : 0xDBE;
            case 0x7F: return loud ? 0xDD3 : 0xDAD;
            }
        }
        break;
    }
    case 4:
        if (7 <= sub && sub <= 10) {
            return sub + 0xDCA;
        }
        break;
    case 5:
        if (sub >= 7 && sub <= 8) {
            return loud ? 0xDD1 : 0xDBD;
        }
        break;
    case 6:
        if (sub == 7) {
            return 0xDD1;
        }
        break;
    case 7:
        if (8 <= sub && sub <= 13) {
            return loud ? sub + 0xDCC : 0xDBE;
        }
        break;
    }
    return -1;
}

cf::CVS_THREAD* PlayRandomVoice(cf::CfObjectActor* actor) {
    if (!(actor->unk64 & 2)) {
        return NULL;
    }
    if (actor->CActorParam_isBattleLocked()) {
        return NULL;
    }
    if (actor->mTarget[0] == NULL) {
        return NULL;
    }
    int sub = actor->mTarget[0]->owner08->mField18;
    if (!(1 <= sub && sub <= 6)) {
        return NULL;
    }
    if (!CCharVoiceMan_DispatchById(0x122, 1)) {
        return NULL;
    }
    RequestVoicePlayback(actorVoice(actor), ml::math::mtRand(3) + 0xD49, 0x122);
    return NULL;
}
