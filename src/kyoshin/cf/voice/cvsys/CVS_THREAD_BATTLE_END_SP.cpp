// CVS_THREAD_BATTLE_END_SP: voice thread for special battle-end sequences.
// Matches the sibling CVS_THREAD_DOWN / CVS_THREAD_HAGE / VISION_BREAK
// patterns: voice removal via biased CCharVoice compare, state-triple reset
// via load-with-update, is-active check via vtable[0x2BC/4], and random
// voice command-string selection.

#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_END_SP.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "monolib/math/Random.hpp"
#include <stdlib.h>

#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/ObjListAccess.hpp"

// The special conversations. The first entry of every set lists the members that must
// be there (count, then sub states), the others are conversations to choose from:
// pairs of a speaker and a line number, ended by 0. create() does not use
// BattleEndSpVoiceShutdownCmd before the story has reached a certain point.
static const char sSet00_Ids[] = { 2, 1, 2 };
static const char sSet00_Cmd1[] = { 1, 1, 2, 1, 0 };
static const char sSet00_Cmd2[] = { 1, 2, 2, 2, 1, 3, 0 };
static const char sSet00_Cmd3[] = { 1, 4, 2, 3, 1, 5, 2, 4, 0 };
static const char sSet01_Ids[] = { 2, 1, 3 };
static const char sSet01_Cmd1[] = { 1, 6, 3, 1, 0 };
static const char sSet02_Ids[] = { 3, 1, 2, 3 };
static const char sSet02_Cmd1[] = { 2, 5, 1, 7, 3, 2, 0 };
static const char sSet03_Ids[] = { 3, 1, 2, 4 };
static const char sSet03_Cmd1[] = { 2, 6, 1, 8, 4, 1, 1, 9, 2, -7, 0 };
static const char sSet04_Ids[] = { 3, 1, 2, 5 };
static const char sSet04_Cmd1[] = { 2, 8, 5, 1, 2, 9, 1, 10, 0 };
static const char sSet05_Ids[] = { 3, 1, 2, 6 };
static const char sSet05_Cmd1[] = { 6, 1, 2, 10, 6, 2, 2, 11, 1, 11, 0 };
static const char sSet06_Ids[] = { 3, 1, 2, 7 };
static const char sSet06_Cmd1[] = { 1, 12, 7, 1, 7, 2, 2, 12, 1, 13, 0 };
static const char sSet07_Ids[] = { 3, 1, 3, 4 };
static const char sSet07_Cmd1[] = { 4, 2, 3, 3, 1, 14, 3, 4, 1, 15, 3, 5, 0 };
static const char sSet08_Ids[] = { 3, 1, 3, 5 };
static const char sSet08_Cmd1[] = { 1, 16, 3, -6, 5, 2, 1, 17, 3, -7, 5, 3, 0 };
static const char sSet09_Ids[] = { 3, 1, 3, 6 };
static const char sSet09_Cmd1[] = { 6, 3, 3, 8, 6, 4, 1, 18, 6, 5, 1, 10, 3, -9, 0 };
static const char sSet10_Ids[] = { 3, 1, 3, 7 };
static const char sSet10_Cmd1[] = { 1, 19, 3, 10, 7, 3, 1, 20, 3, 9, 7, 4, 0 };
static const char sSet11_Ids[] = { 3, 1, 4, 5 };
static const char sSet11_Cmd1[] = { 1, 21, 4, 3, 1, 22, 5, 4, 0 };
static const char sSet12_Ids[] = { 3, 1, 4, 6 };
static const char sSet12_Cmd1[] = { 4, 4, 6, 6, 1, 23, 0 };
static const char sSet13_Ids[] = { 3, 1, 4, 7 };
static const char sSet13_Cmd1[] = { 1, 24, 4, 3, 1, 22, 7, 5, 0 };
static const char sSet14_Ids[] = { 3, 1, 5, 6 };
static const char sSet14_Cmd1[] = { 6, 7, 5, 5, 6, 8, 1, 25, 0 };
static const char sSet15_Ids[] = { 3, 1, 5, 7 };
static const char sSet15_Cmd1[] = { 7, 6, 1, 26, 5, 6, 0 };
static const char sSet16_Ids[] = { 3, 1, 6, 7 };
static const char sSet16_Cmd1[] = { 6, 9, 7, 7, 1, 27, 0 };
static const char sSet17_Ids[] = { 2, 3, 5 };
static const char sSet17_Cmd1[] = { 2, 13, 5, 7, 0 };
static const char sSet18_Ids[] = { 3, 2, 3, 4 };
static const char sSet18_Cmd1[] = { 4, 5, 3, 11, 2, 14, 4, 6, 2, 15, 3, 12, 0 };
static const char sSet19_Ids[] = { 3, 2, 3, 5 };
static const char sSet19_Cmd1[] = { 2, 16, 5, 8, 3, 13, 0 };
static const char sSet20_Ids[] = { 3, 2, 3, 6 };
static const char sSet20_Cmd1[] = { 6, 10, 3, 14, 2, 17, 6, 11, 2, 18, 3, 15, 0 };
static const char sSet21_Ids[] = { 3, 2, 3, 7 };
static const char sSet21_Cmd1[] = { 2, 19, 3, 16, 7, 8, 2, 20, 0 };
static const char sSet22_Ids[] = { 3, 2, 4, 5 };
static const char sSet22_Cmd1[] = { 2, 21, 4, 7, 5, 9, 2, 22, 0 };
static const char sSet23_Ids[] = { 3, 2, 4, 6 };
static const char sSet23_Cmd1[] = { 2, 23, 6, 12, 4, 8, 0 };
static const char sSet24_Ids[] = { 3, 2, 4, 7 };
static const char sSet24_Cmd1[] = { 2, 24, 7, 9, 4, 9, 0 };
static const char sSet25_Ids[] = { 3, 2, 5, 6 };
static const char sSet25_Cmd1[] = { 2, 25, 5, 10, 6, 13, 5, 11, 0 };
static const char sSet26_Ids[] = { 3, 2, 5, 7 };
static const char sSet26_Cmd1[] = { 2, 26, 5, 12, 7, 10, 2, 27, 0 };
static const char sSet27_Ids[] = { 3, 2, 6, 7 };
static const char sSet27_Cmd1[] = { 7, 11, 6, 14, 2, 28, 6, 15, 2, 29, 0 };
static const char sSet28_Ids[] = { 3, 3, 4, 5 };
static const char sSet28_Cmd1[] = { 4, 10, 3, 17, 5, 13, 0 };
static const char sSet29_Ids[] = { 3, 3, 4, 6 };
static const char sSet29_Cmd1[] = { 6, 16, 4, 11, 6, 17, 3, 18, 0 };
static const char sSet30_Ids[] = { 3, 3, 4, 7 };
static const char sSet30_Cmd1[] = { 7, 12, 4, 12, 3, 19, 0 };
static const char sSet31_Ids[] = { 3, 3, 6, 7 };
static const char sSet31_Cmd1[] = { 7, 13, 6, 18, 3, 20, 0 };
static const char sSet32_Ids[] = { 3, 4, 5, 6 };
static const char sSet32_Cmd1[] = { 6, 19, 4, 13, 5, 14, 6, 20, 0 };
static const char sSet33_Ids[] = { 3, 4, 5, 7 };
extern const char BattleEndSpVoiceShutdownCmd[8] = "\x05\x0F\x04\x0E\x07\x0E";
static const char sSet34_Ids[] = { 3, 4, 6, 7 };
static const char sSet34_Cmd1[] = { 7, 15, 4, 15, 6, 21, 0 };
static const char sSet35_Ids[] = { 3, 5, 6, 7 };
static const char sSet35_Cmd1[] = { 6, 22, 7, 16, 6, 23, 5, 16, 0 };

const char* BattleEndSpVoiceSet00[] = { sSet00_Ids, sSet00_Cmd1, sSet00_Cmd2, sSet00_Cmd3, 0 };
const char* BattleEndSpVoiceSet01[] = { sSet01_Ids, sSet01_Cmd1, 0 };
const char* BattleEndSpVoiceSet02[] = { sSet02_Ids, sSet02_Cmd1, 0 };
const char* BattleEndSpVoiceSet03[] = { sSet03_Ids, sSet03_Cmd1, 0 };
const char* BattleEndSpVoiceSet04[] = { sSet04_Ids, sSet04_Cmd1, 0 };
const char* BattleEndSpVoiceSet05[] = { sSet05_Ids, sSet05_Cmd1, 0 };
const char* BattleEndSpVoiceSet06[] = { sSet06_Ids, sSet06_Cmd1, 0 };
const char* BattleEndSpVoiceSet07[] = { sSet07_Ids, sSet07_Cmd1, 0 };
const char* BattleEndSpVoiceSet08[] = { sSet08_Ids, sSet08_Cmd1, 0 };
const char* BattleEndSpVoiceSet09[] = { sSet09_Ids, sSet09_Cmd1, 0 };
const char* BattleEndSpVoiceSet10[] = { sSet10_Ids, sSet10_Cmd1, 0 };
const char* BattleEndSpVoiceSet11[] = { sSet11_Ids, sSet11_Cmd1, 0 };
const char* BattleEndSpVoiceSet12[] = { sSet12_Ids, sSet12_Cmd1, 0 };
const char* BattleEndSpVoiceSet13[] = { sSet13_Ids, sSet13_Cmd1, 0 };
const char* BattleEndSpVoiceSet14[] = { sSet14_Ids, sSet14_Cmd1, 0 };
const char* BattleEndSpVoiceSet15[] = { sSet15_Ids, sSet15_Cmd1, 0 };
const char* BattleEndSpVoiceSet16[] = { sSet16_Ids, sSet16_Cmd1, 0 };
const char* BattleEndSpVoiceSet17[] = { sSet17_Ids, sSet17_Cmd1, 0 };
const char* BattleEndSpVoiceSet18[] = { sSet18_Ids, sSet18_Cmd1, 0 };
const char* BattleEndSpVoiceSet19[] = { sSet19_Ids, sSet19_Cmd1, 0 };
const char* BattleEndSpVoiceSet20[] = { sSet20_Ids, sSet20_Cmd1, 0 };
const char* BattleEndSpVoiceSet21[] = { sSet21_Ids, sSet21_Cmd1, 0 };
const char* BattleEndSpVoiceSet22[] = { sSet22_Ids, sSet22_Cmd1, 0 };
const char* BattleEndSpVoiceSet23[] = { sSet23_Ids, sSet23_Cmd1, 0 };
const char* BattleEndSpVoiceSet24[] = { sSet24_Ids, sSet24_Cmd1, 0 };
const char* BattleEndSpVoiceSet25[] = { sSet25_Ids, sSet25_Cmd1, 0 };
const char* BattleEndSpVoiceSet26[] = { sSet26_Ids, sSet26_Cmd1, 0 };
const char* BattleEndSpVoiceSet27[] = { sSet27_Ids, sSet27_Cmd1, 0 };
const char* BattleEndSpVoiceSet28[] = { sSet28_Ids, sSet28_Cmd1, 0 };
const char* BattleEndSpVoiceSet29[] = { sSet29_Ids, sSet29_Cmd1, 0 };
const char* BattleEndSpVoiceSet30[] = { sSet30_Ids, sSet30_Cmd1, 0 };
const char* BattleEndSpVoiceSet31[] = { sSet31_Ids, sSet31_Cmd1, 0 };
const char* BattleEndSpVoiceSet32[] = { sSet32_Ids, sSet32_Cmd1, 0 };
const char* BattleEndSpVoiceSet33[] = { sSet33_Ids, BattleEndSpVoiceShutdownCmd, 0 };
const char* BattleEndSpVoiceSet34[] = { sSet34_Ids, sSet34_Cmd1, 0 };
const char* BattleEndSpVoiceSet35[] = { sSet35_Ids, sSet35_Cmd1, 0 };

const char** BattleEndSpVoiceCommandList[] = {
    BattleEndSpVoiceSet00, BattleEndSpVoiceSet01, BattleEndSpVoiceSet02,
    BattleEndSpVoiceSet03, BattleEndSpVoiceSet04, BattleEndSpVoiceSet05,
    BattleEndSpVoiceSet06, BattleEndSpVoiceSet07, BattleEndSpVoiceSet08,
    BattleEndSpVoiceSet09, BattleEndSpVoiceSet10, BattleEndSpVoiceSet11,
    BattleEndSpVoiceSet12, BattleEndSpVoiceSet13, BattleEndSpVoiceSet14,
    BattleEndSpVoiceSet15, BattleEndSpVoiceSet16, BattleEndSpVoiceSet17,
    BattleEndSpVoiceSet18, BattleEndSpVoiceSet19, BattleEndSpVoiceSet20,
    BattleEndSpVoiceSet21, BattleEndSpVoiceSet22, BattleEndSpVoiceSet23,
    BattleEndSpVoiceSet24, BattleEndSpVoiceSet25, BattleEndSpVoiceSet26,
    BattleEndSpVoiceSet27, BattleEndSpVoiceSet28, BattleEndSpVoiceSet29,
    BattleEndSpVoiceSet30, BattleEndSpVoiceSet31, BattleEndSpVoiceSet32,
    BattleEndSpVoiceSet33, BattleEndSpVoiceSet34, BattleEndSpVoiceSet35,
    0,
};

namespace cf {

// Constructor / factory for the special battle-end voice thread. Scans the
// global voice-manager circular node list for handles whose voice is
// currently INACTIVE, then selects a command string from the command-list
// table whose trigger matches the active count and whose expected voice IDs
// all appear among the inactive handles. Allocates a 0x46-byte handle buffer
// (discarded) and a 0x34-byte object, initialises it, and returns it.
CVS_THREAD_BATTLE_END_SP* CVS_THREAD_BATTLE_END_SP::create() {
    // Collect the members that can speak.
    reslist<cf::CfObject*>* list = getListB28();
    cf::CfObjectActor* active[4];
    cf::CfObjectActor* handle;
    int count = 0;

    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        // Bias the embedded CfObjectMove back to its owning handle.
        handle = static_cast<cf::CfObjectActor*>(node->mItem);
        if (handle->CActorParam_isBattleLocked() == 0) {
            active[count++] = handle;
        }
        node = node->mNext;
    }

    if (count <= 0) {
        return NULL;
    }

    // Find the set that fits the members.
    const char* cmdString = NULL;
    const char*** work;
    const char** entry;
    for (work = BattleEndSpVoiceCommandList;
         (entry = *work) != NULL;
         work++) {
        const char* ids = entry[0];
        if ((s8)ids[0] != count) {
            continue;
        }
        // Verify each expected voice ID (bytes 1..count) is present.
        int allMatch = 1;
        int idx = 1;
        while (idx < count + 1) {
            int found = 0;
            int j = 0;
            while (j < count) {
                if ((s8)ids[idx] == HpVoice_MapSubState(active[j])) {
                    found = 1;
                    break;
                }
                j++;
            }
            if (found == 0) {
                allMatch = 0;
                break;
            }
            idx++;
        }
        if (allMatch == 0) {
            continue;
        }

        // Choose one of its conversations.
        const char** base = *work;
        const char** w = base;
        int len = 0;
        while (w[1] != 0) {
            w++;
            len++;
        }
        // Pick a random command string from the entry.
        const char** pick = base + ml::math::mtRand(len);
        cmdString = pick[1];
        break;
    }

    if (cmdString == NULL) {
        return NULL;
    }
    // The shutdown sentinel forces a NULL result when the factory gate is up.
    if (HpVoice_SeqBelow94() != 0 && cmdString == BattleEndSpVoiceShutdownCmd) {
        return NULL;
    }

    // Reserve the priority slot, then placement-construct the object in the
    // voice arena and install the first voice-event handler.
    if (CCharVoiceMan_DispatchById(0x46, 1) == NULL) {
        return NULL;
    }
    void* mem = CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_BATTLE_END_SP));
    if (mem == NULL) {
        return NULL;
    }

    CVS_THREAD_BATTLE_END_SP* self =
        new (mem) CVS_THREAD_BATTLE_END_SP(count, cmdString, active);
    self->mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_END_SP::resetAndSweep);
    return self;
}

// Plays the next line of the sequence. The command string holds pairs of a speaker
// (sub state) and a line number; a negative number means that the line may start
// together with the one before. The sequence ends when a speaker is missing or a
// request is refused.
void CVS_THREAD_BATTLE_END_SP::resetAndSweep() {
    mState = static_cast<void (CVS_THREAD::*)()>(
        &CVS_THREAD_BATTLE_END_SP::resetState);

    do {
        cf::CfObjectActor* found = findSpeaker(cmdString[0]);
        if (found == NULL) {
            this->PlayThreadVoice();
            return;
        }
        if (found->CActorParam_isBattleLocked() == 0) {
            int voiceId = labs(cmdString[1]);
            if (TryRequestVoice(this, found, voiceId + VOICE_ID_BIAS) == 0) {
                this->PlayThreadVoice();
                return;
            }
        }
        cmdString += 2;
    } while (cmdString[0] != 0 && cmdString[1] <= 0);
}

// If no voice is active, reset the base state triple in the object header
// (offsets 0x00..0x08) to resetAndSweep.
void CVS_THREAD_BATTLE_END_SP::resetState() {
    if (IsThreadVoiceActive(this) == 0) {
        mState = static_cast<void (CVS_THREAD::*)()>(
            &CVS_THREAD_BATTLE_END_SP::resetAndSweep);
    }
}

// Removes a voice that goes away from the slots.
void CVS_THREAD_BATTLE_END_SP::DetachThreadVoice(cf::CfObjectMove* voicePtr) {
    CVS_THREAD::DetachThreadVoice(voicePtr);

    for (int i = 0; i < count; i++) {
        if (slots[i] == voicePtr) {
            slots[i] = NULL;
        }
    }
}

int CVS_THREAD_BATTLE_END_SP::GetPriority() {
    return 0x46;
}

} // namespace cf
