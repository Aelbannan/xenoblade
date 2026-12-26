#include "kyoshin/cf/chain/CChainEffect.hpp"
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
#include "kyoshin/cf/voice/cvsys/TpVoice.hpp"
#include <decomp.h>
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"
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
        mBattleFrames = 0.0f;
        mEnemyCount = 0;
        mIsWinning = 0;
        mIsInTrouble = 0;
        mStoryLinePending = 0;
        mMonadoArtsPending = 0;
        mPlayerMisses = 0;
        mEscapePressed = 0;
        mBattleWon = 0;
        mVisionBreakerId = 0;
        mBattleBeginEnemyId = 0;
        CfObjectManager* classPtr = getInstance();
        classPtr->registerFactoryEvent(this);
    }

    CCharVoiceMan::~CCharVoiceMan(){
        CfObjectManager* classPtr = getInstance();
        classPtr->unlinkFactory(this);
    }
}

cf::CCharVoiceMan* spCharVoiceMan;
u32 sVoiceEventIdCounter; // for CCharVoiceMan::makeVoiceEventId

// The actor of a party slot. name-guess
static inline cf::CfObjectActor* getPlayerActor(int index) {
    return static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(index));
}

void cf::CCharVoiceMan::create() {
    mtl::ALLOC_HANDLE handle = gmScene->getAllocHandle();
    cf::CCharVoiceMan* man = new (handle) cf::CCharVoiceMan();
    spCharVoiceMan = man;
    sVoiceEventIdCounter = 0;
}
// Ends all threads and empties the list.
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
    spCharVoiceMan->mBattleFrames = 0.0f;
    spCharVoiceMan->mEnemyCount = 0;
    spCharVoiceMan->mIsWinning = 0;
    spCharVoiceMan->mIsInTrouble = 0;
    spCharVoiceMan->mMonadoArtsPending = 0;
    spCharVoiceMan->mPlayerMisses = 0;
    spCharVoiceMan->mEscapePressed = 0;
    spCharVoiceMan->mBattleWon = 0;
    spCharVoiceMan->mVisionBreakerId = 0;
    spCharVoiceMan->mBattleBeginEnemyId = 0;
}

// Appends a thread to the list.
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
// The same for a thread that may be null; false when it is.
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

// The player character comments on the art of the Monado once the action of Shulk is over; tries again until then.
inline void cf::CCharVoiceMan::updateMonadoArtsVoice() {
    if (mMonadoArtsPending == 0)
        return;
    cf::CfObjectActor* shulk = findLivingMember(cf::CHARA_SHULK);
    cf::CfObjectActor* player = getPlayerActor(0);
    if (shulk != nullptr && player != nullptr) {
        if (!shulk->hasActorStatus(cf::ACTOR_STATE_BATTLE))
            return;
        if (!(gmGameFlags & GAME_FLAG_EVENT))
            playMemberVoice(player, 0xbb9, 0x14);
    }
    mMonadoArtsPending = 0;
}

// Once per frame: looks for events in the battle that nobody reports, and runs the threads.
void cf::CCharVoiceMan::tick(){
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (m->mNodeHead != nullptr && (gmGameFlags & GAME_FLAG_VOICE_EVENT)) {
            m->mPaused = 0;
        m->flushNodes();
    }
    m->mEscapePressed = 0;
    if (m->mPaused == 0) {
        bool wasLong;
        // The number of enemies changed, five seconds or more after the start.
        int oldCount = m->mEnemyCount;
        int count = cf::CBattleManager::getInstance()->mEnemyActors.size();
        m->mEnemyCount = count;
        if (count != oldCount && !(m->mBattleFrames < 150.0f) &&
            !(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CVS_THREAD* node = playEnemyCountVoice(count, oldCount);
            if (node != nullptr)
                m->appendNode(node);
        }

        // The enemy says its first line as soon as the player has control.
        if (!(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CfObjectPc* pc = getCfObjectPc(cf::CfGameManager::getPlayer(0));
            if (pc != nullptr) {
                cf::CfObjectImpl* impl = pc->mImpl;
                if (impl != nullptr && !impl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL)) {
                    if (m->mBattleBeginEnemyId != 0) {
                        cf::CfObjectActor* enemy = getObjectActor(findObjectById((BOOL)m->mBattleBeginEnemyId));
                        if (enemy != nullptr) {
                            cf::CVS_THREAD* node = playEnemyBattleBeginVoice(enemy);
                            if (node != nullptr)
                                m->appendNode(node);
                        }
                    }
                    m->mBattleBeginEnemyId = 0;
                }
            }
        }

        // The battle begins to go well.
        u8 wasWinning = m->mIsWinning;
        m->mIsWinning = (u8)m->isBattleGoingWell();
        if (wasWinning == 0 && m->mIsWinning != 0 && !(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_MAIN::create(1);
            if (node != nullptr)
                m->appendNode(node);
        }

        // The party gets into trouble: all living members are below half of their HP.
        u8 wasInTrouble = m->mIsInTrouble;
        cf::CBattleManager* battle = cf::CBattleManager::getInstance();
        int enemyCount = battle->mEnemyActors.size();
        int isInTrouble;
        cf::CfObjectActor* members[3];
        if (enemyCount <= 0) {
            isInTrouble = 0;
        } else {
            int n = collectLivingMembers(members, 3, nullptr);
            if (n <= 1) {
                isInTrouble = 0;
            } else {
                float limit = 0.5f;
                int i = 0;
                cf::CfObjectActor** it = members;
                while (i < n) {
                    if (limit <= (*it)->getHpRatio()) {
                        isInTrouble = 0;
                        goto checked;
                    }
                    ++it;
                    ++i;
                }
                isInTrouble = 1;
            }
        }
checked:
        m->mIsInTrouble = (u8)isInTrouble;
        if (wasInTrouble == 0 && m->mIsInTrouble != 0 && !(gmGameFlags & GAME_FLAG_EVENT)) {
            cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_MAIN::create(0);
            if (node != nullptr)
                m->appendNode(node);
        }

        // On some maps while the story is between 0x109 and 0x115.
        int story = cf::CfGameManager::getStoryProgress();
        if (0x108 < story && 0x116 > story && ((1 << (gmMapId - 1)) & 0xFE00))
            m->mStoryLinePending = 1;

        m->updateMonadoArtsVoice();

        // The battle is won: sometimes a special conversation, otherwise the usual lines.
        if (m->mBattleWon != 0) {
            if ((int)cf::CBattleManager::getInstance()->mEnemyActors.size() <= 0 &&
                !(gmGameFlags & GAME_FLAG_EVENT)) {
                float frames = m->mBattleFrames;
                float minutes = frames / 1800.0f;
                wasLong = (3.0f <= minutes);
                m->mBattleFrames = 0.0f;
                cf::CVS_THREAD* spNode;
                if (ml::math::mtRand(0x64) >= 5 ||
                    ((spNode = cf::CVS_THREAD_BATTLE_END_SP::create()) == nullptr
                         ? false
                         : (m->appendNode(spNode), true)) == false) {
                    cf::CVS_THREAD* endNode = cf::CVS_THREAD_BATTLE_END::create((int)wasLong);
                    if (endNode != nullptr)
                        m->appendNode(endNode);
                }
            }
        }
        m->mBattleWon = 0;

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

        if (!(gCfTPlayClockFlags & PLAY_CLOCK_PAUSED) && !(gmGameFlags & GAME_FLAG_EVENT))
            m->mBattleFrames += 1.0f;
    }
}
// Shulk used an art of the Monado (action 0x10 to 0x17), and somebody comments on it: always the first time, later 15
// times out of 100.
void cf::CCharVoiceMan::noteMonadoArts(cf::CfObjectActor* actor) {
    cf::CCharVoiceMan* m = spCharVoiceMan;
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC))
        return;
    if (actor->mDataIndex != cf::CHARA_SHULK)
        return;
    int actionNo = actor->mTarget[0]->mInput->mActionNo;
    if (actionNo < 0x10)
        return;
    if (actionNo > 0x17)
        return;
    {
        int bit = actionNo + 0x3508;
        if (getGameFlag(bit) == 0 || ml::math::mtRand(0x64) < 0xF)
            m->mMonadoArtsPending = 1;
        setGameFlag(bit, 1);
    }
}
// `attacker` made a move against the attacker or the victim of the vision: a change of the vision is thanks to him.
void cf::CCharVoiceMan::noteVisionBreaker(cf::CfObjectActor* attacker, cf::CfObjectActor* target) {
    cf::CCharVoiceMan* m = spCharVoiceMan;
    cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
    if (vision != nullptr) {
        if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
            if (attacker != nullptr && target != nullptr) {
                u32 attackerId = attacker->mObjectId;
                u32 targetId = target->mObjectId;
                if (targetId == vision->mActorId || targetId == vision->mTargetId)
                    m->mVisionBreakerId = attackerId;
            }
        }
    }
}
void cf::CCharVoiceMan::destroy() {
    if (spCharVoiceMan != nullptr) {
        delete spCharVoiceMan;
        spCharVoiceMan = nullptr;
    }
}
// Sets whether new threads are refused, and stops the voices that play now.
void cf::CCharVoiceMan::setVoicePause(u8 paused) {
    spCharVoiceMan->mPaused = paused;
    cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead;
    while (node != nullptr) {
        if (node->isActive() && node->IsReleasable())
            node->releaseThreadVoice();
        node = node->mNext;
    }
}
bool cf::CVS_THREAD::IsReleasable() { return true; }
// Shulk, whose Monado pierces armour, cannot hurt enemy 0x10C. Whether the line was tried.
int cf::CfObjectActor::tryPlayPierceArmourVoice() {
    if (!(this->mKindFlags & cf::CfObject::KIND_PC))
        return 0;
    if (this->isDead())
        return 0;
    if (this->mDataIndex != cf::CHARA_SHULK)
        return 0;
    if (!this->isStatusActive(cf::BATTLE_STATUS_PIERCE_ARMOUR) && !this->isStatusActive(cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR))
        return 0;
    u32 targetId = this->getTargetId();
    cf::CfObjectActor* target = getObjectActor(findObjectById((BOOL)targetId));
    if (target == nullptr)
        return 0;
    if (target->mDataIndex != 0x10c)
        return 0;
    playMemberVoice(this, 0xfa5, 0x14);
    return 1;
}
void cf::CCharVoiceMan::clearStoryLine() {
    if (spCharVoiceMan != nullptr)
        spCharVoiceMan->mStoryLinePending = 0;
}
// Shulk sees a vision. The two actors are not used.
void cf::CCharVoiceMan::enqueueVisionStartVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    cf::CVS_THREAD* node = playVisionStartVoice();
    addVoiceThread(node);
    spCharVoiceMan->mVisionBreakerId = 0;
}
// `actor` tells `target` about the vision.
void cf::CCharVoiceMan::enqueueVisionTellVoice(cf::CfObjectActor* actor, cf::CfObjectActor* target) {
    cf::CVS_THREAD* node = cf::CVS_THREAD_VISION_TELL::create(actor, target);
    addVoiceThread(node);
}
// The vision changed: a line of the one who did it (`actor`, or the last one who made a move that concerns it) and one
// of the enemy.
void cf::CCharVoiceMan::enqueueVisionBreakVoice(int change, cf::CfObjectActor* actor, cf::CfObjectActor* enemy) {
    if (actor == nullptr) {
        u32 breakerId = spCharVoiceMan->mVisionBreakerId;
        if (breakerId != 0)
            actor = getObjectActor(findObjectById((BOOL)breakerId));
    }
    if (actor != nullptr) {
        cf::CVS_THREAD* node = cf::CVS_THREAD_VISION_BREAK::create(actor, change);
        addVoiceThread(node);
    }
    if (enemy != nullptr) {
        cf::CVS_THREAD* node = playEnemyVisionBreakVoice(enemy);
        addVoiceThread(node);
    }
}
// The player attacks his target.
void cf::CCharVoiceMan::enqueueBattleBeginVoice(cf::CfObjectActor* player) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    u32 targetId = player->getTargetId();
    cf::CfObjectActor* target = static_cast<cf::CfObjectActor*>(findObjectById((BOOL)targetId));
    if (target == nullptr)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BATTLE_BEGIN::create(player, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::noteBattleBeginEnemy(cf::CfObjectActor* enemy) {
    if (hasEnemyBattleBeginVoice(enemy)) {
        spCharVoiceMan->mBattleBeginEnemyId = enemy->mObjectId;
    }
}
void cf::CCharVoiceMan::enqueueHitVoice(cf::CfObjectActor* target, cf::CfObjectActor* attacker,
                                                        int heavy) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playHitVoice(target, heavy);
    addVoiceThread(node);
    node = playEnemyHitVoice(target, attacker, heavy);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueDeathVoice(cf::CfObjectActor* actor) {
    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        if (gmGameFlags & GAME_FLAG_EVENT)
            return;
        int hasNoGauge = 0;
        if (cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue < 100 &&
            (actor->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION))
            hasNoGauge = 1;
        cf::CVS_THREAD* node = playDeathVoice(actor, hasNoGauge);
        addVoiceThread(node);
    } else {
        cf::CVS_THREAD* node = playEnemyDeathVoice(actor);
        addVoiceThread(node);
    }
}
// Returns the id of the thread, or -1.
int cf::CCharVoiceMan::enqueueFaintVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return -1;
    cf::CVS_THREAD* node = playFaintVoice(actor);
    if (addVoiceThread(node))
        return (int)node->mId;
    return -1;
}
// An attack did nothing against an armoured enemy. Once per battle Shulk has a special line for it.
void cf::CCharVoiceMan::enqueueGuardedVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    if (spCharVoiceMan->mPierceArmourLineSaid == 0) {
        if (actor->tryPlayPierceArmourVoice() != 0) {
            spCharVoiceMan->mPierceArmourLineSaid = 1;
            return;
        }
    }
    cf::CVS_THREAD* node = playGuardedVoice(actor);
    addVoiceThread(node);
}
// The player character misses for the third time in a row or more: 25 times out of 100 a line.
void cf::CCharVoiceMan::countPlayerMiss(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    if (actor == cf::CfGameManager::getPlayer(0)) {
        cf::CCharVoiceMan* m = spCharVoiceMan;
        m->mPlayerMisses++;
        if ((int)m->mPlayerMisses >= 3) {
            if (ml::math::mtRand(0x64) < 0x19)
                playMemberVoice(actor, 0x89c, 0x118);
        }
    }
}
// The player character hit something.
void cf::CCharVoiceMan::clearPlayerMisses(cf::CfObjectActor* actor) {
    if (!(gmGameFlags & GAME_FLAG_EVENT)) {
        if (actor == cf::CfGameManager::getPlayer(0)) {
            spCharVoiceMan->mPlayerMisses = 0;
        }
    }
}
// An enemy was defeated in the first 30 seconds of the battle.
void cf::CCharVoiceMan::enqueueQuickKillVoice(cf::CfObjectActor* attacker, cf::CfObjectActor* enemy) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    if ((attacker->mKindFlags & cf::CfObject::KIND_PC) == 0)
        return;
    if ((enemy->mKindFlags & cf::CfObject::KIND_ENE) == 0)
        return;
    float seconds = spCharVoiceMan->mBattleFrames / 30.0f;
    if (30.0f < seconds)
        return;
    if (ml::math::mtRand(0x64) >= 0x32)
        return;
    cf::CfObjectActor* player = getPlayerActor(0);
    if (player != nullptr)
        playMemberVoice(player, 0x899, 0x118);
}
void cf::CCharVoiceMan::enqueueDamageVoice(cf::CfObjectActor* actor, cf::CfObjectActor* attacker, int hpChange) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        cf::CVS_THREAD* node = cf::CVS_THREAD_HP::create(actor, hpChange);
        addVoiceThread(node);
    } else {
        cf::CVS_THREAD* node = cf::CVS_THREAD_EHP::create(actor, attacker, hpChange);
        addVoiceThread(node);
        cf::CVS_THREAD* node2 = playEnemyHpVoice(actor, hpChange);
        addVoiceThread(node2);
    }
}
void cf::CCharVoiceMan::enqueueHealVoice(cf::CfObjectActor* target, cf::CfObjectActor* giver, cf::CActorMove* move) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BUF::create(target, giver, move);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueBuffVoice(cf::CfObjectActor* target, cf::CfObjectActor* giver, cf::CActorMove* move) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_BUF::create(target, giver, move);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueTensionVoice(cf::CfObjectActor* actor, int level, int oldLevel) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    if (level != oldLevel && oldLevel < level) {
        cf::CVS_THREAD* node = cf::CVS_THREAD_TENSION_UP::create(actor, level);
        addVoiceThread(node);
    }
}
void cf::CCharVoiceMan::enqueuePartyGageVoice(int value, int oldValue) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_PARTY_GAGE::create(value, oldValue);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueWakeVoice(cf::CfObjectActor* helper, cf::CfObjectActor* target) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_FAINT::create(helper, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueHelpUpVoice(cf::CfObjectActor* helper, cf::CfObjectActor* target) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_DOWN::create(helper, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueReviveVoice(cf::CfObjectActor* reviver, cf::CfObjectActor* revived) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_REVIVE::create(reviver, revived);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueEncourageVoice(cf::CfObjectActor* helper, cf::CfObjectActor* target) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_HAGE::create(helper, target);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueAttackOrderVoice() {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(cf::CVS_THREAD_ORDER::ORDER_ATTACK);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueCancelOrderVoice() {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(cf::CVS_THREAD_ORDER::ORDER_CANCEL);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueReturnOrderVoice() {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = cf::CVS_THREAD_ORDER::create(cf::CVS_THREAD_ORDER::ORDER_RETURN);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueTpVoice(cf::CfObjectActor* actor, f32 tp, f32 oldTp) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playTpVoice(actor, tp, oldTp);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::noteEscapePressed() {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    spCharVoiceMan->mEscapePressed = 1;
}
void cf::CCharVoiceMan::enqueueEscapeVoice(cf::CfObjectActor* actor) {
    if (!(gmGameFlags & GAME_FLAG_EVENT)) {
        if (spCharVoiceMan->mEscapePressed != 0) {
            cf::CVS_THREAD* node = playEscapeVoice(actor);
            addVoiceThread(node);
        }
    }
}
void cf::CCharVoiceMan::startBattle() {
    const float reset = 0.0f;
    spCharVoiceMan->mBattleFrames = reset;
    spCharVoiceMan->mPlayerMisses = 0;
    spCharVoiceMan->mPierceArmourLineSaid = 0;
    spCharVoiceMan->mBattleWon = 0;
    cf::CVS_THREAD* node = playEncounterVoice();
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
void cf::CCharVoiceMan::noteBattleWon() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    int count = bm->mPartyActors.size();
    if (count > 0 && !(gmGameFlags & GAME_FLAG_EVENT)) {
        spCharVoiceMan->mBattleWon = 1;
    }
}

void cf::CCharVoiceMan::enqueueLevelUpVoice(int actorId) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CfObjectActor* owner = getObjectActor(findObjectById(actorId));
    if (owner == nullptr)
        return;
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playLevelUpVoice(owner);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueAttackVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playAttackVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueArtsVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playArtsVoice(actor);
    addVoiceThread(node);
    node = playEnemyArtsVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueCoolOffVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playCoolOffVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueJumpVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playJumpVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueRandomArtsVoice(cf::CfObjectActor* actor, s32 result) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playRandomArtsVoice(actor, result);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueItemVoice(cf::CfObjectActor* actor) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playItemVoice(actor);
    addVoiceThread(node);
}
void cf::CCharVoiceMan::enqueueTargetChangeVoice(cf::CfObjectActor* actor, u32 oldTargetId, u32 newTargetId) {
    if (gmGameFlags & GAME_FLAG_EVENT)
        return;
    cf::CVS_THREAD* node = playTargetChangeVoice(actor, oldTargetId, newTargetId);
    addVoiceThread(node);
}
int cf::CCharVoiceMan::startChainVoice() {
    cf::CVS_THREAD* node = cf::CVS_THREAD_CHAIN::create();
    if (addVoiceThread(node))
        return (int)node->mId;
    return -1;
}
int cf::CCharVoiceMan::startCommuVoice() {
    cf::CVS_THREAD* node = cf::CVS_THREAD_SUDDEN::create();
    if (addVoiceThread(node))
        return (int)node->mId;
    return -1;
}
// Whether a voice of a priority may start; the lower number goes first. A running thread that goes before it, or voices
// that are off, refuse it. A thread of the same priority refuses it when `mode` is 1 and ends when it is 0. All threads
// that come after it end.
int cf::CCharVoiceMan::claimChannel(int priority, int mode) {
    if (spCharVoiceMan->mActive == 0)
        return 0;

    cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead;
    if (node != nullptr) {
        while (node != nullptr) {
            if (node->isActive()) {
                if (node->GetPriority() < priority)
                    return 0;
            }
            node = node->mNext;
        }

        node = spCharVoiceMan->mNodeHead;
        while (node != nullptr) {
            if (node->isActive()) {
                if (node->GetPriority() == priority) {
                    if (mode == 1)
                        return 0;
                    if (mode == 0)
                        node->EndThread();
                }
            }
            node = node->mNext;
        }

        node = spCharVoiceMan->mNodeHead;
        while (node != nullptr) {
            if (node->isActive()) {
                if (priority < node->GetPriority())
                    node->EndThread();
            }
            node = node->mNext;
        }
    }
    return 1;
}
// Room for a thread in the ring buffer; null when it is full or there must be no new threads.
u8* cf::CCharVoiceMan::allocVoiceArena(int size) {
    if (gmGameFlags & GAME_FLAG_VOICE_EVENT)
        return nullptr;
    if (spCharVoiceMan->mPaused != 0)
        return nullptr;
    if ((int)spCharVoiceMan->mAllocOffset < (int)spCharVoiceMan->mHeadOffset) {
        if ((int)spCharVoiceMan->mHeadOffset - (int)spCharVoiceMan->mAllocOffset < size)
            return nullptr;
        spCharVoiceMan->mAllocOffset = (int)spCharVoiceMan->mAllocOffset + size;
        return spCharVoiceMan->mArena + spCharVoiceMan->mAllocOffset - size;
    }
    // No room at the end of the buffer: goes on at its beginning.
    if (0x200 - (int)spCharVoiceMan->mAllocOffset < size) {
        if ((int)spCharVoiceMan->mHeadOffset < size)
            return nullptr;
        spCharVoiceMan->mAllocOffset = size;
        return spCharVoiceMan->mArena;
    }
    spCharVoiceMan->mAllocOffset = (int)spCharVoiceMan->mAllocOffset + size;
    return spCharVoiceMan->mArena + spCharVoiceMan->mAllocOffset - size;
}
// Id of a thread: a number that counts up, and the lower half of its address.
unsigned int cf::CCharVoiceMan::makeVoiceEventId(unsigned int address) {
    unsigned int counter = sVoiceEventIdCounter;
    sVoiceEventIdCounter = counter + 1;
    return (counter << 16) | (address & 0xFFFF);
}
// A running thread by its id, or null.
static __inline cf::CVS_THREAD* FindVoiceNodeById(u32 id) {
    for (cf::CVS_THREAD* node = spCharVoiceMan->mNodeHead; node != nullptr; node = node->mNext) {
        if (!node->isActive())
            continue;
        if (id == node->mId)
            return node;
    }
    return nullptr;
}

void cf::CCharVoiceMan::endVoice(u32 id) {
    if (spCharVoiceMan == nullptr)
        return;
    cf::CVS_THREAD* node = FindVoiceNodeById(id);
    if (node != nullptr)
        node->EndThread();
}
int cf::CCharVoiceMan::playVoice(u32 id, cf::CfObjectMove* speaker, int voiceId) {
    cf::CVS_THREAD* node = FindVoiceNodeById(id);
    if (node == nullptr)
        return 0;
    return node->PlayVoice(speaker, voiceId);
}
int cf::CVS_THREAD::PlayVoice(cf::CfObjectMove* voice, int voiceId) { return 0; }
// Whether a thread is playing a line.
bool cf::CCharVoiceMan::isVoiceActive(u32 id) {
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

// Whether the player's target, which is not much weaker than he, is down to half of its HP while all living members (two
// or more) have at least half of theirs.
int cf::CCharVoiceMan::isBattleGoingWell() {
    if ((int)cf::CBattleManager::getInstance()->mEnemyActors.size() <= 0)
        return 0;

    cf::CfObjectActor* player = getPlayerActor(0);
    if (player == nullptr)
        return 0;

    cf::CfObjectActor* enemy = static_cast<cf::CfObjectActor*>(findObjectById(player->getTargetId()));
    if (enemy == nullptr)
        return 0;
    if (!(enemy->mKindFlags & cf::CfObject::KIND_ENE))
        return 0;

    int diff = player->getLevel() - 3;
    if ((int)enemy->getLevel() < diff)
        return 0;

    if (0.5f < enemy->getHpRatio())
        return 0;

    cf::CfObjectActor* members[3];
    cf::CfObjectActor** it;
    int cnt;
    int i;
    if ((cnt = collectLivingMembers(members, 3, nullptr)) <= 1)
        return 0;
    float limit = 0.5f;
    for (it = members, i = 0; i < cnt; i++) {
        cf::CfObjectActor* member = *it;
        if (member->getHpRatio() < limit)
            return 0;
        ++it;
    }
    return 1;
}
