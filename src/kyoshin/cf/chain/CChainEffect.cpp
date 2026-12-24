#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/UnkClass_805764CC.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// Look up an effect linkage object by (class-id, actor): the effect binds to
// the actor's CfObjectMove base (target 1).
void* chainResolveMemberPtr(u32 cls, cf::CfObjectActor* actor) {
    return bindIndexedEffect(cls, static_cast<cf::CfObjectMove*>(actor));
}

// Same as chainResolveMemberPtr for the battle actor of a chain actor (target 2).
void* chainResolveMemberFromSrc(u32 cls, cf::CChainActor* src) {
    return bindIndexedEffect(cls, static_cast<cf::CfObjectMove*>(src->unk0));
}

// Removes one effect with data index `id` that belongs to `actor` (any actor when 0).
// False when there is none. name-guess
static inline bool unbindMatchingObject(s32 id, u32 actor) {
    CChainManager* mgr = (CChainManager*)getReslistBE8();
    for (CChainNode* node = mgr->field_04->field_00; node != mgr->field_04;
         node = node->field_00) {
        cf::CfObjectEff* item =
            static_cast<cf::CfObjectEff*>(CollObjHasFlag64Bit5(node->field_08));
        if (item != 0 && id == item->mDataIndex &&
            (actor == 0 || actor == (u32)static_cast<cf::CfObjectActor*>(item->mCaster))) {
            getInstance()->removeManagedObject(item);
            return true;
        }
    }
    return false;
}

// Removes all effects with data index `id` that belong to `actor` (any actor when
// 0). Returns whether there was one.
int chainUnbindMatchingObjects(s32 id, u32 actor) {
    int found = 0;
    while (unbindMatchingObject(id, actor)) {
        found = 1;
    }
    return found;
}

cf::CChainEffect::CChainEffect() : unk4(0), unk8(0) {}
// ~CChainEffect is inline (CChainEffect.hpp); the link-winning weak copy
// is CBattleManager.o's.

// Clear the two link words (+0x04/+0x08) of the effect linkage object.
void cf::CChainEffect::clearLink() {
    unk4 = 0;
    unk8 = 0;
}

void cf::CChainEffect::teardownLink() {
    bindLink(0, 0, 0, 0, 0);
    unk4 = 0;
    unk8 = 0;
}

// Bind a chain effect (target 8). When `a` is non-zero, unlink the previous
// owner (if any) and link this effect to the resolved object; when `a` is zero,
// tear down the current link and clear.
void cf::CChainEffect::bindLink(int a, int b, CChainActor* c, CChainActor* d, int e) {
    if (a != 0) {
        if (unk8 != d) {
            bindLink(0, 0, 0, 0, 0);
        }
        if (unk4 != 0) {
            return;
        }
        // Bind to the owner actor's CfObjectMove base.
        cf::CfObjectActor* owner = (c != 0) ? c->unk0 : NULL;
        cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(
            bindIndexedEffect(b, static_cast<cf::CfObjectMove*>(owner)));
        unk4 = obj;
        if (obj != 0) {
            obj->mListener = this;
        }
        if (d != 0) {
            unk4->setTargetObject(static_cast<cf::CfObjectMove*>(d->unk0));
        }
        unk8 = d;
        if (e != 0) {
            cf::CfSoundMan::playActorSound(0, (u32)e, 0, 0, 0.6f);
        }
        return;
    }

    // Release: unbind the linked object and clear the effect fields.
    if (unk4 != 0) {
        unk4->mListener = 0;
        if (unk4->mResData != 0) {
            unk4->setTargetObject(NULL);
            unk4->setSignal(1);
        } else {
            getInstance()->removeManagedObject(unk4);
        }
        unk4 = 0;
        unk8 = 0;
    }
}

void cf::CChainEffect::unlinkOnOwnerMatch(u32 obj) {
    if (unk4 == 0) {
        return;
    }
    if (unk8 == 0) {
        return;
    }
    if ((u32)unk8->unk0 != obj) {
        return;
    }
    bindLink(0, 0, 0, 0, 0);
}

// Release helper wrappers (targets 4-6).
void cf::CChainEffect::releaseEffect(CfObjectEff* eff) {
    if (eff != unk4) {
        return;
    }
    unk4 = 0;
    unk8 = 0;
}
