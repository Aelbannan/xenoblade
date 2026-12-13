// Auto-scaffolded catalog TU for kyoshin/cf/CfObjectSelectorObj
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "monolib/util/reslist.hpp"
#include <nw4r/math.h>
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate
class CScn;

namespace cf {
class CfObject;
}

// ---------------------------------------------------------------------
// Imports (retail symbol names). Plain global declarations: MWCC does not
// mangle global-scope names, so these emit the exact retail symbols.
// ---------------------------------------------------------------------
// Retail emits bare (unmangled-C) symbol names for these imports; keep
// C linkage so the relocs reference the exact retail names.
extern "C" void __ct__cf_CfObjEnumList(u8* self);
// KEEP (extern-C cleanup 2026-10-23): calling these through operator delete/delete[]
// changes the extab cleanup actions (retail keeps the may-throw call shape).
extern "C" void __dl__FPv(void* p);
extern "C" void __dla__FPv(void* p);

extern u8 lbl_eu_8052585C[];   // reslist base vtable
extern u8 lbl_eu_8052BDD8[];   // selector inner vtable
extern f32 lbl_eu_80661DB0;

// Retail keeps these in split1.s (.sbss 0x80663F10/0x80663F14); declare
// extern so this TU emits no local storage.
extern f32 lbl_eu_80663F10;

// Opaque item tag for the top-level lists; only the pointer type matters.
class CfObjEnumItem;

// Enum-list rebuild / probe helpers shared with CfObjectEnumList.cpp are
// declared by the harness include chain (CTaskGame.hpp and friends); the
// list-rebuild ctors and scan helpers are declared here.
extern "C" {
void sortEntriesByScreenX(void* list);

void* findNextCleanObjectId(void* list, s32 index);
void* findPrevCleanObjectId(void* list, s32 index);
// testActorStatus / findObjectById come from the kyoshin headers (CChainTimer.hpp
// / CTalkWindow.hpp) already on the include chain.
// sortEntriesByDistance comes from CfObjectImplMove.hpp: (CfMoveEnumList*, u32).
}

// Selector request worker (defined below); bare C-linkage name matches
// retail (PLAN.md 17.6 approved rename fix).
namespace cf { class CfSelectorUnit; }
void Selector_RunRequest(cf::CfSelectorUnit* list);

// Layout view over an inner enum-list element slot.
struct SelEnumSlotView {
    u8 _pad_00[0x4];
    void* object;     // 0x04
    u8 _pad_08[0x14 - 0x8];
    f32 field_14;     // 0x14 (cached distance)
    u8 field_18;      // 0x18 (filter mark byte)
};

// Player aux block whose radius widens the distance threshold.
struct SelActorAuxView {
    u8 _pad_00[0x63C];
    f32 radius;
};


// Inner-selector flavour: old declared before cur.
template <>
_reslist_base<cf::CfObject*>::~_reslist_base() {
    *(void**)this = (void*)lbl_eu_8052585C;
    _reslist_node<cf::CfObject*>* old;
    _reslist_node<cf::CfObject*>* cur = mStartNodePtr->mNext;
    while (cur != mStartNodePtr) {
        old = cur;
        cur = cur->mNext;
        old->mNext = nullptr;
    }
    mStartNodePtr->mNext = mStartNodePtr;
    mStartNodePtr->mPrev = mStartNodePtr;
    if (!unk1C && mList != nullptr) {
        __dla__FPv(mList);
        mList = nullptr;
    }
}

// Top-level flavour: old declared before cur.
template <>
_reslist_base<CfObjEnumItem*>::~_reslist_base() {
    *(void**)this = (void*)lbl_eu_8052585C;
    _reslist_node<CfObjEnumItem*>* old;
    _reslist_node<CfObjEnumItem*>* cur = mStartNodePtr->mNext;
    while (cur != mStartNodePtr) {
        old = cur;
        cur = cur->mNext;
        old->mNext = nullptr;
    }
    mStartNodePtr->mNext = mStartNodePtr;
    mStartNodePtr->mPrev = mStartNodePtr;
    if (!unk1C && mList != nullptr) {
        __dla__FPv(mList);
        mList = nullptr;
    }
}

namespace cf {

// Retail instance-data layout for CfObjectSelectorObj.
// Retail accessors address fields relative to a flat 0x0 base (e.g.
// stw r4, 0x608c(r3)), but the class header declares a vtable plus
// oversized padding, which shifts the member offsets away from retail.
// Cast `this` to this layout to reproduce the retail offsets exactly.
// (Kept in the .cpp: the class header is outside this session's scope.)
struct CfSelectorLayout {
    u8 _pad_00[0x608C];
    u32 field_0x608C;
    u8 _pad_6090[0x6094 - 0x6090];
    u32 field_0x6094;
    u32 field_0x6098;
    u8 _pad_609C[0x66C4 - 0x609C];
    u32 field_0x66C4;
    u8 _pad_66C8[0x90D4 - 0x66C8];
    u32 field_0x90D4;
    u8 _pad_90D8[0x90E4 - 0x90D8];
    u32 field_0x90E4; // in-flight token / busy flag (0 = idle)
    u32 field_0x90E8;
    u32 field_0x90EC;
    u8 _pad_90F0[0x90F8 - 0x90F0];
    f32 field_0x90F8;
    u8 _pad_90FC[0x9108 - 0x90FC];
    u32 field_0x9108; // flags; bit0 = result pending
    u8 _pad_910C[0x9730 - 0x910C];
    u32 field_0x9730;
    u8 _pad_9734[0xC140 - 0x9734];
    u32 field_0xC140;
    u8 _pad_C144[0xC150 - 0xC144];
    u32 field_0xC150;
    u8 _pad_C154[0xC164 - 0xC154];
    f32 field_0xC164;
    u8 _pad_C168[0xC174 - 0xC168];
    u32 field_0xC174; // flags; bit0 = clear pending
    struct CfSelectorTarget {
        u8 _pad_00[0x3068];
        u32 field_0x3068; // flags; bits 2/3 toggled by setTargetFlag04/938
    };
    CfSelectorTarget* field_0xC178;
    u32 field_0xC17C;
    u32 field_0xC180; // flags; low byte + bits 20-23
};

// Top-level list wrapper: keeps the custom clear/destroy variants used by
// Selector_ResetState.
class CfObjEnumList : public reslist<CfObjEnumItem*> {
public:
    // Retail reslist::destroyList: clear + free + reset capacity.
    void destroyList() {
        _reslist_node<CfObjEnumItem*>* old;
        _reslist_node<CfObjEnumItem*>* cur = this->mStartNodePtr->mNext;
        while (cur != this->mStartNodePtr) {
            old = cur;
            cur = cur->mNext;
            old->mNext = NULL;
        }
        this->mStartNodePtr->mNext = this->mStartNodePtr;
        this->mStartNodePtr->mPrev = this->mStartNodePtr;
        if (this->unk1C == false && this->mList != NULL) {
            __dla__FPv(this->mList);
            this->mList = NULL;
        }
        this->mCapacity = 0;
    }

    // Variant used by the top-level list teardowns; declaring cur before old
    // flips MWCC's register assignment at those inline sites.
    void teardownTop();

    // Filters defined in CfObjectEnumList.cpp (canonical declarations in
    // CfObjectEnumList.hpp; this TU keeps its own reslist-based view).
    void filterOnScreen(CScn* scene, u32 options);
    void filterInRange(ml::CVec3* spot, u32 options, float range);
    void removeMarked();
    void appendEnumEntries(CfObjEnumList* src);
    void startEnumObjects(u32 type, u32 filter);
    void sortEntriesByDistance(ml::CVec3* spot);
    void rebuildByDistanceCone(ml::CVec3* spot, u32 flags, float range, float cone,
                               float angleOffset);
    u32 getObjectIdAt(int index);
    void* getEntryAt(int index);

    void clearList() {
        _reslist_node<CfObjEnumItem*>* cur = this->mStartNodePtr->mNext;
        _reslist_node<CfObjEnumItem*>* old;
        while (cur != this->mStartNodePtr) {
            old = cur;
            cur = cur->mNext;
            old->mNext = NULL;
        }
        this->mStartNodePtr->mNext = this->mStartNodePtr;
        this->mStartNodePtr->mPrev = this->mStartNodePtr;
        if (this->unk1C == false && this->mList != NULL) {
            __dla__FPv(this->mList);
            this->mList = NULL;
        }
        this->mCapacity = 0;
    }
};

// Inner selector list wrapper.
class CfSelUnitList : public reslist<cf::CfObject*> {
public:
    void teardownInner();
    // Retail reslist::destroyList: clear + free + reset capacity.
    void destroyList() {
        _reslist_node<cf::CfObject*>* old;
        _reslist_node<cf::CfObject*>* cur = this->mStartNodePtr->mNext;
        while (cur != this->mStartNodePtr) {
            old = cur;
            cur = cur->mNext;
            old->mNext = NULL;
        }
        this->mStartNodePtr->mNext = this->mStartNodePtr;
        this->mStartNodePtr->mPrev = this->mStartNodePtr;
        if (this->unk1C == false && this->mList != NULL) {
            __dla__FPv(this->mList);
            this->mList = NULL;
        }
        this->mCapacity = 0;
    }
};

// Selector unit: vtable + embedded list + per-request scalar state block.
// Retail places two instances at obj+0x60A0 and obj+0x910C, so the state
// words land at absolute 0x90E4../0xC150.. respectively.
class CfSelectorUnit {
public:
    u32 vtable;                   // +0x0000 (lbl_eu_8052BDD8)
    CfSelUnitList mList;          // +0x0004 (0x20 bytes)
    u8 _pad24[0x624 - 0x24];      // +0x0024-0x0623
    u32 mCount;                   // +0x0624 (inner list ptr-array count)
    u8 _pad628[0x3034 - 0x628];   // +0x0628-0x3033
    u32 w3034;               // +0x3034 (abs 0x90D4 / 0xC0D4)
    u8 _pad3038[0x3044 - 0x3038]; // +0x3038-0x3043
    u32 w3044;               // +0x3044
    u32 w3048;               // +0x3048
    u32 w304C;               // +0x304C
    u32 w3050;               // +0x3050
    CfObjectMove* w3054;     // +0x3054 (position source: actor's CfObjectMove base)
    f32 f3058;               // +0x3058
    f32 f305C;               // +0x305C
    f32 f3060;               // +0x3060
    CfObjectActor* w3064;    // +0x3064 (owning actor)
    u32 w3068;               // +0x3068

    // Arms a pending request: source object, enum options, result seed.
    void setRequest(CfObjectMove* src, u32 opt1, u32 opt2, u32 seed) {
        w3054 = src;
        w3068 = (w3068 | 1) & 0xFFFFFFF3;
        w3044 = seed;
        w3048 = opt1;
        w304C = opt2;
    }
};

// Full selector data block (retail size 0xC188).
class CfObjectSelectorData {
public:
    CfObjEnumList mList1;       // 0x0000 (0x20)
    u8 _pad20[0x620 - 0x20];    // 0x0020-0x061F
    u32 field620;               // 0x0620 candidate count
    u8 _pad624[0x3040 - 0x624]; // 0x0624-0x303F
    CfObjEnumList mList2;       // 0x3040
    u8 _pad3060[0x3660 - 0x3060]; // 0x3060-0x365F
    u32 field3660;              // 0x3660 previously selected id
    u8 _pad3664[0x6080 - 0x3664]; // 0x3664-0x607F
    u32 field6080;               // 0x6080
    u8 _pad6084[0x608C - 0x6084]; // 0x6084-0x608B
    u32 field608C;               // 0x608C
    u8 _pad6090[0x6094 - 0x6090]; // 0x6090-0x6093
    u32 field6094;               // 0x6094
    u32 field6098;               // 0x6098
    u8 _pad609C[0x60A0 - 0x609C]; // 0x609C-0x609F
    CfSelectorUnit mInner1;      // 0x60A0-0x910B
    CfSelectorUnit mInner2;      // 0x910C-0xC177
    u8* fieldC178;               // 0xC178
    CfObjectActor* fieldC17C;    // 0xC17C (owning actor)
    u32 fieldC180;               // 0xC180
    u32 fieldC184;               // 0xC184
};

void CfObjectSelectorObj::setFloatPair(float val) {
    CfSelectorLayout* self = reinterpret_cast<CfSelectorLayout*>(this);
    self->field_0x90F8 = val;
    self->field_0xC164 = val;
}

unsigned long CfObjectSelectorObj::testFlagBit10() {
    CfSelectorLayout* self = reinterpret_cast<CfSelectorLayout*>(this);
    return (self->field_0xC180 >> 10) & 1;
}

void CfObjectSelectorObj::setTargetFlag04() {
    CfSelectorLayout* self = reinterpret_cast<CfSelectorLayout*>(this);
    self->field_0xC178->field_0x3068 |= 4;
}

void CfObjectSelectorObj::setTargetFlag08() {
    CfSelectorLayout* self = reinterpret_cast<CfSelectorLayout*>(this);
    self->field_0xC178->field_0x3068 |= 8;
}

void CfObjectSelectorObj::setRequestParams(unsigned int a, unsigned int b, unsigned int c) {
    CfSelectorLayout* self = reinterpret_cast<CfSelectorLayout*>(this);
    self->field_0x608C = a;
    self->field_0x6094 = b;
    self->field_0x6098 = c;
    self->field_0x90E8 = a;
    self->field_0x90EC = b;
}

}

extern cf::CfObjectSelectorData* lbl_eu_80663F14;

cf::CfObjectSelectorObj* Selector_GetInstance() {
    return (cf::CfObjectSelectorObj*)lbl_eu_80663F14;
}

// Common selector-request sequence: point 0xC178 at the primary inner list,
// mark the request active (0xC180 low byte = 2), carry over the adjusted
// handle, flag 0x9108 as pending, run the list walk, report result arrival.
bool Selector_IssueRequest(cf::CfObjectSelectorObj* obj, unsigned int a, unsigned int b, unsigned int c) {
    cf::CfObjectSelectorData* self = reinterpret_cast<cf::CfObjectSelectorData*>(obj);
    u32 sel = self->fieldC180 & 0xFFFFFF00;
    self->fieldC178 = (u8*)&self->mInner1;
    self->fieldC180 = sel | 2;
    self->mInner1.setRequest(self->fieldC17C, a, b, c);
    Selector_RunRequest(&self->mInner1);
    return self->mInner1.w3044 != 0;
}

// Re-issues the current filter values (0x608C/0x6094/0x6098) as a request.
extern "C" bool Selector_ReissueRequest(cf::CfObjectSelectorObj* obj, unsigned int) {
    cf::CfObjectSelectorData* self = reinterpret_cast<cf::CfObjectSelectorData*>(obj);
    u32 sel = self->fieldC180 & 0xFFFFFF00;
    self->fieldC178 = (u8*)&self->mInner1;
    self->fieldC180 = sel | 2;
    self->mInner1.setRequest(self->fieldC17C, self->field608C, self->field6094, self->field6098);
    Selector_RunRequest(&self->mInner1);
    return self->mInner1.w3044 != 0;
}

u32 Selector_FetchResult(cf::CfObjectSelectorObj* obj) {
    cf::CfSelectorLayout* self = reinterpret_cast<cf::CfSelectorLayout*>(obj);
    u32 zero = 0;
    if (self->field_0x90E4 == 0) return zero;

    u32 sel = self->field_0xC180;
    // Keep only the low byte of 0xC180, set bit0, then clear bits 8-11.
    self->field_0xC180 = ((sel & 0xFFFFFF00) | 1) & ~0xF00;
    self->field_0xC178 = reinterpret_cast<cf::CfSelectorLayout::CfSelectorTarget*>(zero);
    if ((self->field_0xC174 & 1) != 0) {
        self->field_0xC174 = zero;
        self->field_0xC150 = zero;
        self->field_0x9730 = zero;
        self->field_0xC140 = zero;
    }

    u32 result;
    if (!(self->field_0x9108 & 1)) {
        result = 0;
    } else {
        result = self->field_0x90E4;
        self->field_0x9108 = 0;
        self->field_0x90E4 = 0;
        self->field_0x66C4 = 0;
        self->field_0x90D4 = 0;
    }
    return result;
}

// Stores the new third filter into 0x6098 before re-issuing the request.
bool Selector_UpdateFilter(cf::CfObjectSelectorObj* obj, unsigned int c) {
    cf::CfObjectSelectorData* self = reinterpret_cast<cf::CfObjectSelectorData*>(obj);
    obj->setRequestParams(self->field608C, self->field6094, c);
    self->fieldC180 = (self->fieldC180 & 0xFFFFFF00) | 2;
    self->fieldC178 = (u8*)&self->mInner1;
    self->mInner1.setRequest(self->fieldC17C, self->field608C, self->field6094, self->field6098);
    Selector_RunRequest(&self->mInner1);
    return self->mInner1.w3044 != 0;
}

// ---------------------------------------------------------------------
// Selector_RunRequest (selector request worker).
// Rebuilds the inner enum list for the pending request, then optionally
// applies the distance/cone filter pass (w304C bit 0x4000), and finally
// resolves the requested object id via the projected rebuild + search
// helpers.  Result lands in w3044; status bits land in w3068.
// ---------------------------------------------------------------------
void Selector_RunRequest(cf::CfSelectorUnit* self) {
    if (!(self->w3068 & 1)) {
        return;
    }
    reinterpret_cast<cf::CfObjEnumList*>(&self->mList)->startEnumObjects(self->w3048, self->w304C);
    if (0.0f != self->f3058) {
        ml::CVec3* spot = self->w3054->CfObject_getPosVector();
        reinterpret_cast<cf::CfObjEnumList*>(&self->mList)->filterInRange(spot, 0, self->f3058);
    }

    if (self->w304C & 0x4000) {
        // Distance / facing-cone filter pass over the enumerated entries.
        nw4r::math::VEC3 delta;
        nw4r::math::VEC3 d;
        const f32 twoPi = ml::tau;
        nw4r::math::VEC3* dp = &d;
        const f32 pi = ml::pi;
        nw4r::math::VEC3* deltap = &delta;
        for (u32 i = 0; i < self->mCount; i++) {
            SelEnumSlotView* info =
                reinterpret_cast<SelEnumSlotView*>(
                    reinterpret_cast<cf::CfObjEnumList*>(&self->mList)->getEntryAt(i));
            if (static_cast<cf::CfObject*>(info->object)->unk64 & 4) {
                continue;
            }
            // Stale-distance entries are re-marked before the cone test.
            if (info->field_14 > self->f305C) {
                info->field_18 |= 0x70;
            }
            if (static_cast<cf::CfObject*>(info->object)->unk64 & 0x100) {
                continue;
            }
            f32 range = self->f305C; // distance threshold (+ aux radius)
            SelActorAuxView* aux =
                reinterpret_cast<SelActorAuxView*>(func_800BBC0C(info->object));
            if (aux != NULL) {
                range += aux->radius;
            }
            // Player position (CfObjectMove base, slot 0xAC) and
            // facing angle (owner slot 0x5B4).
            const nw4r::math::VEC3* playerPos =
                reinterpret_cast<const nw4r::math::VEC3*>(
                    self->w3064->CfObject_getPosVector());
            f32 facing = self->w3064->CfObject_getMoveHeadAngle();
            f32 cone = self->f3060; // half-angle

            nw4r::math::VEC3* pos = reinterpret_cast<nw4r::math::VEC3*>(
                static_cast<cf::CfObject*>(info->object)->CfObject_getPosVector());
            nw4r::math::VEC3Sub(deltap, pos, playerPos);
            d.x = deltap->x;
            d.y = deltap->y;
            d.z = deltap->z;
            f32 dist = PSVECMag((const Vec*)dp);
            f32 ang = 0.024543693f * nw4r::math::Atan2FIdx(d.x, d.z) - facing;
            while (pi <= ang) {
                ang -= twoPi;
            }
            while (ang < -pi) {
                ang += twoPi;
            }
            bool hit = range >= dist && -(cone * 0.5f) <= ang &&
                       ang <= cone * 0.5f;
            if (!hit) {
                info->field_18 |= 0x70;
            }
        }
        reinterpret_cast<cf::CfObjEnumList*>(&self->mList)->removeMarked();
    }

    reinterpret_cast<cf::CfObjEnumList*>(&self->mList)->filterOnScreen(reinterpret_cast<CScn*>(self->w3050), 1);
    if (self->w3044 == 0) {
        ml::CVec3* spot = self->w3054->CfObject_getPosVector();
        reinterpret_cast<cf::CfObjEnumList*>(&self->mList)->sortEntriesByDistance(spot);
        u32 got =
            (u32)findFirstCleanObjectId(reinterpret_cast<CfMoveEnumList*>(&self->mList));
        self->w3044 = got;
        self->w3068 &= ~0x30000000u;
        if (got == 0) {
            self->w3068 |= 0x10;
        }
    } else {
        sortEntriesByScreenX(&self->mList);
        // Find the current result entry's index in the rebuilt list.
        u32 idx = 0;
        do {
            if (reinterpret_cast<cf::CfObjEnumList*>(&self->mList)->getObjectIdAt(idx) == self->w3044) {
                break;
            }
            idx++;
        } while (idx < self->mCount);
        if (idx == self->mCount) {
            self->w3044 = 0;
            self->w3068 |= 0x10;
            return;
        }
        // Navigation flags pick the neighbour-scan direction.
        u32 flags = self->w3068;
        if (!(flags & 0x20) && !(flags & 0x40)) {
            if (flags & 4) {
                self->w3044 = (u32)findNextCleanObjectId(&self->mList, idx);
            } else if (flags & 8) {
                self->w3044 = (u32)findPrevCleanObjectId(&self->mList, idx);
            }
        }
        self->w3068 &= ~0x30000000u;
    }
}

// ---------------------------------------------------------------------
// Selector_ReinitState (retail 0x800FE934, size 0xAC).
// Re-initialises the selector state when the singleton exists.
// ---------------------------------------------------------------------
void Selector_ReinitState(cf::CfObjectSelectorData* obj, u32 a4, u32 a5) {
    if (lbl_eu_80663F14 == NULL) return;

    u32 zero = 0;
    u32 v608C = 0x80000004;
    u32 v6094 = 0x4002;
    obj->mInner1.w3044 = zero;
    obj->mInner1.w3048 = zero;
    obj->mInner1.w304C = zero;
    obj->mInner1.w3050 = a5;
    obj->mInner1.f3058 = 0.0f;
    obj->mInner1.w3068 = zero;
    obj->mInner2.w3044 = zero;
    obj->mInner2.w3048 = zero;
    obj->mInner2.w304C = zero;
    obj->mInner2.w3050 = a5;
    obj->mInner2.f3058 = 0.0f;
    obj->mInner2.w3068 = zero;
    obj->mInner1.f305C = lbl_eu_80661DB0;
    obj->mInner2.f305C = lbl_eu_80661DB0;
    obj->mInner1.f3060 = lbl_eu_80663F10;
    obj->mInner2.f3060 = lbl_eu_80663F10;
    obj->mInner1.w3064 = reinterpret_cast<cf::CfObjectActor*>(a4);
    obj->mInner2.w3064 = reinterpret_cast<cf::CfObjectActor*>(a4);
    obj->fieldC184 = a5;
    obj->fieldC178 = NULL;
    obj->fieldC17C = reinterpret_cast<cf::CfObjectActor*>(a4);
    obj->field6080 = zero;
    obj->fieldC180 = obj->field6080 | 1;
    obj->field608C = v608C;
    obj->field6094 = v6094;
    obj->field6098 = zero;
    obj->mInner1.w3048 = v608C;
    obj->mInner1.w304C = v6094;
}

// ---------------------------------------------------------------------
// CfObjectSelectorObj::create (retail 0x800FE634, size 0xD0).
// Singleton factory: allocate the 0xC188 data block, construct the four
// resource lists (two top-level, one inside each inner selector), then
// reset the scalar state fields.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorObj::create() {
    if (lbl_eu_80663F14 == NULL) {
        cf::CfObjectSelectorData* obj = (cf::CfObjectSelectorData*)mtl::MemManager::allocate(0xC188, mtl::MemManager::getHandleMEM2());
        if (obj != NULL) {
            __ct__cf_CfObjEnumList((u8*)&obj->mList1);
            __ct__cf_CfObjEnumList((u8*)&obj->mList2);
            obj->mInner1.vtable = (u32)lbl_eu_8052BDD8;
            __ct__cf_CfObjEnumList((u8*)&obj->mInner1.mList);
            u32 zero = 0;
            obj->mInner1.w3044 = zero;
            f32 fv = 0.0f;
            obj->mInner1.w3048 = zero;
            obj->mInner1.w3050 = zero;
            obj->mInner1.w3054 = (cf::CfObjectMove*)zero;
            obj->mInner1.f3058 = fv;
            obj->mInner1.w3068 = zero;
            obj->mInner2.vtable = (u32)lbl_eu_8052BDD8;
            __ct__cf_CfObjEnumList((u8*)&obj->mInner2.mList);
            obj->mInner2.w3044 = zero;
            fv = 0.0f;
            obj->mInner2.w3048 = zero;
            obj->mInner2.w3050 = zero;
            obj->mInner2.w3054 = (cf::CfObjectMove*)zero;
            obj->mInner2.f3058 = fv;
            obj->mInner2.w3068 = zero;
            obj->fieldC180 = zero;
        }
        lbl_eu_80663F14 = obj;
    }
}

// ---------------------------------------------------------------------
// CfObjectSelectorObj::destroy (retail 0x800FE704, size 0x230).
// Singleton destroy: deleting destructor of the data block (four member
// destructors inlined) then clear the singleton pointer.
// ---------------------------------------------------------------------
void cf::CfObjectSelectorObj::destroy() {
    cf::CfObjectSelectorData* obj = lbl_eu_80663F14;
    if (obj != NULL) {
        // Fully implicit destructor chain: delete expands to the two leading
        // obj guards (skip-to-clear), the four generated member teardowns,
        // then __dl__FPv.
        delete obj;
        lbl_eu_80663F14 = NULL;
    }
}

// ---------------------------------------------------------------------
// Selector_ResetState (retail 0x800FE9E0, size 0x20C).
// Non-deleting reset: re-initialise the scalar state and clear the four
// resource lists (walk + free + reset capacity) when the singleton exists.
// ---------------------------------------------------------------------
void Selector_ResetState(cf::CfObjectSelectorData* obj) {
    if (lbl_eu_80663F14 != NULL) {
        obj->mInner1.w3044 = 0;
        obj->mInner1.w3048 = 0;
        obj->mInner1.w304C = 0;
        obj->mInner1.w3050 = 0;
        obj->mInner1.w3054 = 0;
        obj->mInner1.f3058 = 0.0f;
        obj->mInner1.w3068 = 0;
        obj->mInner1.mList.destroyList();
        obj->mInner2.w3044 = 0;
        obj->mInner2.w3048 = 0;
        obj->mInner2.w304C = 0;
        obj->mInner2.w3050 = 0;
        obj->mInner2.w3054 = 0;
        obj->mInner2.f3058 = 0.0f;
        obj->mInner2.w3068 = 0;
        obj->mInner2.mList.destroyList();
        obj->mList1.clearList();
        obj->mList2.clearList();
        u32 zero = 0;
        obj->fieldC178 = (u8*)zero;
        obj->fieldC17C = (cf::CfObjectActor*)zero;
        // Store-forwarding of fieldC17C is what yields retail's ori r0,r4,1.
        obj->fieldC180 = (u32)obj->fieldC17C | 1;
    }
}

// ---------------------------------------------------------------------
// Selector_SetActive (retail 0x800FF348, size 0xB0).
// Toggles the 0x40 "selected" bits on both selector-target states and the
// 0x100 "active" bit, but only when the request direction matches the
// current activation state.
// ---------------------------------------------------------------------
void Selector_SetActive(cf::CfObjectSelectorData* obj, u32 arg4) {
    // Proceed only when the request direction differs from the active state.
    u32 flag = obj->fieldC180 & 0x100;
    // Redundant-looking nested guards are preserved because MWCC keeps the
    // inner checks as separate compares (no cross-block folding).
    if (flag || arg4 == 0) {
        if (flag == 0) return;
        if (arg4 != 0) return;
    }
    if (arg4 != 0) {
        obj->mInner1.w3068 |= 0x40;
    } else {
        obj->mInner1.w3068 &= ~0x40;
    }
    if (arg4 != 0) {
        obj->mInner2.w3068 |= 0x40;
    } else {
        obj->mInner2.w3068 &= ~0x40;
    }
    if (arg4 == 0) {
        obj->fieldC180 &= ~0x100;
    } else {
        obj->fieldC180 |= 0x100;
    }
}

// ---------------------------------------------------------------------
// Selector_FrameUpdate: per-frame selector update. Refreshes both inner request
// lists, honours pending clear flags on the 0xC174 / 0x9108 state words,
// then rebuilds the candidate list (mList2) and either confirms the
// current selection, scans for it, or resets the singleton's primary
// request when no valid candidate survives.
// ---------------------------------------------------------------------

// Result of owner+0x3E9C slot 0x110: carries a cached distance at +0x14.
struct SelAuxInfo {
    u8 _pad00[0x14];
    f32 dist; // 0x14
};

void Selector_FrameUpdate(cf::CfObjectSelectorData* self) {
    // Early guards: owner pointer only lives in a scratch register here.
    cf::CfObjectActor* probe = self->fieldC17C;
    if (probe == NULL || probe->mSubObj38 == NULL) return;

    Selector_RunRequest(&self->mInner1);
    Selector_RunRequest(&self->mInner2);

    // Pending-clear flag A: bit 29 of 0xC180 gates the 0xC174 clear word.
    if (self->fieldC180 & 0x4) {
        u32 v = self->mInner2.w3068; // abs 0xC174
        if ((v & 0x10) && (v & 1)) {
            self->mInner2.w3068 = 0;
            self->mInner2.w3044 = 0;
            self->mInner2.mCount = 0;
            self->mInner2.w3034 = 0;
        }
        self->fieldC180 = (self->fieldC180 & 0xFFFFFF00) | 2;
    }
    // Pending-clear flag B: bit 30 of 0xC180 gates the 0x9108 clear word.
    if (self->fieldC180 & 0x2) {
        u32 v = self->mInner1.w3068; // abs 0x9108
        if ((v & 0x10) && (v & 1)) {
            self->mInner1.w3068 = 0;
            self->mInner1.w3044 = 0;
            self->mInner1.mCount = 0;
            self->mInner1.w3034 = 0;
        }
        self->fieldC180 = ((self->fieldC180 & 0xFFFFFF00) | 1) & 0xFFFFF0FF;
    }

    {
        cf::CfObjectActor* owner = self->fieldC17C;
        u32 token = *(u32*)static_cast<cf::CObjectState*>(owner->cf::CActorState::unk4)->getStateData();
        if (testActorStatus(reinterpret_cast<void*>(owner), &token, 3) == 0) {
            goto l_ff100;
        }
    }

    {
        cf::CfObjectSelectorData* sel = lbl_eu_80663F14;
        cf::CfObject* obj = static_cast<cf::CfObject*>(
            findObjectById((int)sel->mInner1.w3044));
        u32 f180 = self->fieldC180;
        if ((f180 & 0x400) || (f180 & 0x100) ||
            (obj != NULL && (obj->unk64 & 0x4))) {
            goto l_ff0dc;
        }

        self->mList1.startEnumObjects(0xB00, 0x8802);
        self->mList2.startEnumObjects(0x1000, 2);
        ml::CVec3* pos = self->fieldC17C->CfObject_getPosVector();
        f32 facing = self->fieldC17C->CfObject_getMoveHeadAngle();
        self->mList1.rebuildByDistanceCone(pos, 0, lbl_eu_80661DB0, lbl_eu_80663F10, facing);
        pos = self->fieldC17C->CfObject_getPosVector();
        self->mList2.filterInRange(pos, 0, lbl_eu_80661DB0);
        self->mList1.appendEnumEntries(&self->mList2);
        pos = self->fieldC17C->CfObject_getPosVector();
        self->mList1.sortEntriesByDistance(pos);

        if (self->field620 == 0) goto l_ff090;

        if (self->fieldC17C->mSubObj38->hasAnyFlags(2) == 0)
            goto l_fee90;
        SelAuxInfo* aux = static_cast<SelAuxInfo*>(self->fieldC17C->CfObject_getCurrentTarget());
        if (aux->dist > 0.01f) goto l_fee90;
        if (self->field6080 == self->field3660) goto l_ffeff4;
        goto l_fee90;
    }

l_fee90:
    // Current selection lost or invalid.
    {
        u32 fl = static_cast<cf::CfObject*>(
            findObjectById(self->mList1.getObjectIdAt(0)))->unk64;
        if ((fl & (0x8 | 0x100 | 0x4000)) || (fl & 0x8000)) {
            // Tear down pending request state on the singleton.
            cf::CfObjectSelectorData* s = lbl_eu_80663F14;
            if (s->mInner1.w3044 != 0) {
                u32 c = s->fieldC180;
                s->fieldC180 = ((c & 0xFFFFFF00) | 1) & 0xFFFFF0FF;
                s->fieldC178 = NULL;
                u32 v = s->mInner2.w3068;
                if (v & 1) {
                    s->mInner2.w3068 = 0;
                    s->mInner2.w3044 = 0;
                    s->mInner2.mCount = 0;
                    s->mInner2.w3034 = 0;
                }
                if (s->mInner1.w3068 & 1) {
                    s->mInner1.w3068 = 0;
                    s->mInner1.w3044 = 0;
                    s->mInner1.mCount = 0;
                    s->mInner1.w3034 = 0;
                }
            }
            // Reissue a fresh request on the primary inner list.
            u32 cur = self->mList1.getObjectIdAt(0);
            s->fieldC180 = (s->fieldC180 & 0xFFFFFF00) | 2;
            s->fieldC178 = (u8*)&s->mInner1;
            s->mInner1.setRequest(s->fieldC17C, 0x80000004, 0x4002, cur);
            Selector_RunRequest(&s->mInner1);
            self->fieldC17C->mSubObj38->toggleObjectMask8(4, 1);
        }
        self->fieldC17C->mSubObj38->toggleObjectMask8(2, 1);
        goto l_ff0d0;
    }

l_ffeff4:
    // Scan the rebuilt candidates for the currently highlighted entry.
    {
        void* target = findObjectById((int)lbl_eu_80663F14->mInner1.w3044);
        u32 found = 0;
        for (u32 i = 0; i < self->field620; i++) {
            cf::CfObject* o = static_cast<cf::CfObject*>(
                findObjectById(self->mList1.getObjectIdAt(i)));
            if ((void*)o == target) {
                u32 fl = o->unk64;
                if ((fl & (0x8 | 0x100 | 0x4000)) || (fl & 0x8000)) {
                    found = 1;
                    break;
                }
            }
        }
        self->fieldC17C->mSubObj38->toggleObjectMask8(4, found);
        goto l_ff0d0;
    }

l_ff090:
    // No candidates at all: notify both manager channels.
    {
        self->fieldC17C->mSubObj38->clearObjectMask8(4);
        self->fieldC17C->mSubObj38->clearObjectMask8(2);
        goto l_ff0d0;
    }

l_ff100:
    self->fieldC17C->mSubObj38->clearObjectMask8(4);
    goto l_end;

l_ff0dc:
    self->fieldC17C->mSubObj38->clearObjectMask8(4);
    goto l_end;

l_ff0d0:
    self->field6080 = self->field3660;
l_end:
    // Retire one-shot bits once the request cycle has drained.
    u32 c = self->fieldC180;
    if (c & 0x100) {
        self->mInner1.w3068 &= 0xFFFFFFBF;
        self->mInner2.w3068 &= 0xFFFFFFBF;
        self->fieldC180 = c & 0xFFFFFEFF;
    }
}

void sinit_800FEA14() {
    lbl_eu_80663F10 = 14.0f * (ml::pi / 18.0f);
}
