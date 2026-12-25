// Helpers of all voice threads: who of the party can speak, and which lines the story allows.
// A file of its own (name-guess): retail inlines HpVoice_CollectIdle into HpVoice_PickIdleVoice
// but calls the result from CVS_THREAD_HP::playChange, although it is small enough to be inlined.

#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "monolib/math/Random.hpp"

// The party member (1..7) that a character id stands for: 8 is another form of
// member 3; the ids after it move down by one.
int HpVoice_MapSubState(cf::CfObjectActor* handle) {
    int id = handle->mDataIndex;
    if (id == 8) {
        return 3;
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

// Validates the voice iterator: nonzero only for the state range [1, 7].
int HpVoice_ValidIter(int iter) {
    int result = 0;
    if (1 <= iter && iter <= 7) {
        result = 1;
    }
    return result;
}

// Collects the members that can speak, except `exclude`, and returns their number.
// `capacity` is not used.
int HpVoice_CollectIdle(cf::CfObjectActor** out, int capacity, cf::CfObjectActor* exclude) {
    reslist<cf::CfObject*>* list = getPcObjList();
    int count = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (actor->isDead() == 0 && actor != exclude) {
            out[count++] = actor;
        }
    }
    return count;
}

// The number of members that can speak, except `exclude`. name-guess: retail numbers the
// loop's values as those of an inlined call, so HpVoice_CountActiveVoices only forwards.
static inline int countIdle(cf::CfObjectActor* exclude) {
    reslist<cf::CfObject*>* list = getPcObjList();
    int count = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (actor->isDead() == 0 && actor != exclude) {
            count++;
        }
    }
    return count;
}

int HpVoice_CountActiveVoices(cf::CfObjectActor* exclude) {
    return countIdle(exclude);
}

// A random member that can speak, other than `exclude`; NULL when there is none.
cf::CfObjectActor* HpVoice_PickIdleVoice(cf::CfObjectActor* exclude) {
    cf::CfObjectActor* out[3];  // one slot per active party member
    int count = HpVoice_CollectIdle(out, 3, exclude);
    if (count != 0) {
        return out[ml::math::mtRand(count)];
    }
    return NULL;
}

// Party member `match` if it can speak, else NULL.
cf::CfObjectActor* HpVoice_FindBySubState(int match) {
    cf::CfObjectActor* members[3];
    int count = HpVoice_CollectIdle(members, 3, NULL);
    for (int i = 0; i < count; i++) {
        if (HpVoice_MapSubState(members[i]) == match) {
            return members[i];
        }
    }
    return NULL;
}

// Whether the actors are members 2 and 6, before point 0x91 of the story.
int HpVoice_CheckPair26(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == NULL) {
        return 0;
    }
    if (b == NULL) {
        return 0;
    }
    int memberA = HpVoice_MapSubState(a);
    int memberB = HpVoice_MapSubState(b);
    return memberA == 2 && memberB == 6 && cf::CfGameManager::getStoryProgress() < 0x91u;
}

// Whether the actors are members 1 and 3, before point 0x24 of the story.
int HpVoice_CheckPair13(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == NULL) {
        return 0;
    }
    if (b == NULL) {
        return 0;
    }
    int memberA = HpVoice_MapSubState(a);
    int memberB = HpVoice_MapSubState(b);
    return memberA == 1 && memberB == 3 && cf::CfGameManager::getStoryProgress() < 0x24u;
}

// Whether the actor is member 3, before point 0x24 of the story.
int HpVoice_CheckHpBase(cf::CfObjectActor* handle) {
    if (handle == NULL) {
        return 0;
    }
    int member = HpVoice_MapSubState(handle);
    return member == 3 && cf::CfGameManager::getStoryProgress() < 0x24u;
}

// Whether the actors are members 7 and 1, before point 0x85 of the story.
int HpVoice_CheckPairGate(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    if (a == NULL) {
        return 0;
    }
    if (b == NULL) {
        return 0;
    }
    int memberA = HpVoice_MapSubState(a);
    int memberB = HpVoice_MapSubState(b);
    return memberA == 7 && memberB == 1 && cf::CfGameManager::getStoryProgress() < 0x85u;
}

// Whether the actor is member 1, 3 or 7 and at most one member can speak.
int HpVoice_CheckIdleGate(cf::CfObjectActor* handle) {
    if (handle == NULL) {
        return 0;
    }
    int member = HpVoice_MapSubState(handle);
    return (member == 1 || member == 3 || member == 7) && HpVoice_CountActiveVoices(NULL) <= 1;
}

// Whether the story is before point 0x94.
int HpVoice_SeqBelow94() {
    return cf::CfGameManager::getStoryProgress() < 0x94;
}
