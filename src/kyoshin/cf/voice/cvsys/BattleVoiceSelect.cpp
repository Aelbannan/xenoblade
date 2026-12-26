// Chooses the lines of the party members for arts and attacks.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"          // gmScene
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"

namespace cf { class CfObjectMove; class CfObjectPc; }

int selectTargetedArtsVoice(cf::CfObjectActor* actor);
int selectArtsVoice(cf::CfObjectActor* actor);
int selectTalentArtsVoice(cf::CfObjectActor* actor);

// The number of the action the actor performs, or -1.
static inline int getActionNo(cf::CfObjectActor* actor) {
    return actor->mTarget[0] != nullptr ? actor->mTarget[0]->mInput->mActionNo : -1;
}

// Fiora in the first part of the story, whose arts are others than later.
static inline bool isEarlyFioraMember(cf::CfObjectActor* actor) {
    return getVoiceMemberId(actor) == cf::CHARA_FIORA && cf::CfGameManager::getStoryProgress() < 42;
}

static inline bool isDunbanWithWeaponType1(cf::CfObjectActor* actor) {
    if (getVoiceMemberId(actor) != cf::CHARA_DUNBAN) {
        return false;
    }
    return cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_DUNBAN)->getWeaponType() == 1;
}

static inline cf::CfObjectMove* asSpeaker(cf::CfObjectActor* actor) {
    return actor;
}

// A party member uses an art. Always returns nullptr.
cf::CVS_THREAD* playArtsVoice(cf::CfObjectActor* actor) {
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC)) {
        return nullptr;
    }
    if (actor->isDead()) {
        return nullptr;
    }
    int voiceId = selectTargetedArtsVoice(actor);
    if (voiceId == -1) {
        voiceId = selectArtsVoice(actor);
    }
    if (voiceId == -1) {
        voiceId = selectTalentArtsVoice(actor);
    }
    if (voiceId <= 0) {
        return nullptr;
    }
    if (!cf::CCharVoiceMan::claimChannel(0xA0, 1)) {
        return nullptr;
    }
    RequestVoicePlayback(asSpeaker(actor), voiceId, 0xA0);
    return nullptr;
}

// Shulk sometimes calls the member that his art is for.
int selectTargetedArtsVoice(cf::CfObjectActor* actor) {
    cf::CfObjectPc* pc = getCfObjectPc(findObjectById(actor->getSelectedMove()->mTargetId));
    if (pc == nullptr) {
        return -1;
    }
    if (!actor->getSelectedMove()->isSupportArts()) {
        return -1;
    }
    if (ml::math::mtRand(100) >= 25) {
        return -1;
    }
    int speaker = getVoiceMemberId(actor);
    int other = getVoiceMemberId(pc);
    if (speaker == cf::CHARA_SHULK && other == cf::CHARA_FIORA) {
        return 0x8FD;
    }
    if (speaker == cf::CHARA_SHULK && other == cf::CHARA_REYN) {
        return 0x8FE;
    }
    if (speaker == cf::CHARA_SHULK && other == cf::CHARA_DUNBAN) {
        return 0x8FF;
    }
    return -1;
}

// The line of an art (action 0x10 to 0x1F). The player character uses the second set of lines every other time.
int selectArtsVoice(cf::CfObjectActor* actor) {
    int actionNo = getActionNo(actor);
    if (!(0x10 <= actionNo && actionNo <= 0x1F)) {
        return -1;
    }
    if (isEarlyFioraMember(actor)) {
        cf::CAttackParam* art = actor->getSelectedMove()->mArts;
        if (art == nullptr) {
            return -1;
        }
        actionNo = art->mIdx + 0x10;
    }
    if (getVoiceMemberId(actor) == 10) {
        cf::CAttackParam* art = actor->getSelectedMove()->mArts;
        if (art == nullptr) {
            return -1;
        }
        actionNo = art->mIdx + 0x10;
    }
    bool firstSet = true;
    if (asSpeaker(actor) == cf::CfGameManager::getPlayer(0) && ml::math::mtRand(2) == 0) {
        firstSet = false;
    }
    if (getVoiceMemberId(actor) == cf::CHARA_SHULK) {
        if (actionNo == 0x11) {
            firstSet = true;
        }
        if (actionNo == 0x1C) {
            firstSet = true;
        }
        if (actionNo == 0x1D) {
            firstSet = true;
        }
    }
    if (firstSet) {
        int voiceId = actionNo + 0xDB1;
        if (isDunbanWithWeaponType1(actor)) {
            if (voiceId == 0xDC1) {
                voiceId = 0xDD5;
            } else if (voiceId == 0xDC2) {
                voiceId = 0xDD6;
            }
        }
        if (isEarlyFioraMember(actor)) {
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
        int voiceId = actionNo + 0xD9D;
        if (isDunbanWithWeaponType1(actor)) {
            if (voiceId == 0xDAD) {
                voiceId = 0xDBC;
            } else if (voiceId == 0xDAE) {
                voiceId = 0xDB5;
            }
        }
        if (isEarlyFioraMember(actor)) {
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

// The line of a talent art (action 7 to 14).
int selectTalentArtsVoice(cf::CfObjectActor* actor) {
    bool firstSet = true;
    if (asSpeaker(actor) == cf::CfGameManager::getPlayer(0) && ml::math::mtRand(2) == 0) {
        firstSet = false;
    }
    int memberId = getVoiceMemberId(actor);
    int actionNo = getActionNo(actor);
    if (!(7 <= actionNo && actionNo <= 14)) {
        return -1;
    }
    if (!isVoiceMemberId(memberId)) {
        return -1;
    }
    switch (memberId) {
    case cf::CHARA_SHULK:
        if (actionNo == 7) {
            // The special line of the story comes once.
            bool isStoryLine;
            if (spCharVoiceMan->mStoryLinePending) {
                spCharVoiceMan->mStoryLinePending = 0;
                isStoryLine = true;
            } else {
                isStoryLine = false;
            }
            if (isStoryLine) {
                return 0xBBB;
            }
            return firstSet ? 0xDBD : 0xDD2;
        } else if (actionNo == 8) {
            return firstSet ? 0xDD1 : 0xDB3;
        }
        break;
    case cf::CHARA_REYN:
        if (actionNo == 7) {
            if (!actor->isStatusActive(cf::BATTLE_STATUS_HATE_AROUND)) {
                return firstSet ? 0xDD1 : 0xDBD;
            }
            return firstSet ? 0xDD2 : 0xDBD;
        }
        break;
    case cf::CHARA_FIORA: {
        if (isEarlyFioraMember(actor)) {
            return firstSet ? 0xDD9 : 0xDAD;
        }
        cf::CAttackParam* art = actor->getSelectedMove()->mArts;
        if (art != nullptr) {
            switch (art->mArtsId) {
            case 0x77: return firstSet ? 0xDD1 : 0xDBF;
            case 0x78: return firstSet ? 0xDD2 : 0xDBD;
            case 0x79: return firstSet ? 0xDD3 : 0xDAD;
            case 0x7A: return firstSet ? 0xDD4 : 0xDBE;
            case 0x7B: return firstSet ? 0xDD1 : 0xDBF;
            case 0x7C: return firstSet ? 0xDD2 : 0xDBD;
            case 0x7D: return firstSet ? 0xDD3 : 0xDAD;
            case 0x7E: return firstSet ? 0xDD4 : 0xDBE;
            case 0x7F: return firstSet ? 0xDD3 : 0xDAD;
            }
        }
        break;
    }
    case cf::CHARA_DUNBAN:
        if (7 <= actionNo && actionNo <= 10) {
            return actionNo + 0xDCA;
        }
        break;
    case cf::CHARA_SHARLA:
        if (actionNo >= 7 && actionNo <= 8) {
            return firstSet ? 0xDD1 : 0xDBD;
        }
        break;
    case cf::CHARA_RIKI:
        if (actionNo == 7) {
            return 0xDD1;
        }
        break;
    case cf::CHARA_MELIA:
        if (8 <= actionNo && actionNo <= 13) {
            return firstSet ? actionNo + 0xDCC : 0xDBE;
        }
        break;
    }
    return -1;
}

// A party member attacks without an art (action 1 to 6). Always returns nullptr.
cf::CVS_THREAD* playAttackVoice(cf::CfObjectActor* actor) {
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC)) {
        return nullptr;
    }
    if (actor->isDead()) {
        return nullptr;
    }
    if (actor->mTarget[0] == nullptr) {
        return nullptr;
    }
    int actionNo = actor->mTarget[0]->mInput->mActionNo;
    if (!(1 <= actionNo && actionNo <= 6)) {
        return nullptr;
    }
    if (!cf::CCharVoiceMan::claimChannel(0x122, 1)) {
        return nullptr;
    }
    RequestVoicePlayback(asSpeaker(actor), ml::math::mtRand(3) + 0xD49, 0x122);
    return nullptr;
}
