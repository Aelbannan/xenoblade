#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"          // gmScene
#include "libs/monolib/src/scn/CScn_8049603C.hpp"     // Scn_QueryUnk80State (single owner decl)
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"

// Actor handles are cf::CActorParam: idle check = CActorParam_isBattleLocked
// (+0x2BC), target record = CActorParam_getMoveRecord (+0x2A4).

// Result of CActorParam_getMoveRecord (vtable +0x2A4): +0x04 is an
// actor id fed to findObjectById, +0x50 is a work object carrying a u16
// state word at +0x48 checked by the battle-state helpers.
// Battle-state helper (C++ symbol isBattleStatusKind0__Fi).
bool isBattleStatusKind0(int value);

struct UnkVoiceWork {
    u8 _00[0x48];
    u16 field_48;
};
struct CVoiceVf167Res {
    u8 _00[4];
    u32 field_04;
    u8 _08[0x48];
    UnkVoiceWork* field_50;

    // The target's work object is in a state that allows a voice line.
    bool isWorkActive() {
        UnkVoiceWork* work = field_50;
        if (work != NULL) {
            return isBattleStatusKind0(work->field_48) || isArtsUsable(work->field_48, 1);
        }
        return false;
    }
};

// C++-mangled imports (MWCC emits findObjectById__Fi /
// getCfObjectPc__FPQ22cf12CfObjectMove, matching the retail symbols).
namespace cf { class CfObjectMove; class CfObjectPc; }
void* findObjectById(int id);
cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);

// cf::CVS_THREAD::CVS_THREAD (0x802A61B4): vptr, clear the node link and
// the voice target, then draw a fresh voice-event id. The id helper keeps
// the low 16 bits of its argument; retail passes `this` straight through.
cf::CVS_THREAD::CVS_THREAD() {
    mNext = 0;
    mTarget = 0;
    mId = CCharVoiceMan_MakeVoiceEventId((unsigned int)this);
}

// ── Extern symbols ────────────────────────────────────────────────────────
extern "C" void CfObjectMove_releaseVoiceHandle(void* voice);
int CfObjectMove_checkSubCounter(cf::CfObjectMove* self, int value);
extern cf::CCharVoiceMan* spCharVoiceMan;
extern "C" int PickVoiceTarget(CVoiceHandle* actor);
extern "C" int CheckEquipVoiceTarget(CVoiceHandle* actor);
extern "C" int SelectBattleVoice(CVoiceHandle* actor);

// Scene-voice tuning (.sdata): volume scale and the two audible ranges
// (the long one for actors flagged with bit 2 of CfObject+0x64).
float sVoiceVolumeScale = 1.0f;
float sVoiceRange = 30.0f;
float sVoiceRangeFar = 1000.0f;

// Inline thread helpers shared by the virtuals and the C-ABI entry points.
static inline int isVoicePlaying(cf::CVS_THREAD* thread) {
    if (thread->mTarget != 0 && thread->mTargetSub >= 0) {
        int active = CfObjectMove_checkSubCounter((cf::CfObjectMove*)thread->mTarget, thread->mTargetSub);
        if (!active) {
            thread->mTarget = 0;
            thread->mTargetSub = -1;
        }
        return active;
    }
    return 0;
}

static inline void stopVoice(cf::CVS_THREAD* thread) {
    if (thread->mTarget != 0) {
        CfObjectMove_releaseVoiceHandle(thread->mTarget);
    }
    thread->mTarget = 0;
    thread->mTargetSub = -1;
}

static inline int requestSceneVoice(cf::CCharVoice* voice, int voiceId, int priority) {
    if (voiceId < 0) {
        return 0;
    }
    if (cf::CfGameManager::isSceneLoading()) {
        return 0;
    }
    cf::CfObject* obj = (cf::CfObject*)voice;
    if (obj->unk64 & 4) {
        return obj->requestVoice(voiceId, priority,
            sVoiceVolumeScale * (1.0f - Scn_QueryUnk80State(gmScene)->field_0C),
            sVoiceRangeFar);
    } else {
        return obj->requestVoice(voiceId, priority,
            sVoiceVolumeScale * (1.0f - Scn_QueryUnk80State(gmScene)->field_0C),
            sVoiceRange);
    }
}

// Run the node's installed state handler unless it is idle.
extern "C" void RunVoiceNodeHandler(cf::CVS_THREAD* node) {
    bool active = false;
    if (node->mState != &cf::CVS_THREAD::voiceNoop && node->mState) {
        active = true;
    }
    if (active && node->mState) {
        (node->*(node->mState))();
    }
}

void cf::CVS_THREAD::PlayThreadVoice() {
    mState = &voiceNoop;
    if (isVoicePlaying(this)) {
        mTarget = 0;
        mTargetSub = -1;
    }
}

void cf::CVS_THREAD::DetachThreadVoice(CCharVoice* voice) {
    if (mTarget != 0 && mTarget == voice) {
        stopVoice(this);
    }
}

extern "C" int TryRequestVoice(cf::CVS_THREAD* thread, cf::CCharVoice* voice, int voiceId) {
    if (voiceId < 0) {
        return 0;
    }
    int priority = thread->GetPriority();
    int result = requestSceneVoice(voice, voiceId, priority);
    if (result) {
        thread->mTarget = voice;
        thread->mTargetSub = voiceId;
    }
    return result;
}

extern "C" int RequestVoicePlayback(cf::CCharVoice* voice, int voiceId, int priority) {
    return requestSceneVoice(voice, voiceId, priority);
}

extern "C" void StopThreadVoice(cf::CVS_THREAD* thread) {
    stopVoice(thread);
}

// Stop the thread's voice handle via the sound system call (ported from the
// ctx draft; gives this TU its .text anchor for the retail symbol).
extern "C" void releaseThreadVoice(cf::CVS_THREAD* thread) {
    if (thread->mTarget != 0) {
        CfObjectMove_releaseVoiceHandle(thread->mTarget);
    }
}

extern "C" int IsThreadVoiceActive(cf::CVS_THREAD* thread) {
    return isVoicePlaying(thread);
}

// ── Battle-voice selection (actor-level helpers) ─────────────────────────────

// Sub-state id of the actor's current voice target, or -1 without one.
static inline int voiceTargetSubState(CVoiceHandle* actor) {
    return actor->unkTarget != NULL ? actor->unkTarget->field_0x08->field_0x18 : -1;
}

// Mode-3 actors only talk while the file-event queue is short.
static inline bool isQueueVoiceMode(CVoiceHandle* actor) {
    return HpVoice_MapSubState(actor) == 3 && cf::CfGameManager::getQueuedFileEventCount() < 42;
}

static inline bool isRowOneMode(CVoiceHandle* actor) {
    if (HpVoice_MapSubState(actor) != 4) {
        return false;
    }
    return CtrlObjectParam_GetCurrentRowKey(CtrlObjectParam_GetCharEntry(4)) == 1;
}

static inline cf::CCharVoice* actorVoice(CVoiceHandle* actor) {
    cf::CCharVoice* voice = (cf::CCharVoice*)actor;
    if (actor != NULL) {
        voice = &actor->voice;
    }
    return voice;
}

extern "C" cf::CVS_THREAD* FindThreadVoiceNode(CVoiceHandle* actor) {
    if (!(actor->field_0x3F00 & 2)) {
        return NULL;
    }
    if (((cf::CActorParam*)actor)->CActorParam_isBattleLocked()) {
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

extern "C" int PickVoiceTarget(CVoiceHandle* actor) {
    cf::CfObjectPc* pc = getCfObjectPc((cf::CfObjectMove*)findObjectById(((CVoiceVf167Res*)((cf::CActorParam*)actor)->CActorParam_getMoveRecord())->field_04));
    if (pc == NULL) {
        return -1;
    }
    if (!((CVoiceVf167Res*)((cf::CActorParam*)actor)->CActorParam_getMoveRecord())->isWorkActive()) {
        return -1;
    }
    if (ml::math::mtRand(100) >= 25) {
        return -1;
    }
    int self = HpVoice_MapSubState(actor);
    int other = HpVoice_MapSubState((CVoiceHandle*)pc);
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

extern "C" int CheckEquipVoiceTarget(CVoiceHandle* actor) {
    int sub = voiceTargetSubState(actor);
    if (!(0x10 <= sub && sub <= 0x1F)) {
        return -1;
    }
    if (isQueueVoiceMode(actor)) {
        UnkEquipData* equip = ((UnkWorkObj*)((CVoiceVf167Res*)((cf::CActorParam*)actor)->CActorParam_getMoveRecord()))->field_0x50;
        if (equip == NULL) {
            return -1;
        }
        sub = equip->field_0x77 + 0x10;
    }
    if (HpVoice_MapSubState(actor) == 10) {
        UnkEquipData* equip = ((UnkWorkObj*)((CVoiceVf167Res*)((cf::CActorParam*)actor)->CActorParam_getMoveRecord()))->field_0x50;
        if (equip == NULL) {
            return -1;
        }
        sub = equip->field_0x77 + 0x10;
    }
    bool loud = true;
    if ((cf::CfObjectMove*)actorVoice(actor) == cf::CfGameManager::getPlayer(0) && ml::math::mtRand(2) == 0) {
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

extern "C" int SelectBattleVoice(CVoiceHandle* actor) {
    bool loud = true;
    if ((cf::CfObjectMove*)actorVoice(actor) == cf::CfGameManager::getPlayer(0) && ml::math::mtRand(2) == 0) {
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
            if (!((cf::CBattleState*)&actor->unk8)->CBattleState_isStatusActive(0xED)) {
                return loud ? 0xDD1 : 0xDBD;
            }
            return loud ? 0xDD2 : 0xDBD;
        }
        break;
    case 3: {
        if (isQueueVoiceMode(actor)) {
            return loud ? 0xDD9 : 0xDAD;
        }
        UnkEquipData* equip = ((UnkWorkObj*)((CVoiceVf167Res*)((cf::CActorParam*)actor)->CActorParam_getMoveRecord()))->field_0x50;
        if (equip != NULL) {
            switch (equip->subState) {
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

extern "C" cf::CVS_THREAD* PlayRandomVoice(CVoiceHandle* actor) {
    if (!(actor->field_0x3F00 & 2)) {
        return NULL;
    }
    if (((cf::CActorParam*)actor)->CActorParam_isBattleLocked()) {
        return NULL;
    }
    if (actor->unkTarget == NULL) {
        return NULL;
    }
    int sub = actor->unkTarget->field_0x08->field_0x18;
    if (!(1 <= sub && sub <= 6)) {
        return NULL;
    }
    if (!CCharVoiceMan_DispatchById(0x122, 1)) {
        return NULL;
    }
    RequestVoicePlayback(actorVoice(actor), ml::math::mtRand(3) + 0xD49, 0x122);
    return NULL;
}
