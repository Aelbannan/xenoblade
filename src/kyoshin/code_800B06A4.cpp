#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
// Auto-scaffolded catalog TU for kyoshin/code_800B06A4
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"  // lbl_eu_80663F24 (arts-select ref effect)
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include <types.h>
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/effect/code_804CC2B8.hpp"

// cf::CfObjectEne members (CfObjectEne.hpp cannot be included here yet: its
// CfObjectActor/CfObjectMove chain clashes with this unit's loosely typed
// extern "C" imports).
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfHikariItemManager.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "kyoshin/code_800B06A4.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfScript.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectTbox.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include <string.h>
#include <math.h>
#include <new>
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"  // cf::CfObjectImplTbox (spawnVoiceActor)
#include "monolib/math/MathConstants.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include <kyoshin/cf/CfGameManager.hpp>
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
extern u32 gEventSequenceFlags;

void UnkClass_800B0AD8::clearCounters() {
    unkB00 = 0;
    unkAFC = 0;
}

IUIWindow* UIWin_Create44EE4Win(u32 a1, u32 a2);
int CfRes_acquireSlot(int id, int incRef, int incCount);


// Forward declarations for callees used by my targets
#include "kyoshin/cf/CfMapMineManager.hpp"  // cf::CfMapMineManager (ScanPoints, ctor/dtor)
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
extern void* func_800B61FFC();


// us-800b0f70 - Store float and its square to several globals.
// Retail emits frsp f2,f1 for `float sq` - the float->double->float round-trip
// (double d = a; float sq = (float)d;) keeps the explicit conversion; a plain
// `float sq = a` lets MWCC drop it.
void storeScaleSquare(float a) {
    extern float sFactoryEventBaseReslistSize, sTboxReslistSize;
    extern float sReslistGaugeA, sReslistGaugeASq, sReslistGaugeB, sReslistGaugeBSq;
    double d = (double)a;
    float sq = (float)d;
    sFactoryEventBaseReslistSize = a;
    sq = sq * sq;
    sReslistGaugeA = a;
    sReslistGaugeASq = sq;
    sReslistGaugeB = sTboxReslistSize;
    sReslistGaugeBSq = sq;
}


// us-800b0f94 - loadLayoutScales
// Reads four numeric columns of the current BDAT table/row (string-table
// offsets 0x00/0x0b/0x19/0x27) into the layout-scale globals. Each value is
// an unsigned->float conversion, reproduced with MWCC's 0x43300000 double
// trick: build 0x43300000_<val> as an f64 bit pattern and subtract the named
// 2^52 conversion constant so the pool reloc matches retail. Afterwards
// the values are mirrored into the 80663E__ scratch set (first and last also
// squared) - the same state sinit_800B9A40 seeds.
extern const float gmFieldCountdownStart = 180.0f;

void loadLayoutScales() {
    void* tbl = ::cf::CfBdat::spFldMapListFileData;
    u32 row = gCurFldMapRow;
    // Two conversion scratch buffers: retail alternates between stack slots
    // sp+0x18 / sp+0x20 across the four conversions.
    B6C8F64Conv convA, convB;
    convA.w[0] = 0x43300000;
    convB.w[0] = 0x43300000;

    // Full-word int temps: the raw call result gets its own stack home
    // (retail spills stw r3,N(sp)) and the union write narrows it with an
    // lbz from that slot.
    const char* base = "ene_disp_r";
    int n1 = getBdatStringColumnValue(tbl, base, row);
    convA.w[1] = (u8)n1;
    sFactoryEventReslistSize = (f32)(u8)n1;

    int n2 = getBdatStringColumnValue(tbl, "ene_release_h", row);
    convB.w[1] = (u8)n2;
    sTboxReslistSize = (f32)(u8)n2;

    int n3 = getBdatStringColumnValue(tbl, "ene_release_r", row);
    convA.w[1] = (u8)n3;
    sTboxBaseReslistSize = (f32)(u8)n3;

    int n4 = getBdatStringColumnValue(tbl, "npc_release_r", row);
    convB.w[1] = (u8)n4;
    sFactoryEventBaseReslistSize = (f32)(u8)n4;

    // Read the globals back directly (no cross-call float locals - retail
    // reloads each one here instead of keeping it in a callee-saved FPR).
    sReslistGaugeA = sFactoryEventReslistSize;
    sReslistGaugeASq = sFactoryEventReslistSize * sFactoryEventReslistSize;
    sReslistGaugeB = sTboxReslistSize;
    sReslistGaugeBSq = sFactoryEventBaseReslistSize * sFactoryEventBaseReslistSize;
}
// us-800b1118 - allocFactoryPool
// Size a CfObject* pool from the game resource heap.
#pragma dont_inline on  // noinline-ok: retail calls reslist<CfObject*>::reserve out of line here (allocate inlined into it)
void allocFactoryPool(reslist<cf::CfObject*>* list, unsigned long count) {
    list->reserve(CfRes_getAllocHandle(), count);
}
#pragma dont_inline reset  // noinline-ok: closes the block above


// us-800b186c - ensureFactoryPool
#pragma dont_inline on  // noinline-ok: retail calls reslist<IFactoryEvent*>::capacity and reserve out of line here, emitted right after this caller
void UnkClass_805764CC::ensureFactoryPool() {
    if (field_0xC80.capacity() == 0) {
        field_0xC80.reserve(CfRes_getAllocHandle(), 4);
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above
// zeroFirstWord: zero the u32 at self (retail: li r0,0; stw r0,0x0(r3))
void zeroFirstWord(void* obj) { *(u32*)obj = 0; }
// gflagClearAll: zero the global flag word (retail: li r0,0; stw r0,gEventSequenceFlags@sda21)
void gflagClearAll() { extern u32 gEventSequenceFlags; gEventSequenceFlags = 0; }
void gflag_setBits(unsigned long flags){extern unsigned long gEventSequenceFlags;gEventSequenceFlags |= flags;}
void cf::IFactoryEvent::FactoryEvent3() {}
// Tail-calls reslist<cf::CfObject*>::destroy(), which MWCC emits right after
// this first caller.
#pragma dont_inline on  // noinline-ok: retail calls the in-class reslist::destroy out of line here (b destroy; its body inlines destroyList/clearList), while IResInfo (same noauto flags) inlines it
void factoryListDtor(reslist<cf::CfObject*>* list) { list->destroy(); }
#pragma dont_inline reset  // noinline-ok: closes the block above
void cf::IFactoryEvent::FactoryEvent4() {}

// us-800b2198 - second reslist<cf::IFactoryEvent*> destructor,
// identical body to __dt__800B151C over a different list instance.
// Declaration order (dead before cur, both outer-scope) gives retail's
// coloring: cur=r4, dead=r5, sentinel reloaded from self each iteration.
void __dt__800B18CC(reslist<cf::CfObject*>* list) {
    list->clear();
    if (list->unk1C == false) {
        if (list->mList != nullptr) {
            operator delete[](list->mList);
            list->mList = nullptr;
        }
    }
    list->mCapacity = 0;
}
void gmResetSubMgrs() {
    getInstance()->resetSubManagers();
}

// us-800b9df0 - spawnObjFromRes
cf::CfObjectMap* spawnObjFromRes(u32 token) {
    CfSpawnRecord rec;
    rec.clear();
    rec.setW04(token);
    return static_cast<cf::CfObjectMap*>(getInstance()->spawnMaskedObject(0x200, &rec, 0));
}

// us-800b23f8 - resetSubManagers
// Reset pass over the singleton: copy the default float, then release each
// optional sub-object (each null-guarded) with its own teardown entry point.
void UnkClass_805764CC::resetSubManagers() {
    // const decl lets MWCC hoist the sdata2 load above the frame stores.
    sFieldResetFloat = 0.0f;
    if (field_0xCA0 != 0) {
        field_0xCA0->DispatchChangeList();
    }
    if (mMapItemManager != nullptr) {
        mMapItemManager->clearMapItems();
    }
    if (mValueItemManager != nullptr) {
        mValueItemManager->clearMapItems();
    }
    if (field_0xCFC != 0) {
        field_0xCFC->teardownAll();
    }
    if (field_0xD00 != 0) {
        hikariResetManagerRecords(field_0xD00);
    }
    if (field_0xCAC != 0) {
        field_0xCAC->ReleasePoints();
    }
}

// us-800b765c - reslistFirstItem
// Reset an object-list-backed reslist: bail (return 0) when the guard says
// the manager is busy; otherwise take the game manager's first item, and if
// it passes testObj68bit6, re-bind it via reslistFindObj; otherwise fall back
// to restarting the iteration and returning the raw first item.
#pragma dont_inline on  // noinline-ok: retail calls reslist<CfObject*>::empty/begin and iterator operator* out of line here (removing the pair changes code)
cf::CfObject* reslistFirstItem(reslist<cf::CfObject*>* list) {
    if (list->empty()) {
        return 0;
    }
    cf::CfObject* item = *list->begin();
    if (item->testObj68bit6() != 0) {
        return reslistFindObj(list, item);
    }
    return *list->begin();
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// us-800b7f08 - evictTboxOverflow
// When the TboxInfo reslist holds >= 0x14 entries, file the object owning
// the oldest entry (if its id still resolves) and erase that entry.
#pragma dont_inline on  // noinline-ok: retail calls reslist<TboxInfo>::size/begin/erase and the iterator members out of line here
void evictTboxOverflow() {
    UnkClass_805764CC* ctx = getInstance();
    if (ctx->field_0xC48.size() < 0x14) {
        return;
    }
    reslist<cf::TboxInfo>::iterator it = ctx->field_0xC48.begin();
    if ((*it).field_00 != 0) {
        // Retail forwards the lookup result in r3 straight into gmFileObject.
        cf::CfObject* hit = findObjectById((*it).field_00);
        if (hit != 0) {
            gmFileObject(hit);
        }
    }
    ctx->field_0xC48.erase(it);
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// Unlink every node (freeing it) and close the ring; unlike clearList the
// sentinel's mPrev is left as is.
void clearReslistLinks(reslist<cf::CfObject*>* list) {
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        _reslist_node<cf::CfObject*>* cur = node;
        node = node->mNext;
        list->freeNode(cur);
    }
    list->mStartNodePtr->mNext = list->mStartNodePtr;
}

// us-800b23c0 - resetTboxThenMask: run the list/state init via
// rebuildTboxPool, then clear the 0x100 mask bit via walkReslistByMask.
reslist<cf::TboxInfo>* getReslistC48();

// us-800b7bfc - fetch the node list, run the teardown dtor, then
// pass (list, handle, 0x14) to the binder helper. CfRes_getAllocHandle is declared
// via the TU-wide extern (see line 59 family).
#pragma dont_inline on  // noinline-ok: retail calls the in-class reslist<TboxInfo>::destroy out of line here (bl destroy), as teardownGameMgr does
void rebuildTboxPool() {
    reslist<cf::TboxInfo>* obj = getReslistC48();
    obj->destroy();
    obj->reserve(CfRes_getAllocHandle(), 0x14);
}
#pragma dont_inline reset  // noinline-ok: closes the block above


void UnkClass_805764CC::resetTboxThenMask() {
    rebuildTboxPool();
    walkReslistByMask(0x100);
}


// us-800b2488: if the flag bit-6 test is set, null the self arg, then call
// gflagSetOrClear(8, self-or-0) (declared in code_800B06A4.hpp).
void maybeNullThenFlag(int on) {
    if (gflagTestBit6()) {
        on = 0;
    }
    gflagSetOrClear(8, on);
}
// gflagTestBit6: bit 6 of the global flag word (retail: lwz r0,gEventSequenceFlags; extrwi r3,r0,1,25 = (x>>6)&1)
u32 gflagTestBit6(){ extern u32 gEventSequenceFlags; return (gEventSequenceFlags >> 6) & 1; }
s32 gflagHasMask(u32 mask) {
    return (gEventSequenceFlags & mask) != 0;
}
void gflagSetOrClear(int mask, int on) {
    u32 flags = gEventSequenceFlags & ~mask;
    if (on != 0) {
        flags = gEventSequenceFlags | mask;
    }
    gEventSequenceFlags = flags;
}
s32 gflagGateMask8() {
    if (gflagTestBit6()) {
        return 0;
    }
    return gflagHasMask(8);
}
void gflagClearMask(int mask) {
    gEventSequenceFlags = gEventSequenceFlags & ~mask;
}
void gflagNandMask(int mask) {
    gEventSequenceFlags = gEventSequenceFlags & ~mask;
}

// Turns the map and value item managers' hikari items on or off.
void bindPadSubobjects(u32 enable) {
    UnkClass_805764CC* obj = getInstance();
    if (obj->mMapItemManager != nullptr) {
        obj->mMapItemManager->setItemEnable(enable);
    }
    if (obj->mValueItemManager != nullptr) {
        obj->mValueItemManager->setItemEnable(enable);
    }
}
// field_0xCA0; if nonzero tail-call with (field, r4-passthrough) (retail lwz;cmpwi;beqlr;b)
void UnkClass_805764CC::notifyObjCA0(u32 id){if (field_0xCA0){field_0xCA0->InitChangeRecord(id);}}

// us-800b26f8 - reset the singleton's FixStr scratch buffer, then
// either seed it with `name` and check it against the split1 string table
// (+0x35), or just re-clear it when no name was given.
void setMgrFixStrName(const char* name) {
    UnkClass_805764CC* obj = getInstance();
    obj->resetSubManagers();
    if (name != 0) {
        cf::CfScript_CopyName(&obj->field_0xCB0, name);
        gflagClearMask(2);
        if (strcmp(name, "poptest") == 0) {
            runMgrTeardownSeq();
        }
    } else {
        clearFixStrBuf(&obj->field_0xCB0);
        gflag_setBits(2);
    }
}
// us-800b2794: singleton teardown driver - reset the 0x2 event mask, and if
// clear, run the 0xB2C/0x1F2C release pair; then the 0x1F6C/0x205C/0x2034
// update sequence.
void runMgrTeardownSeq() {
    UnkClass_805764CC* obj = getInstance();
    if (gflagHasMask(2) == 0) {
        obj->resetSubManagers();
        obj->notifyObjCA0D48();
    }
    obj->tickPadSubobjects();
    obj->tickMineSubobject();
    obj->notifyObjCFCccc();
}
void UnkClass_805764CC::notifyObjCA0D48(){if (field_0xCA0){field_0xCA0->LoadBdatTables();}}
void UnkClass_805764CC::notifyObjCA0810(){if (field_0xCA0){field_0xCA0->FlushChangeList();}}

// us-800b2820 - field_0xCA0; if nonzero tail-call UpdatePartyState(const)
void UnkClass_805764CC::setCA0ScaleFloat() {
    if (field_0xCA0 == 0) return;
    extern float sReslistGaugeA;
    field_0xCA0->UpdatePartyState(sReslistGaugeA);
}
// us-800b2838: with the game manager active, run the virtual slot-2 callback
// on the optional 0xCA4 / 0xCA8 sub-objects (each null-guarded).
void UnkClass_805764CC::tickPadSubobjects() {
    if (cf::CfGameManager::getEffectFlagState() == 0) {
        return;
    }
    if (mMapItemManager != nullptr) {
        mMapItemManager->collectItems();
    }
    if (mValueItemManager != nullptr) {
        mValueItemManager->collectItems();
    }
}
// us-800b28a4: release the three optional sub-objects (0xCA4/0xCA8 via
// tryPickupMapItem, 0xD00 via hikariSetFlagBit1), each null-guarded.
void UnkClass_805764CC::releasePadObjects() {
    if (mMapItemManager != nullptr) {
        mMapItemManager->tryPickupMapItem();
    }
    if (mValueItemManager != nullptr) {
        mValueItemManager->tryPickupMapItem();
    }
    if (field_0xD00 != 0) {
        hikariSetFlagBit1(field_0xD00);
    }
}
void UnkClass_805764CC::notifyObjCFCccc(){if (field_0xCFC){field_0xCFC->spawnAll();}}
void UnkClass_805764CC::notifyObjCFC5b4(){if (field_0xCFC){field_0xCFC->updateGlobal();}}
// TEST_FUNC_205C
void UnkClass_805764CC::notifyObjCAC(){if (field_0xCAC){field_0xCAC->UpdateAll();}}
// us-800b2928: if the game-manager getter is nonzero and self->field_0xCAC
// is set, drive mineScanPoints with it.
void UnkClass_805764CC::tickMineSubobject() {
    if (cf::CfGameManager::getEffectFlagState() && field_0xCAC) {
        field_0xCAC->ScanPoints();
    }
}
// us-800b35fc: __dt__17UnkClass_8047BB54Fv is the compiler-emitted copy of the
// inline ~UnkClass_8047BB54 (first use: CfObjectMap ctor in spawnMaskedObject).
void cf::IFactoryEvent::FactoryEvent1(cf::CfObject* obj) {}

// us-800b367c - claim a free pool slot and append the new entry
// before the sentinel (push-back onto the circular chain).
// Finds the first empty slot (entry.next == 0) in the pool array, copies the
// payload's first word into entry.data, then links the entry after the
// sentinel's prev node. The count and pool base are re-read from self inside
// the search loop (retail reloads them each iteration).
// Sorted circular-buffer insertion ordered by the element's sort key at

// element; otherwise binary-searches the insertion point and shifts the
// shorter side (front shift advances the head, back shift does not).
// Field reads stay spelled out through `self` so retail's per-iteration
// reloads of afc/af8/b04 (invalidated by the buf stores) are reproduced.
void ringInsertSorted(UnkClass_800B0AD8* ring, cf::CfObject** item_ptr, void* flagOut) {
    (void)flagOut;
    u32 count = ring->unkB00;

    if (count == 0) {
        // Empty ring: drop the item straight into the head slot.
        ring->unkAF8[ring->unkAFC] = *item_ptr;
        ring->unkB00 += 1;
    } else {
        // head/item/cap/buf are store-free here, so retail caches them.
        u32 head = ring->unkAFC;
        cf::CfObject* item = *item_ptr;
        u32 total = head + count;
        u32 cap = ring->unkB04;
        cf::CfObject** buf = ring->unkAF8;
        u32 lastIdx = (total - 1) % cap;

        // Append fast path: new key >= last element's key.
        if (buf[lastIdx]->field_0x74 <= item->field_0x74) {
            buf[total % cap] = item;
            ring->unkB00 += 1;
        } else {
            // Binary search: number of existing entries whose key < new key.
            // The redundant count re-test reuses the entry compare (cr1).
            u32 lo = 0;
            if (count != 0) {
                s32 range = count;
                while (range > 0) {
                    s32 mid = range / 2;
                    u32 probe = lo + mid;
                    u32 idx = (head + probe) % cap;
                    if (buf[idx]->field_0x74 < (*item_ptr)->field_0x74) {
                        lo = probe + 1;
                        range -= mid + 1;
                    } else {
                        range = mid;
                    }
                }
            }

            if (lo < count / 2) {
                // Front-shift [0, lo) down one slot, then retreat the head
                // (frees the slot just below the insertion point).
                for (s32 i = 0; i < (s32)lo; i++) {
                    u32 src = (ring->unkAFC + i) % ring->unkB04;
                    cf::CfObject* v = ring->unkAF8[src];
                    ring->unkAF8[(src - 1) % ring->unkB04] = v;
                }
                ring->unkAFC = (ring->unkAFC - 1) % ring->unkB04;
            } else {
                // Back-shift (lo, count-1] up one slot.
                for (s32 i = count - 1; i > (s32)lo; i--) {
                    u32 src = (ring->unkAFC + i) % ring->unkB04;
                    cf::CfObject* v = ring->unkAF8[src];
                    ring->unkAF8[(src + 1) % ring->unkB04] = v;
                }
            }

            u32 pos = ring->unkAFC + lo;
            ring->unkB00 += 1;
            ring->unkAF8[pos % ring->unkB04] = *item_ptr;
        }
    }
}
u32 cf::CfObject::get_u32_74(){return field_0x74;}

// us-800b39C8 variant of poolInsertBack that inserts BEFORE the
// current head node instead of before the sentinel: the head pointer is
// captured up front (sentinel->next) and used as the insertion anchor.
// us-800b4b74: walk the reslist at self+4; for each node whose payload's
// field_0x64 mask intersects `mask`, invoke removeManagedObject. The head pointer
// is re-read from memory every iteration (retail reloads self+4).
void UnkClass_805764CC::walkReslistByMask(u32 mask) {
    for (reslist<cf::CfObject*>::iterator it = mObjList.begin(); it != mObjList.end();) {
        cf::CfObject* data = *it;
        ++it;
        if (mask & data->unk64) {
            removeManagedObject(data);
        }
    }
}
// us-800b4be4: same walk over the reslist at self+0xBCC, matching payloads
// whose type id (field_0x94) is 5 and whose low 16 bits of field_0x9C equal
// the search value.
void UnkClass_805764CC::walkReslistByType(u32 value) {
    for (reslist<cf::CfObject*>::iterator it = field_0xBC8.begin(); it != field_0xBC8.end();) {
        cf::CfObjectColl* data = static_cast<cf::CfObjectColl*>(*it);
        ++it;
        if (data->field_0x94 == 5 && (s32)value == (s32)(u16)data->field_0x9C) {
            removeManagedObject(data);
        }
    }
}
// us-800b4c64 - walkReslistByName
// Walk a linked list of CfObject nodes starting from self->field_0xBCC,
// find entries where data->field_0x94 == 2, and if name is NULL or
// strcmp(name, data->field_0x120) == 0, call self->removeManagedObject(data).
// The list has sentinel at *(self+0xBCC), nodes are [0]=next, [8]=data_ptr.
void UnkClass_805764CC::walkReslistByName(const char* name) {
    for (reslist<cf::CfObject*>::iterator it = field_0xBC8.begin(); it != field_0xBC8.end();) {
        cf::CfObjectColl* data = static_cast<cf::CfObjectColl*>(*it);
        ++it;

        if (data->field_0x94 == 2) {
            if (name == NULL || strcmp(data->mNames[0].c_str(), name) == 0) {
                removeManagedObject(data);
            }
        }
    }
}
// Null-guarded triple dispatch: fetch a handle, reset, then pass the reset
// result + handle to the forwarder (retail: handle in r4).
reslist<cf::TboxInfo>* getReslistC48();

void copyTboxFromObj(cf::CfObjectTbox* obj) {
    if (obj != 0) {
        allocTboxEntry(getReslistC48(), obj->getTboxInfo());
    }
}

// us-800b4cfc - rebuildReslistC28
// Clears all nodes from reslist at field_0xC28, then reinitializes its sentinel.
// Then iterates reslist at field_0xBC8, and for each node whose data's field_0x94
// is 1 or 6, calls poolInsertThunk(&this->field_0xC28).
void UnkClass_805764CC::rebuildReslistC28() {
    // Clears the pool list at field_0xC28, re-links its sentinel, then walks
    // the field_0xBC8 list calling poolInsertThunk for nodes whose payload type
    // id (+0x94) is 1 or 6.
    field_0xC28.clear();

    for (reslist<cf::CfObject*>::iterator it = field_0xBC8.begin(); it != field_0xBC8.end(); ++it) {
        cf::CfObject* data = *it;
        s32 type = static_cast<cf::CfObjectModel*>(data)->field_0x94;
        if (type == 1 || type == 6) {
            poolInsertThunk(&field_0xC28, data);
        }
    }
}
int cf::CfObjectMove::CfObjectMove_hasActorScale(){return 0;}
// us-800b5408: flag cascade over field_0x15F0 - equivalent to (4 <= v <= 8)
// but written as retail's chained guards so each stage short-circuits into
// its own compare/branch pair.
int testMode15F0Range(cf::CfObjectEne* ene) {
    int ret = 1;
    int c = 1;
    int b = 1;
    int a = 1;
    int v = ene->unk15F0;
    if (v != 4 && v != 5) {
        a = 0;
    }
    if (a == 0 && v != 6) {
        b = 0;
    }
    if (b == 0 && v != 7) {
        c = 0;
    }
    if (c == 0 && v != 8) {
        ret = 0;
    }
    return ret;
}
int testMode15F0Eq(cf::CfObjectEne* ene, u32 val){return (ene->unk15F0 == val) ? 1 : 0;}
// Target us-800b559c: hudCtrlSlot46
s32 hudCtrlSlot46(cf::CfObjectEne* obj) {
    // Battle-state gate: returns 0 when the enemy is battle-locked or the
    // +0x6C bit-27 flag is on; otherwise requires the battle manager,
    // membership via CBattleManager::listHasValue, and the anim game's bit 18
    // before zeroing the HP (CActorParam_setHp) and returning 1.
    s32 flag;
    cf::CBattleManager* mgr = cf::CBattleManager::getInstance();
    flag = 0;
    if (obj->CActorParam_isBattleLocked() != 0 || (obj->field_0x6C & 0x08000000) != 0) {
        flag = 1;
    }
    if (flag == 0) {
        if ((obj->unk64 & 0x08000000) == 0) {
            if (mgr != 0) {
                if (mgr->listHasValue(obj) != 0) {
                    cf::CActParamAnimGame* anim = obj->mTarget[0];
                    s32 bit = 0;
                    if (anim != 0) {
                        bit = (anim->field4EC >> 18) & 1;
                    }
                    if (bit != 0) {
                        obj->CActorParam_setHp(0.0f);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}
extern u16 sUiWinTimer;
u16 getGlobalU16_4314(){extern u16 sPartsChangeLoadState; return sPartsChangeLoadState;}
void SpeedIdBuffer::clear(){mCount = 0;}
u32 SpeedIdBuffer::size(){return mCount;}

// us-800b13c0 - UnkClass_800B0AD8::~UnkClass_800B0AD8
UnkClass_800B0AD8::~UnkClass_800B0AD8() {
    unkB00 = 0;
    unkAFC = 0;
}

// us-800b6274 - Store value at array index, increment counter.
// Single-expression postfix form is required: it puts the rlwinm addr in r0
// and the addi next in r4 (dead param reg) exactly like retail; the
// two-statement form always emits the swapped colors (r0/r4).
void SpeedIdBuffer::push_back(const u32& value) {
    mItems[mCount++] = value;
}
u16 cf::CfObjectEne::get_u16_45C0(){return field_0x45c0;}

cf::CChain* cf::CBattleManager::getChain(){return &mChain;}
void SpeedSortBuffer::clear(){mCount = 0;}
UnkClass_805764CC* getGameMgr() { return getInstance(); }
reslist<cf::CfObject*>* getListB28() { return &getInstance()->field_0xB28; }
reslist<cf::CfObject*>* getReslistC08() { return &getInstance()->field_0xC08; }
reslist<cf::TboxInfo>* getReslistC48() { return &getInstance()->field_0xC48; }
reslist<cf::CfObject*>* prepareReslistC28() {
    UnkClass_805764CC* obj = getInstance();
    obj->rebuildReslistC28();
    return &obj->field_0xC28;
}

// us-800b76f0 - reslistFindObj
// Locate `obj` in the object list (walk via findListNode between two fresh
// iterators), then double-check it against two more iterator snapshots
// (followIterNext advances the found node) before extracting the matched
// entry. A valid entry is re-bound through a recursive call.
#pragma dont_inline on  // noinline-ok: retail calls reslist<CfObject*>::begin/end, std::find and the iterator members out of line here, emitted right after this caller (removing the pair changes code)
cf::CfObject* reslistFindObj(reslist<cf::CfObject*>* list, cf::CfObject* obj) {
    if (obj == 0) {
        return 0;
    }
    reslist<cf::CfObject*>::iterator it = std::find(list->begin(), list->end(), obj);
    cf::CfObject* next = 0;
    if (it != list->end() && ++it != list->end()) {
        next = *it;
    }
    if (next != 0 && next->testObj68bit6()) {
        return reslistFindObj(list, next);
    }
    return next;
}
#pragma dont_inline reset  // noinline-ok: closes the block above
reslist<cf::CfObject*>* prepareReslistArg(int id) {
    UnkClass_805764CC* obj = getInstance();
    obj->fillReslistC28(id);
    return &obj->field_0xC28;
}
u32 UnkClass_800B0AD8::getCount(){return unkB00;}
cf::CfObject** UnkClass_800B0AD8::getRingElem(u32 index){
    u32 start = unkAFC; u32 count = unkB04;
    cf::CfObject** base = unkAF8; return &base[(start + index) % count];
}

cf::TboxInfo* cf::CfObjectTbox::getTboxInfo(){return &mTbox;}

void cf::CfObject::maskField_6C(u32 mask, int enable){
    u32* field = &field_0x6C;
    if (enable) { *field |= mask; } else { *field &= ~mask; }
}
u16 getGlobalU16_3E42(){extern u16 gmGlobalFlag42; return gmGlobalFlag42;}
u16 getGlobalU16_3E44(){extern u16 gmGlobalFlag44; return gmGlobalFlag44;}

// us-800b7f9c - Count nodes
// Retail assigns head=r5/cur=r4. Winning shape: declare cur BEFORE head
// (uninitialized) so head's vreg is born after cur's, giving head the
// higher register r5 (retail lwz r5,4(r3); lwz r4,0(r5); cmpl r4,r5).
// from findObjB28ById/findObjB48ById; without this the -ipa pass folds them in.
cf::CfObject* nextReslistB28(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    cf::CfObject* next = reslistFindObj(&ctx->field_0xB28, obj);
    // Retail returns the next entry in r3 (kept from reslistFindObj).
    return next;
}

cf::CfObject* insertReslistB68(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    // Retail leaves the next entry in r3 (kept from reslistFindObj).
    return reslistFindObj(&ctx->field_0xB68, obj);
}

// extern "C"

cf::CfObject* nextReslistB48(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    cf::CfObject* next = reslistFindObj(&ctx->field_0xB48, obj);
    // Retail returns the next entry in r3 (kept from reslistFindObj).
    return next;
}

// extern "C": retail symbol is the unmangled name (see reloc fix in hexdiff).
cf::CfObject* nextReslistBE8(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    // Return whatever reslistFindObj left in r3 (retail has no explicit return
    // materialization -- keep the call result live as the function result).
    return reslistFindObj(&ctx->field_0xBE8, obj);
}

// us-800b8218 - Add CfObject to reslist at field_0xBC8
cf::CfObject* insertReslistBC8(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    return reslistFindObj(&ctx->field_0xBC8, obj);
}

// us-800b8250 - Add CfObject to reslist at field_0xBA8
cf::CfObject* insertReslistBA8(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    return reslistFindObj(&ctx->field_0xBA8, obj);
}

// us-800b8288 - Add CfObject to reslist at field_0xC08
cf::CfObject* insertReslistC08(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    return reslistFindObj(&ctx->field_0xC08, obj);
}
cf::CfObject* firstReslistBE8();
// us-800b82c0: while the effect system is up, every effect in the BE8 pool
// (only kind 0x20, cf::CfObjectEff, is filed there) drops its binding to the
// released resource (IResInfo passes the entry's +0x10 handle).
extern "C" void walkReslistBE8vt(void* bound) {
    if (cf::CfGameManager::getResetDataPtr() == 0) {
        return;
    }
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(firstReslistBE8());
    while (eff != 0) {
        eff->detachBoundO_(static_cast<u8*>(bound));
        eff = static_cast<cf::CfObjectEff*>(nextReslistBE8(eff));
    }
}
// us-800b91fc - unlinkFactoryById
void UnkClass_805764CC::unlinkFactoryById(cf::IFactoryEvent* event) {
    field_0xC80.remove(event);
}
// Function-local singleton: the guard/__register_global_object sequence is
// the compiler's static-local init, inlined into every direct user.
inline UnkClass_805764CC* UnkClass_805764CC::getInstance() {
    static UnkClass_805764CC instance;
    return &instance;
}
// us-800b10b4 - getInstance (singleton sinit: init once, then return &singleton)
// so the -ipa pass folds this body into prepareReslistC28/6CF8's spans.
UnkClass_805764CC* getInstance() {
    return UnkClass_805764CC::getInstance();
}
// us-800b2220 - clearAllReslists (list cleanup)

extern u32 sBecListNodeCount;
#pragma dont_inline on  // noinline-ok: retail calls the reslist<TboxInfo> iterator members (begin, operator*, operator++(int), end, operator!=) out of line here and emits them right after this caller
// us-800b2220: clear every event-mask bit, drain all reslists, reset HUD
// state, then walk the C48 reslist nulling each entry.
void UnkClass_805764CC::clearAllReslists() {
    // Retail builds 0xFDFF as lis 1 / subi 0x201: write it as the subtraction.
    walkReslistByMask(0x10000 - 0x201);
    walkReslistByMask(-1);
    clearReslistLinks(&field_0xC28);
    clearReslistLinks(&field_0xC08);
    clearReslistLinks(&field_0xBC8);
    clearReslistLinks(&field_0xBE8);
    clearReslistLinks(&field_0xB88);
    clearReslistLinks(&field_0xB68);
    clearReslistLinks(&field_0xB48);
    clearReslistLinks(&field_0xB28);
    clearReslistLinks(&field_0xBA8);
    clearReslistLinks(&mObjList);
    field_0x20.clearCounters();
    field_0xD0E = 0;
    field_0xD10 = 0;
    field_0xD04 = 0;
    sFieldResetFloat = 0.0f;
    sBecListNodeCount = 0;
    for (reslist<cf::TboxInfo>::iterator it = field_0xC48.begin(); it != field_0xC48.end(); it++) {
        (*it).field_00 = 0;
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block opened above clearAllReslists
// us-800b6fb8 - tickSpeedPass (guard-chain + event queue dispatch)
extern float sReslistGaugeA;
extern float sFactoryEventBaseReslistSize;
// Compiled without auto-inlining: retail emits the inline CChain::isBattleType
// out of line right after this caller (us-800b70c8).
#pragma dont_inline on  // noinline-ok: retail calls the inline CChain::isBattleType and the CfGameManager flag getters out of line here (removing the pair changes code)
void UnkClass_805764CC::tickSpeedPass(cf::CfObjectMove* arg) {
    if (arg == 0) return;
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    if (gflagHasMask(2) == 0) {
    reloadMatchingItems(&field_0xB48);
    }
    if (gmFieldCountdown > 0.0f) {
        float dt = CfT_PlayRateGet();
        gmFieldCountdown -= dt;
        float updated = gmFieldCountdown;
        if (updated < 0.0f) {
            gmFieldCountdown = 0.0f;
        }
    }
    int result = 0;
    cf::CBattleManager* battle;
    if (cf::CfGameManager::getE24Bit22() == 0 && (battle = cf::CBattleManager::getInstance()) != 0) {
        result = battle->getChain()->isBattleType();
    }
    if (result == 0) {
        SpeedSortBuffer buf;
        buf.clear();
        gatherSpeedEntries(arg, &field_0xB48,
                      &buf, sReslistGaugeA);
        gatherSpeedEntries(arg, &field_0xB68,
                      &buf, sFactoryEventBaseReslistSize);
        processSortedBuffer(&buf);
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above
// us-800b70fc - setTrackedTarget
void UnkClass_805764CC::setTrackedTarget(cf::CfObject* target, int flag, float value) {
    if (flag) {
        field_0xCF4 = target->get_u32_74();
        field_0xCF8 = value;
    } else {
        field_0xCF4 = 0;
        field_0xCF8 = 0.0f;
        applyProximitySpeed(0, &field_0xB48, flag, 0.0f);
        applyProximitySpeed(0, &field_0xB68, flag, 0.0f);
    }
    gflagSetOrClear(4, flag);
}
// us-800b79ac - findObjectById (singleton lookup + flag check)
cf::CfObject* findObjectById(int id) {
    UnkClass_805764CC* obj = getInstance();
    cf::CfObject* result = obj->findWorkById(id);
    bool valid = false;
    if (result != 0 && result->testObj68bit6() == 0) {
        valid = true;
    }
    return valid ? result : 0;
}
// us-800b923c - lookupWorkAtAddr
// Checks if an address is aligned and within a valid range [0x80000000, 0x93800000),
// then looks up the singleton and calls singleton.findWorkById(*(this+0x74)).
// Returns 1 if the check passes and findWorkById returns non-zero, else 0.
int lookupWorkAtAddr(cf::CfObject* obj) {
    // Retail computes the singleton address once here (dominating the checks)
    // and reuses it for the findWorkById call below.
    UnkClass_805764CC* inst = UnkClass_805764CC::getInstance();

    // Check alignment: low 2 bits must be 0, and address must be in [0x80000000, 0x93800000)
    u32 a = (u32)obj;
    if ((a & 3) != 0 || 0x80000000 > a || 0x93800000 <= a) {
        return 0;
    }

    u32 val = obj->field_0x74;
    return inst->findWorkById(val) != 0;
}
// us-800b92e8 - lookupCA0ById
// Singleton accessor, then CPartsChange_FindActorById(field_0xCA0, id);
// 0 when field_0xCA0 is NULL.

cf::CfPartyInfo* lookupCA0ById(u32 id) {
    cf::CfPartyInfo* result = NULL;

    cf::CPartsChangeMan* ca0 = UnkClass_805764CC::getInstance()->field_0xCA0;
    if (ca0 != NULL) {
        result = ca0->FindActorById(id);
    }

    return result;
}

// us-800b9380 - lookupCA0By45C0
// Same singleton pattern as lookupCA0ById, but reads a u16 from
// this->field_0x45C0 and passes it as the id to CPartsChange_FindActorById.
cf::CfPartyInfo* lookupCA0By45C0(cf::CfObjectEne* obj) {
    u16 id = obj->field_0x45c0;
    cf::CfPartyInfo* result = NULL;

    cf::CPartsChangeMan* ca0 = UnkClass_805764CC::getInstance()->field_0xCA0;
    if (ca0 != NULL) {
        result = ca0->FindActorById(id);
    }

    return result;
}

// us-800b9418 - lookupCA0BySelf
// Singleton accessor + field_0xCA0 lookup, then calls CPartsChange_FindActorByObj(field_0xCA0, this).
cf::CfObjectActor* lookupCA0BySelf(cf::CfObjectEne* obj) {
    cf::CfObjectActor* result = NULL;

    cf::CPartsChangeMan* ca0 = UnkClass_805764CC::getInstance()->field_0xCA0;
    if (ca0 != NULL) {
        result = ca0->FindActorByObj(obj);
    }

    return result;
}
// Target us-800b94b0 / us-800b9594: findObjB28ById / findObjB48ById
// Walk an object list (head via firstReslistB28/firstReslistB48, advance via
// nextReslistB28/nextReslistB48); when an entry's +0x8C id matches, resolve it
// through MapFx_ResolveOwner and return. Each step re-runs the inlined singleton
// init guard.
cf::CfObjectActor* findObjB28ById(s32 id) {
    if (id == 0) {
        return 0;
    }
    UnkClass_805764CC::getInstance();
    cf::CfObject* obj = firstReslistB28();
    while (obj != 0) {
        if (id == obj->unk8C_3) {
            return MapFx_ResolveOwner(obj);
        }
        UnkClass_805764CC::getInstance();
        obj = nextReslistB28(obj);
    }
    return 0;
}

cf::CfObjectActor* findObjB48ById(s32 id) {
    if (id == 0) {
        return 0;
    }
    UnkClass_805764CC::getInstance();
    cf::CfObject* obj = firstReslistB48();
    while (obj != 0) {
        // Operand order (id first) matches retail's cmpw r26, r0.
        if (id == obj->unk8C_3) {
            return MapFx_ResolveOwner(obj);
        }
        UnkClass_805764CC::getInstance();
        obj = nextReslistB48(obj);
    }
    return 0;
}
// us-800b9c18 - pass the singleton, self and arg to the pair helper.
void gmDispatchPair(cf::CfObjectMove* player, int flag) {
    UnkClass_805764CC* obj = getInstance();
    obj->tickObjectLists(player, flag);
}
// us-800ba0bc - mapKindToSpawn
// Reads the packed resource token at record+0x4, extracts its type field
// (bits 27..5) and translates it into a spawnMaskedObject spawn mask, then
// spawns into the manager singleton, forwarding the record as payload.
u32 getWordAt4(const CfSpawnRecord* record);
cf::CfObject* mapKindToSpawn(const CfSpawnRecord* record, cf::CfObjectImpl* impl) {
    u32 idx = CfRes_extractBits27_5(getWordAt4(record));
    u32 mask = 0;
    switch (idx) {
    case 2:  mask = 0x2; break;
    case 3:  mask = 0x8; break;
    case 4:  mask = 0x4; break;
    case 5:  mask = 0x80; break;
    case 12: mask = 0x100020; break;
    case 14: mask = 0x400020; break;
    case 15:
    case 16:
    case 17: mask = 0x800020; break;
    }
    return getInstance()->spawnMaskedObject(mask, record, impl);
}
// us-800ba178: build a scratch spawn record on the stack, seed it from
// the three arguments, then hand it to
// mapKindToSpawn.
cf::CfObject* spawnFromRecord(u32 resA, u32 resB, cf::CfObjectImpl* impl) {
    CfSpawnRecord rec;
    rec.clear();
    rec.setW04(resA);
    rec.setW00(resB);
    return mapKindToSpawn(&rec, impl);
}


// us-800b128c
// All members are constructed implicitly in declaration order; the zeroed
// words at 0xCA0-0xCAC precede the FixStr<64> at 0xCB0, so they are member
// initializers.
// Retail inlines nothing in this ctor or the dtor (even reslist's in-class
// ctor/dtor stay out of line, unlike every other TU), so both sit in a
// dont_inline block.
#pragma dont_inline on  // noinline-ok: retail ~UnkClass_805764CC/ctor call reslist ctor/dtor out of line (matches only under -inline off)
UnkClass_805764CC::UnkClass_805764CC()
    : field_0xCA0(0), mMapItemManager(nullptr), mValueItemManager(nullptr), field_0xCAC(0) {
    field_0xCFC = 0;
    field_0xD00 = 0;
    field_0xD04 = 0;
    field_0xD0E = 0;
    field_0xD10 = 0;
    extern u32 gEventSequenceFlags;
    zeroFirstWord(&gEventSequenceFlags);
}

// Target us-800b1780: ~UnkClass_805764CC()
// Members are destroyed implicitly in reverse declaration order (C80 .. B28,
// then the +0x20 ring), followed by the reslist<cf::CfObject*> base.
UnkClass_805764CC::~UnkClass_805764CC() {
}
#pragma dont_inline reset  // noinline-ok: closes the block above



// Entry swap through a float-view temp: the value word moves via lfs/stfs.
static inline void swapSortEntries(SortEntry* x, SortEntry* y) {
    SortEntryF tmp = *(SortEntryF*)x;
    *(SortEntryF*)x = *(SortEntryF*)y;
    *(SortEntryF*)y = tmp;
}

// us-800b6178 - selectSortEntries
// Selection sort over a [start,end) array of 8-byte SortEntry pairs using an
// indirect comparator; the best entry each pass is swapped into place.
void selectSortEntries(SortEntry* start, SortEntry* end, SortEntryCompare& compare) {
    if (start == end) {
        return;
    }
    SortEntry* last = end - 1;
    while (start != last) {
        // Inlined min_element: empty-range guard, then scan from start+1.
        SortEntry* it;
        SortEntry* best = start;
        if (start != end) {
            for (it = start + 1; it != end; it++) {
                if (compare(it, best) != 0) {
                    best = it;
                }
            }
        }
        if (best != start) {
            swapSortEntries(best, start);
        }
        start++;
    }
}

// us-800b7a1c - walkListByItemId
// Raises CfObjectPc::setupFrame on every listed player object whose data index
// matches itemId.
#pragma dont_inline on  // noinline-ok: retail calls reslist<CfObject*>::begin/end and the iterator operator++(int)/operator!= out of line here (removing the pair changes code)
void walkListByItemId(u32 itemId, u32 frame) {
    getGlobalU32_40F4();
    reslist<cf::CfObject*>* list = getListB28();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
        cf::CfObjectPc* pc = static_cast<cf::CfObjectPc*>(*it);
        if (itemId == pc->getDataIndex()) {
            pc->setupFrame(frame);
        }
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// us-800b7b34 - allocTboxEntry
// Allocates the first free pool slot of the TboxInfo reslist (link word == 0),
// copies the payload record in, then links the slot at the head of the list.
void allocTboxEntry(reslist<cf::TboxInfo>* list, cf::TboxInfo* src) {
    s32 index = 0;
    u32 off = 0;
    s32 count;
    _reslist_node<cf::TboxInfo>* sentinel = list->mStartNodePtr; // r9: loaded before the loop
    count = list->mCapacity;                 // r8: loaded once
    while (index < count) {
        // Empty slot claimed by this insert: its link word is still null.
        // Pool base re-read every iteration (retail reloads +0x2c in the loop).
        if (*(_reslist_node<cf::TboxInfo>**)((u8*)list->mList + off) == 0) {
            break;
        }
        off += 0x24;
        index++;
    }
    // Base is re-read after the search (retail reloads +0x2c a second time).
    _reslist_node<cf::TboxInfo>* slot = &list->mList[index];
    cf::TboxInfo* dst = &slot->mItem;
    if (dst != 0) {
        // reslist setItem wraps the payload copy in try/catch; under C++
        // exceptions the inlined guard makes MWCC emit the unwinder sp-save
        // (stw r1) inside the copy's scheduling window.
        try {
            dst->field_00 = src->field_00;
            dst->field_04.x = src->field_04.x;
            dst->field_04.y = src->field_04.y;
            dst->field_04.z = src->field_04.z;
            dst->field_10 = src->field_10;
            dst->field_14 = src->field_14;
            dst->field_18 = src->field_18;
            dst->field_1A = src->field_1A;
            dst->field_1B = src->field_1B;
        } catch (...) {
            throw;
        }
    }
    slot->mNext = sentinel;
    // Retail reloads sentinel->prev instead of CSE-ing it.
    slot->mPrev = sentinel->mPrev;
    sentinel->mPrev->mNext = slot;
    sentinel->mPrev = slot;
}


// us-800ba2a8 - call47A8flag1
// Distance test with the Y-mode flag set: forwards everything to
// checkAudibleDistance (the scale stays in f1, the GPR arguments rotate up by
// one to make room for the mode word).
u32 call47A8flag1(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit) {
    return checkAudibleDistance(1, scale, *posA, *posB, modeNear, modeScale, outDist, outHit);
}

// us-800ba2d8 - call47A8flag0
u32 call47A8flag0(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit) {
    return checkAudibleDistance(0, scale, *posA, *posB, modeNear, modeScale, outDist, outHit);
}


// us-800ba308 - unlinkNodesByKey: unlink (and free) every node holding key.
// Same walk as reslist::remove, but the out-of-line retail copy colours the
// head before the cursor, which the shared template (inlined by CView,
// CDeviceVI, CChainActorList and CPartsChange in that order) cannot.
void unlinkNodesByKey(reslist<cf::CfObject*>* list, cf::CfObject* const& key) {
    _reslist_node<cf::CfObject*>* head = list->mStartNodePtr;
    _reslist_node<cf::CfObject*>* next;
    _reslist_node<cf::CfObject*>* cur = head->mNext;
    while (cur != head) {
        next = cur->mNext;
        if (cur->mItem == key) {
            _reslist_node<cf::CfObject*>* prev = cur->mPrev;
            prev->mNext = next;
            next->mPrev = prev;
            list->freeNode(cur);
        }
        cur = next;
    }
}

// us-800ba35c - sinit_800B9A40
extern "C" void sinit_800B9A40() {
    extern float sFactoryEventReslistSize, sFactoryEventBaseReslistSize, sTboxReslistSize;
    extern float sReslistGaugeA, sReslistGaugeASq, sReslistGaugeB, sReslistGaugeBSq;
    extern u32 gEventSequenceFlags;
    sReslistGaugeA = sFactoryEventReslistSize;
    sReslistGaugeASq = sFactoryEventReslistSize * sFactoryEventReslistSize;
    sReslistGaugeB = sTboxReslistSize;
    sReslistGaugeBSq = sFactoryEventBaseReslistSize * sFactoryEventBaseReslistSize;
    gEventSequenceFlags = 0;
}

// us-800b35f4 - spawn record resource token (+0x4)
u32 getWordAt4(const CfSpawnRecord* record) {
    return record->w04;
}
// us-800b3aa0 - extract bit 7 of field at +0x64
// extern "C": retail exports the unmangled name.
u32 cf::CfObject::testObj64bit7() {
    return (unk64 >> 7) & 1;
}
// testObj64bit8: sibling predicate, bit 7 of field at +0x64.
// The asm-scaffold copy carried a stale 0x90 reset body; retail is this 3-op
// bit test (called out-of-line from fileObjIntoReslist / fileObjectIntoPools).
int cf::CfObject::testObj64bit8() {
    return (int)((unk64 >> 8) & 1);
}
// testObj64bit15: sibling predicate, bit 15 of field at +0x64 (retail leaf:
// lwz r0,0x64(r3); rlwinm r3,r0,17,31,31; blr; called out-of-line from
// fileObjIntoReslist). Definition was missing entirely (stale FULL_MATCH status).
int cf::CfObject::testObj64bit15() {
    return (int)((unk64 >> 15) & 1);
}
// us-800b4630 - return bit 31 of field at +0x64
u32 cf::CfObject::testObj64bit31() {
    return (unk64 >> 31) & 1;
}
// us-800b463c - return bit 27 of field at +0x6C
u32 cf::CfObject::testObj6Cbit27() {
    return ((field_0x6C >> 27) & 1);
}
// Target us-800b5320: evtTypeSlot7E
// Rejects null / non-enabled args, then checks whether the parent container's
// field_0x15F0 type id lies in {4,5,6,7,8}. Retail presets four flags to 1
// then clears them in a cascading chain (each stage only re-tests when the
// previous flag cleared).
s32 evtTypeSlot7E(cf::CfObjectMove* obj) {
    s32 result = 0;
    if (obj != 0) {
        if (obj->CfObjectMove_hasActorScale() != 0 && (obj->unk64 & 4) != 0) {
            // CfObjectMove is CfObjectActor's third base (+0x3E9C): the
            // downcast's null guard is the redundant check retail keeps.
            cf::CfObjectActor* container = static_cast<cf::CfObjectActor*>(obj);
            // Retail presets four flags to 1, clearing each in cascade.
            // Declaration order drives MWCC's coloring (free-list
            // order r0,r3,r4,...): isType4to8->r0, isType4to7->r3, isType4to6->r4, isType4or5->r5, value->r6.
            int isType4to8 = 1;
            int isType4to7 = 1;
            int isType4to6 = 1;
            int isType4or5 = 1;
            s32 value = container->unk15F0;
            if (value != 4 && value != 5) {
                isType4or5 = 0;
            }
            if (isType4or5 == 0 && value != 6) {
                isType4to6 = 0;
            }
            if (isType4to6 == 0 && value != 7) {
                isType4to7 = 0;
            }
            if (isType4to7 == 0 && value != 8) {
                isType4to8 = 0;
            }
            if (isType4to8 != 0) {
                result = 1;
            }
        }
    }
    return result;
}

// Target us-800b5484 - evtTypeSlot80
// Same gate chain as evtTypeSlot7E but dispatched from slot 0x80 (+0x200),
// wrapped by a global event-flag kill switch (retail rlwinm masks value bit
// 6) and a gflagGateMask8 fallback when the type cascade rejects.
// Codegen notes: this toolchain emits `& 0x40` as retail's exact rlwinm mask;
// splitting `accepted` into decl-then-assignment while `result` is initialized
// at its declaration reproduces retail's li r30/li r31 emission order.
s32 evtTypeSlot80(cf::CfObjectMove* obj, const ml::CVec3* pos, float range) {
    extern u32 gEventSequenceFlags;
    if (gEventSequenceFlags & 0x40) {
        return 0;
    }
    s32 accepted;
    s32 result = 0;
    accepted = 0;
    if (obj != 0) {
        if (obj->CfObjectMove_hasActorScale() != 0 && (obj->unk64 & 4) != 0) {
            // Same actor downcast as evtTypeSlot7E.
            cf::CfObjectActor* container = static_cast<cf::CfObjectActor*>(obj);
            // Cascade identical to evtTypeSlot7E (declaration order drives
            // MWCC coloring: isType4to8->r0, isType4to7->r3, isType4to6->r4, isType4or5->r5, value->r6).
            int isType4to8 = 1;
            int isType4to7 = 1;
            int isType4to6 = 1;
            int isType4or5 = 1;
            s32 value = container->unk15F0;
            if (value != 4 && value != 5) {
                isType4or5 = 0;
            }
            if (isType4or5 == 0 && value != 6) {
                isType4to6 = 0;
            }
            if (isType4to6 == 0 && value != 7) {
                isType4to7 = 0;
            }
            if (isType4to7 == 0 && value != 8) {
                isType4to8 = 0;
            }
            if (isType4to8 != 0) {
                accepted = 1;
            }
        }
    }
    if (accepted == 0 && gflagGateMask8() != 0) {
        result = 1;
    }
    return result;
}
// us-800b5868 - clear bit 0 and set bit 1 of the field at +0x6C
void cf::CfObject::setObj6Cbit1() {
    field_0x6C = (field_0x6C & ~1u) | 2u;
}
// us-800b588c - clear bit 1 and set bit 0 of the field at +0x6C
void cf::CfObject::setObj6Cbit0() {
    field_0x6C = (field_0x6C & ~2u) | 1u;
}
// us-800b58a0 - accessor returning field at +0x70
u32 cf::CfObject::getTarget70() {
    return mTarget70;
}
// us-800b6dd8 - return pointer field at +0x98
CScnItemModelNw4r* cf::CfObjectModel::getSubModel() {
    return mSubObj98;
}
// us-800b6dcc - return mask & field at +0x6C
u32 cf::CfObject::andObj6Cmask(u32 mask) {
    return mask & field_0x6C;
}
// us-800b3654 - poolInsertThunk
// Append obj to a CfObject* pool list.
#pragma dont_inline on  // noinline-ok: retail calls reslist<CfObject*>::push_back out of line here, emitted right after this caller
void poolInsertThunk(reslist<cf::CfObject*>* list, cf::CfObject* obj) {
    list->push_back(obj);
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// us-800b9bf4 - gmTeardown
// Wrapper: fetch the singleton and forward it to teardownGameMgr.
void gmTeardown() {
    getInstance()->teardownGameMgr();
}

// us-800b9cec - gmNotifyCA0
// Wrapper: fetch the singleton and forward (singleton, id) to notifyObjCA0.
void gmNotifyCA0(u32 id) {
    getInstance()->notifyObjCA0(id);
}

// us-800b9d20 - gmFileObject
// Wrapper: fetch the singleton and forward (singleton, obj) to removeManagedObject.
void gmFileObject(cf::CfObject* obj) {
    getInstance()->removeManagedObject(obj);
}


// us-800b7978 - gmInsertObject
// Wrapper: fetch the singleton and insert obj into it via reslistFindObj.
cf::CfObject* gmInsertObject(cf::CfObject* obj) {
    return reslistFindObj(&getInstance()->mObjList, obj);
}

// ---------------------------------------------------------------------------
// us-800b18c0 / us-800b25a8 / us-800b77e0 / us-800b1c48 / us-800b9e98

void CPartsChange_SetLoadFlag(int arg);

// us-800b25a8 - syncPlayerSubMgr
// Per-frame state driver: on a resource-reload flag, kick the reload helpers
// and clear the event word. Otherwise require game manager + player to report
// ready; bail out early on the scene-blockers, otherwise tear down and rebuild
// the optional sub-objects (with the E24-bit18 shortcut restarting the reload).
void UnkClass_805764CC::syncPlayerSubMgr() {
    cf::CfObjectMap* mgrObj = cf::CfGameManager::getGameSubManager();
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (CfRes_checkFlags_2000400()) {
        CPartsChange_SetLoadFlag(1);
        cf::CfGameManager::disableGameFlag(0x80000000);
        field_0xD0E = 0;
        return;
    }
    if (mgrObj == 0 || player == 0 || !mgrObj->CfObject_isMoveActiveNow() || !player->CfObject_isMoveActiveNow()) {
        field_0xD0E = 0;
        return;
    }
    // Retail calls this import without materializing r3 (leftover from the
    // preceding virtual call).
    if (cf::CfGameManager::isSceneLoading() != 0) {
        return;
    }
    if (testResInfoFlag(0x04000000)) {
        return;
    }
    notifyObjCFC5b4();
    if (cf::CfGameManager::getE24Bit18()) {
        CPartsChange_SetLoadFlag(1);
        cf::CfGameManager::disableGameFlag(0x80000000);
        field_0xD0E = 0;
        return;
    }
    releasePadObjects();
    notifyObjCAC();
    if (gflagHasMask(2) == 0) {
        setCA0ScaleFloat();
    }
}


// us-800b77e0 - findWorkById
// Binary search over the sorted ring buffer at singleton+0x20 by the key
// returned from get_u32_74__17UnkClass_805764CCFv; boundary elements are checked before the
// (unsigned) range rejection, then the classic lo/hi bisection runs.
cf::CfObject* UnkClass_805764CC::findWorkById(int id) {
    if (id == 0) {
        return 0;
    }
    UnkClass_805764CC* inst = ::getInstance();
    UnkClass_800B0AD8* ctx = &inst->field_0x20;
    int lo = 0;
    unsigned long count = ctx->getCount();
    ctx->workBufSize();
    if (count == 0) {
        return 0;
    }
    cf::CfObject* entry = *ctx->getRingElem(0);
    if (entry->get_u32_74() == (u32)id) {
        return entry;
    }
    if ((u32)id < entry->get_u32_74()) {
        return 0;
    }
    entry = *ctx->getRingElem((int)count - 1);
    if (entry->get_u32_74() == (u32)id) {
        return entry;
    }
    if ((u32)id > entry->get_u32_74()) {
        return 0;
    }
    int hi = (int)count;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        entry = *ctx->getRingElem(mid);
        int delta = (int)((u32)id - entry->get_u32_74());
        if (delta == 0) {
            return entry;
        }
        if (delta < 0) {
            hi = mid - 1;
        }
        // Retail re-tests the same delta with a >= guard (blt-skip form).
        if (delta >= 0) {
            lo = mid + 1;
        }
    }
    return 0;
}


// Imports for spawnVoiceActor (voice/actor spawn path).

// us-800b9fe0 - store the box tag at +0x734

// us-800b9ffc - store the row id (low 16 bits) at +0x738


// us-800b9e98 - spawnVoiceActor
// Spawn a voice/actor object: resolve two resources keyed by the tag, build a
// scratch record via the CfGameManager setters, create the object through
// spawnMaskedObject (mask 0x100), populate its fields, heap-construct a 0x7c-byte
// child and hand it to the owner's vtable slot 0x1C.
#pragma dont_inline on  // noinline-ok: retail calls the inline CfObjectTbox setters and the CfObjectImplTbox ctor out of line here and emits them right after this caller
cf::CfObjectTbox* spawnVoiceActor(u32 tag, u32 row, const ml::CVec3* pos, float angle) {
    u32 resA = CfRes_packFourFields(6, 0x53, 0, tag);
    u32 resB = CfRes_packFourFields(0xa, 0x53, 0, tag);
    CfSpawnRecord rec;
    rec.clear();
    rec.setW04(resA);
    rec.setW00(resB);
    UnkClass_805764CC* inst = getInstance();
    cf::CfObjectTbox* obj = static_cast<cf::CfObjectTbox*>(inst->spawnMaskedObject(0x100, &rec, 0));
    if (obj != 0) {
        obj->setTboxTag(tag);
        // Results land in saved regs unmasked; the (u16) zero-extension is
        // deferred to the 96CC argument setup like retail.
        u16 w, v;
        w = getGlobalU16_3E44();
        v = getGlobalU16_3E42();
        obj->set_u8_73A(v, w);
        obj->setTboxId(obj->get_u32_74());
        obj->setTboxRow(row);
        obj->setTboxPos(pos);
        obj->set_float_730(angle);
        obj->CfObject_setImpl(new (CfRes_getHeapHandle()) cf::CfObjectImplTbox);
    }
    return obj;
}
#pragma dont_inline reset  // noinline-ok: closes the block above
// us-800b7c40 - removeTboxById
// Iterate the TboxInfo reslist at singleton->field_0xC48; for each node whose
// data's first word equals obj->get_u32_74(), erase that node and return.
#pragma dont_inline on  // noinline-ok: retail calls the reslist<TboxInfo> iterator members and erase out of line here
void removeTboxById(cf::CfObject* obj) {
    if (obj == 0) {
        return;
    }
    UnkClass_805764CC* singleton = getInstance();
    for (reslist<cf::TboxInfo>::iterator it = singleton->field_0xC48.begin(); it != singleton->field_0xC48.end();) {
        if ((*it).field_00 == obj->get_u32_74()) {
            singleton->field_0xC48.erase(it);
            return;
        } else {
            it++;
        }
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above
// us-800b8334 - triggerObjsByType
// Walks the two object lists (getReslistB48 then getReslistB68); every object
// whose type id equals arg gets CfObjectMove::relaySubB0Slot28.
#pragma dont_inline on  // noinline-ok: retail calls reslist<CfObject*>::begin/end and the iterator members out of line here (removing the pair changes code)
void triggerObjsByType(s32 arg) {
    if (arg < 0) {
        return;
    }
    for (s32 i = 0; i < 2; i++) {
        reslist<cf::CfObject*>* list = i != 0 ? getReslistB68() : getReslistB48();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
            cf::CfObjectMove* object = static_cast<cf::CfObjectMove*>(*it);
            if (arg == CfObjectMove_getSubB0FieldC(object)) {
                object->relaySubB0Slot28();
            }
        }
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above
// Empty manager hooks; retail callers pass the singleton (bl getInstance first).
void UnkClass_805764CC::factoryEventNopA() {}
void UnkClass_805764CC::factoryEventNopB() {}
// Target us-800b9120: registerFactoryEvent(self, event)
// Ensure the reslist pool @ field_0xC80 is set up, then look for an existing
// node whose data pointer equals `event`; if none, claim the first empty
// pool slot (entry[0]==0) and insert a new node holding `event` before the
// sentinel (head).
void UnkClass_805764CC::registerFactoryEvent(cf::IFactoryEvent* event) {
    if (event == 0) {
        return;
    }
    ensureFactoryPool();
    for (reslist<cf::IFactoryEvent*>::iterator it = field_0xC80.begin(); it != field_0xC80.end(); ++it) {
        if (*it == event) {
            return; // already registered
        }
    }
    field_0xC80.push_back(event);
}
// us-800b9d54 - gmWalkByMask
// Fetch the singleton and forward (singleton, arg) to walkReslistByMask.
void gmWalkByMask(u32 mask) {
    getInstance()->walkReslistByMask(mask);
}
// us-800b9d88 - gmWalkByType
// Fetch the singleton and forward (singleton, arg) to walkReslistByType.
void gmWalkByType(u32 type) {
    getInstance()->walkReslistByType(type);
}
// us-800b9dbc - gmWalkByName
// Fetch the singleton and forward (singleton, name) to walkReslistByName.
void gmWalkByName(const char* name) {
    getInstance()->walkReslistByName(name);
}
// us-800b9e64 - gmSpawnMask8000
// Fetch the singleton and forward (singleton, 0x8000, 0, 0) to spawnMaskedObject.
cf::CfObject* gmSpawnMask8000() {
    return getInstance()->spawnMaskedObject(0x8000, 0, 0);
}
// us-800b9ff4 - setter storing val at +0x720


// us-800b4a1c - fileObjIntoReslist
// Route an object into the reslist matching its type: the first predicate
// that fires selects the destination list.
void UnkClass_805764CC::fileObjIntoReslist(cf::CfObject* obj) {
    if (obj == 0) {
        return;
    }
    if (obj->getBit1_64()) {
        unlinkMatchingNode(&field_0xB28, obj);
    } else if (obj->testObj64bit8()) {
        unlinkMatchingNode(&field_0xC08, obj);
    } else if (obj->getBit2_64()) {
        unlinkMatchingNode(&field_0xB48, obj);
    } else if (obj->testFlag64b3()) {
        unlinkMatchingNode(&field_0xB68, obj);
    } else if (obj->testObj64bit7()) {
        unlinkMatchingNode(&field_0xB88, obj);
    } else if (obj->testObj64bit5() || obj->testObj64bit6()) {
        unlinkMatchingNode(&field_0xBE8, obj);
    } else if (obj->testObj64bit15() || obj->testObj64bit14()) {
        unlinkMatchingNode(&field_0xBC8, obj);
    } else if (obj->testObj64bit9()) {
        unlinkMatchingNode(&field_0xBA8, obj);
    }
}

// us-800b6008 - insertSortTriple
// Three-entry insertion step of a sort: order (a,b,c) according to the
// indirect comparator. Both probe results are taken up front; when exactly
// one reports equality the entries are rotated via compare(b,a).
// Swaps go member-wise with a struct-copy temp: MWCC holds the temp's words
// in GPRs and round-trips the value word through the temp's home slot.
// Interleaved member-wise swap, written out at each site: views pin
// retail's save/overwrite interleave; the temp's value word rides a GPR until
// the final float store round-trips it through the temp's home slot.
void insertSortTriple(SortEntry* a, SortEntry* b, SortEntry* c, SortEntryCompare& compare) {
    bool ca = compare(c, a) == 0;
    bool bc = compare(b, c) == 0;
    if (ca && bc) {
        return;
    }
    if (!ca && !bc) {
        swapSortEntries(a, b);
        return;
    }
    if (compare(b, a) != 0) {
        swapSortEntries(a, b);
    }
    if (ca) {
        swapSortEntries(b, c);
    } else {
        swapSortEntries(a, c);
    }
}

// us-800b8cc8 - refreshPartyStatus
// Per-party-member status refresh: for each occupied slot with a valid id,
// copy the source word into the status controller and either reset it (when
// the progress value reached the threshold or the lookup failed) or fire the
// trigger sub-object; finally mark the controller reloaded.
// extern "C": retail exports this helper under the unmangled name.
void refreshPartyStatus() {
    if (cf::CfGameManager::isSceneLoading() != 0 || cf::CfGameManager::isTimerActive() != 0) {
        return;
    }
    cf::CtrlObjectParamPartyIds* ids = &CtrlObjectParam_GetSlotTableBase()->ids;
    float threshold = 0.0f;
    for (int i = 0; i < 6; i++) {
        s32 slotVal = ids->arr2[i];
        if (0 >= slotVal) continue;
        if (13 < slotVal) continue;
        cf::CtrlObjectParamEntry* chr = CtrlObjectParam_GetCharEntry((u16)slotVal);
        u32 src = *chr->mParam.cf::CActorState::unk4->getStateData();
        if (testActorStatus(&chr->mParam, &src, 0x1c) != 0 || chr->mParam.CActorParam_getHp() <= threshold) {
            chr->mParam.CActorParam_resetActorState(1);
            chr->mParam.CActorParam_setupActorState();
            chr->mParam.CActorParam_refreshBattleStatus();
        } else if (chr->mParam.CBattleState_isStatusActive(0x35) == 0) {
            chr->mParam.CBattleState_setBattleParam(0x35);
        }
        chr->mParam.CActorParam_updateTick(1, CfRes_getScene()->getFrameDelta());
    }
}

// us-800b2980 - spawnMaskedObject
// Object spawner: switch on the low half of the spawn mask, allocate and
// construct the matching object type out of the payload record, run the
// npc/pc resource-slot lookup, then register the object with the manager
// (flags at +0x64/+0x70/+0x74, fileObjectIntoPools filing, slot 0x58 init hook)
// and notify every queued factory event (field_0xC80 list, slot 3).



// Npc/pc deep fields filled after construction.

// Eff (kind 0x20) uses cf::CfObjectEff's real name/id fields.


// ObjectModel (kind 0x200): CfObjectMap's real embedded fields.




// Npc/pc common field-setup: seven payload setters through CfObject slot
// 0x144 (+ optional eighth when h1E is set), then the manager counter
// snapshot and the deep halfword row.
#define B20B4_SET_FIELDS(obj) \
    (obj)->CfObject_setAnimSlotEntry(0, w00); \
    (obj)->CfObject_setAnimSlotEntry(1, w04); \
    (obj)->CfObject_setAnimSlotEntry(2, payload->w08); \
    (obj)->CfObject_setAnimSlotEntry(4, payload->w0C); \
    (obj)->CfObject_setAnimSlotEntry(3, payload->w10); \
    (obj)->CfObject_setAnimSlotEntry(5, payload->w14); \
    (obj)->CfObject_setAnimSlotEntry(6, payload->w18); \
    if (payload->h1E != 0) { \
        (obj)->CfObject_setAnimSlotEntry(7, payload->w18); \
    }

// Manager counter bump: increments D08 with a wrap guard keeping it non-zero.
#define B20B4_BUMP(field74) \
    do { \
        field74 = field_0xD08; \
        u32 c = field_0xD08 + 1; \
        if ((c & 0x7fffffff) == 0) { \
            if (c == 0) { \
                c = 1; \
            } \
        } \
        field_0xD08 = c; \
    } while (0)

cf::CfObject* UnkClass_805764CC::spawnMaskedObject(u32 mask,
                    const CfSpawnRecord* payload, cf::CfObjectImpl* impl) {
    cf::CfObject* obj = 0;
    ResInfoTable* res = CfRes_getInstanceField();
    u32 w00 = 0;
    u32 w04 = 0;
    if (payload != 0) {
        w00 = payload->w00;
        w04 = payload->w04;
    }

    switch ((u16)mask) {
    case 0x200: {
        // ObjectModel: flat ctor then a hand-inlined finisher over the block.
        cf::CfObjectMap* map = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectMap();
        obj = map;
        if (obj == 0) {
            break;
        }
        {
            map->mTarget70 = w04;
            B20B4_BUMP(map->field_0x74);
        }
        break;
    }
    case 0x02: {
        // Npc/Pc pair: h24 selects compact npc vs big pc container.
        cf::CfObjectMove* move;
        if (res == 0) {
            break;
        }
        if (payload->h24 != 0) {
            obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectNpc(1);
        } else {
            obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectPc();
        }
        if (obj == 0) {
            break;
        }
        {
            // Slot family from payload bits 5..11 drives the scenario-gated
            // skip or the resource-slot allocation.
            s32 sel = (s32)((w04 >> 5) & 0x7f);
            s32 slot = -1;
            int ok = 1;
            if (sel == 3) {
                if (cf::CfGameManager::getQueuedFileEventCount() >= 0x2a) {
                    ok = 0;
                }
            } else if (sel == 8) {
                if (cf::CfGameManager::getQueuedFileEventCount() < 0x2a) {
                    ok = 0;
                }
            } else {
                slot = CfRes_acquireSlot(sel, 1, 0);
                if (slot < 0) {
                    cfResNopValueSink(0);
                }
            }

            s32 resId = -1;
            s32 handle = -1;
            u32 first = 0;
            if (res != 0 && slot >= 0 && payload->h24 == 0) {
                first = CfRes_hasTblHandle(w00);
                handle = CfRes_registerTblHandle(w00);
                if (handle >= 0) {
                    resId = CfRes_getInstanceField()->hashIndex11(slot);
                }
                if (handle < 0) {
                    slot = -1;
                }
            }

            if (slot < 0 && ok != 0) {
                // No slot available and the scenario gate says fail:
                // tear the fresh object down and return nothing.
                delete obj;
                return 0;
            }
            static_cast<cf::CfObjectMove*>(obj)->setSubB0FieldC((u16)resId);
            static_cast<cf::CfObjectMove*>(obj)->setSubB0FieldA((s16)slot);
            static_cast<cf::CfObjectMove*>(obj)->setSubB0FieldE((s16)handle);
            B20B4_SET_FIELDS(obj)
            {
                // Deep fields: counter snapshot then the halfword row.
                move = static_cast<cf::CfObjectMove*>(obj);
                move->field_0x74 = field_0xD08;
                move->field_70C[0] = payload->h1C;
                move->field_70C[1] = payload->h1E;
                move->field_710[0] = payload->h20;
                move->field_710[1] = payload->h22;
            }
            if (slot >= 0 && handle >= 0) {
                // Claim the slot: stamp our handle into this entry set,
                // then clear earlier duplicates when it was free.
                ResInfoEntry* e1 = CfRes_getArrayElem12Idx(slot);
                ResInfoEntry* e2 = CfRes_getArrayElem19Idx(slot);
                ResInfoEntry* e3 = CfRes_getArrayElem20Idx(slot);
                ResInfoEntry* e4 = CfRes_getArrayElem21Idx(slot);
                ResInfoEntry* e5 = CfRes_getArrayElem22Idx(slot);
                e1->field_0x34 = (s16)handle;
                e2->field_0x34 = (s16)handle;
                e3->field_0x34 = (s16)handle;
                e4->field_0x34 = (s16)handle;
                e5->field_0x34 = (s16)handle;
                mask = 2;
                if (first == 0) {
                    CfRes_releaseCachedBase(e5, true);
                    // resId doubles as the shared zero constant here.
                    resId = 0;
                    e1->field_0x04 = resId;
                    e2->field_0x04 = resId;
                    e3->field_0x04 = resId;
                    e5->field_0x04 = resId;
                    e4->field_0x04 = resId;
                    // Clear stale duplicates across the lower slots.
                    for (first = 0; first != (u32)slot && first < 7; first++) {
                        ResInfoEntry* entry12 = CfRes_getArrayElem12Idx((s32)first);
                        if (entry12->field_0x34 != (s16)handle) {
                            break;
                        }
                        ResInfoEntry* entry19 = CfRes_getArrayElem19Idx((s32)first);
                        ResInfoEntry* entry20 = CfRes_getArrayElem20Idx((s32)first);
                        ResInfoEntry* entry21 = CfRes_getArrayElem21Idx((s32)first);
                        ResInfoEntry* entry22 = CfRes_getArrayElem22Idx((s32)first);
                        CfRes_releaseCachedBase(entry22, true);
                        entry12->field_0x04 = resId;
                        entry19->field_0x04 = resId;
                        entry20->field_0x04 = resId;
                        entry21->field_0x04 = resId;
                        entry22->field_0x04 = resId;
                        entry12->field_0x34 = 0;
                        entry19->field_0x34 = 0;
                        entry20->field_0x34 = 0;
                        entry21->field_0x34 = 0;
                        entry22->field_0x34 = 0;
                    }
                }
            } else {
                mask = 0x80000008;
            }
            B20B4_BUMP(move->field_0x74);
        }
        break;
    }
    case 0x04:
    case 0x05:
    case 0x08: {
        // Enemy / generic npc spawns (kind 4 uses the big enemy container).
        if (res == 0) {
            break;
        }
        if ((u16)mask == 0x04) {
            obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectEne();
        } else {
            obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectNpc(0);
        }
        if (obj == 0) {
            break;
        }
        static_cast<cf::CfObjectMove*>(obj)->setSubB0FieldC(0);
        static_cast<cf::CfObjectMove*>(obj)->setSubB0FieldA(-1);
        obj->CfObject_setAnimSlotEntry(0, w00);
        obj->CfObject_setAnimSlotEntry(1, w04);
        B20B4_BUMP(obj->field_0x74);
        break;
    }
    case 0x80: {
        if (res == 0) {
            break;
        }
        cf::CfObjectObj* objObj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectObj();
        obj = objObj;
        if (obj == 0) {
            break;
        }
        objObj->setup(w04, w00);
        B20B4_BUMP(obj->field_0x74);
        break;
    }
    case 0x100: {
        if (res == 0) {
            break;
        }
        cf::CfObjectTbox* tbox = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectTbox();
        obj = tbox;
        if (obj == 0) {
            break;
        }
        tbox->setup(w04, w00);
        B20B4_BUMP(obj->field_0x74);
        break;
    }
    case 0x20: {
        // Effect object: only spawned while the BE8 pool has spare capacity.
        if (res == 0) {
            break;
        }
        {
            if (field_0xBE8.size() < field_0xBE8.capacity()) {
                obj = new ((unsigned long)CfRes_getAllocHandle()) cf::CfObjectEff();
            }
        }
        if (obj == 0) {
            break;
        }
        {
            const char* name = "";
            cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(obj);
            eff->mObjectNameLen = (u32)strlen(name);
            strcpy(eff->mObjectName, name);
            eff->unk8C_3 = (u16)(w00 & 0x3ff);
            eff->mTarget70 = w04;
            B20B4_BUMP(eff->field_0x74);
        }
        break;
    }
    case 0x18000: {
        if (res == 0) {
            break;
        }
        cf::CfObjectColl* coll = new (CfRes_getAllocHandle()) cf::CfObjectColl();
        obj = coll;
        if (coll == 0) {
            break;
        }
        B20B4_BUMP(coll->field_0x74);
        coll->setPointEnabled(1);
        break;
    }
    case 0x4000: {
        if (res == 0) {
            break;
        }
        cf::CfObjectPoint* point = new (CfRes_getAllocHandle()) cf::CfObjectPoint();
        obj = point;
        if (point == 0) {
            break;
        }
        B20B4_BUMP(point->field_0x74);
        point->setPointEnabled(1);
        break;
    }
    default:
        break;
    }

    // Tail: optional flag bit from the global gate, registration, init hook,
    // then notify every queued factory event.
    if ((gmGameFlags & 0x40000) != 0) {
        mask |= 0x10000;
    }
    if (obj == 0) {
        return 0;
    }
    {
        obj->unk64 = mask;
        fileObjectIntoPools(obj);
        obj->mTarget70 = w04;
        obj->CfObject_initialize(impl);

        for (reslist<cf::IFactoryEvent*>::iterator it = field_0xC80.begin();
             it != field_0xC80.end(); ++it) {
            (*it)->FactoryEvent1(obj);
        }
    }
    return obj;
}

// us-800b50a4 - checkAudibleDistance
// Distance/audibility test between two positions: copies posB, subtracts
// posA, computes the horizontal (x/z) magnitude (with a degenerate-magnitude
// warning and FrSqrt), applies the tuned scale factors, early-outs on the
// absolute Y delta against the tuned limit, feeds y-shifted endpoints to the
// listener callback (its hit id switches the limit factor), then reports
// whether *outDist is under the scaled limit.
u32 checkAudibleDistance(int modeY, float scale, const nw4r::math::VEC3* posA,
                             const nw4r::math::VEC3* posB, int modeNear, int modeScale,
                             float* outDist, u8* outHit) {
    // Struct copy of *posB; component subtracts.
    // NOTE: retail emits paired-single ops here (psq_l/ps_sub/ps_add). Scalar
    // source does not trigger MWCC's PS vectorizer, and inline ASM kernels
    // (CfCam_ps.inl style) regress overall scheduling because MWCC allocates
    // the kernel temps into callee-saved FPRs. Open item for next pass.
    nw4r::math::VEC3 delta = *posB;
    delta -= *posA;
    if (modeScale != 0) {
        scale *= 3.0f;
    }
    // Horizontal magnitude only (x/z); warns on a negative square sum.
    float distSq = delta.x * delta.x + delta.z * delta.z;
    float dist;
    dist = nw4r::math::FSqrt(distSq);
    *outDist = dist;
    float absY = (float)__fabs((double)delta.y);
    float yLimit = sReslistGaugeB;
    if (modeY != 0) {
        yLimit *= 0.75f;
    }
    if (*outDist >= scale || absY >= yLimit) {
        return 0;
    }
    // Feed the y-shifted endpoints (+0,+1,+0) to the listener; its hit id is
    // both stored out and switches the limit factor below.
    u32 hit = 0;
    if (gmScene->unkB4 != 0) {
        nw4r::math::VEC3 offA(0.0f, 1.0f, 0.0f);
        nw4r::math::VEC3 offB(0.0f, 1.0f, 0.0f);
        nw4r::math::VEC3 endA;
        nw4r::math::VEC3 endB;
        endA = *posA + offA;
        endB = *posB + offB;
        int mode = 2;
        if (modeNear != 0) {
            mode = 1;
        }
        // The VEC3 sums go straight to the culler's CVec3 references (same layout).
        hit = gmScene->unkB4->isRayOccluded(reinterpret_cast<const ml::CVec3&>(endA),
                                            reinterpret_cast<const ml::CVec3&>(endB), mode);
        if (outHit != 0) {
            *outHit = (u8)hit;
        }
    }
    float lim = modeNear != 0 ? 0.5f : 0.4f;
    return *outDist < scale * (hit != 0 ? lim : 1.0f);
}


// us-800b6290 - gatherSpeedEntries
// Speed-of-play scaling pass: computes a per-frame speed multiplier from a
// stack of global mode flags (testResInfoFlag masks 0x10/0x20/0x40, resource
// flags, battle state), maintains the D04/D10 ramp counters, then walks the
// CfGameManager object iterator and applies the multiplier to each eligible
// entry (fade setters / BC3B0 boosts / event emission via emitSpeedEvent).
//
// Two retail callees are prototyped with fewer parameters than this call
// site passes (the extra argument registers are ignored by their bodies);
// route those sites through explicitly-typed function pointers so the
// second argument is emitted.
#pragma dont_inline on  // noinline-ok: retail calls the inline CfObject flag helpers (setObj6Cbit0/1, getBit2_64, testObj68mask, testObj6Cmask) and the CVec3 ctor out of line here (removing the pair changes code)
void UnkClass_805764CC::gatherSpeedEntries(cf::CfObjectMove* anchor, reslist<cf::CfObject*>* list,
                   SpeedSortBuffer* listSrc, float speed) {
    if (list->empty()) {
        return;
    }

    ml::CVec3 base30;               // sp+0x30 anchor position
    noopAnimVec3(&base30);
    if (anchor != 0) {
        copyVec3Words(&base30, anchor->CfObject_getPosVector());
    }

    float baseSpeed = speed + sTboxBaseReslistSize;   // scaled base speed
    float speedMul = baseSpeed;                        // current multiplier
    cf::CfGameManager::isTimerActive();

    s32 gFlag20 = gflagHasMask(0x20);
    int camFlag200 = (cf::CfGameManager::isGlobalCamFlagSet(0x200) != 0);
    int resFlag10 = (testResInfoFlag(0x10) != 0);
    int resFlag40 = (testResInfoFlag(0x40) != 0);
    u32 camBit15 = 0;
    if (getUnk80664658() != 0) {
        camBit15 = getUnk80664658()->testFlag15();
    }
    int scaleBase = scaleAboveZero();
    int resFlag20 = (testResInfoFlag(0x20) != 0);
    int resE24 = cf::CfGameManager::getE24Bit22();

    // Ramp counter: counts up while the speed-up gates hold, then drains
    // driving the reslist speed side effects.
    if ((resFlag10 != 0 && resFlag40 == 0) || resFlag20 != 0) {
        u32 d04 = field_0xD04 + 1;
        field_0xD04 = d04;
        if ((s32)d04 > 4 && field_0xD10 == 0) {
            field_0xD10 = 0xa;
        }
    } else {
        field_0xD04 = 0;
    }
    if (field_0xD10 > 0) {
        field_0xD10--;
        if (KyoshinHeap_GetMaxSize38() >= 0x5e8000u) {
            field_0xD10 = 0;
        } else if (field_0xD10 >= 8) {
            bool sub = false;
            if (cf::CfGameManager::getE24Bit22() != 0 && testResInfoFlag(0x30) != 0) {
                sub = true;
            }
            CfRes_callFunc_68110(sub);
        } else {
            CfRes_callFunc_68078();
        }
    }

    // Multiplier selection ladder.
    if (resFlag10 != 0 && resFlag40 != 0) {
        speedMul = 10.0f;
    } else if (scaleBase != 0) {
        speedMul = 30.0f;
    } else if (camBit15 != 0) {
        speedMul = baseSpeed * 0.5f;
    } else if (resFlag10 != 0) {
        speedMul = baseSpeed * 0.5f;
    } else if (resFlag20 != 0 && resFlag40 != 0) {
        speedMul = 30.0f;
    } else if (resFlag20 != 0) {
        speedMul = baseSpeed * 0.5f;
    }

    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObject* cfObj = *it;
        cf::CfObjectModel* obj = static_cast<cf::CfObjectModel*>(cfObj);
        it++;
        if (cfObj->testObj68bit6() == 0) {
            float range = speedMul;
            float rateDist = speedMul;
            int boosted = 0, bit8Flag = 0, bit2Flag = 0, atMaxLevel = 0;

            if (cfObj->testFlag64b3() != 0) {
                if (obj->CfObject_getProgressHigh() == 0.0f) {
                    atMaxLevel = 1;
                }
            }
            if (cfObj->getBit2_64() != 0) {
                // Name-probe on the owning enemy (CfObjectMove base at +0x3e9c);
                // bits 4/3/1 of the result select the per-object branches.
                u8 b18 = (u8)static_cast<cf::CfObjectEne*>(cfObj)->getEneBdatColumn("ene_type");
                if (resFlag10 == 0) {
                    rateDist = range;
                    if ((b18 & 0x10) != 0) {
                        rateDist = speedMul * 3.0f;
                        boosted = 1;
                        range = rateDist;
                    }
                }
                if ((b18 & 0x08) != 0) {
                    bit8Flag = 1;
                }
                if ((b18 & 0x02) != 0) {
                    bit2Flag = 1;
                }
            }
            if (cfObj->testObj68mask(8) != 0 || cfObj->testObj64bit16() != 0) {
                cfObj->setObj6Cbit0();
                goto next;
            }
            if (camFlag200 != 0) {
                if (cfObj->andObj6Cmask(2) != 0) {
                    goto next;
                }
                cfObj->setObj6Cbit1();
                goto next;
            }
            if (anchor == 0) {
                goto next;
            }
            int sel = (bit8Flag != 0 || bit2Flag != 0) ? 1 : 0;
            float pickedSpeed = (bit8Flag != 0 || bit2Flag != 0) ? baseSpeed : speedMul;
            s32 df = cfObj->getBit2_64();
            float tmp20 = 0;               // sp+0x20 out-param of checkAudibleDistance
            s32 audible = checkAudibleDistance(0, pickedSpeed, base30, *obj->CfObject_getPosVector(),
                                               df, boosted, &tmp20, 0);
            if (bit8Flag != 0) {                audible = 1;
            } else if (bit2Flag != 0) {
                ml::CVec3* pos2 = obj->CfObject_getPosVector();
                volatile float t14 = base30.y - pos2->y;   // sp+0x14
                (void)t14;
                if (cfCam_absFloat((const f32*)&t14) < sReslistGaugeB) {
                    audible = 1;
                }
            }
            if (atMaxLevel != 0) {
                audible = 0;
            }
            if (audible != 0) {
                goto big15;
            }
            // r15==0 path: controller-view status walk.
            if (cfObj->testFlags(0x800)) {
                goto ctrl_tail;
            }
            if (cfObj->getBit2_64() == 0 || audible != 0) {
                goto ctrl_tail;
            }
            {
                // The enemy owning this CfObjectMove base (+0x3e9c).
                cf::CfObjectEne* ctrl = static_cast<cf::CfObjectEne*>(cfObj);
                int slotBusy = 0;
                if (ctrl->CActorParam_isBattleLocked() != 0 ||
                    ctrl->testObj6Cbit27() != 0) {
                    slotBusy = 1;
                }
                if (slotBusy != 0) {
                    goto loop_end;
                }
                if (resFlag10 != 0 && resFlag40 != 0) {
                    if (testMode15F0Range(ctrl) == 0) {
                        goto bc8;
                    }
                    if (cfObj->testObj6Cmask(2) != 0) {
                        goto loop_end;
                    }
                    if (cfObj->testObj6Cmask(0x400) != 0) {
                        cfObj->setObj6Cbit0();
                        goto loop_end;
                    }
                    cfObj->setObj6Cbit1();
                    cfObj->orObj6Cmask(0x400);
                    goto loop_end;
                }
            bc8:
                slotBusy = hudCtrlSlot46(ctrl);
                if (slotBusy != 0) {
                    goto loop_end;
                }
                if (ctrl->get_u16_45C0() != 0) {
                    cf::CfObjectMove* obj2 = &static_cast<cf::CfObjectMove&>(*ctrl);
                    if (obj2->testObj64bit26() != 0) {
                        removeManagedObject(obj2);
                    } else if (lookupCA0BySelf(static_cast<cf::CfObjectEne*>(obj2)) == 0) {
                        removeManagedObject(obj2);
                    }
                    goto loop_end;
                }
                if (slotBusy != 0) {
                    goto loop_end;
                }
                if (resE24 != 0) {
                    removeManagedObject(&static_cast<cf::CfObjectMove&>(*ctrl));
                } else {
                    cfObj->orObj68bits5_6();
                }
                goto loop_end;
            }
        big15:
            // r15!=0 path: emit the {object, weight} event record.
            if (!cfObj->testFlags(0x10)) {
                if (cfObj->andObj6Cmask(2) != 0) {
                    goto next;
                }
                cfObj->setObj6Cbit1();
                goto next;
            }
            {
                // Retail reuses the dead base-position slot (sp+0x30) as the
                // B4B88 scratch record.
                if (evtTypeSlot80(static_cast<cf::CfObjectMove*>(cfObj), &base30, range) != 0) {
                    cfObj->setObj6Cbit1();
                    goto next;
                }
                if (cfObj->testObj6Cmask(1) == 0) {
                    if (bit8Flag != 0 || bit2Flag != 0) {
                        cfObj->setObj6Cbit0();
                    }
                }
                SortEntryF rec;
                rec.mPointer = cfObj;
                if (bit8Flag != 0 || bit2Flag != 0) {
                    rec.mValue = 0.1f;
                } else if (boosted != 0) {
                    ml::CVec3* p = obj->CfObject_getPosVector();
                    volatile float t10 = p->y - base30.y;      // sp+0x10
                    (void)t10;
                    float bv = cfCam_absFloat((const f32*)&t10);
                    rec.mValue = (tmp20 + bv) / 3.0f;
                } else {
                    ml::CVec3* p = obj->CfObject_getPosVector();
                    volatile float t0c = p->y - base30.y;      // sp+0x0C
                    (void)t0c;
                    float bv = cfCam_absFloat((const f32*)&t0c);
                    rec.mValue = 4.0f * bv + tmp20;
                }
                cf::CfObjectActor* owner = MapFx_ResolveOwner(obj);
                if (owner != 0 &&
                    testMode15F0Range(static_cast<cf::CfObjectEne*>(owner)) != 0) {
                    rec.mValue *= 0.6f;
                    if (static_cast<cf::CfObjectMove&>(*owner).relaySubB0Slot68() != 0) {
                        if (static_cast<cf::CfObjectMove&>(*owner).relaySubB0Slot68() >= 5 &&
                            testMode15F0Eq(static_cast<cf::CfObjectEne*>(owner), 5) != 0) {
                            rec.mValue = rec.mValue / 10.0f;
                            goto emit;
                        }
                        // Raw 64-bit bit-cast of {r27, fc7c-result} minus D0.
                        B6C8F64Conv conv;
                        conv.w[0] = (u32)(unsigned long)scaleBase;
                        conv.w[1] = static_cast<cf::CfObjectMove&>(*owner).relaySubB0Slot68();
                        rec.mValue = rec.mValue / (float)conv.w[1];
                    }
                }
            emit:
                listSrc->push_back(rec);
            }
            goto next;
        ctrl_tail:
            // Controller tail (.L_800B6C7C): slot-0x74 probe selects whether
            // the removal flag path runs; slot-0x7C gates it otherwise.
            if (obj->CfObject_isMoveActiveNow() != 0) {
                if (cfObj->andObj6Cmask(2) == 0) {
                    cfObj->setObj6Cbit1();
                }
                goto loop_end;
            }
            if (obj->CfObject_notifyMemberRemoved() == 0) {
                goto loop_end;
            }
            if (cfObj->andObj6Cmask(2) != 0) {
                goto loop_end;
            }
            cfObj->setObj6Cbit1();
            goto loop_end;
        next:
            // Fade/level application driven by the residual speed delta.
            if (cfObj->testObj68mask(0xc00) != 0) {
                goto loop_end;
            }
            if (cfObj->testObj68mask(0x10) == 0) {
                goto loop_end;
            }
            if (cf::CfGameManager::isGlobalCamFlagSet(0x980) != 0) {
                goto loop_end;
            }
            {
                float distDelta = rateDist - tmp20;
                if (gFlag20 != 0 && cfObj->getBit2_64() != 0 && obj->CfObject_isMoveActiveNow() != 0) {
                    static_cast<cf::CfObjectMove*>(obj)->setMoveSpeedGated(20.0f);
                    goto loop_end;
                }
                if (bit8Flag != 0 || bit2Flag != 0) {
                    if (cfObj->getBit2_64() != 0 &&
                        obj->CfObject_getProgressLow() > 0.0f) {
                        static_cast<cf::CfObjectMove*>(obj)->setMoveSpeedGated(20.0f);
                    }
                    if (obj->getSubModel() == 0) {
                        goto loop_end;
                    }
                    obj->getSubModel()->vfunc88(0);
                    goto loop_end;
                }
                if (distDelta > 2.0f) {
                    obj->CfObjectModel_setModelRate(1.0f);
                    goto loop_end;
                }
                float blend = 2.0f - distDelta;
                blend *= 0.5f;
                if (blend < 0.0f) {
                    blend = 0.0f;
                } else if (blend > 1.0f) {
                    blend = 1.0f;
                }
                obj->CfObjectModel_setModelRate(1.0f - blend);
            }
        loop_end:;
        }
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above
// us-800b6e58 - reloadMatchingItems
// Walk the game-manager item list; for each entry whose container passes the
// event-type check and whose name matches the split1 string at +0x47, reload
// its data record (guarded by the 0x802 flag test). The two resource-reload
// flags gate entry into the walk and pick the restart helper.
#pragma dont_inline on  // noinline-ok: retail calls the inline CfObject flag helpers (testObj68bit6, orObj68bit6, orObj68bits5_6) out of line here (removing the pair changes code)
void UnkClass_805764CC::reloadMatchingItems(reslist<cf::CfObject*>* list) {
    int big = testResInfoFlag(0x04000000) != 0;
    int small = testResInfoFlag(0x100) != 0;
    if (cf::CfGameManager::isSceneLoading() == 0 || big != 0) {
        if (small == 0) {
        s32 ctx = CfT_DispatchFrameCounts();
        cf::CBattleManager::getInstance();
        reslist<cf::CfObject*>::iterator it = list->begin();
        while (it != list->end()) {
            // The list holds the enemies' CfObjectMove bases (+0x3e9c): the
            // downcast keeps one adjusted pointer, and each CfObject member
            // call re-adds the offset.
            cf::CfObjectEne* p = static_cast<cf::CfObjectEne*>(*it);
            it++;
            if (p->testObj68bit6() == 0) {
                // Retail narrows the column word through a stack word (lbz).
                BdatValue col;
                col.w = p->getEneBdatColumn("POP_TIME");
                u8 matched = col.b;
                if (matched != 0 && CPartsChange_CheckReloadGate(ctx, matched) == 0 &&
                    p->queryVoxArts(0x802) != 0) {
                    CfObjectMove_setRegionAttached(&static_cast<cf::CfObjectMove&>(*p), 0);
                    if (big != 0) {
                        p->orObj68bit6();
                    } else {
                        p->orObj68bits5_6();
                    }
                }
            }
        }
        }
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// us-800b7d30 - scanTboxByXY
// Scan the TboxInfo list (rebuild trigger) for a free entry matching both language bytes and
// spawn a voice/actor object from it; the spawn result is written back over
// the consumed entry.
#pragma dont_inline on  // noinline-ok: retail calls the reslist<TboxInfo> iterator members out of line here
void scanTboxByXY() {
    UnkClass_805764CC* ctx = getInstance();
    u16 langA = getGlobalU16_3E42();
    u16 langB = getGlobalU16_3E44();
    for (reslist<cf::TboxInfo>::iterator it = ctx->field_0xC48.begin(); it != ctx->field_0xC48.end(); it++) {
        // Each failed guard continues to the iterator advance.
        if ((*it).field_00 != 0) {
            continue;
        }
        if (langA != (*it).field_1A) {
            continue;
        }
        if (langB != (*it).field_1B) {
            continue;
        }
        cf::TboxInfo* nVol = &*it;
        cf::TboxInfo* nPos = &*it;
        cf::TboxInfo* nRow = &*it;
        cf::TboxInfo* nTag = &*it;
        cf::CfObjectTbox* obj = spawnVoiceActor(nTag->field_14, nRow->field_18, &nPos->field_04, nVol->field_10);
        // Retail uses the spawn result without a null guard.
        obj->CfObject_setMoveTargetVec(&(*it).field_04);
        obj->CfObject_setMoveHeadAngle((*it).field_10);
        obj->CfObject_setObjScale(1.5f);
        obj->maskField_6C(0x20000000, 1);
        obj->setMoveSpeedGated(20.0f);
        (*it).field_00 = obj->get_u32_74();
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// ---------------------------------------------------------------------------
// us-800b5680 / us-800b4e9c / us-800b19ec / us-800b1e70 / us-800b9678

// us-800b5680 - processSortedBuffer
// Post-processing pass over the sorted scratch buffer built by gatherSpeedEntries:
// sort it (qsortEntries with the cmpFloatAt4 comparator), run the
// resource-flag side effects once, then walk the entries. Each live entry is
// either flagged via setObj6Cbit1/setObj6Cbit0 (depending on the D10 gate
// and the running count), and its id (+0x70 value) is appended to the local
// dedup list unless already present; the count accumulates the per-entry
// weight from CfObjectMove::relaySubB0Slot68.
void UnkClass_805764CC::processSortedBuffer(SpeedSortBuffer* buf) {
    SortEntryF* end = buf->end();
    qsortEntries((void**)buf->begin(), (void**)end, cmpFloatAt4);
    testResInfoFlag(0x10);
    testResInfoFlag(0x40);
    if (getUnk80664658() != 0) {
        getUnk80664658()->testFlag15();
    }
    testResInfoFlag(0x20);
    int hasVal = (s16)field_0xD10 != 0;
    u32 lateFlag = 0;
    if (gflagGateMask8() != 0) {
        // Retail clrlwi's the getter result before the unsigned < 4 compare.
        if ((u32)getGlobalU16_4314() >= 4) {
            lateFlag = 1;
        }
    }
    // Dedup list + count cursor; push_back writes the count at +0x380, so the
    // scratch must span that far (retail frame: spill @ sp+0x8, it @ sp+0xc).
    u32 v;
    SpeedIdBuffer itBuf;
    u32 count = 0;
    itBuf.clear();
    KyoshinHeap_GetMaxSize38();
    SortEntryF* cur = buf->begin();
    while (cur != buf->end()) {
        cf::CfObject* obj = cur->mPointer;
        if (obj->testFlags(0x100000)) {
            if (hasVal != 0 || count >= 8) {
                if (obj->testObj6Cmask(1) != 0) {
                    obj->setObj6Cbit1();
                }
            } else {
                if (obj->testObj6Cmask(1) == 0) {
                    obj->setObj6Cbit0();
                }
            }
            if (count == 0 && lateFlag != 0) {
                count = 8;
            }
            v = obj->getTarget70();
            if (v != 0) {
                u32 found = 0;
                for (u32 i = 0; i < itBuf.size(); i++) {
                    if (itBuf[i] == v) {
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    itBuf.push_back(v);
                    count += static_cast<cf::CfObjectMove*>(obj)->relaySubB0Slot68();
                }
            }
        }
        cur++;
    }
}
SortEntryF* SpeedSortBuffer::begin() { return mRecords; }
// Inlined by probeReadyLists once per list (retail emits four copies).
static inline bool listReady45A0(reslist<cf::CfObject*>* list) {
    _reslist_node<cf::CfObject*>* cur = list->mStartNodePtr->mNext;
    while (cur != list->mStartNodePtr) {
        cf::CfObject* data = cur->mItem;
        if ((data->unk64 & 0x10000) != 0 && !data->CfObject_isMoveActiveNow()) {
            return false;
        }
        cur = cur->mNext;
    }
    return true;
}

// us-800b4e9c - probeReadyLists
// Validity check across four object lists (the B28-family heads): every
// entry whose +0x64 flag word has bit 16 set must report ready through its
// slot-0x1D callback. Any failure aborts with false.
bool probeReadyLists() {
    UnkClass_805764CC::getInstance();
    if (!listReady45A0(getListB28())) {
        return false;
    }
    if (!listReady45A0(getReslistB48())) {
        return false;
    }
    if (!listReady45A0(getReslistB68())) {
        return false;
    }
    if (!listReady45A0(getReslistBE8())) {
        return false;
    }
    return true;
}

// us-800b19ec - buildSingleton
// Singleton construction body: size every reslist pool, build the TboxInfo
// pool, heap-construct the six optional sub-managers, clear the state words,
// then drain the IFactoryEvent queue firing each event's slot-5 callback.
#pragma dont_inline on  // noinline-ok: retail calls reslist<TboxInfo>::reserve, the CfValueItemManager ctor and the reslist<IFactoryEvent*> iterator members out of line here
void UnkClass_805764CC::buildSingleton() {
    allocFactoryPool(&mObjList, 0x2be);
    allocFactoryPool(&field_0xBA8, 2);
    allocFactoryPool(&field_0xB28, 9);
    allocFactoryPool(&field_0xB48, 0x60);
    allocFactoryPool(&field_0xB68, 0x80);
    allocFactoryPool(&field_0xB88, 0x40);
    allocFactoryPool(&field_0xBE8, 0x100);
    allocFactoryPool(&field_0xBC8, 0x80);
    allocFactoryPool(&field_0xC08, 0x14);
    allocFactoryPool(&field_0xC28, 0x80);
    field_0xC48.reserve(CfRes_getAllocHandle(), 0x14);
    field_0x20.clearCounters();

    field_0xCA0 = new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CPartsChangeMan;
    mMapItemManager = new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CfMapItemManager;
    mValueItemManager = new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CfValueItemManager;
    field_0xCFC = new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) CGimmickGlobal;

    field_0xD00 =
        new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CfHikariItemManager;

    field_0xCAC =
        new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CfMapMineManager;

    field_0xD0E = 0;
    field_0xD10 = 0;
    field_0xD04 = 0;
    sBecListNodeCount = 0;
    setFieldD08Hi(this);
    CfRes_initResEntries(-1);
    CfRes_initTblEntries(-1);
    gflag_setBits(1);
    ensureFactoryPool();

    // Drain the IFactoryEvent queue, invoking FactoryEvent3 on each entry.
    for (reslist<cf::IFactoryEvent*>::iterator it = field_0xC80.begin();
         it != field_0xC80.end(); ++it) {
        (*it)->FactoryEvent3();
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// us-800b1bf8: emitted right after its only caller, buildSingleton.
cf::CfValueItemManager::CfValueItemManager() {}

// us-800b1e70 - teardownGameMgr
// Singleton teardown: release each optional sub-manager (each null-guarded,
// field_0xD00 via its slot-2 reset), re-file every game-manager object into
// the matching reslist while nulling the queue slots, destroy all reslists
// in reverse construction order, then drain the IFactoryEvent queue firing
// slot 6 and destroy the queue itself.
#pragma dont_inline on  // noinline-ok: retail calls the reslist iterator operator*, end and reslist<TboxInfo>::destroy out of line here (removing the pair changes code)
void UnkClass_805764CC::teardownGameMgr() {
    if (field_0xCAC != 0) {
        delete field_0xCAC;
        field_0xCAC = 0;
    }
    if (mValueItemManager != nullptr) {
        delete mValueItemManager;
        mValueItemManager = nullptr;
    }
    if (mMapItemManager != nullptr) {
        delete mMapItemManager;
        mMapItemManager = nullptr;
    }
    if (field_0xCA0 != 0) {
        delete field_0xCA0;
        field_0xCA0 = 0;
    }
    if (field_0xCFC != 0) {
        delete field_0xCFC;
        field_0xCFC = 0;
    }
    if (field_0xD00 != 0) {
        delete field_0xD00;
        field_0xD00 = 0;
    }

    // Walk the game-manager item list: file each object into this singleton
    // via fileObjIntoReslist, fire its slot-21 reset, and clear the queue slot.
    for (reslist<cf::CfObject*>::iterator outer = mObjList.begin(); outer != mObjList.end(); outer++) {
        if (*outer != nullptr) {
            fileObjIntoReslist(*outer);
            if (*outer != nullptr) {
                delete *outer;
                *outer = nullptr;
            }
        }
    }

    // Destroy every reslist in reverse construction order.
    factoryListDtor(&field_0xC28);
    factoryListDtor(&field_0xC08);
    factoryListDtor(&field_0xBC8);
    factoryListDtor(&field_0xBE8);
    factoryListDtor(&field_0xB88);
    factoryListDtor(&field_0xB68);
    factoryListDtor(&field_0xB48);
    factoryListDtor(&field_0xB28);
    factoryListDtor(&field_0xBA8);
    factoryListDtor(&mObjList);
    field_0x20.clearCounters();
    field_0xC48.destroy();
    gflagClearAll();

    // Drain the queue firing FactoryEvent4, then destroy the queue list.
    for (reslist<cf::IFactoryEvent*>::iterator it = field_0xC80.begin();
         it != field_0xC80.end(); ++it) {
        (*it)->FactoryEvent4();
    }
    __dt__800B18CC((reslist<cf::CfObject*>*)&field_0xC80);
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// us-800b9678 - scanBattleReady
// Battle-readiness scan over the B28 object list: resolve each node payload
// to its container, skip blocked ones (flag bits / slot-0x1D status), then
// depending on the container's 0x15F0 type id either run the not-in-battle
// checks (returning success when one passes) or the in-battle dispatch chain
// comparing the slot-0x5B float against the shared threshold. On full-scan
// failure a retry counter at singleton+0xD0E is bumped (up to 2).
int scanBattleReady() {
    // rlwinm field masks: bits [9,9] / [27,27] (MSB-numbered).
    if ((gmGameFlags & 0x400000) != 0) {
        CfRes_callFunc_68254();
    }
    if ((gmPauseFlags & 0x10) != 0 && gflagGateMask8() != 0) {
        return 0;
    }
    UnkClass_805764CC* inst = UnkClass_805764CC::getInstance();
    if (inst->field_0xCA0 != 0) {
        inst->field_0xCA0->UpdatePartyState(sReslistGaugeA);
    }
    reslist<cf::CfObject*>* list = getReslistB48();
    float threshold = 0.0f;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* obj = getEffOwner__(*it);
        if (obj == 0) {
            continue;
        }
        if (((obj->mFlags68 & 0x40) != 0) || ((obj->mFlags68 & 0x20) != 0)) {
            continue;
        }
        if (obj->CfObject_isMoveActiveNow() != 0) {
            continue;
        }
        // Type-id gate: stages preset their stage flag to 1 and clear it when
        // every earlier stage failed and the id doesn't match this stage.
        s32 v = obj->unk15F0;
        int s6 = 1;
        int s7 = 1;
        int s8 = 1;
        bool s45 = (v == 4 || v == 5);
        if (s45 == 0 && v != 6) {
            s6 = 0;
        }
        if (s6 == 0 && v != 7) {
            s7 = 0;
        }
        if (s7 == 0 && v != 8) {
            s8 = 0;
        }
        if (s8 == 0) {
            // Not in battle: require the flag triple, a clean validator and
            // an empty 3F60 pointer to report success.
            if ((obj->field_0x6C & 0x40000000) != 0) {
                continue;
            }
            if ((obj->mFlags68 & 0x100000) == 0) {
                continue;
            }
            if ((obj->field_0x6C & 1) == 0) {
                continue;
            }
            if (obj->CfObject_checkSubReady() != 0) {
                continue;
            }
            if (obj->mTarget[0] != 0) {
                continue;
            }
            return 0;
        } else {
            // In battle: run reset + validate; on validator success compare
            // the slot-0x5B float against the threshold.
            if (obj->CfObject_forwardSubObject() != 0) {
                continue;
            }
            if (obj->CfObject_checkSubReady() == 0) {
                return 0;
            }
            if (threshold == obj->CfObject_getProgressLow()) {
                continue;
            }
            return 0;
        }
    }
    // Retry-counter bump: success (1) when saturated, otherwise bump and fail.
    int ret = 1;
    u16 cnt = inst->field_0xD0E;
    if (cnt < 2) {
        inst->field_0xD0E = cnt + 1;
        ret = 0;
    }
    return ret;
}

// ---------------------------------------------------------------------------
// us-800b71a4 / us-800b50a4 / us-800b8e40 / us-800b4354 / us-800b379c

// us-800b71a4 - applyProximitySpeed
// Entries are skipped while busy (testObj64bit16) or while the global cam flag
// 0x1000000 is set. With flag==0 an object flagged 0x100000 whose progress-high
// level (slot 0x174) is above zero gets a CfObjectMove::setMoveSpeedGated boost;
// otherwise the XZ distance to the partner fades the model rate (slots
// 0x168/0x16C) inside the 2.0 ramp before CfObjectMove_setRegionAttached
// commits the result. The distance buffer is a plain Vec: under dont_inline an
// ml::CVec3 local emits an out-of-line ctor call that retail lacks.
// Residual: apply/objPos colour swapped (retail apply=r29, objPos=r31);
// declaration order and eval order were tried without effect.
#pragma dont_inline on  // noinline-ok: retail calls reslist<CfObject*>::begin/end and the inline CfObject flag tests out of line here (removing the pair changes code)
void UnkClass_805764CC::applyProximitySpeed(cf::CfObject* partner,
                              reslist<cf::CfObject*>* list, int flag, float limit) {
    int apply;
    Vec delta;
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObject* obj = *it;
        it++;
        if (obj->testObj64bit16() == 0 && cf::CfGameManager::isGlobalCamFlagSet(0x1000000) == 0) {
            apply = 1;
            if (flag == 0) {
                // Level gate: only boost objects above the zero level.
                if (obj->testObj68mask(0x100000) != 0 && obj->CfObject_getProgressHigh() > 0.0f) {
                    static_cast<cf::CfObjectMove*>(obj)->setMoveSpeedGated(20.0f);
                } else {
                    apply = 0;
                }
            } else if (partner != 0) {
                ml::CVec3* objPos = obj->CfObject_getPosVector();
                ml::CVec3* partnerPos = partner->CfObject_getPosVector();
                subVec3f(&delta.x, &partnerPos->x, &objPos->x);
                float dist = cfCam_xzLength(reinterpret_cast<const ml::CVec3*>(&delta));
                if (dist < limit) {
                    apply = 0;
                    if (obj->testObj68mask(0xC00) == 0 && obj->testObj68mask(0x100000) != 0) {
                        float gap = limit - dist;
                        if (gap <= 2.0f) {
                            // Inside the range ramp: fade volume down from one.
                            float fade = 0.5f * (2.0f - gap);
                            if (fade < 0.0f) {
                                fade = 0.0f;
                            }
                            obj->CfObject_syncModelRate(1.0f - fade);
                        } else if (obj->CfObject_getProgressLow() < 1.0f) {
                            obj->CfObject_syncModelRate(1.0f);
                        }
                    }
                }
            }
            CfObjectMove_setRegionAttached(obj, apply);
        }
    }
}
#pragma dont_inline reset  // noinline-ok: closes the block above


// us-800b8e40 - tickObjectLists
// Per-frame refresh over the object reslist: each payload is gated by flag
// bits and the game-manager state, driven through its slot-0x60/0x64 callbacks
// or the BBC0C sub-record volume check, and finally re-filed via the event
// queue walk plus removeManagedObject when flagged.
// Regalloc notes: non-loop callee-saveds are handed out descending from r31
// in definition order (gmActive=r31, cur=r30, instField=r29), and part A is
// written inverted ((f68 & 0x40) == 0 first) so MWCC keeps the unk18/rewind
// path as fallthrough ahead of the 0x4CF00/unk19 branch target.
void UnkClass_805764CC::tickObjectLists(cf::CfObjectMove* arg, int other) {
    tickSpeedPass(arg);
    refreshCamItems(this);
    CfRes_getScene()->findCamera(-1);
    s32 gmActive = cf::CfGameManager::getEffectFlagState();
    maybeNullThenFlag(0);
    reslist<cf::CfObject*>::iterator it;
    ResInfoTable* instField;
    instField = CfRes_getInstanceField();
    if (instField != 0) {
        instField->initHighGrid();
    }

    float one = 1.0f;
    it = mObjList.begin();
    while (it != mObjList.end()) {
        reslist<cf::CfObject*>::iterator prev = it;
        cf::CfObject* data = *it;
        ++it;
        u32 key = 0;
        if (it != mObjList.end()) {
            key = (*it)->field_0x74;
        }

        if ((data->unk64 & 0x200) != 0 || gmActive != 0) {
            u32 f68 = data->mFlags68;
            if ((f68 & 0x40) == 0) {
                if ((data->unk64 & 0x4) == 0 || other == 0) {
                    data->CfObject_runMoveUpdate();
                    // When the next entry's key lookup fails, rewind the
                    // cursor so the (unchanged) node is visited again.
                    if (key != 0 && findWorkById((int)key) == 0) {
                        it = ++prev;
                    }
                }
            } else {
                if ((f68 & 0x20) != 0 && (data->unk64 & 0x100) != 0 &&
                    static_cast<cf::CfObjectMove*>(data)->mTarget[0] != 0) {
                    static_cast<cf::CfObjectMove*>(data)->mTarget[0]->tickAnimFrame();
                }
                data->CfObject_updateMoveRate();
            }
        }

        if ((data->mFlags68 & 0x20) != 0) {
            cf::CfObjectMove* sub = func_800BBC0C(data);
            if (sub == 0 || sub->mSubObj98 == 0) {
                // Clear everything except bits 4..6 of the flag word.
                data->mFlags68 = data->mFlags68 & 0x70;
            } else if ((sub->mFlags68 & 0x800) != 0) {
                // Leave the flags untouched.
            } else if (sub->CfObject_getProgressLow() < one) {
                sub->setMoveSpeed(20.0f);
            } else {
                data->mFlags68 = data->mFlags68 & 0x70;
            }
        } else if ((data->mFlags68 & 0x40) != 0) {
            // Notify every queued factory event about this object, then remove it.
            for (reslist<cf::IFactoryEvent*>::iterator q = field_0xC80.begin(); q != field_0xC80.end(); ++q) {
                (*q)->FactoryEvent2(data);
            }
            removeManagedObject(data);
        }
    }

    refreshPartyStatus();
    if (gflagGateMask8()) {
        maybeNullThenFlag(1);
    }
    cf::CfObject* probe = firstReslistBA8();
    if (probe != 0) {
        if (probe->CfObject_isMoveActiveNow()) {
            scanAcquireTarget(arg);
        }
    }
    syncPlayerSubMgr();
    if (probe != 0) {
        CfObjectMap_refreshRegion(probe);
    }
    if (instField != 0) {
        if (cf::CfGameManager::isSceneLoading() == 0 &&
            (gmPauseFlags & 0x20) == 0) {
            instField->tickIfFlagged();
        }
    }
    // Count nodes in the BEC list head (sentinel-terminated circular chain).
    u32 count = 0;
    u32 becHead = (u32)field_0xBE8.mStartNodePtr;
    for (u32 p = *(u32*)becHead; p != becHead; p = *(u32*)p) {
        count++;
    }
    sBecListNodeCount = count;
}

// us-800b4354 - removeManagedObject
// Remove an object: clear it from the game manager and its three sub-managers,
// run the type-specific teardown (id lookup / voice-key release), notify every
// queued factory event, then re-file the object into the matching reslists.
#pragma dont_inline on  // noinline-ok: retail calls the reslist<CfObject*> iterator members (ctor, operator*) out of line here and emits them right after the callers (removing the pair changes code)
void UnkClass_805764CC::removeManagedObject(cf::CfObject* obj) {
    if (obj == 0) {
        return;
    }
    if (cf::CfGameManager::getCameraDataBlock() != 0 &&
        cf::CfGameManager::getCameraDataBlock()->getTarget() == obj) {
        cf::CfGameManager::getCameraDataBlock()->setTarget(0);
    }
    CfCamEventManager* camMgr = CfCamEventManager::getInstance();
    if (camMgr != 0) {
        for (int i = 0; i < 3; i++) {
            cf::CfCam* slot = camMgr->getSlot(i);
            if (slot != 0 && slot->getTarget() == obj) {
                slot->setTarget(0);
            }
        }
    }
    if (obj->getBit1_64()) {
        s32 id = static_cast<cf::CfObjectMove*>(obj)->getSubB0FieldE();
        CfRes_decResRefByHandle(obj->getDataIndex());
        if (id >= 0) {
            CfRes_decTblRefByIdx(id);
        }
    } else if (obj->testObj64bit31()) {
        CfRes_decResRefByHandle(obj->getDataIndex());
    } else if (obj->getBit2_64()) {
        // Recover the enclosing container (obj sits at +0x3E9C within it).
        cf::CfObjectEne* container = static_cast<cf::CfObjectEne*>(static_cast<cf::CfObjectMove*>(obj));
        int flag = 0;
        if (container->CActorParam_isBattleLocked() != 0 || obj->testObj6Cbit27() != 0) {
            flag = 1;
        }
        if (flag == 0) {
            CPartsChange_TeardownContainer(container, 1);
        } else {
            if (static_cast<cf::CfObjectMove*>(obj)->relaySubB0Slot60() >= 0) {
                u32 key = obj->get_u32_74();
                CfSoundMan_StopSoundSlots(key, (u32)static_cast<cf::CfObjectMove*>(obj)->relaySubB0Slot60(), 0xa);
            }
            cf::CfPartyInfo* voice = lookupCA0By45C0(container);
            if (voice != 0 && voice->FindVoiceIndex(obj->get_u32_74()) >= 0) {
                CPartsChange_ResetBattleEntry(container, 0, 0);
            }
        }
    }
    // Drain the factory-event queue, firing each payload's remove callback.
    for (reslist<cf::IFactoryEvent*>::iterator it = field_0xC80.begin();
         it != field_0xC80.end(); ++it) {
        (*it)->FactoryEvent2(obj);
    }
    unlinkMatchingNode(&mObjList, obj);
    fileObjIntoReslist(obj);
    removeRingEntry(&field_0x20, &obj);
    if (obj != 0) {
        delete obj;
    }
}

// us-800b379c - fileObjectIntoPools
// File an object into the singleton: route by type into the matching pool
// list (with the game-manager iterator scan building insertion templates),
// register the sort key in the ring buffer, then dispatch through the type
// cascade into the destination reslists.
u32 UnkClass_805764CC::fileObjectIntoPools(cf::CfObject* obj) {
    u8 flag;

    if (obj->testObj64bit9()) {
        mObjList.push_front(obj);
    } else if (obj->getBit1_64()) {
        // Scan the game-manager list once, remembering the position after
        // the last object of each family; a node of neither family ends the
        // scan.
        reslist<cf::CfObject*>::iterator itMain(nullptr);
        reslist<cf::CfObject*>::iterator itOther(nullptr);
        for (reslist<cf::CfObject*>::iterator it = mObjList.begin(); it != mObjList.end();) {
            cf::CfObject* node = *it++;
            if (node->testObj64bit9()) {
                itMain = it;
            } else if (node->getBit1_64()) {
                itOther = it;
            } else {
                break;
            }
        }
        // Insert after the last same-family object (or append when the scan
        // found none).
        if (itOther != reslist<cf::CfObject*>::iterator(nullptr)) {
            mObjList.insert(itOther, obj);
        } else if (itMain != reslist<cf::CfObject*>::iterator(nullptr)) {
            mObjList.insert(itMain, obj);
        } else {
            poolInsertThunk(&mObjList, obj);
        }
    } else {
        poolInsertThunk(&mObjList, obj);
    }

    // Register in the sorted ring buffer, then route into the reslists.
    // Single-exit else-if chain matches retail's shared return tail.
    flag = 0;
    ringInsertSorted(&field_0x20, &obj, &flag);
    if (obj->getBit1_64()) {
        poolInsertThunk(&field_0xB28, obj);
    } else if (obj->testObj64bit8()) {
        poolInsertThunk(&field_0xC08, obj);
    } else if (obj->getBit2_64()) {
        poolInsertThunk(&field_0xB48, obj);
    } else if (obj->testFlag64b3()) {
        poolInsertThunk(&field_0xB68, obj);
    } else if (obj->testObj64bit7()) {
        poolInsertThunk(&field_0xB88, obj);
    } else if (obj->testObj64bit5() || obj->testObj64bit6()) {
        poolInsertThunk(&field_0xBE8, obj);
    } else if (obj->testObj64bit15() || obj->testObj64bit14()) {
        poolInsertThunk(&field_0xBC8, obj);
    } else if (obj->testObj64bit9()) {
        poolInsertThunk(&field_0xBA8, obj);
    }
    return 1;
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// ------------------------------------------------------------------
// us-800b4660 - removeRingEntry
// Remove the entry equal to *itemPtr from the sorted ring buffer,
// compacting from whichever side of the removal point is closer.
// Returns the removed index, or -1 when not found.
s32 removeRingEntry(UnkClass_800B0AD8* ring, cf::CfObject** itemPtr) {
    s32 idx;
    for (idx = ring->unkB00 - 1; idx >= 0; idx--) {
        cf::CfObject** buf = ring->unkAF8;
        if (buf[(ring->unkAFC + idx) % ring->unkB04] == *itemPtr) {
            goto found;
        }
    }
    idx = -1;
found:
    if (idx == -1) {
        return idx;
    }
    ring->unkB00 = ring->unkB00 - 1;
    if ((u32)idx < (ring->unkB00 >> 1)) {
        // Compact toward the head: shift [0, idx) down one slot, then
        // advance the head past the freed low slot.
        for (s32 i = idx - 1; i >= 0; i--) {
            u32 src = (ring->unkAFC + i) % ring->unkB04;
            ring->unkAF8[(src + 1) % ring->unkB04] =
                ring->unkAF8[src];
        }
        ring->unkAFC = (ring->unkAFC + 1) % ring->unkB04;
    } else {
        // Compact toward the tail: shift [idx+1, count) down one slot.
        for (u32 j = idx; j < ring->unkB00; j++) {
            u32 cap = ring->unkB04;
            u32 dst = (ring->unkAFC + j) % cap;
            cf::CfObject* val = ring->unkAF8[(dst + 1) % cap];
            ring->unkAF8[dst] = val;
        }
    }
    return idx;
}

// ------------------------------------------------------------------
// us-800b5c58 - qsortEntriesIndirect
// Quicksort driver over 8-byte SortEntry pairs. `cmp` points at a word
// holding the comparison callable (vtable slot 0 for functors). Pivots are
// dithered by a rotating static so equal-key ranges split irregularly;
// ranges of <=20 entries fall back to the insertion-sort finisher.
// Retail prologue calls _savegpr_25/_restgpr_25 runtime helpers (MSL-style
// object compiled without -use_lmw_stmw).
void qsortEntriesIndirect(void** firstV, void** lastV, SortEntryCompare& cmp) {
    SortEntryF* first = (SortEntryF*)firstV;
    SortEntryF* last = (SortEntryF*)lastV;
    for (;;) {
        s32 count = last - first;
        if (count <= 1) {
            return;
        }
        if (count <= 20) {
            selectSortEntries((SortEntry*)first, (SortEntry*)last, cmp);
            return;
        }
        int j = sQsortIndirectPivotJitter;
        SortEntryF* p1 = first + (count / 4 + j % 5);
        int k = j + 1;
        if (k >= 5) {
            k -= 5;
        }
        SortEntryF* p2 = first + (3 * count / 4 + k % 5);
        int nextJ = k + 1;
        if (nextJ >= 5) {
            sQsortIndirectPivotJitter = -4;
        } else {
            sQsortIndirectPivotJitter = nextJ;
        }
        // Median-of-3 anchor: the slot just below `last`, reused as the
        // partition sentinel.
        SortEntryF* end = last - 1;
        insertSortTriple((SortEntry*)p1, (SortEntry*)p2, (SortEntry*)end, cmp);

        // Hoare partition with the median element parked at last-1.
        SortEntryF* piv = end;
        SortEntryF* hi = end;
        SortEntryF* lo = first;
        while (cmp((SortEntry*)lo, (SortEntry*)piv) != 0) {
            ++lo;
        }
        do {
            --hi;
            if (lo == hi) {
                break;
            }
        } while (cmp((SortEntry*)hi, (SortEntry*)piv) == 0);
        if (lo < hi) {
            // First partition iteration peeled; the trailing loop shares one
            // scan-pair copy (matches retail's two swap bodies / two scans).
            {
                swapSortEntries((SortEntry*)lo, (SortEntry*)hi);
            }
            for (;;) {
                do {
                    ++lo;
                } while (cmp((SortEntry*)lo, (SortEntry*)piv) != 0);
                do {
                    --hi;
                } while (cmp((SortEntry*)hi, (SortEntry*)piv) == 0);
                if (lo >= hi) {
                    break;
                }
                swapSortEntries((SortEntry*)lo, (SortEntry*)hi);
            }
        }

        if (lo == first) {
            // Nothing sorted below lo: swap the stuck first element with
            // the pivot slot, then re-scan comparing everything to *first.
            swapSortEntries((SortEntry*)lo, (SortEntry*)piv);
            ++lo;
            hi = last - 1;
            while (lo != last && cmp((SortEntry*)first, (SortEntry*)lo) == 0) {
                ++lo;
            }
            if (lo < hi) {
                swapSortEntries((SortEntry*)lo, (SortEntry*)hi);
            }
            while (lo < hi) {
                // Unguarded rescan: retail drops the lo!=last check here.
                while (cmp((SortEntry*)first, (SortEntry*)lo) == 0) {
                    ++lo;
                }
                do {
                    --hi;
                } while (cmp((SortEntry*)first, (SortEntry*)hi) != 0);
                if (lo >= hi) {
                    break;
                }
                swapSortEntries((SortEntry*)lo, (SortEntry*)hi);
                ++lo;
            }
            first = lo;
        } else {
            // Recurse into the smaller half; loop on the larger one.
            s32 leftCnt = lo - first;
            s32 rightCnt = last - lo;
            if (leftCnt >= rightCnt) {
                qsortEntriesIndirect((void**)lo, (void**)last, cmp);
                last = lo;
            } else {
                qsortEntriesIndirect((void**)first, (void**)lo, cmp);
                first = lo;
            }
        }
    }
}

// ------------------------------------------------------------------
// us-800b58a8 - qsortEntries
// Same driver as qsortEntriesIndirect but with a plain function-pointer compare;
// the callee takes its address (a stack slot) instead of the value.
// Floor: this group (qsortEntries, qsortEntriesIndirect, insertSortTriple,
// selectSortEntries) is retail's MSL std::sort<SortEntryF*, cmp> instantiation
// (sort<F>, sort<F&>, __sort132, __selection_sort). Written out by hand because
// retail calls __selection_sort out of line here while CPartsChange (same
// -inline noauto flags) inlines it, and no single stl/algorithm header lets
// both TUs match. std::sort with this header is otherwise instruction-identical.
void qsortEntries(void** firstV, void** lastV, int (*cmp)(const void*, const void*)) {
    SortEntryF* first = (SortEntryF*)firstV;
    SortEntryF* last = (SortEntryF*)lastV;
    for (;;) {
        s32 count = last - first;
        if (count <= 1) {
            return;
        }
        if (count <= 20) {
            selectSortEntries((SortEntry*)first, (SortEntry*)last, reinterpret_cast<SortEntryCompare&>(cmp));
            return;
        }
        int j = sQsortDirectPivotJitter;
        SortEntryF* p1 = first + (count / 4 + j % 5);
        int k = j + 1;
        if (k >= 5) {
            k -= 5;
        }
        SortEntryF* p2 = first + (3 * count / 4 + k % 5);
        int nextJ = k + 1;
        if (nextJ >= 5) {
            sQsortDirectPivotJitter = -4;
        } else {
            sQsortDirectPivotJitter = nextJ;
        }
        // Median-of-3 anchor: the slot just below `last`, reused as both
        // the partition pivot and the descending cursor.
        SortEntryF* end = last - 1;
        insertSortTriple((SortEntry*)p1, (SortEntry*)p2, (SortEntry*)end, reinterpret_cast<SortEntryCompare&>(cmp));

        SortEntryF* hi = end;
        SortEntryF* lo = first;
        while (cmp(lo, end) != 0) {
            ++lo;
        }
        do {
            --hi;
            if (lo == hi) {
                break;
            }
        } while (cmp(hi, end) == 0);
        while (lo < hi) {
            SortEntryF t = *lo;
            *lo = *hi;
            *hi = t;
            do {
                ++lo;
            } while (cmp(lo, end) != 0);
            do {
                --hi;
            } while (cmp(hi, end) == 0);
        }

        if (lo == first) {
            // Nothing sorted below lo: swap the stuck first element with
            // the pivot slot, then re-scan comparing everything to *first.
            SortEntryF t = *lo;
            *lo = *end;
            *end = t;
            ++lo;
            hi = last - 1;
            while (lo != last && cmp(first, lo) == 0) {
                ++lo;
            }
            if (lo < hi) {
                SortEntryF t2 = *lo;
                *lo = *hi;
                *hi = t2;
            }
            while (lo < hi) {
                while (lo != last && cmp(first, lo) == 0) {
                    ++lo;
                }
                do {
                    --hi;
                } while (cmp(first, hi) != 0);
                if (lo >= hi) {
                    break;
                }
                SortEntryF t3 = *lo;
                *lo = *hi;
                *hi = t3;
                ++lo;
            }
            first = lo;
        } else {
            s32 leftCnt = lo - first;
            s32 rightCnt = last - lo;
            if (leftCnt >= rightCnt) {
                qsortEntriesIndirect((void**)lo, (void**)last, reinterpret_cast<SortEntryCompare&>(cmp));
                last = lo;
            } else {
                qsortEntriesIndirect((void**)first, (void**)lo, reinterpret_cast<SortEntryCompare&>(cmp));
                first = lo;
            }
        }
    }
}

// ------------------------------------------------------------------
// Per-frame scan over the object reslist (getReslistBC8): find the closest
// object matching the caller's acquisition request and drive the global
// event flags / sequence counters accordingly.
// extern "C": retail exports this entry under the unmangled name.
s32 UnkClass_805764CC::scanAcquireTarget(cf::CfObjectMove* arg) {
    u32 flags = gmGameFlags;
    u8 b64 = 0, b63 = 0, b62 = 0, b61 = 0;
    int flagR20 = 0;
    int flagR19 = 0;

    // Gate-bit ladder over the flag word. Kept as three separate masked
    // temps (bit6, bit13, bit9-record-test) so MWCC cannot fold them into a
    // single andis. like retail never does.
    u32 mA = flags & 0x02000000;
    u32 mB = flags & 0x00040000;
    int t9 = (flags & 0x00400000) != 0;
    u32 gate69 = ((mA | (flags & 0x00400000)) != 0) ? 1 : 0;
    u32 gate13 = (mB != 0) ? 1 : 0;
    u8 eligible = 1;
    {
        int cond = 1;
        if (!t9 && gate13 == 0) {
            cond = 0;
        }
        if (cond == 0 && gate69 == 0) {
            eligible = 0;
        }
    }
    u8 b65 = (flags & 0x40) == 0 ? 1 : 0;
    int gateBits = ((flags & 0x80000) | (flags & 0x4)) != 0 ? 1 : 0;

    cf::CfGameManager* gm = cf::CfGameManager::getInstance();
    u32 sp68 = cf::CfGameManager::isSceneActive();
    u32 sp6C = gm->isSceneReadyForInput();

    if (arg == 0 || !arg->CfObject_isMoveActiveNow()) {
        return 0;
    }
    if ((gmGameFlags & 0x80) == 0) {   // retail reloads the flag word here
        return 0;
    }
    if (gateBits != 0) {
        return 0;
    }

    int count = 0;
    reslist<cf::CfObject*>* list = getReslistBC8();
    reslist<cf::CfObject*>::iterator node = list->begin();
    ml::CVec3 accum;
    accum.setZero();
    u8 b60 = 0;

    // A running chain attack suppresses acquisition candidates.
    if (cf::CBattleManager::getInstance() != 0) {
        b60 = cf::CBattleManager::getInstance()->isChainActive();
    }

    // Optional payload refresh: copy an oversized 0x803-byte span seeded with
    // the child record's leading word.
    cf::CfObjectActor* rec = MapFx_ResolveOwner(arg);
    s32 statusObj;
    if (rec != 0) {
        u32 word = *rec->cf::CActorState::unk4->getStateData();
        statusObj = testActorStatus(rec, &word, 0x803);
    } else {
        statusObj = 0;
    }

    float minDistSq = 1e+07f;
    u32 inEventRange = cf::CfGameManager::isPlayerInEventRange(0);
    cf::CfObjectColl* bestObj = 0;
    int found = 0;

    while (node != list->end()) {
        cf::CfObjectColl* item = static_cast<cf::CfObjectColl*>(*node);
        if ((item->unk64 & 0x4000) == 0) {
            ml::CVec3 pos = *item->CfObject_getPosVector();
            int keep = 1;
            s32 t = item->field_0x94;
            if (t == 4) {
                if (inEventRange == 0) {
                    keep = 0;
                }
            } else if (t == 5) {
                keep = 0;
                if ((u16)item->field_0x9C == 1) {
                    if (CollObjLoadResourceTimed(item, arg, 0, 0.0f)) {
                        minDistSq = 0.0f;
                        bestObj = item;
                        found = 1;
                        flagR19 = 1;
                    } else {
                        if (statusObj == 0 && CollObjLoadResourceTimed(item, arg, 0, 75.0f)) {
                            ml::CVec3 diff = *arg->CfObject_getPosVector() - *item->CfObject_getPosVector();
                            // Horizontal (XZ) distance: y is never squared.
                            float d = diff.z * diff.z + diff.x * diff.x;
                            if (d < minDistSq) {
                                minDistSq = d;
                                bestObj = item;
                            }
                        }
                        if (statusObj == 0 && CollObjLoadResourceTimed(item, arg, 0, 10.0f)) {
                            if (eligible == 0 && sp6C != 0) {
                                flagR19 = 1;
                            }
                        }
                    }
                }
            }
            if (b60 != 0) {
                keep = 0;
            }
            // Retail issues this probe even when the candidate is rejected.
            int ab = CollObjLoadResourceTimed(item, arg, 0, 0.0f);
            if (keep != 0 && ab != 0) {
                b64 = 1;
                u32 f9c = item->field_0x9C;
                s32 ty = item->field_0x94;
                if (ty == 3) {
                    if (eligible == 0) {
                        cf::CfGameManager::func_8008372C(
                            item->mNames[0].c_str(), item->mNames[1].c_str(), item->field_0x74);
                    }
                    b62 = 1;
                }
                ty = item->field_0x94;
                if (ty == 4 && eligible == 0 && sp68 == 0 && inEventRange != 0 && found == 0) {
                    if ((item->mFlags68 & 0x80000) == 0) {
                        item->mFlags68 |= 0x80000;
                        if ((item->field_0x158 & 0x300) == 0) {
                            CtrlRemote_SetSharedBit(0x3f, f9c >> 16);
                        }
                        if (CollObjTestResIdReady(item) != 0) {
                            UIWin_Create44EE4Win(f9c >> 16, 1);
                        } else {
                            CollObjSetResIdReady(item, 1);
                            if ((item->field_0x158 & 0x200) != 0) {
                                // Sequence-counter ladders (ids 0x61/0x66).
                                u32 n = cf::CfGameManager::getEventValue40(0x61) + 1;
                                cf::CfGameManager::setEventManagerValue(0x61, n);
                                if (n == 1) {
                                    cf::CfGameManager::queueEventId(0x61);
                                } else if (n == 0xa) {
                                    cf::CfGameManager::queueEventId(0x62);
                                } else if (n == 0x28) {
                                    cf::CfGameManager::queueEventId(0x63);
                                } else if (n == 0x50) {
                                    cf::CfGameManager::queueEventId(0x64);
                                } else if (n == 0x96) {
                                    cf::CfGameManager::queueEventId(0x65);
                                }
                                if ((item->field_0x158 & 0x400) != 0) {
                                    n = cf::CfGameManager::getEventValue40(0x66) + 1;
                                    cf::CfGameManager::setEventManagerValue(0x66, n);
                                    if (n == 1) {
                                        cf::CfGameManager::queueEventId(0x66);
                                    } else if (n == 6) {
                                        cf::CfGameManager::queueEventId(0x67);
                                    } else if (n == 0xc) {
                                        cf::CfGameManager::queueEventId(0x68);
                                    }
                                }
                            }
                        }
                    }
                    b61 = 1;
                    cf::CfGameManager::setEventCounterA(f9c >> 16);
                } else if (f9c != 0) {
                    u32 lo = (f9c >> 20) & 0x7f;
                    u32 hi = (f9c >> 10) & 0x3ff;
                    u32 id = f9c & 0x3ff;
                    if (ty == 2) {
                        cf::CfGameManager::toggleFlag10(lo, hi, id);
                        flagR20 = 1;
                    } else if (ty == 0) {
                        if (gate69 == 0 && gate13 == 0 &&
                            (gmGameFlags & 0x400) == 0 &&
                            flagR20 == 0 && flagR19 == 0 &&
                            (gmGameFlags & 0x40) == 0) {
                            CfRes_runUpdatePipeline();
                            cf::CfGameManager::clearGlobalState(lo, hi, 0);
                            b63 = 1;
                        }
                    } else if (ty == 1) {
                        if (gate69 == 0 && gate13 == 0) {
                            ml::CVec3 out30;
                            CollObjLerpVecPair(&out30, item);
                            float fv = item->field_0x148;
                            cf::CfGameManager::queueSceneEventB(
                                lo, hi, &out30, item->mNames[0].c_str(), fv);
                        }
                    } else if (ty == 6) {
                        if (gate69 == 0 && gate13 == 0) {
                            reslist<cf::CfObject*>* lst = getReslistC08();
                            int found = 0;
                            // Quirk: retail passes each node's payload as the
                            // probe's second argument on this path.
                            for (reslist<cf::CfObject*>::iterator n2 = lst->begin(); n2 != lst->end(); ++n2) {
                                if (CollObjLoadResourceTimed(item, *n2, 0, 0.0f)) {
                                    found = 1;
                                    break;
                                }
                            }
                            if (!found && (gmGameFlags & 0x400) == 0) {
                                ml::CVec3 out24;
                                CollObjLerpVecPair(&out24, item);
                                float fv = item->field_0x148;
                                cf::CfGameManager::queueSceneEventC(
                                    lo, hi, &out24, item->mNames[0].c_str(),
                                    item->field_0x15C, item->field_0x15A, item->field_0x160, item->field_0x15E,
                                    fv);
                            }
                        }
                    }
                } else {
                    if ((item->mFlags68 & 0x10000) != 0) {
                        count++;
                        accum += pos;
                    }
                }
            } else {
                // Rejected candidate: type-4 objects get their trigger bits
                // masked down to 0x700000 (bits 16-18 kept).
                if (item->field_0x94 == 4 && ab == 0) {
                    item->mFlags68 &= 0x700000;
                }
            }
        }
        ++node;
    }

    if (count > 0) {
        // Move the acquirer to the centroid of the flagged objects.
        accum /= (float)count;
        arg->CfObject_syncMoveTarget(&accum);
    }

    int fired = 0;
    if (b63 == 0 && eligible == 0 && sp6C != 0 && bestObj != 0) {
        gm->func_8008360C();
        fired = 1;
    }
    if (fired == 0) {
        // Retail masks the word down to bits 9-11 rather than clearing one.
        gmPauseFlags = gmPauseFlags & 0xe00;
    }
    if (b61 == 0 && eligible == 0 && sp68 == 0) {
        cf::CfGameManager::setEventCounterA(0);
    }
    if (b63 == 0) {
        gmGameFlags = gmGameFlags & 0x38000000;
    }
    if (flagR20 == 0) {
        gmGameFlags = gmGameFlags & 0x1c000000;
    }
    if (b62 == 0) {
        gm->clearFieldFlagsA();
    if (b65 != 0) {
        gmGameFlags |= 8;
    }
    }
    return b64;
}

// us-800b98e0 - scanBattleObjects
// Timer accumulator + world scan. Lapses to 1 once the shared accumulator
// passes its threshold; otherwise walks the object list: objects near the
// player (or failing their status gates with <4 processed) return 0.
s32 gflagGateMask8();
s32 scanBattleObjects() {
    extern float sReslistGaugeA;
    s32 mgr = gflagGateMask8();
    // Retail expands the getInstance singleton-init sequence inline here.
    UnkClass_805764CC* inst = UnkClass_805764CC::getInstance();
    // Bit 25 of the shared event-flag word gates the pause shortcut.
    if ((gmPauseFlags & 0x40) != 0 && mgr == 0 && (s16)inst->field_0xD10 == 0) {
        return 1;
    }
    float dt = CfT_PlayRateGet();
    float accum = sFieldResetFloat + dt;
    sFieldResetFloat = accum;
    if (accum > 180.0f) {
        return 1;
    }
    if (inst->field_0xCA0 != 0) {
        inst->field_0xCA0->UpdatePartyState(sReslistGaugeA);
    }
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    reslist<cf::CfObject*>* list = getReslistB48();
    float maxDistSq = 5640.01f;
    float maxY = 15.0f;
    s32 processed = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* obj = getEffOwner__(*it);
        if (obj != 0) {
            processed++;
            u32 flags68 = obj->mFlags68;
            // Bits 25/26 of the object status word suppress this scan.
            if ((flags68 & 0x40) == 0 && (flags68 & 0x20) == 0 &&
                obj->CfObject_isMoveActiveNow() == 0) {
                // Type cascade over unk15F0 (values 4..8 keep the flags
                // set; anything else clears them stage by stage).
                s32 v = obj->unk15F0;
                int nearOk = 1;
                int c = 1;
                int b = 1;
                int a = 1;
                if (v != 4 && v != 5) {
                    a = 0;
                }
                if (a == 0 && v != 6) {
                    b = 0;
                }
                if (b == 0 && v != 7) {
                    c = 0;
                }
                if (c == 0 && v != 8) {
                    nearOk = 0;
                }
                if (nearOk != 0) {
                    // Proximity check against the player's position:
                    // horizontal (x/z) distance plus an absolute-Y gate.
                    if (player != 0) {
                        ml::CVec3 delta = *player->CfObject_getPosVector() - *obj->CfObject_getPosVector();
                        if (delta.z * delta.z + delta.x * delta.x > maxDistSq) {
                            continue;
                        }
                        if ((float)__fabs((double)delta.y) > maxY) {
                            continue;
                        }
                        // Within range of the player: retail returns 0.
                        return 0;
                    }
                } else if (obj->CfObject_forwardSubObject() == 0 &&
                           (obj->field_0x6C & 0x2) == 0 &&
                           (obj->mFlags68 & 0x00100000) != 0 &&
                           (obj->field_0x6C & 0x1) != 0 &&
                           obj->CfObject_checkSubReady() == 0 && obj->mTarget[0] == 0 &&
                           processed < 4) {
                    // Object passed its status gates with few processed:
                    // retail returns 0 here as well.
                    return 0;
                }
            }
        }
    }
    return 1;
}



// Bit/word accessors over the shared manager and object layouts.
int cf::CfObject::testObj64bit9() { return (unk64 >> 9) & 1; }
int cf::CfObject::testFlag64b3() { return (unk64 >> 3) & 1; }
int cf::CfObject::testObj64bit5() { return (unk64 >> 5) & 1; }
int cf::CfObject::testObj64bit6() { return (unk64 >> 6) & 1; }
int cf::CfObject::testObj64bit14() { return (unk64 >> 14) & 1; }
int cf::CfObject::testObj64bit16() { return (unk64 >> 16) & 1; }
int cf::CfObject::testObj64bit26() { return (unk64 >> 26) & 1; }
int cf::CfObject::testObj68bit6() { return (mFlags68 >> 6) & 1; }
u32 CGimmickGlobal::testFlag15() {
    return (mFlags >> 15) & 1;
}
void setFieldD08Hi(UnkClass_805764CC* mgr) {
    mgr->field_0xD08 = 0x10000;
}
void cf::CfObject::orObj6Cmask(u32 mask) {
    field_0x6C |= mask;
}
void cf::CfObject::orObj68bit6() {
    mFlags68 |= 0x40;
}
void cf::CfObject::orObj68bits5_6() {
    mFlags68 |= 0x60;
}
u32 UnkClass_800B0AD8::workBufSize() {
    return unkB04;
}
void clearFixStrBuf(ml::FixStr<64>* str) {
    str->clear();
}
SortEntryF* SpeedSortBuffer::end() {
    return mRecords + mCount;
}
u32& SpeedIdBuffer::operator[](u32 index) {
    return mItems[index];
}
int cmpFloatAt4(const void* a, const void* b) {
    return ((const float*)a)[1] < ((const float*)b)[1];
}

int scaleAboveZero() {
    return gmFieldCountdown > ml::epsilon;
}

// Singleton reslist addressors and first-item helpers.
reslist<cf::CfObject*>* getReslistB48() { return &getInstance()->field_0xB48; }
reslist<cf::CfObject*>* getReslistB68() { return &getInstance()->field_0xB68; }
reslist<cf::CfObject*>* getReslistB88() { return &getInstance()->field_0xB88; }
reslist<cf::CfObject*>* getReslistBE8() { return &getInstance()->field_0xBE8; }
reslist<cf::CfObject*>* getReslistBC8() { return &getInstance()->field_0xBC8; }
cf::CfObject* resetMgrReslist() { return reslistFirstItem(&getInstance()->mObjList); }
cf::CfObject* firstReslistB28() { return reslistFirstItem(&getInstance()->field_0xB28); }
cf::CfObject* firstReslistB48() { return reslistFirstItem(&getInstance()->field_0xB48); }
cf::CfObject* firstReslistB68() { return reslistFirstItem(&getInstance()->field_0xB68); }
cf::CfObject* firstReslistB88() { return reslistFirstItem(&getInstance()->field_0xB88); }
cf::CfObject* firstReslistBE8() { return reslistFirstItem(&getInstance()->field_0xBE8); }
cf::CfObject* firstReslistBC8() { return reslistFirstItem(&getInstance()->field_0xBC8); }
cf::CfObject* firstReslistC08() { return reslistFirstItem(&getInstance()->field_0xC08); }
cf::CfObject* firstReslistBA8() { return reslistFirstItem(&getInstance()->field_0xBA8); }
cf::CfObject* insertReslistB88(cf::CfObject* obj) {
    UnkClass_805764CC* mgr = getInstance();
    return reslistFindObj(&mgr->field_0xB88, obj);
}

// Drop every entry holding obj from a CfObject* pool list.
void unlinkMatchingNode(reslist<cf::CfObject*>* list, cf::CfObject* obj) {
    unlinkNodesByKey(list, obj);
}
int cf::CfObject::testObj68mask(u32 mask) {
    return (mFlags68 & mask) != 0;
}
void SpeedSortBuffer::push_back(const SortEntryF& rec) {
    mRecords[mCount++] = rec;
}

u32 getGlobalU32_40F4() {
    return (u32)::cf::CfBdat::spItmWpnListFileData;
}

// Fill the C28 reslist
void UnkClass_805764CC::fillReslistC28(int id) {
    field_0xC28.clear();

    for (reslist<cf::CfObject*>::iterator it = field_0xBC8.begin(); it != field_0xBC8.end(); ++it) {
        cf::CfObject* data = *it;
        cf::CfObjectModel* payload = static_cast<cf::CfObjectModel*>(data);
        s32 type = payload->field_0x94;
        if (type == 5 && id == (u16)payload->field_0x9C) {
            poolInsertThunk(&field_0xC28, data);
        }
    }
}




// --- retail catalog helpers emitted at their own text addresses ---

// us-800b13a4 - UnkClass_800B0AD8::UnkClass_800B0AD8()
UnkClass_800B0AD8::UnkClass_800B0AD8() {
    unkB04 = 0x2be;
    unkAF8 = mRing;
    unkB00 = 0;
    unkAFC = 0;
}

// us-800b4648 - mask test over the object flag word.
int cf::CfObject::testObj6Cmask(u32 mask) {
    return (field_0x6C & mask) != 0;
}

// us-800b7414 - refresh the two proximity lists from the tracked target.
void refreshCamItems(UnkClass_805764CC* mgr) {
    if (gflagHasMask(4) == 0) return;
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    cf::CfGameManager::updatePlayerContainers(0);
    cf::CfObject* partner = findObjectById(mgr->field_0xCF4);
    float limit = mgr->field_0xCF8;
    if (partner != 0) {
        mgr->applyProximitySpeed(partner, &mgr->field_0xB48, 1, limit);
        mgr->applyProximitySpeed(partner, &mgr->field_0xB68, 1, limit);
    }
}

// us-800b9bd0/us-800b9c5c/us-800b9c80/us-800b9ca4 - one-line manager calls.
void gmCallInit1120() { getInstance()->buildSingleton(); }
void gmCallNopA() { getInstance()->factoryEventNopA(); }
void gmCallNopB() { getInstance()->factoryEventNopB(); }
void gmCallInit1954() { getInstance()->clearAllReslists(); }

// us-800b9e40 - pack the two ids then spawn the object.
cf::CfObjectMap* gmSpawnAfterAA2(u32 first, u32 second) {
    return spawnObjFromRes(Tok_Pack08(first, second));
}

// us-800ba1e4 - broadcast the red-mono flag to every enumerated model.
void setMonoFlag(u32 enable) {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x408, 0);
    for (u32 i = 0; i < holder.get()->getObjCount(); i++) {
        cf::CfObject* obj = findObjectById(holder.get()->getObjectIdAt(i));
        cf::CfObjectModel* model = dynamic_cast<cf::CfObjectModel*>(obj);
        if (model != 0) {
            model->CfObjectModel_setMono(enable);
        }
    }
}
// us-800ba2a0
u32 cf::CfObjEnumList::getObjCount() { return mObjList.mCount; }
