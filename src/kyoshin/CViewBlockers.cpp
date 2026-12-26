// Marks the bodies that hide a target, and picks battle voices.
#include "kyoshin/CChainCamera.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoice.hpp"
#include "monolib/math/CCapsule.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

// name-guess: takes all marks away.
void CViewBlockers::release() {
    if (mIsActive != 0) {
        clearMarks();
    }
}

// With `flag` marks what hides the target of the player, else takes the marks away.
void CViewBlockers::update(int flag) {
    if (flag != 0) {
        CScnItemCamera* camera = cf::CfRes::getScene()->findCamera(-1);
        cf::CfObjectActor* viewer = getObjectActor(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* target;
        if (player == nullptr) {
            target = nullptr;
        } else {
            u32 targetId = player->getTargetId();
            if (targetId == 0) {
                target = nullptr;
            } else {
                cf::CfObjectActor* actor = getObjectActor(findObjectById(targetId));
                if (actor != nullptr) {
                    target = actor;
                } else {
                    target = nullptr;
                }
            }
        }
        if (viewer != nullptr && target != nullptr) {
            markBlockers(viewer, target, camera);
        } else {
            clearMarks();
        }
    } else {
        if (mIsActive != 0) {
            clearMarks();
        }
    }
}

// Squared distance between two points.
static inline f32 distSq(const ml::CVec3& a, const ml::CVec3& b) {
    ml::CVec3 diff = a - b;
    return diff.lenSq();
}

// Whether a body at `pos` hides `target` from `eye`: it is nearer and its capsule crosses the line of sight.
static inline bool isBlockingView(const ml::CVec3& eye, const ml::CVec3& target, const ml::CVec3& pos,
                                  f32 height, f32 radius) {
    if (distSq(eye, target) < distSq(eye, pos)) {
        return false;
    }
    ml::CCapsule view(eye, target, 0.0f);
    ml::CCapsule body(pos, pos + ml::CVec3(0.0f, height, 0.0f), radius);
    return nw4r::math::IntersectionCapsule(view, body);
}

// Same test with the object's own collision extent.
static inline bool isBlockingView(const ml::CVec3& eye, const ml::CVec3& target, cf::CfObjectMove* obj) {
    return isBlockingView(eye, target, *obj->getPosVector(), obj->mColi.mBodySize.y,
                          obj->mColi.mBodySize.x);
}

// name-guess, stripped: height and radius of the capsule that stands for a party member and for a treasure box.
// markBlockers has all four inlined and the linker dropped the functions themselves. Evidence: retail's constants
// 1.75 0.75 0.1 1.0 stand in this order before the 0.0 of markBlockers, whose own code would put 0.75 first and 0.0
// third. That they were functions, and four of them, is a guess.
f32 getPcBodyHeight() {
    return 1.75f;
}

f32 getPcBodyRadius() {
    return 0.75f;
}

f32 getTboxBodyHeight() {
    return 0.1f;
}

f32 getTboxBodyRadius() {
    return 1.0f;
}

// Marks the party members, enemies and treasure boxes between the camera and the target, but never the player or the
// target.
void CViewBlockers::markBlockers(cf::CfObjectActor* player, cf::CfObjectActor* target,
                                 CScnItemCamera* camera) {
    ml::CVec3 eye = camera->mTransform.mPrevPos;
    ml::CVec3 targetPos = *target->getPosVector();

    reslist<cf::CfObject*>* pcList = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = pcList->begin(); it != pcList->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        u8& blocksView = actor->mBlocksView;
        if (actor == player) {
            blocksView = false;
        } else {
            blocksView = isBlockingView(eye, targetPos, *actor->getPosVector(), getPcBodyHeight(),
                                        getPcBodyRadius());
        }
    }
    reslist<cf::CfObject*>* eneList = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = eneList->begin(); it != eneList->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        u8& blocksView = actor->mBlocksView;
        if (actor == target) {
            blocksView = false;
        } else {
            blocksView = isBlockingView(eye, targetPos, actor);
        }
    }
    reslist<cf::CfObject*>* tboxList = getTboxObjList();
    for (reslist<cf::CfObject*>::iterator it = tboxList->begin(); it != tboxList->end(); ++it) {
        u8& blocksView = static_cast<cf::CfObjectMove*>(*it)->mBlocksView;
        blocksView = isBlockingView(eye, targetPos, *(*it)->getPosVector(), getTboxBodyHeight(),
                                    getTboxBodyRadius());
    }
    mIsActive = 1;
}

// Takes the marks from all party members, enemies and treasure boxes.
void CViewBlockers::clearMarks() {
    reslist<cf::CfObject*>* pcList = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = pcList->begin(); it != pcList->end(); ++it) {
        static_cast<cf::CfObjectActor*>(*it)->mBlocksView = 0;
    }
    reslist<cf::CfObject*>* eneList = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = eneList->begin(); it != eneList->end(); ++it) {
        static_cast<cf::CfObjectActor*>(*it)->mBlocksView = 0;
    }

    reslist<cf::CfObject*>* tboxList = getTboxObjList();
    for (reslist<cf::CfObject*>::iterator it = tboxList->begin(); it != tboxList->end(); ++it) {
        static_cast<cf::CfObjectMove*>(*it)->mBlocksView = 0;
    }

    mIsActive = 0;
}

// name-guess: an enemy turns from one party member to another, and the first may say something. The original
// always returns null.
cf::CVS_THREAD* playTargetChangeVoice(cf::CfObjectActor* enemy, u32 oldTargetId, u32 newTargetId) {
    cf::CfObjectActor* oldTarget = getObjectActor(findObjectById(oldTargetId));
    cf::CfObjectActor* newTarget = getObjectActor(findObjectById(newTargetId));
    if (oldTarget == nullptr || newTarget == nullptr) return nullptr;
    if (oldTarget->isDead()) return nullptr;
    if (newTarget->isDead()) return nullptr;
    int voiceId = pickTargetChangeVoiceId(enemy, oldTarget, newTarget);
    if (voiceId <= 0) return nullptr;

    if (!oldTarget->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) return nullptr;
    if (cf::CCharVoiceMan::claimChannel(0xa0, 1) == 0) return nullptr;

    RequestVoicePlayback(oldTarget, voiceId, 0xa0);
    return nullptr;
}

// Number of the voice, or -1. One time in four, and only for an enemy and two party members.
int pickTargetChangeVoiceId(cf::CfObjectActor* enemy, cf::CfObjectActor* oldTarget,
                            cf::CfObjectActor* newTarget) {
    if (!(enemy->mKindFlags & cf::CfObject::KIND_ENE)) return -1;
    if (!(oldTarget->mKindFlags & cf::CfObject::KIND_PC)) return -1;
    if (!(newTarget->mKindFlags & cf::CfObject::KIND_PC)) return -1;
    if (ml::math::mtRand(100) >= 25) return -1;
    int oldMember = getVoiceMemberId(oldTarget);
    int newMember = getVoiceMemberId(newTarget);
    if (oldMember == 1 && newMember == 3) return 0x900;
    if (oldMember == 1 && newMember == 2) return 0x901;
    if (oldMember == 1 && newMember == 4) return 0x902;
    if (oldMember == 3 && newMember == 2) return 0x901;
    return -1;
}
