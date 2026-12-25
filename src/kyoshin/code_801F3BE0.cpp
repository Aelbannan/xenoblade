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

// Bdat table pointers for the lock / elevator / warp tables (sda21 globals).
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include <types.h>
#include "monolib/coli/code_804B59C8.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/CfRes.hpp"

CGimmickGlobal* getGimmickGlobal(void) {
    return spGimmickGlobal;
}

CGimmickGlobal::CGimmickGlobal() {
    spGimmickGlobal = this;
    mGimmickCount = 0;
    mTouchTimer = 0.0f;
    mTouchedObject = 0;
    mFlags = 0;
}

// Used by the destructor and spawnAll.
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
    cf::CfGimmick::initPartyGlobals();
}

CGimmickGlobal::~CGimmickGlobal() {
    releaseAll();
    spGimmickGlobal = 0;
}

// Creates the gimmicks of the map from its tables, and stops when there is no room left.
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

bool CGimmickGlobal::spawnObjects() {
    mObjectCount = 0;
    BdatHeader* bdat = ::cf::CfBdat::spCurGimListFileData;
    if (bdat == NULL) {
        cf::CfGimmick::setRowOffset(0);
        return true;
    }
    mFlags |= 0x100;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 n = (s32)CBdat::getMaxRow(bdat);
    u32 buf[8];
    memset(buf, 0, sizeof(buf));
    cf::CfGimmick::setRowOffset(row - 1);
    s32 count0 = mGimmickCount;
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (cf::CfRes::getAllocHandle()) cf::CfGimmickObject(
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

bool CGimmickGlobal::spawnLocks() {
    BdatHeader* bdat = ::cf::CfBdat::spCurFieldLockFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x200;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 n = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (cf::CfRes::getAllocHandle()) cf::CfGimmickLock(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

bool CGimmickGlobal::spawnElevators() {
    BdatHeader* bdat = ::cf::CfBdat::spCurElvGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x400;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 n = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (cf::CfRes::getAllocHandle()) cf::CfGimmickElv(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

bool CGimmickGlobal::spawnWarps() {
    BdatHeader* bdat = ::cf::CfBdat::spCurWarpGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x800;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 n = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (cf::CfRes::getAllocHandle()) cf::CfGimmickWarp(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

bool CGimmickGlobal::spawnJumps() {
    BdatHeader* bdat = ::cf::CfBdat::spCurJumpGmFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x1000;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 n = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (cf::CfRes::getAllocHandle()) cf::CfGimmickJump(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

bool CGimmickGlobal::spawnItems() {
    BdatHeader* bdat = ::cf::CfBdat::spCurItemGmFileData;  // item bdat table (CfGimmickItem.hpp)
    if (bdat == NULL)
        return true;
    mFlags |= 0x2000;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 n = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (cf::CfRes::getAllocHandle()) cf::CfGimmickItem(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

// Creates the save-off gimmicks. The original has only the copy inlined into spawnAll.
inline bool CGimmickGlobal::spawnSaveOffs() {
    BdatHeader* bdat = ::cf::CfBdat::spCurGimSvOffFileData;
    if (bdat == NULL)
        return true;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 n = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (cf::CfRes::getAllocHandle()) cf::CfGimmickSaveOff(row);
        mGimmicks[mGimmickCount] = obj;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

// Creates the enemy gimmicks, which stand together from mEneBegin to mEneEnd.
bool CGimmickGlobal::spawnEnemies() {
    BdatHeader* bdat = ::cf::CfBdat::spCurGimEneFileData;
    if (bdat == NULL)
        return true;
    mFlags |= 0x4000;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 n = (s32)CBdat::getMaxRow(bdat);
    if (n != 0) {
        mFlags |= 0x4;
        mEneBegin = mGimmickCount;
        mEneEnd = mGimmickCount;
    }
    for (s32 i = 0; i < n; i++) {
        cf::CfGimmick* obj = new (cf::CfRes::getAllocHandle()) cf::CfGimmickEne(row);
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
    cf::CfGimmick::initPartyGlobals();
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
        mGimmicks[i]->update();
    }
}

// Reads the state of the party, updates every gimmick and looks for one near the player.
void CGimmickGlobal::updateGlobal() {
    clearFlag(0x003F804A);
    cf::CfGimmick::updatePartyState(static_cast<const cf::CfObjectPoint*>(mTouchedObject), isFlag(0x01000000),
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
        clearFlag(0x00C00000);
        if (!(mFlags & 0x10)) {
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
                mGimmicks[i]->update();
            }
        }
        setVisionResumeDist(1.0f);
    } else {
        clearFlag(0x10);
        updateGimmicks();
        if (CfCamEventManager::isResetPending()) {
            setFlag(0x000C0042);
            setFlag(0x001E0000);
            if (isFlag(0x00400000)) {
                clearFlag(0x00400000);
                setFlag(0x00800000);
                cf::CfGimmick::fadeOutParty(0.0f);
            }
        } else if (isFlag(0x00800000)) {
            clearFlag(0x00800000);
            cf::CfGimmick::fadeInParty(0.0f);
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
                u32* seenBits = Coli_GetDisabledVolumes();
                u32 savedBits[10];
                memcpy(savedBits, seenBits, sizeof(savedBits));
                memcpy(seenBits, gGimmickLodSeenBits, sizeof(savedBits));
                sColiQueryState.useStaticFaces = 0;
                if (ScnColi_QuerySphere(player->getPosVector(), 0x44A05, 0, 0, 3.5f) &&
                    ScnColi_AnyHitOnVolume()) {
                    setFlag(0x8);
                }
                sColiQueryState.useStaticFaces = 1;
                memcpy(seenBits, savedBits, sizeof(savedBits));
            }
        }
    }

    float rate = gGimmickMoveRateScale;
    if (1.0f != rate) {
        CTaskLOD::setLODPlaySpeed(rate * CTaskLOD::getLODPlaySpeed());
    }
}

void cf::CfGimmick::update() {}

// Sets the speed of the enemies and the party. 0.0f sets the flag, and another value counts only while it is set.
void CGimmickGlobal::setVisionResumeDist(f32 value) {
    if (0.0f == value) {
        mFlags |= 0x20;
    } else {
        if (!isFlag(0x20))
            return;
        clearFlag(0x20);
    }
    reslist<cf::CfObject*>* list = getEneObjList();
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>(*it);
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
    for (s32 i = 0; i < mGimmickCount; i++) {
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

// Hands an enemy to the enemy gimmicks.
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

// Takes an enemy from the enemy gimmicks.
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

// Position of the gimmick of row `id`, or zero.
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
        if (g->mGimmickType == cf::CfGimmick::GIMMICK_LOCK && ((cf::CfGimmickLock*)g)->dispatchState(pos))
            return 1;
    }
    return 0;
}
