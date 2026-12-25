// Marks the bodies that hide a target, and picks battle voices.
#include "kyoshin/CErrMesEntry.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "monolib/math/CCapsule.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/voice/cvsys/CVS_THREAD.hpp"

// name-guess: takes all marks away.
void CViewBlockers::release() {
    if (isActive != 0) {
        clearMarks();
    }
}

// With `flag` marks what hides the target of the player, else takes the marks away.
void CViewBlockers::update(int flag) {
    if (flag != 0) {
        CScnItemCamera* camera = cf::CfRes::getScene()->findCamera(-1);
        cf::CfObjectActor* viewer = getObjectActor(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* candidate;
        if (player == 0) {
            candidate = 0;
        } else {
            BOOL id = player->getTargetId();
            if (id == 0) {
                candidate = 0;
            } else {
                cf::CfObjectActor* src = getObjectActor(findObjectById(id));
                if (src != 0) {
                    candidate = src;
                } else {
                    candidate = 0;
                }
            }
        }
        if (viewer != 0 && candidate != 0) {
            markBlockers(viewer, candidate, camera);
        } else {
            clearMarks();
        }
    } else {
        if (isActive != 0) {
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

// Marks the party members, enemies and other objects between the camera and the target, but never the player or the
// target.
void CViewBlockers::markBlockers(cf::CfObjectActor* player, cf::CfObjectActor* candidate,
                           CScnItemCamera* camera) {
    ml::CVec3 eye = camera->mTransform.mPrevPos;
    ml::CVec3 target = *candidate->getPosVector();

    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        u8& blocksView = actor->mBlocksView;
        if (actor == player) {
            blocksView = false;
        } else {
            blocksView = isBlockingView(eye, target, *actor->getPosVector(), getPcBodyHeight(),
                                        getPcBodyRadius());
        }
    }
    reslist<cf::CfObject*>* glist = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        u8& blocksView = actor->mBlocksView;
        if (actor == candidate) {
            blocksView = false;
        } else {
            blocksView = isBlockingView(eye, target, actor);
        }
    }
    reslist<cf::CfObject*>* elist = getTboxObjList();
    for (reslist<cf::CfObject*>::iterator it = elist->begin(); it != elist->end(); ++it) {
        u8& blocksView = static_cast<cf::CfObjectMove*>(*it)->mBlocksView;
        blocksView = isBlockingView(eye, target, *(*it)->getPosVector(), getTboxBodyHeight(),
                                    getTboxBodyRadius());
    }
    isActive = 1;
}

// Takes the marks from all party members, objects and enemies.
void CViewBlockers::clearMarks() {
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        static_cast<cf::CfObjectActor*>(*it)->mBlocksView = 0;
    }
    reslist<cf::CfObject*>* glist = getEneObjList();
    for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
        static_cast<cf::CfObjectActor*>(*it)->mBlocksView = 0;
    }

    reslist<cf::CfObject*>* elist = getTboxObjList();
    for (reslist<cf::CfObject*>::iterator it = elist->begin(); it != elist->end(); ++it) {
        static_cast<cf::CfObjectMove*>(*it)->mBlocksView = 0;
    }

    isActive = 0;
}

// Plays a battle voice for two living party members. The original always returns null.
cf::CVS_THREAD* playErrMesBattleVoice(cf::CfObjectActor* owner, u32 actorA, u32 actorB) {
    cf::CfObjectActor* hA = getObjectActor(findObjectById(actorA));
    cf::CfObjectActor* hB = getObjectActor(findObjectById(actorB));
    if (hA == 0 || hB == 0) return 0;
    if (hA->isDead() != 0) return 0;
    if (hB->isDead() != 0) return 0;
    int voiceId = pickErrMesVoiceId(owner, hA, hB);
    if (voiceId <= 0) return 0;

    // Query the attacker's arts-state word and gate on it.
    if (hA->hasActorStatus(0x803) == 0) return 0;
    if (cf::CCharVoiceMan::dispatchById(0xa0, 1) == 0) return 0;

    RequestVoicePlayback(hA, voiceId, 0xa0);
    return 0;
}

// Number of the voice, or -1. One time in four, and only for an enemy and two party members.
int pickErrMesVoiceId(cf::CfObjectActor* a, cf::CfObjectActor* b, cf::CfObjectActor* c) {
    if (!(a->mKindFlags & cf::CfObject::KIND_ENE)) return -1;
    if (!(b->mKindFlags & cf::CfObject::KIND_PC)) return -1;
    if (!(c->mKindFlags & cf::CfObject::KIND_PC)) return -1;
    if (ml::math::mtRand(100) >= 25) return -1;
    int x = getVoiceMemberId(b);
    int y = getVoiceMemberId(c);
    if (x == 1 && y == 3) return 0x900;
    if (x == 1 && y == 2) return 0x901;
    if (x == 1 && y == 4) return 0x902;
    if (x == 3 && y == 2) return 0x901;
    return -1;
}
