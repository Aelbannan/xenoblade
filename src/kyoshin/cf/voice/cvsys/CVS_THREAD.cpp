#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"          // gmScene
#include "libs/monolib/src/scn/CScn_8049603C.hpp"     // Scn_QueryUnk80State (single owner decl)
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"

// Phantom vtable view over a CVoiceHandle vtable (vptr at +0x00) so the
// idle-check slot lands at byte offset 0x2BC (declared slot 173; MWCC
// places declared slot P at vtable offset (P+2)*4). Cast+call only, so no
// vtable is emitted for this view.

// Result of the target-state virtual at vtable offset 0x2A4: +0x04 is an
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
namespace cf { class CfObjectMove; }
void* findObjectById(int id);
void* getCfObjectPc(cf::CfObjectMove* objMove);

struct CVoiceVTV {
#define CVTV_N(n) virtual void s##n();
    CVTV_N(0) CVTV_N(1) CVTV_N(2) CVTV_N(3) CVTV_N(4) CVTV_N(5) CVTV_N(6) CVTV_N(7) CVTV_N(8) CVTV_N(9)
    CVTV_N(10) CVTV_N(11) CVTV_N(12) CVTV_N(13) CVTV_N(14) CVTV_N(15) CVTV_N(16) CVTV_N(17) CVTV_N(18) CVTV_N(19)
    CVTV_N(20) CVTV_N(21) CVTV_N(22) CVTV_N(23) CVTV_N(24) CVTV_N(25) CVTV_N(26) CVTV_N(27) CVTV_N(28) CVTV_N(29)
    CVTV_N(30) CVTV_N(31) CVTV_N(32) CVTV_N(33) CVTV_N(34) CVTV_N(35) CVTV_N(36) CVTV_N(37) CVTV_N(38) CVTV_N(39)
    CVTV_N(40) CVTV_N(41) CVTV_N(42) CVTV_N(43) CVTV_N(44) CVTV_N(45) CVTV_N(46) CVTV_N(47) CVTV_N(48) CVTV_N(49)
    CVTV_N(50) CVTV_N(51) CVTV_N(52) CVTV_N(53) CVTV_N(54) CVTV_N(55) CVTV_N(56) CVTV_N(57) CVTV_N(58) CVTV_N(59)
    CVTV_N(60) CVTV_N(61) CVTV_N(62) CVTV_N(63) CVTV_N(64) CVTV_N(65) CVTV_N(66) CVTV_N(67) CVTV_N(68) CVTV_N(69)
    CVTV_N(70) CVTV_N(71) CVTV_N(72) CVTV_N(73) CVTV_N(74) CVTV_N(75) CVTV_N(76) CVTV_N(77) CVTV_N(78) CVTV_N(79)
    CVTV_N(80) CVTV_N(81) CVTV_N(82) CVTV_N(83) CVTV_N(84) CVTV_N(85) CVTV_N(86) CVTV_N(87) CVTV_N(88) CVTV_N(89)
    CVTV_N(90) CVTV_N(91) CVTV_N(92) CVTV_N(93) CVTV_N(94) CVTV_N(95) CVTV_N(96) CVTV_N(97) CVTV_N(98) CVTV_N(99)
    CVTV_N(100) CVTV_N(101) CVTV_N(102) CVTV_N(103) CVTV_N(104) CVTV_N(105) CVTV_N(106) CVTV_N(107) CVTV_N(108) CVTV_N(109)
    CVTV_N(110) CVTV_N(111) CVTV_N(112) CVTV_N(113) CVTV_N(114) CVTV_N(115) CVTV_N(116) CVTV_N(117) CVTV_N(118) CVTV_N(119)
    CVTV_N(120) CVTV_N(121) CVTV_N(122) CVTV_N(123) CVTV_N(124) CVTV_N(125) CVTV_N(126) CVTV_N(127) CVTV_N(128) CVTV_N(129)
    CVTV_N(130) CVTV_N(131) CVTV_N(132) CVTV_N(133) CVTV_N(134) CVTV_N(135) CVTV_N(136) CVTV_N(137) CVTV_N(138) CVTV_N(139)
    CVTV_N(140) CVTV_N(141) CVTV_N(142) CVTV_N(143) CVTV_N(144) CVTV_N(145) CVTV_N(146) CVTV_N(147) CVTV_N(148) CVTV_N(149)
    CVTV_N(150) CVTV_N(151) CVTV_N(152) CVTV_N(153) CVTV_N(154) CVTV_N(155) CVTV_N(156) CVTV_N(157) CVTV_N(158) CVTV_N(159)
    CVTV_N(160) CVTV_N(161) CVTV_N(162) CVTV_N(163) CVTV_N(164) CVTV_N(165) CVTV_N(166)
    virtual CVoiceVf167Res* voiceTarget(); // slot 167 -> vtable offset 0x2A4
    CVTV_N(168) CVTV_N(169) CVTV_N(170) CVTV_N(171) CVTV_N(172)
#undef CVTV_N
    virtual int idle();               // slot 173 -> vtable offset 0x2BC
};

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
    if (((CVoiceVTV*)actor)->idle()) {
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
    void* pc = getCfObjectPc((cf::CfObjectMove*)findObjectById(((CVoiceVTV*)actor)->voiceTarget()->field_04));
    if (pc == NULL) {
        return -1;
    }
    if (!((CVoiceVTV*)actor)->voiceTarget()->isWorkActive()) {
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
        UnkEquipData* equip = ((UnkWorkObj*)((CVoiceVTV*)actor)->voiceTarget())->field_0x50;
        if (equip == NULL) {
            return -1;
        }
        sub = equip->field_0x77 + 0x10;
    }
    if (HpVoice_MapSubState(actor) == 10) {
        UnkEquipData* equip = ((UnkWorkObj*)((CVoiceVTV*)actor)->voiceTarget())->field_0x50;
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
        UnkEquipData* equip = ((UnkWorkObj*)((CVoiceVTV*)actor)->voiceTarget())->field_0x50;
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
    if (((CVoiceVTV*)actor)->idle()) {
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
