#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_BEGIN.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_END.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_END_SP.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_BUF.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_CHAIN.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_DOWN.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_EHP.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_FAINT.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_HP.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_ORDER.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_PARTY_GAGE.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_REVIVE.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_SUDDEN.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_TENSION_UP.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_BREAK.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_TELL.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include <decomp.h>
#include "kyoshin/cfsys/CfObjectImplPc.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
#include "kyoshin/UnkClass_805764CC.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

namespace cf{
    CCharVoiceMan::CCharVoiceMan(){
        mAllocOffset = 0;
        mHeadOffset = 0;
        mNodeHead = 0;
        mNodeTail = 0;
        mActive = 1;
        mPaused = 0;
        mVoiceTimer = 0.0f;
        mPrevBattleCount = 0;
        mGaugeState = 0;
        mInteractState = 0;
        mFieldFlag = 0;
        mAutoTalkPending = 0;
        mPcVoiceCount = 0;
        mPendingVoice = 0;
        mBattleActive = 0;
        mPendingActorId = 0;
        mPendingActionId = 0;
        UnkClass_805764CC* classPtr = getInstance();
        classPtr->registerFactoryEvent(this);
    }

    CCharVoiceMan::~CCharVoiceMan(){
        UnkClass_805764CC* classPtr = getInstance();
        classPtr->unlinkFactoryById(this);
    }
}

cf::CCharVoiceMan* spCharVoiceMan; // CCharVoiceMan singleton
u32 sVoiceEventIdCounter; // global character-voice counter

// The actor of a party slot. name-guess: the register of the result in
// CCharVoiceMan::checkBattleGauge is that of an inlined call's result.
static inline cf::CfObjectActor* getPlayerActor(int index) {
    return static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(index));
}

// Allocate the 0x234-byte CCharVoiceMan and store it as the singleton.
void cf::CCharVoiceMan::create() {
    mtl::ALLOC_HANDLE handle = gmScene->getAllocHandle();
    cf::CCharVoiceMan* man = new (handle) cf::CCharVoiceMan();
    spCharVoiceMan = man;
    sVoiceEventIdCounter = 0;
}
// Play out every active node's level-thread handler, then empty the list.
static inline void flushVoiceNodes(cf::CCharVoiceMan* m) {
    cf::CVS_THREAD* node = m->mNodeHead;
    while (node != 0) {
        if (node->isActive())
            node->PlayThreadVoice();
        node = node->mNext;
    }
    m->mNodeHead = 0;
    m->mNodeTail = 0;
    m->mAllocOffset = 0;
    m->mHeadOffset = 0;
}
// Reset the voice-event list: run each node's level-thread handler (+0x08),
// then clear the list and all resetable manager fields.
void cf::CCharVoiceMan::flushAll() {
    cf::CCharVoiceMan* m = spCharVoiceMan;
    m->mPaused = 0;
    flushVoiceNodes(m);
    spCharVoiceMan->mVoiceTimer = 0.0f;
    spCharVoiceMan->mPrevBattleCount = 0;
    spCharVoiceMan->mGaugeState = 0;
    spCharVoiceMan->mInteractState = 0;
    spCharVoiceMan->mAutoTalkPending = 0;
    spCharVoiceMan->mPcVoiceCount = 0;
    spCharVoiceMan->mPendingVoice = 0;
    spCharVoiceMan->mBattleActive = 0;
    spCharVoiceMan->mPendingActorId = 0;
    spCharVoiceMan->mPendingActionId = 0;
}

// Link node at the tail of m's voice list (Tick's form: the manager is
// already cached in a caller local).
static inline void appendVoiceNode(cf::CCharVoiceMan* m, cf::CVS_THREAD* node) {
    cf::CVS_THREAD* tail = m->mNodeTail;
    if (tail != 0)
        tail->mNext = node;
    if (m->mNodeHead == 0) {
        m->mNodeHead = node;
        m->mHeadOffset = (u8*)node - m->mArena;
    }
    m->mNodeTail = node;
}
// Appends a node to the voice list; false when there is no node.
static inline bool addVoiceThread(cf::CVS_THREAD* node) {
    cf::CVS_THREAD* tail;
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (node == 0)
        return false;
    tail = m->mNodeTail;
    if (tail != 0)
        tail->mNext = node;
    if (m->mNodeHead == 0) {
        m->mNodeHead = node;
        m->mHeadOffset = (u8*)node - m->mArena;
    }
    m->mNodeTail = node;
    return true;
}

// Battle voice auto-talk: resolve the talking actor and the current player,
// then fire. A failed status test keeps the pending flag set so the talk is
// retried next frame.
static inline void updateAutoTalk(cf::CCharVoiceMan* m) {
    if (m->mAutoTalkPending == 0)
        return;
    cf::CfObjectActor* src = findIdleVoiceById(1);
    cf::CfObjectActor* player = getPlayerActor(0);
    if (src != 0 && player != 0) {
        if (src->hasActorStatus(6) == 0)
            return;
        if (!(gmGameFlags & 0x00400000))
            playGatedBattleVoice(player, 0xbb9, 0x14);
    }
    m->mAutoTalkPending = 0;
}

// Main per-frame character-voice tick. Flush the level-thread list on a
// presentation pause, then run every gate (battle count, party gauge, field
// id, per-player flags and random gauges) that can enqueue a voice node.
void cf::CCharVoiceMan::tick(){
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (m->mNodeHead != 0 && (gmGameFlags & 0x10000000)) {
        // Presentation pause: play out and drop every queued node.
        m->mPaused = 0;
        flushVoiceNodes(m);
    }
    m->mPendingVoice = 0;
    if (m->mPaused == 0) {
        bool ge;
        // Battle-participant count changed: gate a frequency voice node.
        int oldCount = m->mPrevBattleCount;
        int count = cf::CBattleManager::getInstance()->mActorList3.size();
        m->mPrevBattleCount = count;
        if (count != oldCount && !(m->mVoiceTimer < 150.0f) &&
            !(gmGameFlags & 0x00400000)) {
            cf::CVS_THREAD* node = selectEhpVoicePair(count, oldCount);
            if (node != 0)
                appendVoiceNode(m, node);
        }

        // Battle-participant play-gate: resolve the current player to a
        // battle object and, if its browse gate passes, voice the pending
        // action source (mPendingActionId) as a node.
        if (!(gmGameFlags & 0x00400000)) {
            cf::CfObjectPc* br = getCfObjectPc(cf::CfGameManager::getPlayer(0));
            if (br != 0) {
                cf::CfObjectImpl* edge = br->mImpl;
                if (edge != 0 && edge->hasAnyFlags(0x800) == 0) {
                    if (m->mPendingActionId != 0) {
                        cf::CfObjectActor* src = getObjectActor(findObjectById((BOOL)m->mPendingActionId));
                        if (src != 0) {
                            cf::CVS_THREAD* node = playBattleBeginVoice(src);
                            if (node != 0)
                                appendVoiceNode(m, node);
                        }
                    }
                    m->mPendingActionId = 0;
                }
            }
        }

        // Party-gauge rising edge: enqueue a levelled voice node.
        u8 oldGauge = m->mGaugeState;
        m->mGaugeState = (u8)m->checkBattleGauge();
        if (oldGauge == 0 && m->mGaugeState != 0 && !(gmGameFlags & 0x00400000)) {
            cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_MAIN::create(1);
            if (node != 0)
                appendVoiceNode(m, node);
        }

        // Interact/battle voice: probe the top gauges and enqueue on rising edge.
        u8 oldInteract = m->mInteractState;
        cf::CBattleManager* bm2 = cf::CBattleManager::getInstance();
        _reslist_node<cf::CfObjectActor*>* cur2;
        int icount = 0;
        _reslist_node<cf::CfObjectActor*>* sentinel2 =
            bm2->mActorList3.mStartNodePtr;
        for (cur2 = sentinel2->mNext; cur2 != sentinel2; cur2 = cur2->mNext)
            icount++;
        int iresult;
        cf::CfObjectActor* arr2[3];
        if (icount <= 0) {
            iresult = 0;
        } else {
            int n = collectIdleVoices(arr2, 3, 0);
            if (n <= 1) {
                iresult = 0;
            } else {
                float limit = 0.5f;
                int i = 0;
                cf::CfObjectActor** it = arr2;
                while (i < n) {
                    if (limit <= (*it)->getHpRatio()) {
                        iresult = 0;
                        goto interactStore;
                    }
                    ++it;
                    ++i;
                }
                iresult = 1;
            }
        }
interactStore:
        m->mInteractState = (u8)iresult;
        if (oldInteract == 0 && m->mInteractState != 0 && !(gmGameFlags & 0x00400000)) {
            cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_MAIN::create(0);
            if (node != 0)
                appendVoiceNode(m, node);
        }

        // While the story is between 0x109 and 0x115.
        int phase = cf::CfGameManager::getStoryProgress();
        if (0x108 < phase && 0x116 > phase && ((1 << (gmMapId - 1)) & 0xFE00))
            m->mFieldFlag = 1;

        updateAutoTalk(m);

        // No battle participants and the flag is clear: rolling gauge node.
        if (m->mBattleActive != 0) {
            if ((int)cf::CBattleManager::getInstance()->mActorList3.size() <= 0 &&
                !(gmGameFlags & 0x00400000)) {
                float g = m->mVoiceTimer;
                float timerRatio = g / 1800.0f;
                ge = (3.0f <= timerRatio);
                m->mVoiceTimer = 0.0f;
                cf::CVS_THREAD* spNode;
                if (ml::math::mtRand(0x64) >= 5 ||
                    ((spNode = cf::CVS_THREAD_BATTLE_END_SP::create()) == 0
                         ? false
                         : (appendVoiceNode(m, spNode), true)) == false) {
                    cf::CVS_THREAD* endNode = cf::CVS_THREAD_BATTLE_END::create((int)ge);
                    if (endNode != 0)
                        appendVoiceNode(m, endNode);
                }
            }
        }
        m->mBattleActive = 0;

        // Run the handlers of all nodes, then drop finished nodes from the front of
        // the list.
        if (m->mNodeHead != 0 && !(gmGameFlags & 0x00400000)) {
            cf::CVS_THREAD* cur = m->mNodeHead;
            while (cur != 0) {
                cur->runHandler();
                cur = cur->mNext;
            }
            cf::CVS_THREAD* head;
            while ((head = m->mNodeHead) != 0) {
                if (head->isActive())
                    break;
                if (m->mNodeHead != 0) {
                    cf::CVS_THREAD* nxt = m->mNodeHead->mNext;
                    if (nxt != 0) {
                        m->mNodeHead = nxt;
                        m->mHeadOffset = (u8*)nxt - m->mArena;
                    } else {
                        m->mNodeHead = 0;
                        m->mNodeTail = 0;
                        m->mAllocOffset = 0;
                        m->mHeadOffset = 0;
                    }
                }
            }
        }

        // Passive cell count: accumulate every tick unless the flag blocks it.
        if (!(visionSharedStateFlags & 1) && !(gmGameFlags & 0x00400000))
            m->mVoiceTimer += 1.0f;
    }
}
// Battle-voice state probe: only for an interact/battle-flagged actor in
// state id 1 whose +0x3F60 chain selects a voice id in [0x10, 0x17]. When the
// source is dead (or luck holds on a 15/100 roll) flag byte 0x223, then always
// set game flag 0x3508 + voice id.
void cf::CCharVoiceMan::checkAutoTalk(cf::CfObjectActor* actor) {
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC))
        return;
    if (actor->mDataIndex != 1)
        return;
    int v = actor->mTarget[0]->mInput->mActionNo;
    if (v < 0x10)
        return;
    if (v > 0x17)
        return;
    {
        int bit = v + 0x3508;
        if (getGameFlag(bit) == 0 || ml::math::mtRand(0x64) < 0xF)
            m->mAutoTalkPending = 1;
        setGameFlag(bit, 1);
    }
}
// Battle-slot voice hook: if the battle slot manager reports a slot whose id
// matches b's voice id, copy a's pending id into mPendingActorId.
void cf::CCharVoiceMan::hookBattleSlotVoice(cf::CfObjectActor* a, cf::CfObjectActor* b) {
    cf::CCharVoiceMan* m = spCharVoiceMan;
    cf::CVisionSub* bs = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (bs != 0) {
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) == 0) {
            if (a != 0 && b != 0) {
                u32 af = a->mObjectId;
                u32 bf = b->mObjectId;
                if (bf == bs->mActorId || bf == bs->mTargetId)
                    m->mPendingActorId = af;
            }
        }
    }
}
void cf::CCharVoiceMan::destroy() {
    // Deletes the manager.
    if (spCharVoiceMan != 0) {
        delete spCharVoiceMan;
        spCharVoiceMan = 0;
    }
}
// Set the manager's voice-enable byte, then run every matching node's +0x14
// voice probe; nodes whose probe returns nonzero are handed to CVS_THREAD::releaseThreadVoice.
void cf::CCharVoiceMan::releaseVoices(u8 flag) {
    spCharVoiceMan->mPaused = flag;
    cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead;
    while (node != 0) {
        if (node->isActive() && node->IsReleasable() != 0)
            node->releaseThreadVoice();
        node = node->mNext;
    }
}
bool cf::CVS_THREAD::IsReleasable() { return true; }
// If the actor is in battle and its state checks pass, find the voice action of its
// target and play a battle or level voice.
int cf::CfObjectActor::CharVoiceMan_TryPlayCharVoice() {
    if (!(this->mKindFlags & cf::CfObject::KIND_PC))
        return 0;
    if (this->isDead() != 0)
        return 0;
    if (this->mDataIndex != 1)
        return 0;
    // State already registers either slot 0xCF or 0xD0; otherwise bail.
    if (this->isStatusActive(0xcf) == 0 && this->isStatusActive(0xd0) == 0)
        return 0;
    u32 moveRes = this->CObjectParam_getTargetId();
    cf::CfObjectActor* target = getObjectActor(findObjectById((BOOL)moveRes));
    if (target == 0)
        return 0;
    if (target->mDataIndex != 0x10c)
        return 0;
    playGatedBattleVoice(this, 0xfa5, 0x14);
    return 1;
}
void cf::CCharVoiceMan::clearFieldFlag() {
    cf::CCharVoiceMan* voice_man = spCharVoiceMan;
    if (voice_man != 0)
        voice_man->mFieldFlag = 0;
}
// Register a freshly-created sound node, then clear byte 0x22C. The engaged
// pair is passed by CVision but not used.
void cf::CCharVoiceMan::pushFreshSoundNode(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    cf::CVS_THREAD* node = playVisionBreakVoice();
    addVoiceThread(node);
    spCharVoiceMan->mPendingActorId = 0;
}
// Append a freshly-created sound node to the manager's voice-event list.
void cf::CCharVoiceMan::pushChainVoiceNode(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    cf::CVS_THREAD* node = cf::CVS_THREAD_VISION_TELL::create(actor, target);
    addVoiceThread(node);
}
// Resolve a pending voice-action id (from the manager's 0x22C holder) and
// enqueue an action node plus a clear node, if the arguments are non-null.
void cf::CCharVoiceMan::enqueuePendingActionVoice(int voiceId, cf::CfObjectActor* actor, cf::CfObjectActor* other) {
    if (actor == 0) {
        u32 pending = spCharVoiceMan->mPendingActorId;
        if (pending != 0)
            actor = getObjectActor(findObjectById((BOOL)pending));
    }
    if (actor != 0) {
        cf::CVS_THREAD* node = cf::CVS_THREAD_VISION_BREAK::create(actor, voiceId);
        addVoiceThread(node);
    }
    if (other != 0) {
        cf::CVS_THREAD* node = playBattleVoice32(other);
        addVoiceThread(node);
    }
}
// Player-voice enqueue: if the actor's battle move-base resolves to a live
// battle actor, construct a battle-begin node and append it to the list.
void cf::CCharVoiceMan::enqueueBattleBeginVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return;
    u32 moveRes = actor->CObjectParam_getTargetId();
    cf::CfObjectActor* target = static_cast<cf::CfObjectActor*>(findObjectById((BOOL)moveRes));
    if (target == 0)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_BEGIN::create(actor, target);
    addVoiceThread(node);
}
// If the passed actor is active, teed a u32 from +0x3F10 into mPendingActionId.
void cf::CCharVoiceMan::latchPendingVoiceId(cf::CfObjectActor* actor) {
    if (isBattleBeginVoiceBit(actor) != 0) {
        spCharVoiceMan->mPendingActionId = actor->mObjectId;
    }
}
// Enqueue a break-freq node [chainVoiceLifetimeHandler(target,flag)] and a
// party-gauge node [playBattleVoice12C(target,attacker,flag)] onto the listener
// list (unless paused).
void cf::CCharVoiceMan::enqueueBreakAndGaugeVoice(cf::CfObjectActor* target, cf::CfObjectActor* attacker,
                                                        int flag) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = chainVoiceLifetimeHandler(target, flag);
    addVoiceThread(node);
    node = playBattleVoice12C(target, attacker, flag);
    addVoiceThread(node);
}
// Battle/interact voice trigger. If the actor's battle flag is set, resolve a
// battle-voice node (gated on battle count + actor flag); otherwise enqueue a
// plain voice node.
void cf::CCharVoiceMan::triggerBattleOrPlainVoice(cf::CfObjectActor* actor) {
    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        if (gmGameFlags & 0x00400000)
            return;
        int useBattle = 0;
        if (cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue < 0x64 &&
            (actor->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION))
            useBattle = 1;
        cf::CVS_THREAD* node = chainVoiceActorTrigger(actor, useBattle);
        addVoiceThread(node);
    } else {
        cf::CVS_THREAD* node = playBattleVoice0A(actor);
        addVoiceThread(node);
    }
}
// Construct a FAINT voice node and enqueue it; return its event id (or -1).
int cf::CCharVoiceMan::enqueueFaintVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return -1;
    cf::CVS_THREAD* node = playFaintVoice(actor);
    if (addVoiceThread(node))
        return (int)node->mId;
    return -1;
}
// Battle/interact pending-voice hook: on the first pass run the state probe
// (CCharVoiceMan_TryPlayCharVoice); if it fires, latch byte 0x228 so later passes fall through
// to the plain battle-voice node enqueue instead.
void cf::CCharVoiceMan::hookPendingBattleVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return;
    if (spCharVoiceMan->mBattleVoiceLatched == 0) {
        if (actor->CharVoiceMan_TryPlayCharVoice() != 0) {
            spCharVoiceMan->mBattleVoiceLatched = 1;
            return;
        }
    }
    cf::CVS_THREAD* node = playPartyGageVoice(actor);
    addVoiceThread(node);
}
// If the passed actor's move-base is the current player, raise the manager's
// voice count; on the 3rd+ tick roll a 25% chance to play the 0x89c battle
// voice with a 0x118 flavour.
void cf::CCharVoiceMan::tickPlayerVoiceCount(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return;
    if (actor == cf::CfGameManager::getPlayer(0)) {
        cf::CCharVoiceMan* m = spCharVoiceMan;
        m->mPcVoiceCount++;
        if ((int)m->mPcVoiceCount >= 3) {
            if (ml::math::mtRand(0x64) < 0x19)
                playGatedBattleVoice(actor, 0x89c, 0x118);
        }
    }
}
// If the passed actor's move-base is the current player, clear voice count 0x224.
void cf::CCharVoiceMan::clearPlayerVoiceCount(cf::CfObjectActor* actor) {
    if (!(gmGameFlags & 0x00400000)) {
        if (actor == cf::CfGameManager::getPlayer(0)) {
            spCharVoiceMan->mPcVoiceCount = 0;
        }
    }
}
// If both actors are flagged and luck holds, enqueue a battle-voice event.
void cf::CCharVoiceMan::playPairVoice(cf::CfObjectActor* actor, cf::CfObjectActor* other) {
    if (gmGameFlags & 0x00400000)
        return;
    if ((actor->mKindFlags & cf::CfObject::KIND_PC) == 0)
        return;
    if ((other->mKindFlags & cf::CfObject::KIND_ENE) == 0)
        return;
    cf::CCharVoiceMan* m = spCharVoiceMan;
    float f = m->mVoiceTimer / 30.0f;
    if (30.0f < f)
        return;
    if (ml::math::mtRand(0x64) >= 0x32)
        return;
    cf::CfObjectActor* player = getPlayerActor(0);
    if (player != 0)
        playGatedBattleVoice(player, 0x899, 0x118);
}
void cf::CCharVoiceMan::enqueueDamageVoice(cf::CfObjectActor* actor, cf::CfObjectActor* other, int value) {
    if (gmGameFlags & 0x00400000)
        return;
    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        cf::CVS_THREAD* node = cf::CVS_THREAD_HP::create(actor, value);
        addVoiceThread(node);
    } else {
        cf::CVS_THREAD* node = cf::CVS_THREAD_EHP::create(actor, other, value);
        addVoiceThread(node);
        cf::CVS_THREAD* node2 = playBattleVoiceB4(actor, value);
        addVoiceThread(node2);
    }
}
void cf::CCharVoiceMan::enqueueHurtVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target, void* arg) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BUF::create(actor, target, arg);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueBattleEventVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target, void* arg) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BUF::create(actor, target, arg);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueGaugeClampVoice(cf::CfObjectActor* actor, int level, int prev) {
    if (gmGameFlags & 0x00400000)
        return;
    if (level != prev && prev < level) {
        cf::CVS_THREAD* node = cf::CVS_THREAD_TENSION_UP::create(actor, level);
        addVoiceThread(node);
    }
}
// Append a freshly constructed sound node to the voice-event list.
void cf::CCharVoiceMan::enqueuePartyGageVoice(int a, int b) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_PARTY_GAGE::create(a, b);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueCtrlActVoiceA(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_FAINT::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueCtrlActVoiceB(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_DOWN::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueGaugeResultVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_REVIVE::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueCtrlActVoiceC(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_HAGE::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueOrderVoice0() {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(0);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueOrderVoice1() {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(1);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueOrderVoice2() {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(2);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueGaugePairVoice(cf::CfObjectActor* owner, f32 cur, f32 prev) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = BattleGaugeTierVoiceGate(owner, cur, prev);
    addVoiceThread(node);
}
// If the character-voice-disable flag is clear, flag the manager's byte 0x229.
void cf::CCharVoiceMan::flagPendingVoice() {
    if (gmGameFlags & 0x00400000)
        return;
    spCharVoiceMan->mPendingVoice = 1;
}
void cf::CCharVoiceMan::flushPendingActorVoice(cf::CfObjectActor* actor) {
    cf::CCharVoiceMan* m;
    if (!(gmGameFlags & 0x00400000)) {
        m = spCharVoiceMan;
        if (m->mPendingVoice != 0) {
            cf::CVS_THREAD* node = playEhpStartVoice(actor);
            addVoiceThread(node);
        }
    }
}
void cf::CCharVoiceMan::resetAndAppend() {
    const float reset = 0.0f;
    cf::CCharVoiceMan* m0 = spCharVoiceMan;
    m0->mVoiceTimer = reset;
    spCharVoiceMan->mPcVoiceCount = 0;
    spCharVoiceMan->mBattleVoiceLatched = 0;
    spCharVoiceMan->mBattleActive = 0;
    cf::CVS_THREAD* node = requestOrderConfigVoice();
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (node != 0) {
        cf::CVS_THREAD* tail = m->mNodeTail;
        if (tail != 0)
            tail->mNext = node;
        if (m->mNodeHead == 0) {
            m->mNodeHead = node;
            m->mHeadOffset = (u8*)node - m->mArena;
        }
        m->mNodeTail = node;
    }
}
// If the battle-manager actor ring has any entries and the flag is clear,
// flag the manager's byte 0x22A.
void cf::CCharVoiceMan::flagBattleActiveVoice() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    int count = bm->mActorList2.size();
    if (count > 0 && !(gmGameFlags & 0x00400000)) {
        spCharVoiceMan->mBattleActive = 1;
    }
}


// Play a level-up-style character voice: resolve the actor id -> voice action,
// and enqueue a fresh HP-thread node (re-checking the presentation flag).
void cf::CCharVoiceMan::playLevelUpVoice(int id) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CfObjectActor* owner = getObjectActor(findObjectById(id));
    if (owner == 0)
        return;
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = playHpVoice(owner);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueDownedActorVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = PlayRandomVoice(actor);
    addVoiceThread(node);
}
// Enqueue a frequency-voice node [FindThreadVoiceNode] and a level-up node
// [playBattleVoiceA0(actor)] onto the manager's event list (unless paused).
void cf::CCharVoiceMan::enqueueFreqAndLevelVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = FindThreadVoiceNode(actor);
    addVoiceThread(node);
    node = playBattleVoiceA0(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueuePcStateVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = playTutorialVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueuePcActionVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = playPlayerHpVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueArtsVoice(cf::CfObjectActor* actor, s32 artsSlot) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = ReviveVxInitVoice6E(actor, artsSlot);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueItemVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = ReviveVxInitVoice3C(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueRebindVoice(cf::CfObjectActor* actor, u32 oldId, u32 newId) {
    if (gmGameFlags & 0x00400000)
        return;
    cf::CVS_THREAD* node = playErrMesBattleVoice(actor, oldId, newId);
    addVoiceThread(node);
}
int cf::CCharVoiceMan::allocChainVoiceId() {
    cf::CVS_THREAD* node = cf::CVS_THREAD_CHAIN::create();
    if (addVoiceThread(node))
        return (int)node->mId;
    return -1;
}
int cf::CCharVoiceMan::allocCommuVoiceId() {
    cf::CVS_THREAD* node = cf::CVS_THREAD_SUDDEN::create();
    if (addVoiceThread(node))
        return (int)node->mId;
    return -1;
}
// Asks for the voice channel for priority `a`. Fails (0) while voices are off or a
// node with a higher priority is playing. On a node with the same priority, `b` == 1
// fails and `b` == 0 ends that node. Nodes with a lower priority are ended. Returns 1
// when the channel is free.
int cf::CCharVoiceMan::dispatchById(int a, int b) {
    if (spCharVoiceMan->mActive == 0)
        return 0;

    cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead;
    if (node != 0) {
        while (node != 0) {
            if (node->isActive()) {
                if (node->GetPriority() < a)
                    return 0;
            }
            node = node->mNext;
        }

        node = spCharVoiceMan->mNodeHead;
        while (node != 0) {
            if (node->isActive()) {
                if (node->GetPriority() == a) {
                    if (b == 1)
                        return 0;
                    if (b == 0)
                        node->PlayThreadVoice();
                }
            }
            node = node->mNext;
        }

        node = spCharVoiceMan->mNodeHead;
        while (node != 0) {
            if (node->isActive()) {
                if (a < node->GetPriority())
                    node->PlayThreadVoice();
            }
            node = node->mNext;
        }
    }
    return 1;
}
// Ring-buffer allocate `size` bytes from CCharVoiceMan's 0x200-byte arena
// [head mAllocOffset / tail mHeadOffset]; returns 0 if full or the flag/cooldown
// gates are active.
u8* cf::CCharVoiceMan::allocVoiceArena(int size) {
    if (gmGameFlags & 0x10000000)
        return 0;
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (m->mPaused != 0)
        return 0;
    if ((int)m->mAllocOffset < (int)m->mHeadOffset) {
        // Linear region still free before the tail.
        if ((int)m->mHeadOffset - (int)m->mAllocOffset < size)
            return 0;
        m->mAllocOffset = (int)m->mAllocOffset + size;
        return spCharVoiceMan->mArena + spCharVoiceMan->mAllocOffset - size;
    }
    // Wrapped: space up to the 0x200 limit, else restart at the buffer base.
    if (0x200 - (int)m->mAllocOffset < size) {
        if ((int)m->mHeadOffset < size)
            return 0;
        m->mAllocOffset = size;
        return spCharVoiceMan->mArena;
    }
    m->mAllocOffset = (int)m->mAllocOffset + size;
    return spCharVoiceMan->mArena + spCharVoiceMan->mAllocOffset - size;
}
unsigned int cf::CCharVoiceMan::makeVoiceEventId(unsigned int value) {
    unsigned int counter = sVoiceEventIdCounter;
    sVoiceEventIdCounter = counter + 1;
    return (counter << 16) | (value & 0xFFFF);
}
// The playing node with an id, or null.
static __inline cf::CVS_THREAD* FindVoiceNodeById(u32 id) {
    cf::CVS_THREAD* node;
    for (node = spCharVoiceMan->mNodeHead; node != 0; node = node->mNext) {
        if (!node->isActive())
            continue;
        if (id == node->mId)
            return node;
    }
    // Not found: the loop-exit path nulls the node; the found jump keeps it.
    return 0;
}

// Runs the handler of the playing node with an id.
void cf::CCharVoiceMan::playNodeById(u32 arg) {
    cf::CVS_THREAD* node;
    if (spCharVoiceMan == 0)
        return;
    node = FindVoiceNodeById(arg);
    if (node != 0)
        node->PlayThreadVoice();
}
int cf::CCharVoiceMan::forwardNodeCall(u32 nodeId, cf::CfObjectMove* voice, int flag) {
    cf::CVS_THREAD* node = FindVoiceNodeById(nodeId);
    if (node == 0)
        return 0;
    return node->PlayVoice(voice, flag);
}
int cf::CVS_THREAD::PlayVoice(cf::CfObjectMove* voice, int voiceId) { return 0; }
// Whether the node with an id is still playing.
int cf::CCharVoiceMan::isNodeActive(u32 arg) {
    cf::CVS_THREAD* node = FindVoiceNodeById(arg);
    if (node == 0)
        return 0;
    return node->isThreadVoiceActive();
}
// Factory tick: if the incoming actor is in an interact/battle state (any of
// bits 0x2/0x4/0x8 at +0x64), broadcast to every matching type of voice node.
void cf::CCharVoiceMan::FactoryEvent2(cf::CfObject* actor) {
    cf::CCharVoiceMan* man = this;
    u32 flags = actor->mKindFlags;
    if (!(flags & 0x2) && !(flags & 0x8) && !(flags & 0x4))
        return;
    cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead;
    while (node != 0) {
        if (node->isActive())
            node->DetachThreadVoice((cf::CfObjectMove*)actor);
        node = node->mNext;
    }
}

// Whether the gauges of the current player and its target allow a character voice.
int cf::CCharVoiceMan::checkBattleGauge() {
    if ((int)cf::CBattleManager::getInstance()->mActorList3.size() <= 0)
        return 0;

    cf::CfObjectActor* actor = getPlayerActor(0);
    if (actor == 0)
        return 0;

    cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(findObjectById(actor->CObjectParam_getTargetId()));
    if (other == 0)
        return 0;
    if (!(other->mKindFlags & cf::CfObject::KIND_ENE))
        return 0;

    int diff = actor->getLevel() - 3;
    if ((int)other->getLevel() < diff)
        return 0;

    if (0.5f < other->getHpRatio())
        return 0;

    cf::CfObjectActor* arr[3];
    cf::CfObjectActor** it;
    int cnt;
    int i;
    if ((cnt = collectIdleVoices(arr, 3, 0)) <= 1)
        return 0;
    float limit = 0.5f;
    for (it = arr, i = 0; i < cnt; i++) {
        cf::CfObjectActor* obj = *it;
        if (obj->getHpRatio() < limit)
            return 0;
        ++it;
    }
    return 1;
}
