// Auto-scaffolded catalog TU for kyoshin/code_801F3BE0
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGimmickSaveOff.hpp"
#include "kyoshin/cf/CfGimmickItem.hpp"
#include "kyoshin/cf/CfGimmickLock.hpp"
#include "kyoshin/cf/CfGimmickJump.hpp"
#include "kyoshin/cf/CfGimmickWarp.hpp"
#include "kyoshin/cf/CfGimmickElv.hpp"
#include "kyoshin/cf/CfGimmickEne.hpp"
#include "kyoshin/cf/CfGimmickObject.hpp"

#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"

// ---------------------------------------------------------------------------
// Singleton gimmick container (the object getUnk80664658() returns; see
// cf/CfGimmick.hpp for the shared CfGimmickGlobal subset used by other TUs).
// ---------------------------------------------------------------------------

// Singleton instance (retail .sbss). Global-scope name - no extern "C" needed
// (MWCC does not mangle global variable names).
CGimmickGlobal* spGimmickGlobal; // name-guess: TU-private singleton returned by getUnk80664658 (retail .sbss 0x80664658)

// Teardown / spawn helpers used by the lifecycle functions below.
// CfGimmick_InitPartyGlobals resets the shared CfGimmick state globals (CfGimmick.cpp).
void CfGimmick_InitPartyGlobals();
// CBdat table helpers: prepare table, first row index, row count.


// Heap-handle query used as the allocation region for spawned gimmicks.
u32 CfRes_getAllocHandle();
// Bdat table pointers for the lock / elevator / warp tables (sda21 globals).
#include "kyoshin/cf/CfBdat.hpp"  // cf::CfBdat file-data pointers
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "monolib/coli/code_804B59C8.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
// Bdat table pointers for the object / jump / item / enemy tables (sda21
// globals). u8* opaque buffers (no void* in this TU's imports).

// CfGimmick ctors for the remaining gimmick types. These are C-linkage retail
// names (no C++ mangling markers; the defining TUs emit them with extern "C"
// and their recovered u16 row signatures are not byte-matched yet), so they
// are declared with C linkage here to keep the call relocs on the retail
// names. The row is passed untruncated (32-bit) like the retail call sites.

// CfGimmick shared bdat-row reset (CfGimmick.cpp): stores the row into a
// global state slot.
void CfGimmick_SetGlobalB8Value(u32 value);


CGimmickGlobal* getUnk80664658(void) {
    return spGimmickGlobal;
}

// Constructor: register the singleton and clear the load-state fields.
CGimmickGlobal::CGimmickGlobal() {
    spGimmickGlobal = this;
    mGimmickCount = 0;
    field_0x21C = 0.0f;
    field_0x218 = 0;
    mFlags = 0;
}

// Shared by the destructor and spawnAll (inlined in both): reset the state and
// delete every gimmick.
inline void CGimmickGlobal::releaseAll() {
    mFlags = 0;
    field_0x200 = 0;
    field_0x21C = 0.0f;
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g == NULL)
            continue;
        delete g;
        mGimmicks[i] = NULL;
    }
    mGimmickCount = 0;
    field_0x218 = 0;
    field_0x210 = 0;
    CfGimmick_InitPartyGlobals();
}

// Destructor: same teardown as teardownAll, then unregisters the singleton.
CGimmickGlobal::~CGimmickGlobal() {
    releaseAll();
    spGimmickGlobal = 0;
}

// spawnAll: (re)initialize the gimmick container. Tears down every stored
// gimmick (dispatch slot 0x08 with 1) and resets the counters/state, then
// re-spawns the object/lock/elevator/warp/jump/item families from their bdat
// tables in order, stopping at the first failure. The save-off family is
// spawned inline from ::cf::CfBdat::spCurGimSvOffFileData (0x88-byte objects); the enemy family
// (spawnEnemies) runs only when every other family fit in the 0x80 slots.
void CGimmickGlobal::spawnAll() {
    releaseAll();
    if (!spawnObjects())
        return;
    if (!spawnLocks())
        return;
    if (!spawnElevators())
        return;
    if (!spawnWarps())
        return;
    if (!spawnJumps())
        return;
    if (!spawnItems())
        return;
    if (!spawnSaveOffs())
        return;
    spawnEnemies();
}

// spawnObjects: spawn the object gimmicks from the object bdat table. The
// shared state reset runs first (0 on the empty-table path, row-1 otherwise)
// and the ctor registers each object into the tail of the container via the
// (row, &mGimmicks[count0], count-count0, column-buf) argument bundle.
bool CGimmickGlobal::spawnObjects() {
    field_0x208 = 0;
    u8* bdat = (u8*)::cf::CfBdat::spCurGimListFileData;
    if (bdat == NULL) {
        CfGimmick_SetGlobalB8Value(0);
        return true;
    }
    mFlags |= 0x100;
    Bdat_GetTable_AA34();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    u32 buf[8];
    memset(buf, 0, sizeof(buf));
    CfGimmick_SetGlobalB8Value(row - 1);
    s32 count0 = mGimmickCount;
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickObject(
            row, (cf::CfGimmickObject**)&mGimmicks[count0],
            mGimmickCount - count0, buf);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80) {
            field_0x208 = mGimmickCount;
            return false;
        }
        row++;
    }
    field_0x208 = mGimmickCount;
    return true;
}

// spawnLocks: spawn the lock gimmicks from the lock bdat table. Returns
// false if the 0x80-slot container fills up mid-spawn.
bool CGimmickGlobal::spawnLocks() {
    u8* bdat = (u8*)::cf::CfBdat::spCurFieldLockFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x200;
    Bdat_GetTable_AA34();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickLock(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

// spawnElevators: spawn the elevator gimmicks from the elevator bdat table;
// same shape as spawnLocks with the 0x400 flag and 0x1d8-byte objects.
bool CGimmickGlobal::spawnElevators() {
    u8* bdat = (u8*)::cf::CfBdat::spCurElvGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x400;
    Bdat_GetTable_AA34();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickElv(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

// spawnWarps: spawn the warp gimmicks from the warp bdat table; same shape
// as spawnLocks with the 0x800 flag and 0x10c-byte objects.
bool CGimmickGlobal::spawnWarps() {
    u8* bdat = (u8*)::cf::CfBdat::spCurWarpGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x800;
    Bdat_GetTable_AA34();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickWarp(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

// spawnJumps: spawn the jump gimmicks from the jump bdat table; same
// shape as spawnLocks with the 0x1000 flag and 0x170-byte objects.
bool CGimmickGlobal::spawnJumps() {
    u8* bdat = (u8*)::cf::CfBdat::spCurJumpGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x1000;
    Bdat_GetTable_AA34();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickJump(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

// spawnItems: spawn the item gimmicks from the item bdat table; same shape
// as spawnLocks with the 0x2000 flag and 0xa4-byte objects.
bool CGimmickGlobal::spawnItems() {
    u8* bdat = (u8*)::cf::CfBdat::spCurItemGmFileData;  // item bdat table (CfGimmickItem.hpp)
    if (bdat == NULL)
        return true;
    mFlags |= 0x2000;
    Bdat_GetTable_AA34();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickItem(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

// spawnSaveOffs: spawn the save-point gimmicks from the save-off bdat table.
// Retail only has the copy inlined into spawnAll.
inline bool CGimmickGlobal::spawnSaveOffs() {
    u8* bdat = (u8*)::cf::CfBdat::spCurGimSvOffFileData;
    if (bdat == NULL)
        return true;
    Bdat_GetTable_AA34();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickSaveOff(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

// spawnEnemies: spawn the enemy gimmicks from the enemy bdat table. When the
// table is non-empty the enemy run window [0x200, 0x204) is opened at the
// current count; it is re-closed at the final count on both exit paths.
bool CGimmickGlobal::spawnEnemies() {
    u8* bdat = (u8*)::cf::CfBdat::spCurGimEneFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x4000;
    Bdat_GetTable_AA34();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    if (n != 0) {
        mFlags |= 0x4;
        field_0x200 = mGimmickCount;
        field_0x204 = mGimmickCount;
    }
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickEne(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80) {
            field_0x204 = mGimmickCount;
            return false;
        }
        row++;
    }
    field_0x204 = mGimmickCount;
    return true;
}

// teardownAll: teardown the gimmick container. Flags and the iteration
// window are reset first, then every stored gimmick's teardown slot (retail
// vtable + 0x08) is invoked with 1 and the slot cleared, then the shared
// state reset helper runs.
void CGimmickGlobal::teardownAll() {
    mFlags = 0;
    field_0x200 = 0;
    field_0x21C = 0.0f;
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g == NULL)
            continue;
        delete g;
        mGimmicks[i] = NULL;
    }
    mGimmickCount = 0;
    field_0x218 = 0;
    field_0x210 = 0;
    CfGimmick_InitPartyGlobals();
}

// Hand `value` to every gimmick's effect.
inline void CGimmickGlobal::pushRefreshValue(f32 value) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        mGimmicks[i]->PushRefreshValue(value);
    }
}

// Per-frame update of every gimmick.
inline void CGimmickGlobal::updateGimmicks() {
    for (s32 i = 0; i < mGimmickCount; i++) {
        mGimmicks[i]->CfGimmick_Update();
    }
}

// Per-frame update of the container: refresh the party anchor, run the pause /
// event gates, tick every gimmick and probe the scene for a nearby target.
void CGimmickGlobal::updateGlobal() {
    clearFlag(0x003F804A);
    CfGimmick_UpdatePartyAnchorState(static_cast<const cf::CfObjectPoint*>(field_0x218), isFlag(0x01000000),
                                     isFlag(0x02000000));
    clearFlag(0x03000000);
    if (field_0x218 != NULL) {
        setFlag(0x04000000);
        field_0x21C = 10.0f;
    }
    field_0x218 = NULL;
    if (isFlag(0x04000000)) {
        field_0x21C -= gmScene->getFrameDelta();
        if (field_0x21C <= 0.0f) {
            clearFlag(0x04000000);
        }
    }

    if (gmGameFlags & 0x04000000) {
        if (!isFlag(0x08000000)) {
            setFlag(0x08000000);
            pushRefreshValue(0.0f);
        }
        return;
    }
    if (isFlag(0x08000000)) {
        clearFlag(0x08000000);
        pushRefreshValue(1.0f);
    }
    if (isFlag(0x1)) {
        return;
    }

    if (gmGameFlags & 0xABA40000) {
        u32 flags = mFlags;
        clearFlag(0x00C00000);
        if (!(flags & 0x10)) {
            setFlag(0x10);
            for (s32 i = 0; i < mGimmickCount; i++) {
                cf::CfGimmick* g = mGimmicks[i];
                if (g->field_82 == 3 || g->field_82 == 4 || g->field_82 == 5) {
                    g->StopManagedSound();
                }
            }
        }
        for (s32 i = 0; i < mGimmickCount; i++) {
            if (mGimmicks[i]->field_66 & 0x8000) {
                mGimmicks[i]->CfGimmick_Update();
            }
        }
        setVisionResumeDist(1.0f);
    } else {
        clearFlag(0x10);
        updateGimmicks();
        if (CamEvtGetFl46()) {
            setFlag(0x000C0042);
            setFlag(0x001E0000);
            if (isFlag(0x00400000)) {
                clearFlag(0x00400000);
                setFlag(0x00800000);
                CfGimmick_ApplyPartyMoveSpeed(0.0f);
            }
        } else if (isFlag(0x00800000)) {
            clearFlag(0x00800000);
            CfGimmick_ApplyPartyMoveSpeedGated(0.0f);
        }
        if (isFlag(0x40)) {
            setVisionResumeDist(0.0f);
        } else {
            setVisionResumeDist(1.0f);
        }
        if (isFlag(0x400)) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != NULL) {
                // Query with the gimmicks' own seen-bit table swapped in.
                u32 savedBits[10];
                u32* seenBits = Coli_GetWorkBase_5A70();
                memcpy(savedBits, seenBits, sizeof(savedBits));
                memcpy(seenBits, gGimmickPartySlotState, sizeof(savedBits));
                sColiQueryState.linkedMatrixFlag = 0;
                if (ScnRes_RegPassSelect_E2E8(player->CfObject_getPosVector(), 0x44A05, 0, 0, 3.5f) &&
                    ScnRes_AnyEntryValued_E5C8()) {
                    setFlag(0x8);
                }
                sColiQueryState.linkedMatrixFlag = 1;
                memcpy(seenBits, savedBits, sizeof(savedBits));
            }
        }
    }

    float rate = gGimmickMoveRateScale;
    if (1.0f != rate) {
        CTaskLOD::updateLODFrame(rate * CTaskLOD::getLODScale());
    }
}

void cf::CfGimmick::CfGimmick_Update() {}

// setVisionResumeDist: enable/disable the vision-fusion resume distance. Passing
// 0.0f sets the 0x20 flag; any other value clears it (and is a no-op when the
// flag is already clear). While enabled, every gimmick-list battle object and
// every player gets the value pushed into its vtable slot 0x5C4, gated on the
// testActorStatus actor-id check (flag 3).
void CGimmickGlobal::setVisionResumeDist(f32 value) {
    if (0.0f == value) {
        mFlags |= 0x20;
    } else {
        if (!isFlag(0x20))
            return;
        clearFlag(0x20);
    }
    reslist<cf::CfObject*>* list = getReslistB48();
    cf::CfObjectActor* obj;
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        obj = static_cast<cf::CfObjectActor*>(*it);
        u32 local = *obj->cf::CActorState::unk4->getStateData();
        if (testActorStatus(obj, &local, 3) == 0)
            obj->CfObject_pushRefreshValue(value);
        ++it;
    }
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player)
            player->CfObject_pushRefreshValue(value);
    }
}

// Dispatch slot 0x14 on every eligible (state bit 15) gimmick whose bdat row
// id matches.
void CGimmickGlobal::dispatch14ByRow(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if ((g->field_66 & 0x8000) && id == g->field_64)
            g->setBusyBit();
    }
}

void cf::CfGimmick::setBusyBit() {}

// Dispatch slot 0x18 on every eligible (state bit 15) gimmick whose bdat row
// id matches.
void CGimmickGlobal::dispatch18ByRow(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if ((g->field_66 & 0x8000) && id == g->field_64)
            g->clearStepBits();
    }
}

void cf::CfGimmick::clearStepBits() {}

// Dispatch slot 0x1C on the type-1 gimmick whose bdat row id matches.
void CGimmickGlobal::dispatch1CType1(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g->field_82 == 1 && id == g->field_64)
            g->finishStep();
    }
}

void cf::CfGimmick::finishStep() {}

// Look up the type-3 (elevator) gimmick with the given bdat row id and toggle
// its LOD visibility (tail-call into CfGimmickElv::setLodVisible).
void CGimmickGlobal::toggleElevatorLod(s32 id, int show) {
    cf::CfGimmick* g;
    s32 i;
    for (i = 0; i < mGimmickCount; i++) {
        g = mGimmicks[i];
        if (g->field_82 == 3 && id == g->field_64) {
            return ((cf::CfGimmickElv*)mGimmicks[i])->setLodVisible(show);
        }
    }
}

// Deactivate every type-2 (lock) gimmick in the container.
void CGimmickGlobal::deactivateLocks() {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g->field_82 == 2)
            ((cf::CfGimmickLock*)g)->clearBinding();
    }
}

// Bind an actor to the enemy (type-7) gimmicks in the [0x200, 0x204) range;
// iteration stops at the first non-enemy gimmick.
void CGimmickGlobal::bindEnemyActor(cf::CfObjectEne* actor) {
    if (mFlags & 0x4) {
        for (s32 i = field_0x200; i < field_0x204; i++) {
            cf::CfGimmick* g = mGimmicks[i];
            if (g->field_82 != 7)
                break;
            ((cf::CfGimmickEne*)g)->bindActor(actor);
        }
    }
}

// Unbind the actor from the enemy (type-7) gimmicks starting at field_0x200;
// iteration stops at the first non-enemy gimmick.
void CGimmickGlobal::unbindEnemyActor(cf::CfObjectEne* actor) {
    if (mFlags & 0x4) {
        for (s32 i = field_0x200; i < mGimmickCount; i++) {
            cf::CfGimmick* g = mGimmicks[i];
            if (g->field_82 != 7)
                break;
            ((cf::CfGimmickEne*)g)->unbindActor(actor);
        }
    }
}

// Find the gimmick whose bdat row id matches and return its base position;
// falls back to a zero vector.
const ml::CVec3* CGimmickGlobal::findPosByRow(s32 id) const {
    if (mFlags & 0x100) {
        for (s32 i = 0; i < field_0x208; i++) {
            cf::CfGimmick* g = mGimmicks[i];
            if (id == g->field_64)
                return &mGimmicks[i]->field_04;
        }
    }
    ml::CVec3 zero(0.0f, 0.0f, 0.0f);
    return &zero;
}

// Probe every type-2 (lock) gimmick; return 1 as soon as one accepts the id.
int CGimmickGlobal::probeLockAccept(const ml::CVec3* pos) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g->field_82 == 2 && ((cf::CfGimmickLock*)g)->dispatchState((void*)pos))
            return 1;
    }
    return 0;
}
