// Auto-scaffolded catalog TU for kyoshin/cf/chain/CChainEffect
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"

namespace cf {}

cf::CChainEffect::CChainEffect() : unk4(0), unk8(0) {}
// ~CChainEffect is inline (CChainEffect.hpp); the link-winning weak copy
// is CBattleManager.o's.

// Look up an effect linkage object by (class-id, member pointer). The member
// pointer stores the object offset as a run-time pointer; when non-null it is
// rebased by 0x3E9C before the lookup (target 1).
void* chainResolveMemberPtr(u32 cls, int mem) {
    if (mem != 0) {
        mem += 0x3E9C;
    }
    return bindIndexedEffect(cls, (void*)mem);
}

// Same as chainResolveMemberPtr, but the member pointer is loaded from src->field_00
// first (target 2).
void* chainResolveMemberFromSrc(u32 cls, u32* src) {
    int mem = *src;
    if (mem != 0) {
        mem += 0x3E9C;
    }
    return bindIndexedEffect(cls, (void*)mem);
}

// Bind a chain effect (target 8). When `a` is non-zero, unlink the previous
// owner (if any) and link `effect` to the resolved object; when `a` is zero,
// tear down the current link and clear.
void chainBindEffectLink(cf::CChainEffect* effect, int a, int b, int c, int d, int e) {
    if (a != 0) {
        if (effect->unk8 != (u32)d) {
            chainBindEffectLink(effect, 0, 0, 0, 0, 0);
        }
        if (effect->unk4 != 0) {
            return;
        }
        // Resolve the member pointer encoded in c (0x3E9C rebase).
        u32 member = (c != 0) ? *(u32*)c : 0;
        if (member != 0) {
            member += 0x3E9C;
        }
        CChainObj* obj = (CChainObj*)bindIndexedEffect(b, (void*)member);
        effect->unk4 = (u32)obj;
        if (obj != 0) {
            obj->field_b0 = effect;
        }
        if (d != 0) {
            u32 m2 = *(u32*)d;
            if (m2 != 0) {
                m2 += 0x3E9C;
            }
            setTargetObj_((cf::CfObjectEff*)(void*)effect->unk4, (cf::CfObjectModel*)m2);
        }
        effect->unk8 = (u32)d;
        if (e != 0) {
            cf::CfSoundMan::playActorSound(0, (u32)e, 0, 0, 0.6f);
        }
        return;
    }

    // Release: unbind the linked object and clear the effect fields.
    if (effect->unk4 != 0) {
        ((CChainObj*)effect->unk4)->field_b0 = 0;
        if (((CChainObj*)effect->unk4)->field_98 != 0) {
            setTargetObj_((cf::CfObjectEff*)(void*)effect->unk4, NULL);
            setChildB59__((void*)effect->unk4, 1);
        } else {
            removeManagedObject((UnkClass_805764CC*)getInstance(), (void*)effect->unk4);
        }
        effect->unk4 = 0;
        effect->unk8 = 0;
    }
}

// Release helper wrappers (targets 4-6).
void cf::CChainEffect::releaseEffect(CfObjectEff* eff) {
    if ((u32)eff != unk4) {
        return;
    }
    unk4 = 0;
    unk8 = 0;
}

void chainUnlinkOnOwnerMatch(cf::CChainEffect* effect, u32 obj) {
    if (effect->unk4 == 0) {
        return;
    }
    if (effect->unk8 == 0) {
        return;
    }
    if (*(u32*)(effect->unk8) != obj) {
        return;
    }
    chainBindEffectLink(effect, 0, 0, 0, 0, 0);
}

void chainTeardownLinkClear(cf::CChainEffect* effect) {
    chainBindEffectLink(effect, 0, 0, 0, 0, 0);
    effect->unk4 = 0;
    effect->unk8 = 0;
}

// Clear the two link words (+0x04/+0x08) of the effect linkage object.
// Callers pass a cf::CChainEffect (retail signature is void*).
void chainClearTwoWords(void* effect) {
    ((cf::CChainEffect*)effect)->unk4 = 0;
    ((cf::CChainEffect*)effect)->unk8 = 0;
}

// Scan the manager's circular object list and bind-remove every object matching
// (id, p2). The scan repeats until a pass finds nothing; the return flags
// whether any object was matched (target 7).
int chainUnbindMatchingObjects(s32 id, u32 p2) {
    CChainManager* mgr;
    cf::CfObjectEff* item;
    CChainNode* node;
    int found = 0;
    int matched;
    goto scan;
loopback:
    found = 1;
scan:
    {
        mgr = (CChainManager*)getReslistBE8();
        node = mgr->field_04->field_00;
        while (node != mgr->field_04) {
            item = static_cast<cf::CfObjectEff*>(CollObjHasFlag64Bit5(node->field_08));
            if (item != 0 && id == item->unk8C_3) {
                if (p2 != 0) {
                    // Member pointer is stored rebased by 0x3E9C; the rebase
                    // must stay after the p2==0 test (short-circuit order).
                    u32 member = (u32)item->mField9C;
                    if (member != 0) {
                        member -= 0x3E9C;
                    }
                    if (p2 != member) {
                        goto next_node;
                    }
                }
                removeManagedObject((UnkClass_805764CC*)getInstance(), item);
                matched = 1;
                goto check;
            }
        next_node:
            node = node->field_00;
        }
        matched = 0;
    check:
        if (matched) {
            goto loopback;
        }
        return found;
    }
}