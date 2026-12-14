// Auto-scaffolded catalog TU for kyoshin/cf/chain/CChainActorEne
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CBattleManagerApi.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/chain/CChainActorEne.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/chain/CChainActorPc.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

// ---- Cross-TU helper declarations ---------------------------------------
// getEffOwner / findObjectById are mangled C++ retail symbols; the rest are
// plain (unmangled) C-ABI functions and are declared with C linkage.
extern "C" void* CPartsChange_GetActorTable(void);
extern "C" void* CPartsChange_FindActorByObj(void* list, void* obj);
extern "C" void* CPartsChange_FindActorById(void* list, u32 id);


// Battle-actor mash returned by CPartsChange_FindActorById; only the low flag word is read.
struct BattleActor {
    u8  _pad0[0xa0];
    u16 flagA0;   //0xa0
};

// Node in the circular gimmick object list returned by getReslistB48.
struct GlistNode {
    struct GlistNode* next;   //0x00
    u32  field_04;            //0x04
    cf::CfObject* obj;        //0x08
};

// List header whose 0x04 field is the sentinel node of the circular list.
struct GlistList {
    u32 field_00;             //0x00
    GlistNode* field_04;      //0x04
};

// Word view of the resolve-owner object: the sub-object pointer lives at
// +0x04 (same CChainBigObj shape as the PC-side TU).
struct EneOwnerObj {
    u8 _pad0[4];
    void* sub;   //0x04
};



// Resets chain state and clears the chain effect.
void cf::CChainActorEne::attach(cf::CfObjectActor* obj) {
    CChainActor::attach(obj);
    chainClearTwoWords(&mEffect);
}

// Drops any stock on the enemy, resets the chain effect, then the base detach.
void cf::CChainActorEne::detach() {
    clearStock();
    chainTeardownLinkClear(&mEffect);
    CChainActor::detach();
}

// Validates an enemy-chain candidate: non-null source, resolves the parts
// object id, and only then runs the chain logic.
int cf::CChainActorEne::checkReady(int arg) {
    if (arg == 0) return 0;
    void* handle = findObjectById(arg);
    void* obj = MapFx_ResolveOwner(handle);
    if (obj == 0) return 0;
    void* sub = ((EneOwnerObj*)obj)->sub;
    int v = *(int*)static_cast<cf::CObjectState*>(sub)->getStateData();
    if (testActorStatus(obj, &v, 0x803) != 0) {
        return CChainActor::checkReady(arg);
    }
    return 0;
}

// 4-arg effect bind: fills the constant 0xb9 class slot, forwards the other
// three args, and drives the 6th param from a non-zero flag sentinel.
void cf::CChainActorEne::bindEffect(int link, CChainActor* next, int arg) {
    chainBindEffectLink(&mEffect, link, 0xb9, (int)this, (int)next, arg != 0 ? 0x5f : 0);
}

// Tail-calls chainResolveMemberFromSrc binding the actor to the 0xba effect class.
void cf::CChainActorEne::makeEffect() {
    chainResolveMemberFromSrc(0xba, (u32*)this);
}

// True if this actor's timeline object is the one currently wired into the
// battle parts system, or if it carries the special 0x96b enemy-chain type.
int cf::CChainActorEne::isPrimary() const {
    cf::CfObjectEne* obj = getEffOwner__(unk0);
    if (obj != 0) {
        if (obj == (cf::CfObjectEne*)CPartsChange_FindActorByObj(CPartsChange_GetActorTable(), (void*)obj)) return 1;
        if (obj->unk8C_3 == 0x96b) return 1;
    }
    return 0;
}

// Compares two timeline objects by id; falls back to comparing their enemy
// chain types when the ids differ. Requires the flag bit at 0x3f00 on the
// second object.
int cf::CChainActorEne::isChainableWith(CfObjectActor* arg2) {
    if (arg2->unk64 & 4) {
        cf::CfObject* a1 = unk0;
        cf::CfObjectEne* e1 = getEffOwner__(a1);
        cf::CfObjectEne* e2 = getEffOwner__(arg2);
        if (e1->field_0x45c0 == e2->field_0x45c0) return 1;
        int s1 = (e1->unk8C_3 == 0x96b) || (e1->unk8C_3 == 0x96c);
        if (s1) {
            int s2 = (e2->unk8C_3 == 0x96b) || (e2->unk8C_3 == 0x96c);
            if (s2) return 1;
        }
    }
    return 0;
}

// Looks up the enemy actor wired into this chain's timeline and reads the
// "rework" flag bit (bit 1 of the 0xa0 flag word). For the special enemy-
// chain types (0x96b/0x96c) it first scans the gimmick object list for the
// 0x96b timeline and uses that id; otherwise it falls back to the actor's own
// timeline object.
// Special enemy-chain types (0x96b/0x96c) share the 0x96b timeline.
inline bool cf::CChainActorEne::isChainEneSpecial(cf::CfObjectEne* obj) {
    if (obj != 0) {
        return obj->unk8C_3 == 0x96b || obj->unk8C_3 == 0x96c;
    }
    return false;
}

// Scan the gimmick-object circular list for the 0x96b timeline owner.
inline cf::CfObjectEne* cf::CChainActorEne::findChainEneTimeline() {
    GlistList* list = (GlistList*)getReslistB48();
    for (GlistNode* node = list->field_04->next; node != list->field_04; node = node->next) {
        cf::CfObjectEne* o = getEffOwner__(node->obj);
        if (o != 0 && (int)o->unk8C_3 == 0x96b) {
            return o;
        }
    }
    return 0;
}

inline BattleActor* cf::CChainActorEne::findChainEneActor(cf::CfObjectEne* obj) {
    if (obj != 0) {
        return (BattleActor*)CPartsChange_FindActorById(CPartsChange_GetActorTable(), obj->field_0x45c0);
    }
    return 0;
}

int cf::CChainActorEne::hasStock() const {
    cf::CfObject* a0 = unk0;
    if (cf::CChainActorEne::isChainEneSpecial(getEffOwner__(a0))) {
        BattleActor* act = cf::CChainActorEne::findChainEneActor(cf::CChainActorEne::findChainEneTimeline());
        if (act != 0) return (act->flagA0 >> 1) & 1;
    }
    cf::CfObject* a2 = unk0;
    cf::CfObjectEne* o2 = getEffOwner__(a2);
    if (o2 != 0) {
        BattleActor* act = (BattleActor*)CPartsChange_FindActorById(CPartsChange_GetActorTable(), o2->field_0x45c0);
        if (act != 0) return (act->flagA0 >> 1) & 1;
    }
    return 0;
}

// Clears the "rework" (break/chain-related) bit on the enemy actor found
// through the timeline object of this chain actor, for both the special
// enemy chain case and the plain self case.
void cf::CChainActorEne::clearStock() const {
    cf::CfObject* a1 = unk0;
    if (cf::CChainActorEne::isChainEneSpecial(getEffOwner__(a1))) {
        BattleActor* act = cf::CChainActorEne::findChainEneActor(cf::CChainActorEne::findChainEneTimeline());
        if (act != 0) act->flagA0 &= ~2;
    }
    cf::CfObject* a2 = unk0;
    cf::CfObjectEne* obj2 = getEffOwner__(a2);
    if (obj2 != 0) {
        BattleActor* act2 = (BattleActor*)CPartsChange_FindActorById(CPartsChange_GetActorTable(), obj2->field_0x45c0);
        if (act2 != 0) act2->flagA0 &= ~2;
    }
}

// Classifies the actor's timeline object: 0x96b -> 0, 0x96c -> 1, missing -> 4,
// otherwise 3 minus (vtable state hook result truth).
int cf::CChainActorEne::getSlotType() {
    cf::CfObject* addr = unk0;
    cf::CfObjectEne* obj = getEffOwner__(addr);
    if (obj != 0) {
        if (obj->unk8C_3 == 0x96b) return 0;
        if (obj->unk8C_3 == 0x96c) return 1;
        int v = isPrimary();
        // 3 when hook false, 2 when true - a small-constant ternary if-converts
        // to MWCC's branchless neg/or/srawi/addi (sign mask of v plus 3).
        return (v != 0) ? 2 : 3;
    }
    return 4;
}
