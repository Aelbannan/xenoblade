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

CGimmickGlobal* spGimmickGlobal; // name-guess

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


// CfGimmick shared bdat-row reset (CfGimmick.cpp): stores the row into a
// global state slot.
void CfGimmick_SetRowOffset(u32 value);


CGimmickGlobal* getGimmickGlobal(void) {
    return spGimmickGlobal;
}

// Constructor: register the singleton and clear the load-state fields.
CGimmickGlobal::CGimmickGlobal() {
    spGimmickGlobal = this;
    mGimmickCount = 0;
    mTouchTimer = 0.0f;
    mTouchedObject = 0;
    mFlags = 0;
}

// Shared by the destructor and spawnAll (inlined in both): reset the state and
// delete every gimmick.
inline void CGimmickGlobal::releaseAll() {
    mFlags = 0;
    mEneBegin = 0;
    mTouchTimer = 0.0f;
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g == NULL)
            continue;
        delete g;
        mGimmicks[i] = NULL;
    }
    mGimmickCount = 0;
    mTouchedObject = 0;
    mWeatherArea = 0;
    CfGimmick_InitPartyGlobals();
}

// Destructor: same teardown as teardownAll, then unregisters the singleton.
CGimmickGlobal::~CGimmickGlobal() {
    releaseAll();
    spGimmickGlobal = 0;
}

// (re)initialize the gimmick container. Tears down every stored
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

// Spawn the object gimmicks from the object bdat table. The
// shared state reset runs first (0 on the empty-table path, row-1 otherwise)
// and the ctor registers each object into the tail of the container via the
// (row, &mGimmicks[count0], count-count0, column-buf) argument bundle.
bool CGimmickGlobal::spawnObjects() {
    mObjectCount = 0;
    BdatHeader* bdat = ::cf::CfBdat::spCurGimListFileData;
    if (bdat == NULL) {
        CfGimmick_SetRowOffset(0);
        return true;
    }
    mFlags |= 0x100;
    CBdat::getInstance();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    u32 buf[8];
    memset(buf, 0, sizeof(buf));
    CfGimmick_SetRowOffset(row - 1);
    s32 count0 = mGimmickCount;
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickObject(
            row, (cf::CfGimmickObject**)&mGimmicks[count0],
            mGimmickCount - count0, buf);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80) {
            mObjectCount = mGimmickCount;
            return false;
        }
        row++;
    }
    mObjectCount = mGimmickCount;
    return true;
}

// Spawn the lock gimmicks from the lock bdat table. Returns
// false if the 0x80-slot container fills up mid-spawn.
bool CGimmickGlobal::spawnLocks() {
    BdatHeader* bdat = ::cf::CfBdat::spCurFieldLockFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x200;
    CBdat::getInstance();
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

// Spawn the elevator gimmicks from the elevator bdat table;
// same shape as spawnLocks with the 0x400 flag and 0x1d8-byte objects.
bool CGimmickGlobal::spawnElevators() {
    BdatHeader* bdat = ::cf::CfBdat::spCurElvGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x400;
    CBdat::getInstance();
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

// Spawn the warp gimmicks from the warp bdat table; same shape
// as spawnLocks with the 0x800 flag and 0x10c-byte objects.
bool CGimmickGlobal::spawnWarps() {
    BdatHeader* bdat = ::cf::CfBdat::spCurWarpGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x800;
    CBdat::getInstance();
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

// Spawn the jump gimmicks from the jump bdat table; same
// shape as spawnLocks with the 0x1000 flag and 0x170-byte objects.
bool CGimmickGlobal::spawnJumps() {
    BdatHeader* bdat = ::cf::CfBdat::spCurJumpGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x1000;
    CBdat::getInstance();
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

// Spawn the item gimmicks from the item bdat table; same shape
// as spawnLocks with the 0x2000 flag and 0xa4-byte objects.
bool CGimmickGlobal::spawnItems() {
    BdatHeader* bdat = ::cf::CfBdat::spCurItemGmFileData;  // item bdat table (CfGimmickItem.hpp)
    if (bdat == NULL)
        return true;
    mFlags |= 0x2000;
    CBdat::getInstance();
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

// Spawn the save-off gimmicks from the save-off bdat table.
// Retail only has the copy inlined into spawnAll.
inline bool CGimmickGlobal::spawnSaveOffs() {
    BdatHeader* bdat = ::cf::CfBdat::spCurGimSvOffFileData;
    if (bdat == NULL)
        return true;
    CBdat::getInstance();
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

// Spawn the enemy gimmicks from the enemy bdat table. When the
// table is non-empty the enemy run window [0x200, 0x204) is opened at the
// current count; it is re-closed at the final count on both exit paths.
bool CGimmickGlobal::spawnEnemies() {
    BdatHeader* bdat = ::cf::CfBdat::spCurGimEneFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x4000;
    CBdat::getInstance();
    u32 row = Bdat_GetRowBase_B41C(bdat);
    s32 n = (s32)Bdat_GetMaxRow_B1EC(bdat);
    if (n != 0) {
        mFlags |= 0x4;
        mEneBegin = mGimmickCount;
        mEneEnd = mGimmickCount;
    }
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (CfRes_getAllocHandle()) cf::CfGimmickEne(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80) {
            mEneEnd = mGimmickCount;
            return false;
        }
        row++;
    }
    mEneEnd = mGimmickCount;
    return true;
}

// Teardown the gimmick container. Flags and the iteration
// window are reset first, then every stored gimmick's teardown slot (retail
// vtable + 0x08) is invoked with 1 and the slot cleared, then the shared
// state reset helper runs.
void CGimmickGlobal::teardownAll() {
    mFlags = 0;
    mEneBegin = 0;
    mTouchTimer = 0.0f;
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g == NULL)
            continue;
        delete g;
        mGimmicks[i] = NULL;
    }
    mGimmickCount = 0;
    mTouchedObject = 0;
    mWeatherArea = 0;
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

// Per-frame update of the container: read the state of the party, run the pause /
// event gates, tick every gimmick and probe the scene for a nearby target.
void CGimmickGlobal::updateGlobal() {
    clearFlag(0x003F804A);
    CfGimmick_UpdatePartyState(static_cast<const cf::CfObjectPoint*>(mTouchedObject), isFlag(0x01000000),
                                     isFlag(0x02000000));
    clearFlag(0x03000000);
    if (mTouchedObject != NULL) {
        setFlag(0x04000000);
        mTouchTimer = 10.0f;
    }
    mTouchedObject = NULL;
    if (isFlag(0x04000000)) {
        mTouchTimer -= gmScene->getFrameDelta();
        if (mTouchTimer <= 0.0f) {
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
                if (g->mGimmickType == cf::CfGimmick::GIMMICK_ELV || g->mGimmickType == cf::CfGimmick::GIMMICK_WARP || g->mGimmickType == cf::CfGimmick::GIMMICK_JUMP) {
                    g->StopManagedSound();
                }
            }
        }
        for (s32 i = 0; i < mGimmickCount; i++) {
            if (mGimmicks[i]->mRectype & 0x8000) {
                mGimmicks[i]->CfGimmick_Update();
            }
        }
        setVisionResumeDist(1.0f);
    } else {
        clearFlag(0x10);
        updateGimmicks();
        if (CamEvtIsResetPending()) {
            setFlag(0x000C0042);
            setFlag(0x001E0000);
            if (isFlag(0x00400000)) {
                clearFlag(0x00400000);
                setFlag(0x00800000);
                CfGimmick_FadeOutParty(0.0f);
            }
        } else if (isFlag(0x00800000)) {
            clearFlag(0x00800000);
            CfGimmick_FadeInParty(0.0f);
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
                memcpy(seenBits, gGimmickLodSeenBits, sizeof(savedBits));
                sColiQueryState.linkedMatrixFlag = 0;
                if (ScnColi_QuerySphere(player->getPosVector(), 0x44A05, 0, 0, 3.5f) &&
                    ScnColi_AnyHitOnVolume()) {
                    setFlag(0x8);
                }
                sColiQueryState.linkedMatrixFlag = 1;
                memcpy(seenBits, savedBits, sizeof(savedBits));
            }
        }
    }

    float rate = gGimmickMoveRateScale;
    if (1.0f != rate) {
        CTaskLOD::setLODPlaySpeed(rate * CTaskLOD::getLODPlaySpeed());
    }
}

void cf::CfGimmick::CfGimmick_Update() {}

// enable/disable the vision-fusion resume distance. Passing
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
    reslist<cf::CfObject*>* list = getEneObjList();
    cf::CfObjectActor* obj;
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        obj = static_cast<cf::CfObjectActor*>(*it);
        if (obj->hasActorStatus(3) == 0)
            obj->setActSpeed(value);
        ++it;
    }
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player)
            player->setActSpeed(value);
    }
}

// Script setGimmick(id, 0): start the gimmicks of row `id` that listen to scripts (rectype 0x8000).
void CGimmickGlobal::startGimmick(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if ((g->mRectype & 0x8000) && id == g->mRowId)
            g->scriptStart();
    }
}

void cf::CfGimmick::scriptStart() {}

// Script setGimmick(id, 1).
void CGimmickGlobal::stopGimmick(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if ((g->mRectype & 0x8000) && id == g->mRowId)
            g->scriptStop();
    }
}

void cf::CfGimmick::scriptStop() {}

// Script setGimmick(id, 2): put the object gimmick of row `id` into its final state.
void CGimmickGlobal::finishGimmick(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g->mGimmickType == cf::CfGimmick::GIMMICK_OBJECT && id == g->mRowId)
            g->scriptFinish();
    }
}

void cf::CfGimmick::scriptFinish() {}

// Script setElvGim: put the lift of row `id` at call point B (`atB`) or A.
void CGimmickGlobal::setElvGim(s32 id, int atB) {
    cf::CfGimmick* g;
    s32 i;
    for (i = 0; i < mGimmickCount; i++) {
        g = mGimmicks[i];
        if (g->mGimmickType == cf::CfGimmick::GIMMICK_ELV && id == g->mRowId) {
            return ((cf::CfGimmickElv*)mGimmicks[i])->setLiftAtB(atB);
        }
    }
}

// Deactivate every type-2 (lock) gimmick in the container.
void CGimmickGlobal::deactivateLocks() {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g->mGimmickType == cf::CfGimmick::GIMMICK_LOCK)
            ((cf::CfGimmickLock*)g)->clearBinding();
    }
}

// Bind an actor to the enemy (type-7) gimmicks in the [0x200, 0x204) range;
// iteration stops at the first non-enemy gimmick.
void CGimmickGlobal::bindEnemyActor(cf::CfObjectEne* actor) {
    if (mFlags & 0x4) {
        for (s32 i = mEneBegin; i < mEneEnd; i++) {
            cf::CfGimmick* g = mGimmicks[i];
            if (g->mGimmickType != cf::CfGimmick::GIMMICK_ENE)
                break;
            ((cf::CfGimmickEne*)g)->bindActor(actor);
        }
    }
}

// Unbind the actor from the enemy (type-7) gimmicks starting at mEneBegin;
// iteration stops at the first non-enemy gimmick.
void CGimmickGlobal::unbindEnemyActor(cf::CfObjectEne* actor) {
    if (mFlags & 0x4) {
        for (s32 i = mEneBegin; i < mGimmickCount; i++) {
            cf::CfGimmick* g = mGimmicks[i];
            if (g->mGimmickType != cf::CfGimmick::GIMMICK_ENE)
                break;
            ((cf::CfGimmickEne*)g)->unbindActor(actor);
        }
    }
}

// Find the gimmick whose bdat row id matches and return its base position;
// falls back to a zero vector.
const ml::CVec3* CGimmickGlobal::findPosByRow(s32 id) const {
    if (mFlags & 0x100) {
        for (s32 i = 0; i < mObjectCount; i++) {
            cf::CfGimmick* g = mGimmicks[i];
            if (id == g->mRowId)
                return &mGimmicks[i]->mPos;
        }
    }
    ml::CVec3 zero(0.0f, 0.0f, 0.0f);
    return &zero;
}

// Probe every type-2 (lock) gimmick; return 1 as soon as one accepts the id.
int CGimmickGlobal::probeLockAccept(const ml::CVec3* pos) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* g = mGimmicks[i];
        if (g->mGimmickType == cf::CfGimmick::GIMMICK_LOCK && ((cf::CfGimmickLock*)g)->dispatchState((void*)pos))
            return 1;
    }
    return 0;
}
