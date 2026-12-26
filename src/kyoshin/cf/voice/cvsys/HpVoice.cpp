// Helpers of all voice threads: who of the party can speak, and which lines the story allows. A file of its own
// (name-guess): CVS_THREAD_HP calls even its small functions.

#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "monolib/math/Random.hpp"

// The number of a character in the voice lines: the second form of Fiora counts as Fiora, and the ids after it move
// down by one. The party members have 1 to 7.
int getVoiceMemberId(cf::CfObjectActor* handle) {
    int id = handle->mDataIndex;
    if (id == cf::CHARA_FIORA_MECHON) {
        return cf::CHARA_FIORA;
    }
    if (id == 9) {
        return 8;
    }
    if (id == 0xA) {
        return 9;
    }
    if (id == 0xB) {
        return 0xA;
    }
    if (id == 0xC) {
        return 0xB;
    }
    if (id == 0xD) {
        return 0xC;
    }
    return id;
}

// Whether it is one of the seven party members.
bool isVoiceMemberId(int memberId) {
    bool result = false;
    if (1 <= memberId && memberId <= 7) {
        result = true;
    }
    return result;
}

// Collects the members who are alive, except `exclude`, and returns their number.
// `capacity` is not used.
int collectLivingMembers(cf::CfObjectActor** out, int capacity, cf::CfObjectActor* exclude) {
    reslist<cf::CfObject*>* list = getPcObjList();
    int count = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (!actor->isDead() && actor != exclude) {
            out[count++] = actor;
        }
    }
    return count;
}

// name-guess: the number of members who are alive, except `exclude`.
static inline int countLiving(cf::CfObjectActor* exclude) {
    reslist<cf::CfObject*>* list = getPcObjList();
    int count = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (!actor->isDead() && actor != exclude) {
            count++;
        }
    }
    return count;
}

int countLivingMembers(cf::CfObjectActor* exclude) {
    return countLiving(exclude);
}

// A random member who is alive, other than `exclude`; null when there is none.
cf::CfObjectActor* pickLivingMember(cf::CfObjectActor* exclude) {
    cf::CfObjectActor* out[3];
    int count = collectLivingMembers(out, 3, exclude);
    if (count != 0) {
        return out[ml::math::mtRand(count)];
    }
    return nullptr;
}

// A party member by voice member id, or null when he is dead or not there.
cf::CfObjectActor* findLivingMember(int memberId) {
    cf::CfObjectActor* members[3];
    int count = collectLivingMembers(members, 3, nullptr);
    for (int i = 0; i < count; i++) {
        if (getVoiceMemberId(members[i]) == memberId) {
            return members[i];
        }
    }
    return nullptr;
}

// Reyn and Riki, before point 0x91 of the story.
bool isEarlyReynAndRiki(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == nullptr) {
        return false;
    }
    if (b == nullptr) {
        return false;
    }
    int memberA = getVoiceMemberId(a);
    int memberB = getVoiceMemberId(b);
    return memberA == cf::CHARA_REYN && memberB == cf::CHARA_RIKI && cf::CfGameManager::getStoryProgress() < 0x91u;
}

// Shulk and Fiora, before point 0x24 of the story.
bool isEarlyShulkAndFiora(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == nullptr) {
        return false;
    }
    if (b == nullptr) {
        return false;
    }
    int memberA = getVoiceMemberId(a);
    int memberB = getVoiceMemberId(b);
    return memberA == cf::CHARA_SHULK && memberB == cf::CHARA_FIORA && cf::CfGameManager::getStoryProgress() < 0x24u;
}

// Fiora, before point 0x24 of the story.
int isEarlyFiora(cf::CfObjectActor* handle) {
    if (handle == nullptr) {
        return 0;
    }
    int member = getVoiceMemberId(handle);
    return member == cf::CHARA_FIORA && cf::CfGameManager::getStoryProgress() < 0x24u;
}

// Melia and Shulk, before point 0x85 of the story.
int isEarlyMeliaAndShulk(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == nullptr) {
        return 0;
    }
    if (b == nullptr) {
        return 0;
    }
    int memberA = getVoiceMemberId(a);
    int memberB = getVoiceMemberId(b);
    return memberA == cf::CHARA_MELIA && memberB == cf::CHARA_SHULK && cf::CfGameManager::getStoryProgress() < 0x85u;
}

// Shulk, Fiora or Melia, when nobody else is alive.
int isAloneShulkFioraOrMelia(cf::CfObjectActor* handle) {
    if (handle == nullptr) {
        return 0;
    }
    int member = getVoiceMemberId(handle);
    return (member == cf::CHARA_SHULK || member == cf::CHARA_FIORA || member == cf::CHARA_MELIA) && countLivingMembers(nullptr) <= 1;
}

// Whether the story is before point 0x94.
bool isBeforeStory94() {
    return cf::CfGameManager::getStoryProgress() < 0x94;
}
