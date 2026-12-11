// Auto-scaffolded catalog TU for kyoshin/cf/CPartsChange
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // canonical isResourceFlagSet decl
#include "kyoshin/cf/CfSoundMan.hpp"     // real CfSoundMan::playActorSound
#include "monolib/math/Random.hpp"       // real ml::math::mtRand
#include <nw4r/math/math_triangular.h>   // real SinFIdx / CosFIdx
#include <nw4r/db/db_assert.h>           // real nw4r::db::Warning
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"  // real CActorParam virtuals at primary-vtable slots
#include "kyoshin/cf/object/CfObjectActor.hpp"  // real actor hierarchy (CfObjectMove at +0x3E9C)
#include "kyoshin/cf/object/CfObjectTbox.hpp"  // real Tbox object (field_73C)
#include "monolib/util/reslist.hpp"  // real _reslist_base layout for the manager list
#include "monolib/util/CPathUtil.hpp"
#include <string.h>
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

using cf::CfPartyInfo;
using cf::CfPartyInfoSortKey;
using cf::CfActorAccessors;
using cf::CfObjectPcExt;

// Real owner of the CfObjectMove subobject at actor+0x3E9C. Base members are
// reached by member access through the derived pointer (no null-guarded
// upcast), exactly as the retail code addresses them.
static inline cf::CfObjectActor* asActor(void* p) {
    return static_cast<cf::CfObjectActor*>(p);
}
// Counted view debt for the two tail regions whose real owner header clashes
// with this TU (VS-OBJ CfObjectPc / CfObjectMove): keep them explicit.
struct CfObjectPcTailView {
    u8 _pad[0x45C0];
    u16 field_45C0;
    u16 field_45C2;
    u16 field_45C4;
    u16 field_45C6;
    u16 field_45C8;
};
struct PcExt60CView {
    u8 _pad[0x60C];
    void* slot;
};

struct CfPartsElem4C {
    u8 pad_00[0x10];
    f32 field_10;
    f32 field_14;
    f32 field_18;
    u16 field_1C;
    u16 field_1E;
    u16 field_20;    // 0x20
    u16 field_22;    // 0x22
    u8 pad_24;       // 0x24
    u8 field_25;     // 0x25
    u8 field_26;     // 0x26
    u8 field_27[9];  // 0x27
    u8 field_30[9];  // 0x30
    u8 field_39[9];  // 0x39
    u8 field_42[9];  // 0x42
};
// The manager's element table is its first sub-object: a 0x200-entry array
// followed by the live count. A 16-slot actor table and the party-info
// reslist follow at higher offsets in the manager object.
struct CfPartsElemArray {
    CfPartsElem4C mElems[0x200];
    u32 mCount;
};
struct CfPartsManager {
    CfPartsElemArray mElems;
};
// Load-flag halfwords of the manager object reached through spPartsActorTable
// (+0xB276 cleared when a load starts, +0xB278 set to the load flag).
struct PartsLoadFlags {
    u8 _pad[0xB276];
    u16 clearB276;  // +0xB276
    u16 setB278;    // +0xB278
};

// 8-byte slot pair (id + payload), e.g. the FindFreeSlot table.
struct SlotPair8 {
    u32 id;
    u32 data;
};
// Pointer-first view of an 8-byte slot pair (exact layout): the entry
// GetSlotEntryAt indexes holds its object link in the first word.
struct SlotPtr8 {
    void* ptr;  // 0x00
    u32 data;   // 0x04
};
// Actor slot table: 16 SlotPair8 entries, live-count words at +0x94/+0xA0/+0xA2.
struct ActorSlotTable {
    SlotPair8 slots[16];
    u8 _pad80[0x14];
    u32 f94;
    u8 _pad98[8];
    u16 fA0;
    s16 fA2;
};
// Intrusive list node for the +0xA808 list (next/prev/key at +0/+4/+8).
struct PartsRNode {
    PartsRNode* next;
    PartsRNode* prev;
    u32 key;
};
// ---- retail data labels / runtime helpers ----------------------------------
extern "C" {

// CfPartyInfo pose-dispatch table (0x80532AF0): 12-byte CodeWarrior member
// function pointers {delta, vtableIndex=-1, fn}, selected by field_0C.
extern int (cf::CfPartyInfo::*const lbl_eu_80532AF0)(void*);
void __ptmf_scall();

// BDAT name-table handle and its column-name string block.
extern const char sPartsChangeColumnNames[];
u32 getBdatStringColumnValue(void* bdat, const char* col, s32 index);

// Manager-object helpers used by TeardownContainer.



int CPartsChange_DispatchChangeRecord(void* mgr, void* elem, void* pRecord, int flags);

// Slot-name format string ("%s%s") and the "_ppp" name prefix pointer.
extern const char lbl_eu_80503BFC[];
extern const char* lbl_eu_806624E8;

// Collection-state helpers (raw retail symbol spellings).
extern u32 gmGameFlags;
void awardCollectCount(void* self);
int isCollepediaId(void* self);
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
void CtrlObjectParam_BumpArtsCounter(void* p, int flag);
void* getPlayer__Q22cf13CfGameManagerFi(int idx);
void fireLvUpMode2(void* p);

// Reslist vtables (0x80532AE4 base / 0x80532ACC derived), runtime alloc
// helpers and the manager-instance globals.
extern void* lbl_eu_80532AE4[];
extern void* lbl_eu_80532ACC[];
extern const f32 lbl_eu_80667AD0;
extern const f32 lbl_eu_80667B28;
extern int spPartsLandmarkTable;
extern u32 spPartsActorTable;
extern unsigned char sPartsChangeEntryActive;
extern s16 sPartsChangeScratch;
extern s16 sPartsChangeLoadState;



// Pose floor constant (0.0f; name-guess, .sdata2 0x80667AD4).
extern const f32 sPartsChangeZeroF;

// Same-TU helpers referenced before their definitions below. noinline keeps
// MWCC from inlining the (stub) bodies and collapsing retail's bl sites.
void* CPartsChange_FindActorById(void* self, u32 id);


// Same lookup, but TU-local so MWCC inlines it at the FireIdEffect site
// (retail inlines the scan there and keeps a bl at ResolveActorEntry).
static inline CfPartsElem4C* FindEntryByIdInline(u8* self, u32 id) {
    if (id != 0) {
        u32 n = reinterpret_cast<CfPartsManager*>(self)->mElems.mCount;
        CfPartsElem4C* p = reinterpret_cast<CfPartsManager*>(self)->mElems.mElems;
        for (u32 i = 0; i < n; i++) {
            if (id == p->field_1C) return &reinterpret_cast<CfPartsManager*>(self)->mElems.mElems[i];
            p++;
        }
    }
    return 0;
}




}
u32 CfRes_getAllocHandle();
void CPartsChange_RemoveBattleEntry(void* mgr, void* obj);
void CPartsChange_ReleaseEntryWithDrop(void* mgr, void* obj, int a, int b);
void CPartsChange_NotifySlotStates(u8* self);
void* CPartsChange_FindEntryById(u8* self, u32 id);
void CPartsChange_InitActorEntry(u8* self);
int CPartsChange_CountListNodes(u8* self);
void CPartsChange_RemoveListNode(u8* self, void** key);

// Store+lbz is MWCC's (u8)u32 cast shape; used as the row check in
// CheckNameEntry.

// 0x58: vtable install, three zeroed scalars, then 0x20 bytes of 0xFF at +0xC.
// (Retail schedules the memset fill byte before the scalar stores.)
cf::CPartsChange::CPartsChange() {
    mField04 = 0;
    mField08 = 0;
    mField2C = 0;
    memset(mData, 0xFF, 0x20);
}

// removed destructor to suppress vtable duplication

// 0x40: the D0 destructor body is empty (no member teardown, no vtable reset)
// -- it only runs the size-gated operator delete and returns self. It is
// spelled with the raw retail symbol so that defining it does not make MWCC
// emit __vt__Q22cf12CPartsChange here before the other slots are members.
extern "C" void* __dt__Q22cf12CPartsChangeFv(void* self, int flags) {
    if (self != 0) {
        if (flags > 0) operator delete(self);
    }
    return self;
}

// Name-source object reached through this+8: slot 0x20 returns the name
// count, slot 0x24 the indexed name string. (MWCC reserves two words of
// vtable header, so the first dummy lands at +0x8: six dummies put the
// count at +0x20.)
class CNameSource {
public:
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual u32 getCount();          // index 6  -> vtable 0x20
    virtual const char* getName(u32 index);   // index 7 -> 0x24
    virtual void v8();               // index 8  -> 0x28
    virtual void v9();               // index 9  -> 0x2C
    virtual void notifySlot(u32 slot, int flag);  // index 10 -> 0x30
    virtual int querySlot(u32 slot);              // index 11 -> 0x34
};

// Slot-name record: bound name source at +8, live-slot bytes at +0xC,
// dirty flag at +0x2C (ResolveSlotNames binds it, NotifySlotStates and
// SyncSlotState consume it).
struct SlotNameState {
    u8 pad00[8];
    CNameSource* src08;   // +0x08
};

// 0x114: for each of the 32 slots, build the "_pppNN" name from the slot
// index and look it up in the suffix-name source at +8; store the matching
// index in the 0xC..0x2B byte array and flag the record dirty at +0x2C.
extern "C" void CPartsChange_ResolveSlotNames(u8* self, u8 flag, CNameSource* src) {
    cf::CPartsChange* rec = reinterpret_cast<cf::CPartsChange*>(self);
    if (src == 0) return;
    *(void**)(self + 8) = src;
    *(u8*)(self + 4) = flag;
    for (u32 i = 0; i < 0x20; i++) {
        s32 idx;
        if (*(CNameSource**)(self + 8) == 0) {
            idx = -1;
        } else {
            u32 n = (*(CNameSource**)(self + 8))->getCount();
            ml::FixStr<16> name;
            ml::FixStr<16> num;
            ml::CPathUtil::itoa(num, (int)i, 2);
            name.format(lbl_eu_80503BFC, lbl_eu_806624E8, num.c_str());
            for (idx = 0; (u32)idx < n; idx++) {
                if (strstr((*(CNameSource**)(self + 8))->getName((u32)idx),
                           name.c_str()) != 0) break;
            }
            if ((u32)idx >= n) idx = -1;
        }
        if (idx >= 0) {
            rec->mData[i] = (u8)idx;
            rec->mField2C = 1;
        }
    }
    CPartsChange_NotifySlotStates(self);
}

// 0x10C: when the slot table is dirty, a name source is bound and the
// +4 flag is clear, walk the 0x20 slot bytes: while nothing has been matched
// the source is queried per live slot, and once something matched the source
// is *notified* with flag 0. If the walk found nothing, notify the first live
// slot with flag 1.
void CPartsChange_NotifySlotStates(u8* self) {
    SlotNameState* st = (SlotNameState*)self;
    if (self[0x2C] == 0) return;
    if (st->src08 == 0) return;
    if (self[4] != 0) return;
    int found = 0;
    for (u32 i = 0; i < 0x20; i++) {
        u8 slot = self[i + 0xC];
        if (slot != 0xFF) {
            if (found != 0) {
                st->src08->notifySlot(slot, 0);
            } else if (st->src08->querySlot(slot) != 0) {
                found = 1;
            }
        }
    }
    if (found != 0) return;
    for (u32 j = 0; j < 0x20; j++) {
        u8 slot = self[j + 0xC];
        if (slot != 0xFF) {
            st->src08->notifySlot(slot, 1);
            return;
        }
    }
}

// 0x130: force the slot table to the bound name source: with the +4 flag
// clear, first notify every live slot with 0, then notify the requested slot
// with the given flag and (when nothing was flagged) notify the first live
// slot other than the requested one with 1.
extern "C" void CPartsChange_SyncSlotState(u8* self, u32 idx, int flag) {
    if (self[0x2C] != 0 && *(u32*)(self + 8) != 0) {
        if (self[4] == 0) {
            for (u32 i = 0; i < 0x20; i++) {
                u8 slot = self[i + 0xC];
                if (slot != 0xFF) {
                    ((CNameSource*)*(u32*)(self + 8))->notifySlot(slot, 0);
                }
            }
        }
        u8 slot = self[idx + 0xC];
        if (slot != 0xFF) {
            ((CNameSource*)*(u32*)(self + 8))->notifySlot(slot, flag);
            if (self[4] != 0) return;
            if (flag != 0) return;
            for (u32 j = 0; j < 0x20; j++) {
                u8 other = self[j + 0xC];
                if (other == 0xFF) continue;
                if (j == idx) continue;
                ((CNameSource*)*(u32*)(self + 8))->notifySlot(other, 1);
                break;
            }
        }
    }
}

// 0xB4: _reslist_base<cf::CfPartyInfo*>::~_reslist_base() -- reinstall the
// base vtable, unlink every node (next=0), relink the sentinel to itself, then
// free the owned pool buffer unless the ownership flag at +0x1C is set.
extern "C" void* __dt___reslist_base_cf_CfPartyInfo(u8* self, int flags) {
    if (self != 0) {
    *(void**)self = lbl_eu_80532AE4;
    u32 zero = 0;
    u32* node = (u32*)*(u32*)(*(u32**)(self + 4));
    while (node != *(u32**)(self + 4)) {
        u32* cur = node;
        node = (u32*)*node;
        *cur = zero;
    }
    u32* sentinel = *(u32**)(self + 4);
    *sentinel = (u32)sentinel;
    sentinel = *(u32**)(self + 4);
    sentinel[1] = (u32)sentinel;
    if (reinterpret_cast<reslist<CfPartyInfo*>*>(self)->unk1C == 0) {
        void* mem = *(void**)(self + 0x14);
        if (mem != 0) {
            operator delete[](mem);
            *(u32*)(self + 0x14) = 0;
        }
    }
    if (flags > 0) operator delete(self);
    }
    return self;
}

// 0x15C: full manager construction -- base+derived reslist vtables with a
// self-linked sentinel, counters/flags, the 0xA40 work-buffer wipe, the
// manager globals, then a freshly allocated 16-slot 0xC0-byte actor table.
extern "C" u8* __ct__80193270(u8* self) {
    u8* list = self + 0xA808;
    u32 zero = 0;
    f32 one = lbl_eu_80667AD0;
    *(void**)list = lbl_eu_80532AE4;
    *(u32*)(self + 0x9800) = zero;
    *(u32*)(self + 0xA804) = zero;
    *(u32*)(self + 0xA81C) = zero;
    *(u32*)(self + 0xA820) = zero;
    *(u8*)(self + 0xA824) = 0;
    *(u32*)(self + 0xA80C) = (u32)(self + 0xA810);
    *(u32*)(*(u32**)(self + 0xA80C) + 0) = (u32)(self + 0xA810);
    *(u32*)((u8*)*(u32**)(self + 0xA80C) + 4) = *(u32*)(self + 0xA80C);
    *(void**)list = lbl_eu_80532ACC;
    *(f32*)(self + 0xB268) = one;
    *(f32*)(self + 0xB26C) = one;
    *(u16*)(self + 0xB270) = 1;
    *(u16*)(self + 0xB276) = 0xF;
    *(u16*)(self + 0xB278) = 1;
    spPartsLandmarkTable = (u32)self;
    spPartsActorTable = (u32)self;
    sPartsChangeEntryActive = 0;
    sPartsChangeLoadState = 0;
    memset(self + 0xA828, 0, 0xA40);
    void* arr = mtl::MemManager::allocate_array(0xC0, CfRes_getAllocHandle());
    *(void**)(self + 0xA81C) = arr;
    // Retail reloads the table pointer before each unrolled slot store (the
    // stores may alias the member), so index through the member expression.
    for (int i = 0; i < 16; i++) {
        *(u32*)((u8*)*(u32**)(self + 0xA81C) + i * 0xC) = 0;
    }
    *(u32*)(self + 0xA820) = 16;
    return self;
}

// 0xB8: reslist<cf::CfPartyInfo*>::~reslist() -- the base teardown inlined
// behind its own null guard, then the flags-gated free.
extern "C" void* __dt__reslist_cf_CfPartyInfo(u8* self, int flags) {
    if (self != 0) {
        if (self != 0) {
            *(void**)self = lbl_eu_80532AE4;
            u32 zero = 0;
            u32* cur;
            u32* node = (u32*)*(u32*)(*(u32**)(self + 4));
            while (node != *(u32**)(self + 4)) {
                cur = node;
                node = (u32*)*node;
                *cur = zero;
            }
            u32* sentinel = *(u32**)(self + 4);
            *sentinel = (u32)sentinel;
            sentinel = *(u32**)(self + 4);
            sentinel[1] = (u32)sentinel;
            if (reinterpret_cast<reslist<CfPartyInfo*>*>(self)->unk1C == 0) {
                void* mem = *(void**)(self + 0x14);
                if (mem != 0) {
                    operator delete[](mem);
                    *(u32*)(self + 0x14) = 0;
                }
            }
        }
        if (flags > 0) operator delete(self);
    }
    return self;
}

// 0x138: reslist<cf::CfPartyInfo*>::~reslist()
// unlink + free the owned actor table, then run the inlined base teardown on
// the embedded reslist at +0xA808 and free the object when flags > 0.
extern "C" void* __dt__80193538(u8* self, int flags) {
    if (self != 0) {
    u32 zero = 0;
    spPartsLandmarkTable = zero;
    spPartsActorTable = zero;
    u32* node = (u32*)*(u32*)(*(u32**)(self + 0xA80C));
    while (node != *(u32**)(self + 0xA80C)) {
        u32* cur = node;
        node = (u32*)*node;
        *cur = zero;
    }
    u32* sentinel = *(u32**)(self + 0xA80C);
    *sentinel = (u32)sentinel;
    sentinel = *(u32**)(self + 0xA80C);
    sentinel[1] = (u32)sentinel;
    if (*(u8*)(self + 0xA824) == 0) {
        void* mem = *(void**)(self + 0xA81C);
        if (mem != 0) {
            operator delete[](mem);
            *(u32*)(self + 0xA81C) = 0;
        }
    }
    *(u32*)(self + 0xA820) = zero;
    u8* list = self + 0xA808;
    if (list != 0) {
    if (list != 0) {
        *(void**)list = lbl_eu_80532AE4;
        node = (u32*)*(u32*)(*(u32**)(list + 4));
        while (node != *(u32**)(list + 4)) {
            u32* cur = node;
            node = (u32*)*node;
            *cur = zero;
        }
        sentinel = *(u32**)(list + 4);
        *sentinel = (u32)sentinel;
        sentinel = *(u32**)(list + 4);
        sentinel[1] = (u32)sentinel;
        if (reinterpret_cast<reslist<CfPartyInfo*>*>(list)->unk1C == 0) {
            void* mem2 = *(void**)(list + 0x14);
            if (mem2 != 0) {
                operator delete[](mem2);
                *(u32*)(list + 0x14) = 0;
            }
        }
    }
    }
    if (flags > 0) operator delete(self);
    }
    return self;
}

extern "C" u32 spPartsActorTable;
extern "C" int spPartsLandmarkTable;
extern "C" void CPartsChange_FlushChangeList(u8* self);

extern "C" void* CPartsChange_GetActorTable(void) { return (void*)spPartsActorTable; }

// 0x98: find the live party-change entry for an id, clear its 0x1E "fired"
// bit, snap its 0x10 gauge to zero, and if it had not started falling wipe
// the 9-byte 0x30 block.
extern "C" void CPartsChange_FireIdEffect(u32 id) {
    u8* mgr = (u8*)spPartsActorTable;
    if (mgr == 0) return;
    // Retail inlines the FindEntryById body here (no bl), so call it plainly
    // and let MWCC's inliner decide per site (ResolveActorEntry keeps a call).
    CfPartsElem4C* entry = FindEntryByIdInline(mgr, id);
    if (entry == 0) return;
    u16 flags = entry->field_1E;
    f32 zero = sPartsChangeZeroF;
    flags &= ~0x4u;                     // u16 mask -> retail's `andi.`
    entry->field_1E = flags;
    entry->field_10 = zero;
    if (entry->field_14 <= zero) {
        memset(entry->field_30, 0, 9);
    }
}

// 0xF4: when the object is flagged (0x3F00 bit 3, live 0x45C0) clear the
// element selected by 0x456C >> 4 after the 0xa8 virtual runs: drop flag 0x4,
// zero the 0x10 timer, and clear the 9-byte name when the 0x14 timer expired.
extern "C" void CPartsChange_ClearElemTimerForObj(u8* obj) {
    u16 key;
    u8* mgr = (u8*)spPartsActorTable;
    if (mgr == 0) return;
    if ((*(u32*)(obj + 0x3F00) & 0x4) == 0) return;
    if (reinterpret_cast<CfObjectPcTailView*>(obj)->field_45C0 == 0) return;
    key = (u16)((s32)*(u16*)(obj + 0x456C) >> 4);
    reinterpret_cast<cf::CActorParam*>(obj)->CActorParam_commitArtsStatus(1);
    CfPartsElem4C* found;
    if (key != 0) {
        CfPartsElem4C* p = (CfPartsElem4C*)mgr;
        u32 n = *(u32*)(mgr + 0x9800);
        for (u32 i = 0; i < n; i++) {
            if (key == p->field_1C) {
                found = (CfPartsElem4C*)(mgr + i * 0x4C);
                goto done;
            }
            p++;
        }
    }
    found = 0;
done:;
    if (found == 0) return;
    found->field_1E &= (u16)~0x4u;
    found->field_10 = sPartsChangeZeroF;
    if (found->field_14 <= sPartsChangeZeroF) {
        memset(found->field_30, 0, 9);
    }
}

int CPartsChange_GetLandmarkTable(void) { return spPartsLandmarkTable; }

extern "C" void CPartsChange_DispatchChangeList(u8* self) { CPartsChange_FlushChangeList(self); }

extern void* findObjectById(int);
int lookupWorkAtAddr(void* addr);
extern "C" void gmFileObject(void* addr);
extern "C" s16 sPartsChangeLoadState;

// Walk the party-change list at this+0xA80C: for each node whose slot
// table has bit0 set, resolve up to 16 object ids through findObjectById,
// keep those that pass lookupWorkAtAddr, then notify each via gmFileObject
// and reset the list / 0xA40-byte work buffer.
extern "C" void CPartsChange_FlushChangeList(u8* self) {
    struct Slot {
        int id;
        u32 pad;
    };
    struct Node {
        Node* next;
        u32 pad04;
        Slot* slots;
    };

    Node* sentinel = *(Node**)(self + 0xA80C);
    Node* node = sentinel->next;
    void* found[96];
    u32 count = 0;

    while (node != sentinel) {
        Slot* slots = node->slots;
        if ((reinterpret_cast<cf::CActorParam*>(slots)->mFieldA0 & 1) != 0) {
            int i;
            for (i = 0; i < 16; i++, slots++) {
                void* p = findObjectById(slots->id);
                cf::CfObjectActor* q = static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(p));
                if (q != 0) {
                    if (lookupWorkAtAddr(static_cast<cf::CfObjectMove*>(q)) != 0) {
                        found[count++] = static_cast<cf::CfObjectMove*>(q);
                    }
                }
            }
        }
        node = node->next;
    }

    {
        u32 i;
        for (i = 0; i < count; i++) {
            gmFileObject(found[i]);
        }
    }

    *(u32*)(self + 0x9800) = 0;
    *(u32*)(self + 0xA804) = 0;
    {
        Node* n = sentinel->next;
        while (n != sentinel) {
            Node* cur = n;
            n = n->next;
            cur->next = 0;
        }
        sentinel->next = sentinel;
        ((u32*)sentinel)[1] = (u32)sentinel;
    }
    memset(self + 0xA828, 0, 0xA40);
    *(s16*)(self + 0xB272) = 5;
    *(s16*)(self + 0xB270) = 1;
    *(s16*)(self + 0xB274) = 0;
    sPartsChangeLoadState = 0;
}

// 0x10C: append a change record for `id` -- bail when the id is already
// present (or zero), otherwise build the 0x4C record on the stack (three zero
// floats, the id, flag word 1 with bit 0x400 cleared, four zeroed 9-byte
// names) and memcpy it past the tail of the array before bumping the count.
extern "C" void* Bdat_GetTable_AA34();
extern "C" void CPartsChange_InitChangeRecord(u8* self, u32 id) {
    Bdat_GetTable_AA34();
    if (id == 0) return;
    CfPartsManager* mgr = reinterpret_cast<CfPartsManager*>(self);
    CfPartsElem4C* p = mgr->mElems.mElems;
    CfPartsElem4C* end = mgr->mElems.mElems + mgr->mElems.mCount;
    while (p != end) {
        if (id == p->field_1C) return;
        p++;
    }
    CfPartsElem4C rec;
    rec.field_10 = sPartsChangeZeroF;
    rec.field_14 = sPartsChangeZeroF;
    rec.field_18 = sPartsChangeZeroF;
    rec.field_1C = (u16)id;
    rec.field_1E = 1;
    rec.field_22 = 0;
    rec.field_25 = 0;
    rec.field_26 = 0;
    memset(rec.field_27, 0, 9);
    memset(rec.field_30, 0, 9);
    memset(rec.field_39, 0, 9);
    memset(rec.field_42, 0, 9);
    rec.field_1E &= (u16)~0x400u;
    u32 n = mgr->mElems.mCount;
    mgr->mElems.mCount = n + 1;
    memcpy(mgr->mElems.mElems + n, &rec, 0x4C);
}

void CfActorAccessors::SetFlag400(int enable) { cf::CActorParam* a = reinterpret_cast<cf::CActorParam*>(this); if (enable) a->mFlags1E |= 0x400; else a->mFlags1E &= ~0x400; }

u32 CfActorAccessors::GetField94() { return reinterpret_cast<cf::CActorParam*>(this)->mField94; }

// Scan 16 actor slots at self+0xA828 (stride 0xA4); match word at +0xA8BC.
extern "C" void* CPartsChange_FindActorById(void* self, u32 id) {
    // Shared null epilogue (retail or r3,r7). Pure reg_swap vs retail p/result
    // colours is accepted via witness when FULL is not reached.
    u8* p;
    void* result = 0;
    if (id != 0) {
        p = (u8*)self;
        for (u32 i = 0; i < 16; i++) {
            if (id == *(u32*)(p + 0xA8BC)) {
                result = (u8*)self + 0xA828 + i * 0xA4;
                break;
            }
            p += 0xA4;
        }
    }
    return result;
}

void CPartsChange_InitActorTable(){}
// 0x54: wipe the 0x80-byte actor entry then re-seed its 0x90..0x9A block.
void CPartsChange_InitActorEntry(u8* self) {
    memset(self, 0, 0x80);
    f32 zero = sPartsChangeZeroF;
    *(u16*)(self + 0xA2) = 0;
    *(u16*)(self + 0xA0) = 0;
    *(f32*)(self + 0x90) = zero;
    *(u32*)(self + 0x94) = 0;
    *(u16*)(self + 0x98) = 0;
    *(u16*)(self + 0x9A) = 0;
}

u16 CfActorAccessors::GetField9E() { return reinterpret_cast<cf::CActorParam*>(this)->mField9E; }

// 0x180: sum the per-item offsets the B48 gimmick list reports and average
// them (falling back to the second argument's vector when nothing matched).
// Each item contributes through two virtual slots: 0xE0 (a float) and 0xAC (a
// pointer) which, with the incoming float and the caller's vector, feed
// VecMath_PushApartCircles into a scratch vector that is accumulated on success.
// The gimmick list returned by getReslistB48 is a real reslist of
// cf::CfObject pointers (the CfObjectMove sub-object base).
extern "C" reslist<cf::CfObject*>* getReslistB48();
extern "C" int VecMath_PushApartCircles(void* a, void* b, f32 c, f32 d, void* out);

int CPartsChange_AverageGimmickOffsets(ml::CVec3* out, u8* arg2, f32 f1) {
    *out = ml::CVec3::zero;
    ml::CVec3 tmp;
    s32 count = 0;
    _reslist_node<cf::CfObject*>* sentinel = getReslistB48()->mStartNodePtr;
    for (_reslist_node<cf::CfObject*>* node = sentinel->mNext; node != sentinel; node = node->mNext) {
        cf::CfObject* item = node->mItem;
        f32 a = item->CfObject_getObjScale();
        ml::CVec3* p = item->CfObject_getPosVector();
        if (VecMath_PushApartCircles(arg2, p, f1, a, &tmp) != 0) {
            out->x += tmp.x;
            out->y += tmp.y;
            out->z += tmp.z;
            count++;
        }
    }
    if (count > 0) {
        f32 s = lbl_eu_80667AD0 / (f32)count;
        out->x *= s;
        out->y *= s;
        out->z *= s;
    } else {
        *out = *(ml::CVec3*)arg2;
    }
    return count != 0;
}

void CPartsChange_ComputeSpawnPoseBlend(){}

void CPartsChange_ApplyPoseToPlayer(){}

// 0x11C: reload-parameter gate. Flags low nibble + the reload id (0..2) select
// the ok path; then the same low nibble must name this slot (1..4) or the
// whole gate passes vacuously when no low-nibble flag is set.
u32 getReloadParam2();
extern "C" int CPartsChange_CheckReloadGate(s32 self, u32 flags) {
    if (flags == 0) return 1;
    u32 v = getReloadParam2();
    int ok = 0;
    if ((flags & 0x40) != 0 && (u16)v == 0) {
        ok = 1;
    } else if ((flags & 0x10) != 0 && (u16)v == 1) {
        ok = 1;
    } else if ((flags & 0x20) != 0 && (u16)v == 2) {
        ok = 1;
    }
    if (!ok) return 0;
    if ((flags & 0xF) == 0) return 1;
    if ((flags & 1) != 0 && self == 1) return 1;
    if ((flags & 2) != 0 && self == 2) return 1;
    if ((flags & 4) != 0 && self == 3) return 1;
    if ((flags & 8) != 0 && self == 4) return 1;
    return 0;
}

void CPartsChange_FindActorForFileEvent(){}

void CPartsChange_CheckPlayerReload(){}

int CfRes_getD80Flag();
f32 Scn_GetFrameDelta(void* view);
extern u32 gCurFldMapRow;

// 0xA0: re-seed one party-change element: clear flag 0x4, read the BDAT row
// (0 means 1), set the 0x14 delay to 1800 and the 0x10 timer to 60 * 30 *
// (float)row, then wipe the 9-byte name at +0x42.
void CPartsChange_ReseedElemTimer(CfPartsElem4C* self) {
    self->field_1E &= (u16)~0x4u;
    u32 val = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, sPartsChangeColumnNames,
                                       (s32)gCurFldMapRow);
    u8 row = *(u8*)&val;
    if (row == 0) row = 1;
    f32 v = 60.0f * (30.0f * (f32)row);
    self->field_10 = v;
    self->field_14 = 1800.0f;
    memset(self->field_42, 0, 9);
}

// Per-frame speed decay across the party-change element array.
void CPartsChange_UpdateElemSpeeds(CfPartsManager* self) {
    void* scene = reinterpret_cast<void*>(CfRes_getD80Flag());
    f32 step = Scn_GetFrameDelta(scene);
    CfPartsElemArray* arr = &self->mElems;
    for (CfPartsElem4C* e = arr->mElems; e != arr->mElems + arr->mCount; e++) {
        if (e->field_1E & 0x400) {
            e->field_14 = 1800.0f;
        } else if (e->field_14 > sPartsChangeZeroF) {
            e->field_14 -= step;
            if (e->field_14 < sPartsChangeZeroF) e->field_14 = sPartsChangeZeroF;
        }
        if ((e->field_1E & 0x4) != 0) continue;
        if (!(e->field_10 > sPartsChangeZeroF)) continue;
        volatile u16& curFlags = e->field_1E;
        if ((curFlags & 0x800) != 0) continue;
        e->field_10 -= step;
        if (!(e->field_10 > sPartsChangeZeroF)) {
            e->field_10 = sPartsChangeZeroF;
            if ((e->field_1E & 0x200) != 0 && (e->field_1E & 0x80) != 0) {
                e->field_1E |= 0x20;
            }
            memset(&e->field_30[0], 0, 9);
        }
    }
}

u32 CfActorAccessors::TestFlag400() { return (reinterpret_cast<cf::CActorParam*>(this)->mFlags1E >> 10) & 0x1u; }

#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Retail bl's CtrlRemote_TouchBitByArg(self+0x1D44), then cntlzw/rlwinm bool coerce.
int CPartsChange_IsSubStateClear(u8* self) {
    if (self == 0) return 0;
    return CtrlRemote_TouchBitByArg((u32)(self + 0x1D44)) == 0;
}

// 0xB8: one-shot collection bookkeeping when the 0x400000 gate is clear:
// set the shared bit, award the collect count, then (when the id is a
// collepedia id) flip every set resource flag and fire the player level-up
// callback for the first three players.
void CPartsChange_UpdateCollectionState(u8* self) {
    if (self == 0) return;
    if ((gmGameFlags & 0x400000u) != 0) return;
    CtrlRemote_SetSharedBit((u32)(self + 0x1D44), 1);
    awardCollectCount(self);
    if (isCollepediaId(self) == 0) return;
    for (s32 i = 1; i <= 8; i++) {
        if (cf::CfGameManager::isResourceFlagSet((u32)i) != 0) {
            CtrlObjectParam_BumpArtsCounter(CtrlObjectParam_GetCharEntry((u16)i), 1);
        }
    }
    for (s32 j = 0; j < 3; j++) {
        u8* player = (u8*)getPlayer__Q22cf13CfGameManagerFi(j);
        if (player != 0) {
            fireLvUpMode2(reinterpret_cast<cf::CActorParam*>(player)->mField74);
        }
    }
}

// 0x64: a live name-entry flag forces a BDAT row lookup; rows above 3 fail.
int CPartsChange_CheckNameEntry(u32 row, void* unused1, void* unused2,
                            cf::CfActorAccessors* actor) {
    int ok = 1;
    if ((reinterpret_cast<cf::CActorParam*>(actor)->mFlags1E & 0x20) != 0) {
        // Retail keeps the raw u32 result in a stack slot and reads its
        // first byte (big-endian stw+lbz), i.e. a byte view of the value.
        u32 val = getBdatStringColumnValue(::cf::CfBdat::spCurBtlEneListFileData, sPartsChangeColumnNames + 0x40,
                                           (s32)row);
        u8 v = *(u8*)&val;
        if (v > 3) ok = 0;
    }
    return ok;
} static cf::CfObjectActor* PcActorOf(u32 id); // fwd: defined below GetEnemySlotAt

// 0x78: walk the +0xA80C list for the entry whose id matches the object's
// 0x45C0 halfword, then resolve its object id through the actor table.
extern "C" void* CPartsChange_FindActorByObj(u8* self, u8* obj) {
    struct Entry {
        u32 objectId;
        u8 pad04[0x90];
        u32 id;
    };
    struct Node {
        Node* next;
        u32 pad04;
        Entry* entry;
    };
    Node* sentinel;
    Entry* e;
    Node* node;
    void* result = 0;
    u32 id = reinterpret_cast<CfObjectPcTailView*>(obj)->field_45C0;
    if (id != 0) {
        sentinel = (Node*)reinterpret_cast<reslist<CfPartyInfo*>*>(self + 0xA808)->mStartNodePtr;
        node = sentinel->next;
        while (node != sentinel) {
            e = node->entry;
            if (id == e->id) {
                result = PcActorOf(e->objectId);
                break;
            }
            node = node->next;
        }
    }
    return result;
}

u32 CfActorAccessors::TestFlag8() { return (reinterpret_cast<cf::CActorParam*>(this)->mFlags1E >> 3) & 0x1u; }

void CfActorAccessors::SetField8C(float val) { reinterpret_cast<cf::CActorParam*>(this)->mField8C = val; }

void CfObjectPcExt::SetField45C4(u16 val) { reinterpret_cast<CfObjectPcTailView*>(this)->field_45C4 = val; }

void CfObjectPcExt::SetField45C8(u16 val) { reinterpret_cast<CfObjectPcTailView*>(this)->field_45C8 = val; }

u16 CfObjectPcExt::GetField45C6() { return reinterpret_cast<CfObjectPcTailView*>(this)->field_45C6; }

void* CfActorAccessors::GetField30() { return &reinterpret_cast<cf::CActorParam*>(this)->mField30; }

void* CfObjectPcExt::GetField60C() { return &reinterpret_cast<PcExt60CView*>(this)->slot; }

void CfPartyInfo::SetField2D(u8 val) { field_2D = val; }

// 0xD0: look the id up in the manager's element table (count at +0x9800,
// 0x4C stride, id at +0x1C) and, when found, arm the element: flag 0x1, both
// timers cleared, manager spawn helper, then clear 0x20 bit 3 and set the
// 0x810 armed flags. Returns whether an element matched.
extern "C" int CPartsChange_SpawnById(u32 id) {
    u16 key = (u16)id;
    u8* mgr = (u8*)spPartsActorTable;
    CfPartsElem4C* found;
    if (key != 0) {
        CfPartsElem4C* p = (CfPartsElem4C*)mgr;
        u32 n = reinterpret_cast<CfPartsManager*>(mgr)->mElems.mCount;
        for (u32 i = 0; i < n; i++) {
            if (key == p->field_1C) {
                found = (CfPartsElem4C*)(mgr + i * 0x4C);
                goto done;
            }
            p++;
        }
    }
    found = 0;
done:;
    u8 zero = 0;
    if (found != 0) {
        found->field_1E |= 0x1;
        found->field_10 = sPartsChangeZeroF;
        found->field_14 = sPartsChangeZeroF;
        CPartsChange_DispatchChangeRecord(mgr, found, &zero, 0);
        found->field_20 &= (u16)~0x8u;
        found->field_1E |= 0x810;
    }
    return found != 0;
}

// True when any of the eight part slots (bytes 0x28..0x2F) is set.
static inline bool HasAnyPartSlot(const CfPartsElem4C* e) {
    bool any = false;
    if (e->field_27[1] != 0) {
        any = true;
    } else if (e->field_27[2] != 0) {
        any = true;
    } else if (e->field_27[3] != 0) {
        any = true;
    } else if (e->field_27[4] != 0) {
        any = true;
    } else if (e->field_27[5] != 0) {
        any = true;
    } else if (e->field_27[6] != 0) {
        any = true;
    } else if (e->field_27[7] != 0) {
        any = true;
    } else if (e->field_27[8] != 0) {
        any = true;
    }
    return any;
}

// Walks the spawn chain starting at `id` (column +0xBC of each row names the
// next one, up to 8 links) and dispatches a change record for every linked
// element; `slot` != 0 restricts it to that link. An element with no part
// slots set first has its 0x4 / 0x400 flags dropped and its gauge reset.
// Returns whether anything was dispatched (0 on a failed dispatch).
// OPEN ITEM (33%, 0x280/0x288): MWCC hoists the lookup's mgr+0x10000 count
// address out of the loop (one more saved GPR); retail recomputes it per lookup.
extern "C" s32 CPartsChange_SubmitSpawnRequest(u32 id, u16 slot) {
    int count = 0;
    f32 zero = sPartsChangeZeroF;
    void* bdat = (void*)cf::CfGameManager::getGlobalPtr6409C();
    u8* mgr = (u8*)spPartsActorTable;
    if (gmGameFlags & 0x4000000) return 0;
    for (int i = 1; i <= 8; i++) {
        union { u32 w; u16 h; } col;
        col.w = getBdatStringColumnValue(bdat, sPartsChangeColumnNames + 0xbc, id);
        id = col.h;
        if (id == 0) break;
        if (slot != 0 && i != slot) continue;
        CfPartsElem4C* e = FindEntryByIdInline(mgr, id);
        if (e == 0) break;
        if (!HasAnyPartSlot(e)) {
            CfPartsElem4C* entry = FindEntryByIdInline(mgr, id);
            if (entry != 0) {
                entry->field_1E &= (u16)~0x4u;
                entry->field_10 = zero;
                if (entry->field_14 <= zero) {
                    memset(entry->field_30, 0, 9);
                }
            }
            e->field_1E &= (u16)~0x400u;
        }
        e->field_10 = zero;
        e->field_14 = zero;
        u8 rec;
        if (!CPartsChange_DispatchChangeRecord(mgr, e, &rec, 0)) return 0;
        count++;
        if (slot != 0) break;
    }
    return count != 0;
}

extern "C" void CPartsChange_UpdatePartyState(){}

// Not yet decompiled (0x6d8): manager spawn helper reached from
// CPartsChange_SpawnById. Kept as a stub so the call site resolves.
int CPartsChange_DispatchChangeRecord(void* mgr, void* elem, void* pRecord, int flags) { return 0; }

bool CompareSortKey(const CfPartyInfoSortKey* a, const CfPartyInfoSortKey* b) {
    return a->sortKey < b->sortKey;
}

void CPartsChange_SortPartyRecords(){}

void CPartsChange_SortPartyRecordsStep(){}

// 0x170: four-way swap dispatcher over the 8-byte {u32, f32} party records.
// The dispatcher predicate lives in the function-pointer slot at +0 of the
// fourth argument; the guard pair decides whether the pair is untouched, just
// swapped between a/b, or re-ordered with the third record.
struct CfPair8 {
    u32 w0;   // 0x00
    f32 f1;   // 0x04
};

struct CfPairOps {
    int (*fp)(CfPair8* x, CfPair8* y);   // 0x00
};

static inline void CfPairSwap(CfPair8* x, CfPair8* y) {
    CfPair8 t = *x;
    *x = *y;
    *y = t;
}

void CPartsChange_CopyObjFields(CfPair8* a, CfPair8* b, CfPair8* c, CfPairOps* ops) {
    bool f1 = ops->fp(c, a) == 0;
    bool f2 = ops->fp(b, c) == 0;
    if (f1 && f2) return;
    if (!f1 && !f2) {
        CfPairSwap(a, b);
        return;
    }
    if (ops->fp(b, a) != 0) {
        CfPairSwap(a, b);
    }
    if (f1) {
        CfPairSwap(b, c);
    } else {
        CfPairSwap(a, c);
    }
}

void CPartsChange_RebuildPartyTable(){}

void* CPartsChange_FindEntryById(u8* self, u32 id) {
    // Ascending i < n → mtctr + cmpli/ble (PATTERNS); shared null epilogue.
    if (id != 0) {
        u32 n = reinterpret_cast<CfPartsManager*>(self)->mElems.mCount;
        CfPartsElem4C* p = reinterpret_cast<CfPartsManager*>(self)->mElems.mElems;
        for (u32 i = 0; i < n; i++) {
            if (id == p->field_1C) {
                return &reinterpret_cast<CfPartsManager*>(self)->mElems.mElems[i];
            }
            p++;
        }
    }
    return 0;
}

extern "C" void* CPartsChange_FindPartsElem(u8* self, u8* obj) {
    if ((asActor(obj)->unk64 & 0x4) != 0) {
        u16 raw = *(u16*)&asActor(obj)->_6D0;
        u32 idx = (u32)((s32)raw >> 4);
        if (idx != 0) {
            CfPartsElem4C* p = reinterpret_cast<CfPartsManager*>(self)->mElems.mElems;
            u32 id = (u32)(u16)idx;
            for (u32 i = 0; i < reinterpret_cast<CfPartsManager*>(self)->mElems.mCount; i++) {
                if (id == p->field_1C) {
                    return (void*)&reinterpret_cast<CfPartsManager*>(self)->mElems.mElems[i];
                }
                p++;
            }
        }
        return 0;
    }
    return 0;
}

void CPartsChange_RemoveBattleEntry(void* mgr, void* obj){}

// 0x88: clear the actor's slot entry (0x9E index), reset the actor entry,
// then unlink it from the +0xA808 list if that list is non-empty.
void CPartsChange_ResolveActorEntry(u8* self, u32 id) {
    u8* actor = (u8*)CPartsChange_FindActorById(self, id);
    if (actor != 0) {
        u16 v = ((cf::CfActorAccessors*)actor)->GetField9E();
        u8* entry = (u8*)CPartsChange_FindEntryById(self, v);
        if (entry != 0) reinterpret_cast<CfPartsElem4C*>(entry)->field_22 = 0;
        CPartsChange_InitActorEntry(actor);
        if (CPartsChange_CountListNodes(self + 0xA808) != 0) {
            CPartsChange_RemoveListNode(self + 0xA808, (void**)&actor);
        }
    }
}

int CPartsChange_CountListNodes(u8* self) {
    // Retail colours: end=r5, cur=r4, n=r3. Declare cur before end so the
    // allocator gives end the later volatile (r5) after cur claims r4.
    void* cur;
    void* end;
    int n;
    end = reinterpret_cast<reslist<CfPartyInfo*>*>(self)->mStartNodePtr;
    n = 0;
    cur = *(void**)end;
    goto check;
loop:
    cur = *(void**)cur;
    n++;
check:
    if (cur != end) goto loop;
    return n;
}

// 0x58: drop the container from the live manager (unlink + count-0 delete).
extern "C" void CPartsChange_TeardownContainer(u8* self) {
    if (self == 0) return;
    if (spPartsActorTable == 0) return;
    CPartsChange_RemoveBattleEntry((void*)spPartsActorTable, self);
    CPartsChange_ReleaseEntryWithDrop((void*)spPartsActorTable, self, 0, 0);
}

// 0xC8: only when a live manager exists and the object reports ready (its
// 0x2bc virtual, or the +0x3F08 bit 27): run the pending collection update,
// then drop the container from the manager.
extern "C" void CPartsChange_ResetBattleEntry(u8* self, u32 a, u32 b) {
    if (self == 0) return;
    if (spPartsActorTable == 0) return;
    bool flag = false;
    if (reinterpret_cast<cf::CActorParam*>(self)->CActorParam_isBattleLocked() ||
        (asActor(self)->field_0x6C & 0x08000000) != 0) {
        flag = true;
    }
    if (flag) {
        u16 v = reinterpret_cast<CfObjectPcTailView*>(self)->field_45C8;
        if (v != 0) {
            CPartsChange_UpdateCollectionState((u8*)(u32)v);
            reinterpret_cast<CfObjectPcTailView*>(self)->field_45C8 = 0;
        }
    }
    CPartsChange_RemoveBattleEntry((void*)spPartsActorTable, self);
    CPartsChange_ReleaseEntryWithDrop((void*)spPartsActorTable, self, (int)a, (int)b);
}

// 0x17C: spawn the item-drop actor for `id` unless it is already in the
// TboxInfo reslist, the overflow flag blocks spawning, or no box row rolls.
// The actor gets the position (raised by the 0x80667AE8 offset) through the
// 0x9C slot, the angle through 0xC4, the 0x80667B24 constant through 0xDC,
// the id at +0x73C, the Tbox copy, and a per-row sound.
struct CfDropNode {
    CfDropNode* next;   // 0x00
    u8 pad_04[4];
    u8* object;         // 0x08
};
struct CfDropList {
    u8* field_00;
    CfDropNode* sentinel;   // 0x04
};

CfDropList* getReslistC08();
s32 CItem_rollBoxContents(u32 row, u32 flag);
void evictTboxOverflow();
cf::CfObjectTbox* spawnVoiceActor(void* tag, void* argB, void* argC, f32 val);
void copyTboxFromObj(void* arg);
extern const u16 sPartsChangeDropSoundIds[4];  // name-guess: 0/0x1CC/0x1CD/0x1CE sound IDs indexed by the box roll result; only xref is CPartsChange_SpawnItemDrop

void CPartsChange_SpawnItemDrop(u32 id, u8* obj, f32* pos, u8* arg4, f32 angle) {
    f32 ang = angle;
    CfDropList* list = getReslistC08();
    CfDropNode* sentinel = list->sentinel;
    CfDropNode* node = sentinel->next;
    u32 found = 0;
    while (node != sentinel) {
        if (*(u32*)(node->object + 0x73C) == id) {
            found = 1;
            break;
        }
        node = node->next;
    }
    if (found) return;
    if ((*(u32*)gmGameFlags & 0x20) != 0) return;
    s32 n = *(u16*)&sPartsChangeScratch;
    if (n == 0) {
        n = CItem_rollBoxContents((u32)(size_t)obj, (u32)(size_t)arg4);
    }
    *(u8*)sPartsChangeEntryActive = 0;
    if (n == 0) return;
    evictTboxOverflow();
    cf::CfObjectTbox* actor = spawnVoiceActor((void*)(size_t)n, obj, pos, ang);
    ml::CVec3 vec;
    vec.x = pos[0];
    vec.y = pos[1] + 0.1f;
    vec.z = pos[2];
    actor->CfObject_setMoveTargetVec(&vec);
    actor->CfObject_setMoveHeadAngle(ang);
    reinterpret_cast<cf::CActorParam*>(actor)->CActorParam_setStatScale(1.5f);
    actor->field_73C = id;
    copyTboxFromObj(actor);
    cf::CfSoundMan::playActorSound(0, sPartsChangeDropSoundIds[n], 0, 0, lbl_eu_80667AD0);
}

void CPartsChange_ReleaseEntryWithDrop(void* mgr, void* obj, int a, int b){}

int spPartsLandmarkTable;
u32 spPartsActorTable;
unsigned char sPartsChangeEntryActive;
short sPartsChangeScratch;
void CPartsChange_SetLoadFlag(int arg) {
    if (spPartsActorTable == 0) return;
    ((PartsLoadFlags*)spPartsActorTable)->setB278 = (unsigned short)arg;
    if (arg == 0) return;
    ((PartsLoadFlags*)spPartsActorTable)->clearB276 = 0;
}

// 0x14C: first of the 16 eight-byte slots whose leading word is zero, found
// by a fully unrolled scan. Slot 0 doubles as scratch: when the caller passes
// flag 1 and the free slot is not slot 0, slot 0's payload is moved into the
// free slot and slot 0 becomes the target. Fills the slot with the object's
// 0x3F10 id (second word cleared), mirrors the id/count into the object and
// bumps the live-slot count. Returns 0 when all 16 slots are occupied.
int CPartsChange_FindFreeSlot(u8* self, u8* obj, u32 arg3, u32 flags) {
    s32 slot = -1;
    for (u32 i = 0; i < 16; i++) {
        if (reinterpret_cast<ActorSlotTable*>(self)->slots[i].id == 0) {
            slot = (s32)i;
            break;
        }
    }
    u32* slots = (u32*)self;
    if (slot >= 0) {
    if (slot > 0 && flags == 1) {
        u32 idx = (u32)slot * 2;
        slots[idx] = slots[0];
        slot = 0;
        slots[idx + 1] = slots[1];
    }
    u32 idx2 = (u32)slot * 2;
    slots[idx2] = asActor(obj)->field_0x74;
    slots[idx2 + 1] = 0;
    reinterpret_cast<CfObjectPcTailView*>(obj)->field_45C0 = (u16)reinterpret_cast<ActorSlotTable*>(self)->f94;
    reinterpret_cast<CfObjectPcTailView*>(obj)->field_45C6 = (u16)slot;
    reinterpret_cast<ActorSlotTable*>(self)->fA2 = (s16)(reinterpret_cast<ActorSlotTable*>(self)->fA2 + 1);
    return 1;
    }
    return 0;
}

// 0x8C: clear the actor-entry slot holding obj's 0x3F10 id and decrement the
// live-slot counter; when it hits zero the entry is marked empty.
int CPartsChange_UnregisterEntry(u8* actor, u8* obj) {
    // One combined guard keeps a single shared `li r3,0` epilogue (retail jumps
    // both early-outs and the loop fall-through to the same block).
    if (obj != 0 && asActor(obj)->field_0x74 != 0) {
        u8* p = actor;
        for (u32 i = 0; i < 16; i++) {
            // Retail re-reads the 0x3F10 id every iteration (the slot
            // stores may alias obj), so the id load must stay in the loop.
            if (*(u32*)p == asActor(obj)->field_0x74) {
                u32* slots = (u32*)actor;
                slots[i * 2] = 0;
                slots[i * 2 + 1] = 0;
                s16 c = reinterpret_cast<ActorSlotTable*>(actor)->fA2 - 1;
                reinterpret_cast<ActorSlotTable*>(actor)->fA2 = c;
                if (c <= 0) {
                    reinterpret_cast<ActorSlotTable*>(actor)->fA2 = 0;
                    reinterpret_cast<ActorSlotTable*>(actor)->f94 = 0;
                    reinterpret_cast<ActorSlotTable*>(actor)->fA0 &= ~1u;
                }
                return 1;
            }
            p += 8;
        }
    }
    return 0;
}

extern "C" void* CPartsChange_ResolveLinkedObj(int* self) {
    return PcActorOf(*self);
}

int CPartsChange_HasAnyEntry(u8* self) {
    // Scan 16 eight-byte {id, data} records for a live id. The 16-count loop
    // unrolls 8x into the retail two-trip CTR form and keeps the dead
    // per-iteration induction update (li r4,0 / addi r4,r4,7).
    struct Entry {
        u32 id;
        u32 data;
    };
    Entry* e = (Entry*)self;
    for (s32 i = 0; i < 16; i++) {
        if (e[i].id != 0) return 1;
    }
    return 0;
}

// 0xE4: 16-slot, 8-byte-stride search for a non-zero voice id (MWCC unrolls
// it 8x under a 2x counted outer loop); -1 when absent.
extern "C" int CPartsChange_FindVoiceIndex(u32* table, u32 key) {
    if (key == 0) goto notfound;
    for (s32 i = 0; i < 16; i++) {
        if (table[i * 2] == key) return i;
    }
notfound:
    return -1;
}

void* CPartsChange_GetSlotEntryAt(void* self, unsigned long idx) {
    return reinterpret_cast<SlotPtr8*>(self)[idx].ptr;
}

extern "C" void* CPartsChange_GetEnemySlotAt(u8* table, u32 idx) {
    return PcActorOf(reinterpret_cast<SlotPair8*>(table)[idx].id);
}

// Inline helper: resolve one slot id to its pc-actor object (the same
// findObjectById + -0x3E9C shape CPartsChange_GetEnemySlotAt uses);
// PcActorOf appears twice in the first sweep, hence the duplicated call.
static inline cf::CfObjectActor* PcActorOf(u32 id) {
    return static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(findObjectById((int)id)));
}


// 0x1A8: three sweeps over the 16 eight-byte id slots at self+0.
//  1. resolve each slot: live actors lose 0x20 from their 0x3F00 flags,
//     dead slots whose id still resolves are zeroed;
//  2. the first slot arms the object's 0x40000 flag and mirrors the actor's
//     0x3F28 replay id into self+0x98/0x9A (the 0x9A mirror is skipped when
//     bit 2 of self+0xA0 is set and 0x9A is already non-zero);
//  3. each live slot's 0x3F28 id is looked up in the BDAT name column: a
//     "2" result commits that id and breaks out, otherwise a 1-in-100 roll
//     (<= 30) commits it while the 0x9A mirror is unset.
void CPartsChange_ResolveSlotReplayIds(u8* self) {
    for (s32 i = 0; i < 16; i++) {
        cf::CfObjectActor* act = PcActorOf(*(u32*)(self + i * 8));
        if (act != 0) {
            act->unk64 &= ~0x04000000u;
        } else if (PcActorOf(*(u32*)(self + i * 8)) != 0) {
            *(u32*)(self + i * 8) = 0;
        }
    }
    cf::CfObjectActor* act0 = PcActorOf(*(u32*)self);
    if (act0 != 0) {
        act0->unk64 |= 0x04000000u;
        *(u16*)(self + 0x98) = act0->unk8C_3;
        if ((*(u16*)(self + 0xA0) & 4) == 0 || *(u16*)(self + 0x9A) == 0) {
            *(u16*)(self + 0x9A) = act0->unk8C_3;
        }
    } else {
        *(u16*)(self + 0x98) = 0;
    }
    u16 replay = 0;
    void* bdat = ::cf::CfBdat::spCurBtlEneListFileData;
    const char* col = sPartsChangeColumnNames;
    for (s32 i = 0; i < 16; i++) {
        cf::CfObjectActor* act = PcActorOf(*(u32*)(self + i * 8));
        if (act != 0) {
            replay = act->unk8C_3;
            u32 val = getBdatStringColumnValue(bdat, col + 0x40, (s32)replay);
            u8 b = *(u8*)&val;
            if (b == 2) {
                *(u16*)(self + 0x9A) = replay;
                *(u16*)(self + 0xA0) |= 4;
                break;
            }
            if (ml::math::mtRand(100) <= 30) {
                if ((*(u16*)(self + 0xA0) & 4) == 0 ||
                    *(u16*)(self + 0x9A) == 0) {
                    *(u16*)(self + 0x9A) = replay;
                }
            }
        } else if (*(u32*)(self + i * 8) != 0) {
            *(u32*)(self + i * 8) = 0;
        }
    }
}

void CPartsChange_RemoveListNode(u8* self, void** key) {
    // Same shape as matched unlinkNodesByKey (code_800B06A4): next before
    // cur, next loaded first in the loop body → cur r8 / next r7.
    PartsRNode* sentinel = (PartsRNode*)reinterpret_cast<reslist<CfPartyInfo*>*>(self)->mStartNodePtr;
    PartsRNode* next;
    PartsRNode* cur = sentinel->next;
    while (cur != sentinel) {
        next = cur->next;
        if (cur->key == *(u32*)key) {
            PartsRNode* prev = cur->prev;
            prev->next = next;
            next->prev = prev;
            cur->next = nullptr;
        }
        cur = next;
    }
}

void CfPartyInfo::InitRecord(const ml::CVec3* pos, float f1, int poseIdx, int count, float f2, float f3) {
    mPos = *pos;
    field_18 = f1;
    field_0C = poseIdx;
    field_14 = count;
    field_1C = f2;
    field_20 = f3;
    if (count <= 0) {
        field_14 = 1;
    }
    field_28 = lbl_eu_80667B28;
    field_2C = 0;
    field_2D = 1;
    field_2E = 0;
}

// 0x38: dispatch the pose routine selected by the info record's move-type
// index through the retail ptmf table (r12 = &entry, r3 = info, r4 = arg).
extern "C" int CPartsChange_ProcessPartyInfo(cf::CfPartyInfo* info, void* arg) {
    typedef int (cf::CfPartyInfo::*PoseFn)(void*);
    const PoseFn* tbl = &lbl_eu_80532AF0;
    return (info->*tbl[info->field_0C])(arg);
}

void CPartsChange_ProbePartyCollisions(u32* src, u32* dst);
// 0x320: not decoded yet -- every pose variant tail-calls it, so the stub
// keeps the symbol resolvable for the TU link.
void CPartsChange_ProbePartyCollisions(u32* src, u32* dst) {}

// Pose records consumed/produced by the spawn-pose helpers: the 12-byte
// position vector (ml::CVec3, the monolib position type -- its nameless-struct
// layout makes the pose copy a 12-byte lwz/stw move) followed by the
// 0x0C..0x1C scalars.
struct SpawnPose {
    ml::CVec3 pos; // 0x00
    u32 f0C;       // 0x0C
    u32 f10;       // 0x10
    s32 field_14;  // 0x14
    f32 field_18;  // 0x18
    f32 field_1C;  // 0x1C
    f32 field_20;  // 0x20
};

// nw4r FIdx trig plus the spawn-angle constants (pi/4 offset, 40.743664 FIdx
// scale, 2^52+2^31 signed int->double magic).

void CPartsChange_CopyHeaderAndLoad(u32* src, u32* dst) {
    u32 w0 = src[0];
    u32 w1 = src[1];
    dst[1] = w1;
    dst[0] = w0;
    dst[2] = src[2];
    CPartsChange_ProbePartyCollisions(src, dst);
}

// 0x144: pose variant driven by the 0x14 count: the mod-360 remainder with the
// 0x8066A210 scale feeds the angle, the mod-100 remainder with the 0x80667B4C
// scale scales the radius (plus the 0x20 offset), and the rotated offset is
// accumulated onto the copied dst position x/z.
void CPartsChange_ComputeSpawnPoseModulo(SpawnPose* src, SpawnPose* dst) {
    s32 v = src->field_14;
    s32 rem360 = v % 360;
    s32 rem100 = v % 100;
    f32 off = (f32)rem360 * ml::deg2rad;
    f32 angle = src->field_18 + off;
    f32 rad = 0.01f * (f32)rem100 * src->field_1C + src->field_20;
    dst->pos = src->pos;
    dst->pos.x += rad * nw4r::math::SinFIdx(40.743664f * angle);
    dst->pos.z += rad * nw4r::math::CosFIdx(40.743664f * angle);
    CPartsChange_ProbePartyCollisions((u32*)src, (u32*)dst);
}

// 0x120: pose A uses the pi/2 offset and a radius derived from the halved
// (field_14-1) step; odd field_14 adds the rotated offset, even subtracts it.
void CPartsChange_ComputeSpawnPoseA(SpawnPose* src, SpawnPose* dst) {
    u32* s = (u32*)src;
    u32* d = (u32*)dst;
    u32 w0 = s[0];
    u32 w1 = s[1];
    d[1] = w1;
    d[0] = w0;
    d[2] = s[2];
    s32 n = src->field_14;
    f32 radius = (f32)((n - 1) >> 1) * src->field_1C + src->field_1C;
    f32 angle = src->field_18 + ml::halfpi;
    if ((n & 1) != 0) {
        dst->pos.x += radius * nw4r::math::SinFIdx(40.743664f * angle);
        dst->pos.z += radius * nw4r::math::CosFIdx(40.743664f * angle);
    } else {
        dst->pos.x -= radius * nw4r::math::SinFIdx(40.743664f * angle);
        dst->pos.z -= radius * nw4r::math::CosFIdx(40.743664f * angle);
    }
    CPartsChange_ProbePartyCollisions((u32*)src, (u32*)dst);
}

// 0xC8: pose rotation without the angle offset -- the FIdx argument is just
// the field_18 angle (scaled), the radius is field_14 * field_1C, both
// components subtract, then the party-collision probe.
void CPartsChange_ComputeSpawnPoseDirect(SpawnPose* src, SpawnPose* dst) {
    u32* s = (u32*)src;
    u32* d = (u32*)dst;
    u32 w0 = s[0];
    u32 w1 = s[1];
    d[1] = w1;
    d[0] = w0;
    d[2] = s[2];
    f32 radius = (f32)src->field_14 * src->field_1C;
    dst->pos.x -= radius * nw4r::math::SinFIdx(40.743664f * src->field_18);
    dst->pos.z -= radius * nw4r::math::CosFIdx(40.743664f * src->field_18);
    CPartsChange_ProbePartyCollisions((u32*)src, (u32*)dst);
}

// 0xDC: copy the record, then rotate the copied position about the +0x18
// angle (pi/4 offset, FIdx scale) by the field_14 * field_1C radius, and
// probe the party collision state.
void CPartsChange_ComputeSpawnPoseB(SpawnPose* src, SpawnPose* dst) {
    // Only the 12-byte position is copied (word moves, second word first).
    u32* s = (u32*)src;
    u32* d = (u32*)dst;
    u32 w0 = s[0];
    u32 w1 = s[1];
    d[1] = w1;
    d[0] = w0;
    d[2] = s[2];
    f32 radius = (f32)src->field_14 * src->field_1C;
    f32 angle = src->field_18 + ml::quarterpi;
    dst->pos.x -= radius * nw4r::math::SinFIdx(40.743664f * angle);
    dst->pos.z -= radius * nw4r::math::CosFIdx(40.743664f * angle);
    CPartsChange_ProbePartyCollisions((u32*)src, (u32*)dst);
}

// 0xDC: ComputeSpawnPoseB with the pi/4 offset subtracted instead of added.
void CPartsChange_ComputeSpawnPoseC(SpawnPose* src, SpawnPose* dst) {
    u32* s = (u32*)src;
    u32* d = (u32*)dst;
    u32 w0 = s[0];
    u32 w1 = s[1];
    d[1] = w1;
    d[0] = w0;
    d[2] = s[2];
    f32 radius = (f32)src->field_14 * src->field_1C;
    f32 angle = src->field_18 - ml::quarterpi;
    dst->pos.x -= radius * nw4r::math::SinFIdx(40.743664f * angle);
    dst->pos.z -= radius * nw4r::math::CosFIdx(40.743664f * angle);
    CPartsChange_ProbePartyCollisions((u32*)src, (u32*)dst);
}

// 0x12C: pose D keeps the halved (field_14-1) radius, but the pi/4 offset is
// added for odd (field_14-1) and subtracted otherwise; both arms subtract.
void CPartsChange_ComputeSpawnPoseD(SpawnPose* src, SpawnPose* dst) {
    u32* s = (u32*)src;
    u32* d = (u32*)dst;
    u32 w0 = s[0];
    u32 w1 = s[1];
    d[1] = w1;
    d[0] = w0;
    d[2] = s[2];
    s32 m = src->field_14 - 1;
    f32 radius = (f32)(m >> 1) * src->field_1C + src->field_1C;
    if ((m & 1) != 0) {
        f32 angle = src->field_18 + ml::quarterpi;
        dst->pos.x -= radius * nw4r::math::SinFIdx(40.743664f * angle);
        dst->pos.z -= radius * nw4r::math::CosFIdx(40.743664f * angle);
    } else {
        f32 angle = src->field_18 - ml::quarterpi;
        dst->pos.x -= radius * nw4r::math::SinFIdx(40.743664f * angle);
        dst->pos.z -= radius * nw4r::math::CosFIdx(40.743664f * angle);
    }
    CPartsChange_ProbePartyCollisions((u32*)src, (u32*)dst);
}

// 0x13C: pose variant that subtracts half the step always and adds the
// pi/2-offset rotation only when field_14 bit 0 is set.
void CPartsChange_ComputeSpawnPoseStaggered(SpawnPose* src, SpawnPose* dst) {
    u32* s = (u32*)src;
    u32* d = (u32*)dst;
    u32 w0 = s[0];
    u32 w1 = s[1];
    d[1] = w1;
    d[0] = w0;
    d[2] = s[2];
    f32 dx = lbl_eu_80667B28;
    f32 dz = lbl_eu_80667B28;
    if ((src->field_14 & 1) != 0) {
        f32 a = src->field_18 + ml::halfpi;
        dx += src->field_1C * nw4r::math::SinFIdx(40.743664f * a);
        dz += src->field_1C * nw4r::math::CosFIdx(40.743664f * a);
    }
    f32 rad = (f32)(src->field_14 >> 1) * src->field_1C;
    dx -= rad * nw4r::math::SinFIdx(src->field_18 * 40.743664f);
    dz -= rad * nw4r::math::CosFIdx(src->field_18 * 40.743664f);
    dst->pos.x += dx;
    dst->pos.z += dz;
    CPartsChange_ProbePartyCollisions(s, d);
}

// 0x198: the step-count pose variant. The (field_14 - 1) modulo 3 picks the
// angle nudge (minus pi/4, plus pi/4) and, for the remaining case, normalises
// the radius to its (rad, rad) 2-vector magnitude through the nw4r FrSqrt
// helper. The radius is then scaled by (m / 3) + 1 and the rotated offset is
// subtracted from the destination x/z before the party probe.

void CPartsChange_ComputeSpawnPoseFull(SpawnPose* src, SpawnPose* dst) {
    u32* s = (u32*)src;
    u32* d = (u32*)dst;
    u32 w0 = s[0];
    u32 w1 = s[1];
    d[1] = w1;
    d[0] = w0;
    d[2] = s[2];
    s32 m = src->field_14 - 1;
    f32 rad = src->field_1C;
    f32 ang = src->field_18;
    if (m % 3 == 0) {
        ang -= ml::quarterpi;
    } else if (m % 3 == 1) {
        ang += ml::quarterpi;
    } else {
        f32 d2 = rad * rad + rad * rad;
        rad = nw4r::math::FSqrt(d2);
    }
    rad = (f32)(m / 3) * rad + rad;
    dst->pos.x -= rad * nw4r::math::SinFIdx(40.743664f * ang);
    dst->pos.z -= rad * nw4r::math::CosFIdx(40.743664f * ang);
    CPartsChange_ProbePartyCollisions((u32*)src, (u32*)dst);
}


// absorb tails - generated to match retail ET_REL bytes
__attribute__((aligned(8))) __attribute__((used)) unsigned char __tail_kyoshin_cf_CPartsChange_data[0xB8] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x3F, 0x80, 0x00, 0x00, 0x3F, 0x40, 0x00, 0x00,
    0x3F, 0x00, 0x00, 0x00, 0x3E, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
};

__attribute__((aligned(8))) __attribute__((used)) const unsigned char __tail_kyoshin_cf_CPartsChange_rodata[0x128] = {
    0x63, 0x66, 0x3A, 0x3A, 0x43, 0x50, 0x61, 0x72, 0x74, 0x73, 0x43, 0x68,
    0x61, 0x6E, 0x67, 0x65, 0x00, 0x00, 0x00, 0x00, 0x25, 0x73, 0x25, 0x73,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x72, 0x65, 0x73, 0x6C,
    0x69, 0x73, 0x74, 0x3C, 0x63, 0x66, 0x3A, 0x3A, 0x43, 0x66, 0x50, 0x61,
    0x72, 0x74, 0x79, 0x49, 0x6E, 0x66, 0x6F, 0x20, 0x2A, 0x3E, 0x00, 0x00,
    0x5F, 0x72, 0x65, 0x73, 0x6C, 0x69, 0x73, 0x74, 0x5F, 0x62, 0x61, 0x73,
    0x65, 0x3C, 0x63, 0x66, 0x3A, 0x3A, 0x43, 0x66, 0x50, 0x61, 0x72, 0x74,
    0x79, 0x49, 0x6E, 0x66, 0x6F, 0x20, 0x2A, 0x3E, 0x00, 0x00, 0x00, 0x00,
    0x65, 0x5F, 0x72, 0x65, 0x70, 0x6F, 0x70, 0x74, 0x69, 0x6D, 0x65, 0x00,
    0x70, 0x6F, 0x73, 0x58, 0x00, 0x70, 0x6F, 0x73, 0x59, 0x00, 0x70, 0x6F,
    0x73, 0x5A, 0x00, 0x52, 0x61, 0x64, 0x69, 0x75, 0x73, 0x00, 0x70, 0x6F,
    0x70, 0x5F, 0x74, 0x79, 0x70, 0x65, 0x00, 0x65, 0x6E, 0x65, 0x5F, 0x74,
    0x79, 0x70, 0x65, 0x00, 0x66, 0x6F, 0x72, 0x6D, 0x00, 0x70, 0x6F, 0x73,
    0x41, 0x54, 0x52, 0x00, 0x6E, 0x61, 0x6D, 0x65, 0x64, 0x00, 0x72, 0x65,
    0x73, 0x6F, 0x75, 0x72, 0x63, 0x65, 0x00, 0x73, 0x6E, 0x61, 0x70, 0x00,
    0x44, 0x69, 0x72, 0x00, 0x42, 0x54, 0x4C, 0x5F, 0x65, 0x6E, 0x65, 0x6C,
    0x69, 0x73, 0x74, 0x00, 0x72, 0x6F, 0x75, 0x74, 0x65, 0x49, 0x44, 0x00,
    0x71, 0x75, 0x65, 0x73, 0x74, 0x49, 0x44, 0x00, 0x71, 0x75, 0x65, 0x73,
    0x74, 0x5F, 0x53, 0x54, 0x46, 0x4C, 0x47, 0x00, 0x53, 0x5F, 0x46, 0x4C,
    0x47, 0x5F, 0x4D, 0x49, 0x4E, 0x00, 0x53, 0x5F, 0x46, 0x4C, 0x47, 0x5F,
    0x4D, 0x41, 0x58, 0x00, 0x50, 0x4F, 0x50, 0x5F, 0x54, 0x49, 0x4D, 0x45,
    0x00, 0x6D, 0x6F, 0x76, 0x65, 0x5F, 0x74, 0x79, 0x70, 0x65, 0x00, 0x66,
    0x6F, 0x72, 0x6D, 0x5F, 0x72, 0x61, 0x6E, 0x67, 0x65, 0x00, 0x4E, 0x41,
    0x4D, 0x45, 0x44, 0x5F, 0x46, 0x4C, 0x47, 0x00, 0x63, 0x68, 0x69, 0x6C,
    0x64, 0x5F, 0x49, 0x44, 0x00, 0x00, 0x00, 0x00
};

__declspec(section ".sdata") __attribute__((aligned(8))) __attribute__((used)) unsigned char __tail_kyoshin_cf_CPartsChange_sdata[0x58] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x65, 0x6E, 0x65, 0x3F, 0x49, 0x44, 0x00, 0x00, 0x65, 0x6E, 0x65, 0x3F,
    0x50, 0x65, 0x72, 0x00, 0x65, 0x6E, 0x65, 0x3F, 0x6E, 0x75, 0x6D, 0x00,
    0xFF, 0xFF, 0xFF, 0xFC, 0xFF, 0xFF, 0xFF, 0xFC, 0x65, 0x6E, 0x65, 0x3F,
    0x49, 0x44, 0x00, 0x00, 0x00, 0x00, 0x01, 0xCC, 0x01, 0xCD, 0x01, 0xCE,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
};

__declspec(section ".sdata2") __attribute__((aligned(8))) __attribute__((used)) const unsigned char __tail_kyoshin_cf_CPartsChange_sdata2[0xB0] = {
    0x5F, 0x70, 0x70, 0x70, 0x00, 0x00, 0x00, 0x00, 0x42, 0x70, 0x00, 0x00,
    0x41, 0xF0, 0x00, 0x00, 0x44, 0xE1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x43, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3F, 0x80, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x65, 0x6E, 0x65, 0x3F, 0x49, 0x44, 0x00, 0x00,
    0x65, 0x6E, 0x65, 0x3F, 0x6E, 0x75, 0x6D, 0x00, 0x3D, 0xCC, 0xCC, 0xCD,
    0x3C, 0x23, 0xD7, 0x0A, 0x43, 0x30, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00,
    0x42, 0x22, 0xF9, 0x83, 0x42, 0x34, 0x00, 0x00, 0x42, 0x20, 0x00, 0x00,
    0x40, 0x00, 0x00, 0x00, 0x41, 0x20, 0x00, 0x00, 0x3F, 0x40, 0x00, 0x00,
    0x44, 0x7A, 0x00, 0x00, 0x40, 0xA0, 0x00, 0x00, 0x3E, 0xAA, 0xAA, 0xAB,
    0x42, 0x48, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x3F, 0xC0, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x40, 0x80, 0x00, 0x00, 0xC1, 0x00, 0x00, 0x00,
    0x3F, 0x35, 0x04, 0x81, 0x46, 0x1C, 0x40, 0x00, 0x42, 0xC8, 0x00, 0x00,
    0x40, 0x00, 0x00, 0x00, 0x3D, 0xCC, 0xCC, 0xCD, 0x3C, 0x23, 0xD7, 0x0B,
    0x3C, 0x23, 0xD7, 0x0A, 0x42, 0x22, 0xF9, 0x83, 0x00, 0x00, 0x00, 0x00,
    0x43, 0x30, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00
};
