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
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "kyoshin/CTutorialList.hpp"
#include "kyoshin/BattleGaugeTierVoiceGate.hpp"
#include <decomp.h>
#include "kyoshin/cfsys/CfObjectImplPc.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

namespace cf{
    CCharVoiceMan::CCharVoiceMan(){
        mAllocOffset = 0;
        mHeadOffset = 0;
        mNodeHead = nullptr;
        mNodeTail = nullptr;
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
        CfObjectManager* classPtr = getInstance();
        classPtr->registerFactoryEvent(this);
    }

    CCharVoiceMan::~CCharVoiceMan(){
        CfObjectManager* classPtr = getInstance();
        classPtr->unlinkFactory(this);
    }
}

cf::CCharVoiceMan* spCharVoiceMan; // CCharVoiceMan singleton
u32 sVoiceEventIdCounter; // global character-voice counter

// The actor of a party slot. name-guess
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
inline void cf::CCharVoiceMan::flushNodes() {
    cf::CVS_THREAD* node = mNodeHead;
    while (node != nullptr) {
        if (node->isActive())
            node->EndThread();
        node = node->mNext;
    }
    mNodeHead = nullptr;
    mNodeTail = nullptr;
    mAllocOffset = 0;
    mHeadOffset = 0;
}
// Ends all voices.
void cf::CCharVoiceMan::flushAll() {
    cf::CCharVoiceMan* m = spCharVoiceMan;
    m->mPaused = 0;
    m->flushNodes();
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
inline void cf::CCharVoiceMan::appendNode(cf::CVS_THREAD* node) {
    cf::CVS_THREAD* tail = mNodeTail;
    if (tail != nullptr)
        tail->mNext = node;
    if (mNodeHead == nullptr) {
        mNodeHead = node;
        mHeadOffset = (u8*)node - mArena;
    }
    mNodeTail = node;
}
// Appends a node to the voice list; false when there is no node.
static inline bool addVoiceThread(cf::CVS_THREAD* node) {
    cf::CVS_THREAD* tail;
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (node == nullptr)
        return false;
    tail = m->mNodeTail;
    if (tail != nullptr)
        tail->mNext = node;
    if (m->mNodeHead == nullptr) {
        m->mNodeHead = node;
        m->mHeadOffset = (u8*)node - m->mArena;
    }
    m->mNodeTail = node;
    return true;
}

// Battle voice auto-talk: resolve the talking actor and the current player,
// then fire. A failed status test keeps the pending flag set so the talk is
// retried next frame.
inline void cf::CCharVoiceMan::updateAutoTalk() {
    if (mAutoTalkPending == 0)
        return;
    cf::CfObjectActor* src = findLivingMember(1);
    cf::CfObjectActor* player = getPlayerActor(0);
    if (src != nullptr && player != nullptr) {
        if (!src->hasActorStatus(cf::ACTOR_STATE_BATTLE))
            return;
        if (!(gmGameFlags & GAME_FLAG_EVENT))
            playGatedBattleVoice(player, 0xbb9, 0x14);
    }
    mAutoTalkPending = 0;
}

// Main per-frame character-voice tick. Flush the level-thread list on a
// presentation pause, then run every gate (battle count, party gauge, field
// id, per-player flags and random gauges) that can enqueue a voice node.
void cf::CCharVoiceMan::tick(){
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (m->mNodeHead != nullptr && (gmGameFlags & GAME_FLAG_VOICE_EVENT)) {
        // Presentation pause: play out and drop every queued node.
        m->mPaused = 0;
        m->flushNodes();
    }
    m->mPendingVoice = 0;
    if (m->mPaused == 0) {
        bool ge;
        // Battle-participant count changed: gate a frequency voice node.
        int oldCount = m->mPrevBattleCount;
        int count = cf::CBattleManager::getInstance()->mEnemyActors.size();
        m->mPrevBattleCount = count;
        if (count != oldCount && !(m->mVoiceTimer < 150.0f) &&
            !(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CVS_THREAD* node = selectEhpVoicePair(count, oldCount);
            if (node != nullptr)
                m->appendNode(node);
        }

        // Battle-participant play-gate: resolve the current player to a
        // battle object and, if its browse gate passes, voice the pending
        // action source (mPendingActionId) as a node.
        if (!(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CfObjectPc* br = getCfObjectPc(cf::CfGameManager::getPlayer(0));
            if (br != nullptr) {
                cf::CfObjectImpl* edge = br->mImpl;
                if (edge != nullptr && !edge->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL)) {
                    if (m->mPendingActionId != 0) {
                        cf::CfObjectActor* src = getObjectActor(findObjectById((BOOL)m->mPendingActionId));
                        if (src != nullptr) {
                            cf::CVS_THREAD* node = playBattleBeginVoice(src);
                            if (node != nullptr)
                                m->appendNode(node);
                        }
                    }
                    m->mPendingActionId = 0;
                }
            }
        }

        // Party-gauge rising edge: enqueue a levelled voice node.
        u8 oldGauge = m->mGaugeState;
        m->mGaugeState = (u8)m->checkBattleGauge();
        if (oldGauge == 0 && m->mGaugeState != 0 && !(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_MAIN::create(1);
            if (node != nullptr)
                m->appendNode(node);
        }

        // Interact/battle voice: probe the top gauges and enqueue on rising edge.
        u8 oldInteract = m->mInteractState;
        cf::CBattleManager* battle = cf::CBattleManager::getInstance();
        int icount = battle->mEnemyActors.size();
        int iresult;
        cf::CfObjectActor* arr2[3];
        if (icount <= 0) {
            iresult = 0;
        } else {
            int n = collectLivingMembers(arr2, 3, nullptr);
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
        if (oldInteract == 0 && m->mInteractState != 0 && !(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_MAIN::create(0);
            if (node != nullptr)
                m->appendNode(node);
        }

        // While the story is between 0x109 and 0x115.
        int phase = cf::CfGameManager::getStoryProgress();
        if (0x108 < phase && 0x116 > phase && ((1 << (gmMapId - 1)) & 0xFE00))
            m->mFieldFlag = 1;

        m->updateAutoTalk();

        // No battle participants and the flag is clear: rolling gauge node.
        if (m->mBattleActive != 0) {
            if ((int)cf::CBattleManager::getInstance()->mEnemyActors.size() <= 0 &&
                !(gmGameFlags & GAME_FLAG_EVENT)) {
                float g = m->mVoiceTimer;
                float timerRatio = g / 1800.0f;
                ge = (3.0f <= timerRatio);
                m->mVoiceTimer = 0.0f;
                cf::CVS_THREAD* spNode;
                if (ml::math::mtRand(0x64) >= 5 ||
                    ((spNode = cf::CVS_THREAD_BATTLE_END_SP::create()) == nullptr
                         ? false
                         : (m->appendNode(spNode), true)) == false) {
                    cf::CVS_THREAD* endNode = cf::CVS_THREAD_BATTLE_END::create((int)ge);
                    if (endNode != nullptr)
                        m->appendNode(endNode);
                }
            }
        }
        m->mBattleActive = 0;

        // Run the handlers of all nodes, then drop finished nodes from the front of
        // the list.
        if (m->mNodeHead != nullptr && !(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CVS_THREAD* cur = m->mNodeHead;
            while (cur != nullptr) {
                cur->runHandler();
                cur = cur->mNext;
            }
            cf::CVS_THREAD* head;
            while ((head = m->mNodeHead) != nullptr) {
                if (head->isActive())
                    break;
                if (m->mNodeHead != nullptr) {
                    cf::CVS_THREAD* nxt = m->mNodeHead->mNext;
                    if (nxt != nullptr) {
                        m->mNodeHead = nxt;
                        m->mHeadOffset = (u8*)nxt - m->mArena;
                    } else {
                        m->mNodeHead = nullptr;
                        m->mNodeTail = nullptr;
                        m->mAllocOffset = 0;
                        m->mHeadOffset = 0;
                    }
                }
            }
        }

        // Passive cell count: accumulate every tick unless the flag blocks it.
        if (!(gCfTPlayClockFlags & PLAY_CLOCK_PAUSED) && !(gmGameFlags & GAME_FLAG_EVENT))
            m->mVoiceTimer += 1.0f;
    }
}
// Character 1 talks to himself after one of the actions 0x10 to 0x17: always the first time, later 15 times out of 100.
void cf::CCharVoiceMan::checkAutoTalk(cf::CfObjectActor* actor) {
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC))
        return;
    if (actor->mDataIndex != cf::CHARA_SHULK)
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
    cf::CVisionSub* bs = cf::CBattleManager::getInstance()->getActiveVision();
    if (bs != nullptr) {
        if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
            if (a != nullptr && b != nullptr) {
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
    if (spCharVoiceMan != nullptr) {
        delete spCharVoiceMan;
        spCharVoiceMan = nullptr;
    }
}
// Sets whether the voices are paused, and ends those that can be ended.
void cf::CCharVoiceMan::releaseVoices(u8 flag) {
    spCharVoiceMan->mPaused = flag;
    cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead;
    while (node != nullptr) {
        if (node->isActive() && node->IsReleasable())
            node->releaseThreadVoice();
        node = node->mNext;
    }
}
bool cf::CVS_THREAD::IsReleasable() { return true; }
// If the actor is in battle and its state checks pass, find the voice action of its
// target and play a battle or level voice.
int cf::CfObjectActor::tryPlayCharVoice() {
    if (!(this->mKindFlags & cf::CfObject::KIND_PC))
        return 0;
    if (this->isDead())
        return 0;
    if (this->mDataIndex != cf::CHARA_SHULK)
        return 0;
    // Only while the status 0xCF or 0xD0 is active.
    if (!this->isStatusActive(cf::BATTLE_STATUS_PIERCE_ARMOUR) && !this->isStatusActive(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR))
        return 0;
    u32 moveRes = this->getTargetId();
    cf::CfObjectActor* target = getObjectActor(findObjectById((BOOL)moveRes));
    if (target == nullptr)
        return 0;
    if (target->mDataIndex != 0x10c)
        return 0;
    playGatedBattleVoice(this, 0xfa5, 0x14);
    return 1;
}
void cf::CCharVoiceMan::clearFieldFlag() {
    if (spCharVoiceMan != nullptr)
        spCharVoiceMan->mFieldFlag = 0;
}
// Register a freshly-created sound node, then clear byte 0x22C. The engaged
// pair is passed by CVision but not used.
void cf::CCharVoiceMan::pushFreshSoundNode(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    cf::CVS_THREAD* node = playVisionBreakVoice();
    addVoiceThread(node);
    spCharVoiceMan->mPendingActorId = 0;
}
// Append a freshly-created sound node to the manager's voice-event list.
void cf::CCharVoiceMan::pushVisionTellNode(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    cf::CVS_THREAD* node = cf::CVS_THREAD_VISION_TELL::create(actor, target);
    addVoiceThread(node);
}
// Resolve a pending voice-action id (from the manager's 0x22C holder) and
// enqueue an action node plus a clear node, if the arguments are non-null.
void cf::CCharVoiceMan::enqueuePendingActionVoice(int phase, cf::CfObjectActor* actor, cf::CfObjectActor* other) {
    if (actor == nullptr) {
        u32 pending = spCharVoiceMan->mPendingActorId;
        if (pending != 0)
            actor = getObjectActor(findObjectById((BOOL)pending));
    }
    if (actor != nullptr) {
        cf::CVS_THREAD* node = cf::CVS_THREAD_VISION_BREAK::create(actor, phase);
        addVoiceThread(node);
    }
    if (other != nullptr) {
        cf::CVS_THREAD* node = playBattleVoice32(other);
        addVoiceThread(node);
    }
}
// Player-voice enqueue: if the actor's battle move-base resolves to a live
// battle actor, construct a battle-begin node and append it to the list.
void cf::CCharVoiceMan::enqueueBattleBeginVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    u32 moveRes = actor->getTargetId();
    cf::CfObjectActor* target = static_cast<cf::CfObjectActor*>(findObjectById((BOOL)moveRes));
    if (target == nullptr)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_BEGIN::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::latchPendingVoiceId(cf::CfObjectActor* actor) {
    if (isBattleBeginVoiceBit(actor)) {
        spCharVoiceMan->mPendingActionId = actor->mObjectId;
    }
}
// Enqueue a break-freq node [chainVoiceLifetimeHandler(target,flag)] and a
// party-gauge node [playBattleVoice12C(target,attacker,flag)] onto the listener
// list (unless paused).
void cf::CCharVoiceMan::enqueueBreakAndGaugeVoice(cf::CfObjectActor* target, cf::CfObjectActor* attacker,
                                                        int flag) {
    if (gmGameFlags & GAME_FLAG_EVENT)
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
        if (gmGameFlags & GAME_FLAG_EVENT)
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
    if (gmGameFlags & GAME_FLAG_EVENT)
        return -1;
    cf::CVS_THREAD* node = playFaintVoice(actor);
    if (addVoiceThread(node))
        return (int)node->mId;
    return -1;
}
// Battle/interact pending-voice hook: on the first pass run the state probe
// (CfObjectActor::tryPlayCharVoice); if it fires, set mBattleVoiceLatched so later passes fall through
// to the plain battle-voice node enqueue instead.
void cf::CCharVoiceMan::hookPendingBattleVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    if (spCharVoiceMan->mBattleVoiceLatched == 0) {
        if (actor->tryPlayCharVoice() != 0) {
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
    if (gmGameFlags & GAME_FLAG_EVENT)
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
    if (!(gmGameFlags & GAME_FLAG_EVENT)) {
        if (actor == cf::CfGameManager::getPlayer(0)) {
            spCharVoiceMan->mPcVoiceCount = 0;
        }
    }
}
// If both actors are flagged and luck holds, enqueue a battle-voice event.
void cf::CCharVoiceMan::playPairVoice(cf::CfObjectActor* actor, cf::CfObjectActor* other) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    if ((actor->mKindFlags & cf::CfObject::KIND_PC) == 0)
        return;
    if ((other->mKindFlags & cf::CfObject::KIND_ENE) == 0)
        return;
    float f = spCharVoiceMan->mVoiceTimer / 30.0f;
    if (30.0f < f)
        return;
    if (ml::math::mtRand(0x64) >= 0x32)
        return;
    cf::CfObjectActor* player = getPlayerActor(0);
    if (player != nullptr)
        playGatedBattleVoice(player, 0x899, 0x118);
}
void cf::CCharVoiceMan::enqueueDamageVoice(cf::CfObjectActor* actor, cf::CfObjectActor* other, int value) {
    if (gmGameFlags & GAME_FLAG_EVENT)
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
void cf::CCharVoiceMan::enqueueHurtVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BUF::create(actor, target, move);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueBattleEventVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BUF::create(actor, target, move);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueGaugeClampVoice(cf::CfObjectActor* actor, int level, int prev) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    if (level != prev && prev < level) {
        cf::CVS_THREAD* node = cf::CVS_THREAD_TENSION_UP::create(actor, level);
        addVoiceThread(node);
    }
}
// Append a freshly constructed sound node to the voice-event list.
void cf::CCharVoiceMan::enqueuePartyGageVoice(int a, int b) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_PARTY_GAGE::create(a, b);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueCtrlActVoiceA(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_FAINT::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueCtrlActVoiceB(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_DOWN::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueGaugeResultVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_REVIVE::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueCtrlActVoiceC(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_HAGE::create(actor, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueOrderVoice0() {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(0);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueOrderVoice1() {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(1);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueOrderVoice2() {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(2);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueGaugePairVoice(cf::CfObjectActor* owner, f32 cur, f32 prev) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = BattleGaugeTierVoiceGate(owner, cur, prev);
    addVoiceThread(node);
}
// If the character-voice-disable flag is clear, flag the manager's byte 0x229.
void cf::CCharVoiceMan::flagPendingVoice() {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    spCharVoiceMan->mPendingVoice = 1;
}
void cf::CCharVoiceMan::flushPendingActorVoice(cf::CfObjectActor* actor) {
    if (!(gmGameFlags & GAME_FLAG_EVENT)) {
        if (spCharVoiceMan->mPendingVoice != 0) {
            cf::CVS_THREAD* node = playEhpStartVoice(actor);
            addVoiceThread(node);
        }
    }
}
void cf::CCharVoiceMan::resetAndAppend() {
    const float reset = 0.0f;
    spCharVoiceMan->mVoiceTimer = reset;
    spCharVoiceMan->mPcVoiceCount = 0;
    spCharVoiceMan->mBattleVoiceLatched = 0;
    spCharVoiceMan->mBattleActive = 0;
    cf::CVS_THREAD* node = requestOrderConfigVoice();
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (node != nullptr) {
        cf::CVS_THREAD* tail = m->mNodeTail;
        if (tail != nullptr)
            tail->mNext = node;
        if (m->mNodeHead == nullptr) {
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
    int count = bm->mPartyActors.size();
    if (count > 0 && !(gmGameFlags & GAME_FLAG_EVENT)) {
        spCharVoiceMan->mBattleActive = 1;
    }
}


// Play a level-up-style character voice: resolve the actor id -> voice action,
// and enqueue a fresh HP-thread node (re-checking the presentation flag).
void cf::CCharVoiceMan::playLevelUpVoice(int id) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CfObjectActor* owner = getObjectActor(findObjectById(id));
    if (owner == nullptr)
        return;
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playHpVoice(owner);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueDownedActorVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = PlayRandomVoice(actor);
    addVoiceThread(node);
}
// Enqueue a frequency-voice node [FindThreadVoiceNode] and a level-up node
// [playBattleVoiceA0(actor)] onto the manager's event list (unless paused).
void cf::CCharVoiceMan::enqueueFreqAndLevelVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = FindThreadVoiceNode(actor);
    addVoiceThread(node);
    node = playBattleVoiceA0(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueuePcStateVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playTutorialVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueuePcActionVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playPlayerHpVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueArtsVoice(cf::CfObjectActor* actor, s32 artsSlot) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = ReviveVxInitVoice6E(actor, artsSlot);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueItemVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = ReviveVxInitVoice3C(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueTargetChangeVoice(cf::CfObjectActor* actor, u32 oldTargetId, u32 newTargetId) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playTargetChangeVoice(actor, oldTargetId, newTargetId);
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
    if (node != nullptr) {
        while (node != nullptr) {
            if (node->isActive()) {
                if (node->GetPriority() < a)
                    return 0;
            }
            node = node->mNext;
        }

        node = spCharVoiceMan->mNodeHead;
        while (node != nullptr) {
            if (node->isActive()) {
                if (node->GetPriority() == a) {
                    if (b == 1)
                        return 0;
                    if (b == 0)
                        node->EndThread();
                }
            }
            node = node->mNext;
        }

        node = spCharVoiceMan->mNodeHead;
        while (node != nullptr) {
            if (node->isActive()) {
                if (a < node->GetPriority())
                    node->EndThread();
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
    if (gmGameFlags & GAME_FLAG_VOICE_EVENT)
        return nullptr;
    if (spCharVoiceMan->mPaused != 0)
        return nullptr;
    if ((int)spCharVoiceMan->mAllocOffset < (int)spCharVoiceMan->mHeadOffset) {
        // Linear region still free before the tail.
        if ((int)spCharVoiceMan->mHeadOffset - (int)spCharVoiceMan->mAllocOffset < size)
            return nullptr;
        spCharVoiceMan->mAllocOffset = (int)spCharVoiceMan->mAllocOffset + size;
        return spCharVoiceMan->mArena + spCharVoiceMan->mAllocOffset - size;
    }
    // Wrapped: space up to the 0x200 limit, else restart at the buffer base.
    if (0x200 - (int)spCharVoiceMan->mAllocOffset < size) {
        if ((int)spCharVoiceMan->mHeadOffset < size)
            return nullptr;
        spCharVoiceMan->mAllocOffset = size;
        return spCharVoiceMan->mArena;
    }
    spCharVoiceMan->mAllocOffset = (int)spCharVoiceMan->mAllocOffset + size;
    return spCharVoiceMan->mArena + spCharVoiceMan->mAllocOffset - size;
}
unsigned int cf::CCharVoiceMan::makeVoiceEventId(unsigned int value) {
    unsigned int counter = sVoiceEventIdCounter;
    sVoiceEventIdCounter = counter + 1;
    return (counter << 16) | (value & 0xFFFF);
}
// The playing node with an id, or null.
static __inline cf::CVS_THREAD* FindVoiceNodeById(u32 id) {
    for (cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead; node != nullptr; node = node->mNext) {
        if (!node->isActive())
            continue;
        if (id == node->mId)
            return node;
    }
    // Not found: the loop-exit path nulls the node; the found jump keeps it.
    return nullptr;
}

// Runs the handler of the playing node with an id.
void cf::CCharVoiceMan::playNodeById(u32 id) {
    if (spCharVoiceMan == nullptr)
        return;
    cf::CVS_THREAD* node = FindVoiceNodeById(id);
    if (node != nullptr)
        node->EndThread();
}
int cf::CCharVoiceMan::forwardNodeCall(u32 nodeId, cf::CfObjectMove* voice, int flag) {
    cf::CVS_THREAD* node = FindVoiceNodeById(nodeId);
    if (node == nullptr)
        return 0;
    return node->PlayVoice(voice, flag);
}
int cf::CVS_THREAD::PlayVoice(cf::CfObjectMove* voice, int voiceId) { return 0; }
// Whether the node with an id is still playing.
bool cf::CCharVoiceMan::isNodeActive(u32 id) {
    cf::CVS_THREAD* node = FindVoiceNodeById(id);
    if (node == nullptr)
        return false;
    return node->isThreadVoiceActive();
}
// Lets every voice forget the object.
void cf::CCharVoiceMan::FactoryEvent2(cf::CfObject* actor) {
    u32 flags = actor->mKindFlags;
    if (!(flags & cf::CfObject::KIND_PC) && !(flags & cf::CfObject::KIND_NPC) && !(flags & cf::CfObject::KIND_ENE))
        return;
    cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead;
    while (node != nullptr) {
        if (node->isActive())
            node->DetachThreadVoice((cf::CfObjectMove*)actor);
        node = node->mNext;
    }
}

// Whether the gauges of the current player and its target allow a character voice.
int cf::CCharVoiceMan::checkBattleGauge() {
    if ((int)cf::CBattleManager::getInstance()->mEnemyActors.size() <= 0)
        return 0;

    cf::CfObjectActor* actor = getPlayerActor(0);
    if (actor == nullptr)
        return 0;

    cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(findObjectById(actor->getTargetId()));
    if (other == nullptr)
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
    if ((cnt = collectLivingMembers(arr, 3, nullptr)) <= 1)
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
