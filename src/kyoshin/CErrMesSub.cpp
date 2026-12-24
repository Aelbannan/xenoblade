// CErrMesSub: the view-blocking marks and battle voices of an error-message
// record. A TU of its own: retail emits CUIErrMesWin's template members and
// thunks (end of a TU) right before these functions.
#include "kyoshin/CErrMesEntry.hpp"
#include "kyoshin/CErrMesSubImports.hpp"
#include "kyoshin/ObjListAccess.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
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

// ErrWin_ClearSubIfActive (us-802b7bb8) - if the sub-object's active flag is set, run its
// update (ErrWin_ClearAllLists_58A4); otherwise do nothing.
// name-guess: named for the Win_ClearAllLists() call gated on isActive.
void CErrMesSub::clearSubIfActive() {
    CErrMesSub* sub = this;
    if (sub->isActive != 0) {
        sub->Win_ClearAllLists();
    }
}

// ErrWin_UpdateSub_515C (us-802b7bcc) - per-frame error-message sub-object update.
// With a non-zero `flag`, resolve the player's current action source and, when
// a valid candidate is found, play its voice (ErrWin_PlayVoice_5254); otherwise reset
// the active records (ErrWin_ClearAllLists_58A4). With flag == 0, reset when the
// sub-object is active.
void CErrMesSub::Win_UpdateSub(int flag) {
    if (flag != 0) {
        CScnItemCamera* camera = CfRes_getScene()->findCamera(-1);
        cf::CfObjectActor* p1 = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* p2 = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* candidate;
        if (p2 == 0) {
            candidate = 0;
        } else {
            BOOL id = p2->CObjectParam_getTargetId();
            if (id == 0) {
                candidate = 0;
            } else {
                cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById(id));
                if (src != 0) {
                    candidate = src;
                } else {
                    candidate = 0;
                }
            }
        }
        if (p1 != 0 && candidate != 0) {
            this->playVoice(p1, candidate, camera);
        } else {
            this->Win_ClearAllLists();
        }
    } else {
        if (this->isActive != 0) {
            this->Win_ClearAllLists();
        }
    }
}

// Squared distance between two points.
static inline f32 distSq(const ml::CVec3& a, const ml::CVec3& b) {
    ml::CVec3 diff = a - b;
    return diff.lenSq();
}

// True when a body of the given height and radius standing at `pos` hides
// `target` from `eye`: it is nearer than the target and its capsule crosses the
// view line.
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
    return isBlockingView(eye, target, *obj->getPosVector(), obj->mColi.mExtent.y,
                          obj->mColi.mExtent.x);
}

// ErrWin_PlayVoice_5254 (us-802b7cc4) - mark (+0x6F4) every party member, enemy
// and list-C08 object standing between the camera and the candidate. The player
// and the candidate themselves are never marked.
void CErrMesSub::playVoice(cf::CfObjectActor* player, cf::CfObjectActor* candidate,
                           CScnItemCamera* camera) {
    ml::CVec3 eye = camera->mTransform.mPrevPos;
    ml::CVec3 target = *candidate->getPosVector();

    reslist<cf::CfObject*>* list = getListB28();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (actor == player) {
            actor->mBlocksView = false;
        } else {
            actor->mBlocksView = isBlockingView(eye, target, *actor->getPosVector(), 1.75f, 0.75f);
        }
    }
    reslist<cf::CfObject*>* glist = getReslistB48();
    for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        if (actor == candidate) {
            actor->mBlocksView = false;
        } else {
            actor->mBlocksView = isBlockingView(eye, target, actor);
        }
    }
    reslist<cf::CfObject*>* elist = getReslistC08();
    for (reslist<cf::CfObject*>::iterator it = elist->begin(); it != elist->end(); ++it) {
        cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(*it);
        obj->mBlocksView = isBlockingView(eye, target, *obj->getPosVector(), 0.1f, 1.0f);
    }
    this->isActive = 1;
}

// ErrWin_ClearAllLists_58A4 (us-802b8314) - clear the active flag on every live record in
// the voice/actor list, the gimmick list and the enemy list, then clear this
// sub-object's own active flag. The actor-list items point at the embedded
// +0x3E9C sub-object, so the record base is recovered by subtracting 0x3E9C.
void CErrMesSub::Win_ClearAllLists() {
    reslist<cf::CfObject*>* list = getListB28();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        static_cast<cf::CfObjectActor*>(*it)->mBlocksView = 0;
    }
    reslist<cf::CfObject*>* glist = getReslistB48();
    for (reslist<cf::CfObject*>::iterator it = glist->begin(); it != glist->end(); ++it) {
        static_cast<cf::CfObjectActor*>(*it)->mBlocksView = 0;
    }

    reslist<cf::CfObject*>* elist = getReslistC08();
    for (reslist<cf::CfObject*>::iterator it = elist->begin(); it != elist->end(); ++it) {
        static_cast<cf::CfObjectMove*>(*it)->mBlocksView = 0;
    }

    this->isActive = 0;
}

// ErrWin_PlayBattleVoice_5970 (us-802b83e0) - play an error-message voice for a battle
// triple (owner, attacker, target). Resolves both actors' action sources,
// requires both to exist and be voice-idle, picks a voice id via
// ErrWin_PickOwnerRand_5AC8, verifies the arts-state gate (testActorStatus, mode 0x803)
// and allocates a 0xA0 voice handle before playing through the attacker's
// embedded +0x3E9C sub-object. Always returns null (the caller queues the result).
extern "C" cf::CVS_THREAD* ErrWin_PlayBattleVoice_5970(cf::CfObjectActor* owner, u32 actorA, u32 actorB) {
    cf::CfObjectActor* hA = MapFx_ResolveOwner(findObjectById(actorA));
    cf::CfObjectActor* hB = MapFx_ResolveOwner(findObjectById(actorB));
    if (hA == 0 || hB == 0) return 0;
    if (hA->isDead() != 0) return 0;
    if (hB->isDead() != 0) return 0;
    int voiceId = ErrWin_PickOwnerRand_5AC8(owner, hA, hB);
    if (voiceId <= 0) return 0;

    // Query the attacker's arts-state word and gate on it.
    u32 val = *hA->mObjectState->getStateData();
    if (testActorStatus(hA, &val, 0x803) == 0) return 0;
    if (CCharVoiceMan_DispatchById(0xa0, 1) == 0) return 0;

    RequestVoicePlayback(static_cast<cf::CfObjectMove*>(hA), voiceId, 0xa0);
    return 0;
}

// ErrWin_PickOwnerRand_5AC8 (us-802b8538) - pick the error-message voice id for a
// battle-relevant triple (owner/attacker/target flag words). Requires the
// attacker flag bit 2 and both other flag bit 1, plus a 25% random gate;
// then maps the two actors' battle states (HpVoice_MapSubState) to a voice id
// (0x900..0x902) or -1. C linkage so the definition emits the retail
// unmangled name ErrWin_PickOwnerRand_5AC8.
int ErrWin_PickOwnerRand_5AC8(cf::CfObjectActor* a, cf::CfObjectActor* b, cf::CfObjectActor* c) {
    if (!(a->mKindFlags & cf::CfObject::KIND_ENE)) return -1;
    if (!(b->mKindFlags & cf::CfObject::KIND_PC)) return -1;
    if (!(c->mKindFlags & cf::CfObject::KIND_PC)) return -1;
    if (ml::math::mtRand(100) >= 25) return -1;
    int x = HpVoice_MapSubState(b);
    int y = HpVoice_MapSubState(c);
    if (x == 1 && y == 3) return 0x900;
    if (x == 1 && y == 2) return 0x901;
    if (x == 1 && y == 4) return 0x902;
    if (x == 3 && y == 2) return 0x901;
    return -1;
}
