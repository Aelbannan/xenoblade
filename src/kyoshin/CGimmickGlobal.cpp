#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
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

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include <types.h>
#include "monolib/coli/ColiQueryState.hpp"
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
    mTouchedObject = nullptr;
    mFlags = 0;
}

// Used by the destructor and spawnAll.
inline void CGimmickGlobal::releaseAll() {
    mFlags = 0;
    mEneBegin = 0;
    mTouchTimer = 0.0f;
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* gimmick = mGimmicks[i];
        if (gimmick == nullptr)
            continue;
        delete gimmick;
        mGimmicks[i] = nullptr;
    }
    mGimmickCount = 0;
    mTouchedObject = nullptr;
    mWeatherArea = 0;
    cf::CfGimmick::initPartyGlobals();
}

CGimmickGlobal::~CGimmickGlobal() {
    releaseAll();
    spGimmickGlobal = nullptr;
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
    if (bdat == nullptr) {
        cf::CfGimmick::setRowOffset(0);
        return true;
    }
    mFlags |= FLAG_OBJECT_TABLE;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 rowCount = (s32)CBdat::getMaxRow(bdat);
    u32 buf[8];
    memset(buf, 0, sizeof(buf));
    cf::CfGimmick::setRowOffset(row - 1);
    s32 first = mGimmickCount;
    for (s32 i = 0; i < rowCount; i++) {
        cf::CfGimmick* gimmick = new (cf::CfRes::getAllocHandle()) cf::CfGimmickObject(
            row, (cf::CfGimmickObject**)&mGimmicks[first],
            mGimmickCount - first, buf);
        mGimmicks[mGimmickCount] = gimmick;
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
    if (bdat == nullptr)
        return true;
    mFlags |= FLAG_LOCK_TABLE;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 rowCount = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < rowCount; i++) {
        cf::CfGimmick* gimmick = new (cf::CfRes::getAllocHandle()) cf::CfGimmickLock(row);
        mGimmicks[mGimmickCount] = gimmick;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

bool CGimmickGlobal::spawnElevators() {
    BdatHeader* bdat = ::cf::CfBdat::spCurElvGmFileData;
    if (bdat == nullptr)
        return true;
    mFlags |= FLAG_ELEVATOR_TABLE;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 rowCount = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < rowCount; i++) {
        cf::CfGimmick* gimmick = new (cf::CfRes::getAllocHandle()) cf::CfGimmickElv(row);
        mGimmicks[mGimmickCount] = gimmick;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

bool CGimmickGlobal::spawnWarps() {
    BdatHeader* bdat = ::cf::CfBdat::spCurWarpGmFileData;
    if (bdat == nullptr)
        return true;
    mFlags |= FLAG_WARP_TABLE;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 rowCount = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < rowCount; i++) {
        cf::CfGimmick* gimmick = new (cf::CfRes::getAllocHandle()) cf::CfGimmickWarp(row);
        mGimmicks[mGimmickCount] = gimmick;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

bool CGimmickGlobal::spawnJumps() {
    BdatHeader* bdat = ::cf::CfBdat::spCurJumpGmFileData;
    if (bdat == nullptr)
        return true;
    mFlags |= FLAG_JUMP_TABLE;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 rowCount = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < rowCount; i++) {
        cf::CfGimmick* gimmick = new (cf::CfRes::getAllocHandle()) cf::CfGimmickJump(row);
        mGimmicks[mGimmickCount] = gimmick;
        mGimmickCount++;
        if (mGimmickCount >= 0x80)
            return false;
        row++;
    }
    return true;
}

bool CGimmickGlobal::spawnItems() {
    BdatHeader* bdat = ::cf::CfBdat::spCurItemGmFileData;
    if (bdat == nullptr)
        return true;
    mFlags |= FLAG_ITEM_TABLE;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 rowCount = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < rowCount; i++) {
        cf::CfGimmick* gimmick = new (cf::CfRes::getAllocHandle()) cf::CfGimmickItem(row);
        mGimmicks[mGimmickCount] = gimmick;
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
    if (bdat == nullptr)
        return true;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 rowCount = (s32)CBdat::getMaxRow(bdat);
    for (s32 i = 0; i < rowCount; i++) {
        cf::CfGimmick* gimmick = new (cf::CfRes::getAllocHandle()) cf::CfGimmickSaveOff(row);
        mGimmicks[mGimmickCount] = gimmick;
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
    if (bdat == nullptr)
        return true;
    mFlags |= FLAG_ENEMY_TABLE;
    CBdat::getInstance();
    u32 row = CBdat::getRowBase(bdat);
    s32 rowCount = (s32)CBdat::getMaxRow(bdat);
    if (rowCount != 0) {
        mFlags |= FLAG_HAS_ENEMIES;
        mEneBegin = mGimmickCount;
        mEneEnd = mGimmickCount;
    }
    for (s32 i = 0; i < rowCount; i++) {
        cf::CfGimmick* gimmick = new (cf::CfRes::getAllocHandle()) cf::CfGimmickEne(row);
        mGimmicks[mGimmickCount] = gimmick;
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
        cf::CfGimmick* gimmick = mGimmicks[i];
        if (gimmick == nullptr)
            continue;
        delete gimmick;
        mGimmicks[i] = nullptr;
    }
    mGimmickCount = 0;
    mTouchedObject = nullptr;
    mWeatherArea = 0;
    cf::CfGimmick::initPartyGlobals();
}

// Sets the speed of the effects of all gimmicks; 0 while they pause.
inline void CGimmickGlobal::setEffectSpeed(f32 speed) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        mGimmicks[i]->setEffectSpeed(speed);
    }
}

// Per-frame update of every gimmick.
inline void CGimmickGlobal::updateGimmicks() {
    for (s32 i = 0; i < mGimmickCount; i++) {
        mGimmicks[i]->update();
    }
}

// Reads the state of the party and updates every gimmick. Forbids saving while the player is close to a lift.
void CGimmickGlobal::updateGlobal() {
    clearFlag(FLAG_EACH_FRAME);
    cf::CfGimmick::updatePartyState(static_cast<const cf::CfObjectPoint*>(mTouchedObject), isFlag(FLAG_PC1_MOVES),
                                     isFlag(FLAG_PC2_MOVES));
    clearFlag(FLAG_PC1_MOVES | FLAG_PC2_MOVES);
    if (mTouchedObject != nullptr) {
        setFlag(FLAG_TOUCH_WAIT);
        mTouchTimer = 10.0f;
    }
    mTouchedObject = nullptr;
    if (isFlag(FLAG_TOUCH_WAIT)) {
        mTouchTimer -= gmScene->getFrameDelta();
        if (mTouchTimer <= 0.0f) {
            clearFlag(FLAG_TOUCH_WAIT);
        }
    }

    if (gmGameFlags & GAME_FLAG_VISION_EVENT) {
        if (!isFlag(FLAG_PAUSED)) {
            setFlag(FLAG_PAUSED);
            setEffectSpeed(0.0f);
        }
        return;
    }
    if (isFlag(FLAG_PAUSED)) {
        clearFlag(FLAG_PAUSED);
        setEffectSpeed(1.0f);
    }
    if (isFlag(0x1)) {
        return;
    }

    if (gmGameFlags & (GAME_MASK_BUSY & ~GAME_FLAG_VISION_EVENT)) {
        clearFlag(FLAG_HIDE_PARTY | FLAG_PARTY_HIDDEN);
        if (!(mFlags & FLAG_SOUNDS_STOPPED)) {
            setFlag(FLAG_SOUNDS_STOPPED);
            for (s32 i = 0; i < mGimmickCount; i++) {
                cf::CfGimmick* gimmick = mGimmicks[i];
                if (gimmick->mGimmickType == cf::CfGimmick::GIMMICK_ELV || gimmick->mGimmickType == cf::CfGimmick::GIMMICK_WARP || gimmick->mGimmickType == cf::CfGimmick::GIMMICK_JUMP) {
                    gimmick->StopManagedSound();
                }
            }
        }
        for (s32 i = 0; i < mGimmickCount; i++) {
            if (mGimmicks[i]->mRectype & cf::CfGimmick::RECT_SET) {
                mGimmicks[i]->update();
            }
        }
        setActorSpeed(1.0f);
    } else {
        clearFlag(FLAG_SOUNDS_STOPPED);
        updateGimmicks();
        if (CfCamEventManager::isResetPending()) {
            setFlag(FLAG_NO_CONTROL | FLAG_STOP_ACTORS | FLAG_NO_MAP_JUMP | FLAG_NO_MENU);
            setFlag(FLAG_NO_DETECTION | FLAG_NO_MAP_JUMP | FLAG_NO_MENU | FLAG_HUD_HIDDEN);
            if (isFlag(FLAG_HIDE_PARTY)) {
                clearFlag(FLAG_HIDE_PARTY);
                setFlag(FLAG_PARTY_HIDDEN);
                cf::CfGimmick::fadeOutParty(0.0f);
            }
        } else if (isFlag(FLAG_PARTY_HIDDEN)) {
            clearFlag(FLAG_PARTY_HIDDEN);
            cf::CfGimmick::fadeInParty(0.0f);
        }
        if (isFlag(FLAG_STOP_ACTORS)) {
            setActorSpeed(0.0f);
        } else {
            setActorSpeed(1.0f);
        }
        if (isFlag(FLAG_ELEVATOR_TABLE)) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != nullptr) {
                // All volumes but the lifts are off for this query.
                u32* disabledVolumes = Coli_GetDisabledVolumes();
                u32 savedVolumes[10];
                memcpy(savedVolumes, disabledVolumes, sizeof(savedVolumes));
                memcpy(disabledVolumes, gGimmickLodSeenBits, sizeof(savedVolumes));
                sColiQueryState.useStaticFaces = 0;
                if (ScnColi_QuerySphere(player->getPosVector(), SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0, 3.5f) &&
                    ScnColi_AnyHitOnVolume()) {
                    setFlag(FLAG_NO_SAVING);
                }
                sColiQueryState.useStaticFaces = 1;
                memcpy(disabledVolumes, savedVolumes, sizeof(savedVolumes));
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
void CGimmickGlobal::setActorSpeed(f32 value) {
    if (0.0f == value) {
        mFlags |= FLAG_ACTORS_STOPPED;
    } else {
        if (!isFlag(FLAG_ACTORS_STOPPED))
            return;
        clearFlag(FLAG_ACTORS_STOPPED);
    }
    reslist<cf::CfObject*>* list = getEneObjList();
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>(*it);
        if (!obj->hasActorStatus(cf::ACTOR_STATE_IDLE))
            obj->setActSpeed(value);
        ++it;
    }
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player)
            player->setActSpeed(value);
    }
}

// Script setGimmick(id, 0): start the gimmicks of row `id` that listen to scripts (RECT_SET).
void CGimmickGlobal::startGimmick(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* gimmick = mGimmicks[i];
        if ((gimmick->mRectype & cf::CfGimmick::RECT_SET) && id == gimmick->mRowId)
            gimmick->scriptStart();
    }
}

void cf::CfGimmick::scriptStart() {}

// Script setGimmick(id, 1).
void CGimmickGlobal::stopGimmick(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* gimmick = mGimmicks[i];
        if ((gimmick->mRectype & cf::CfGimmick::RECT_SET) && id == gimmick->mRowId)
            gimmick->scriptStop();
    }
}

void cf::CfGimmick::scriptStop() {}

// Script setGimmick(id, 2): put the object gimmick of row `id` into its final state.
void CGimmickGlobal::finishGimmick(s32 id) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* gimmick = mGimmicks[i];
        if (gimmick->mGimmickType == cf::CfGimmick::GIMMICK_OBJECT && id == gimmick->mRowId)
            gimmick->scriptFinish();
    }
}

void cf::CfGimmick::scriptFinish() {}

// Script setElvGim: put the lift of row `id` at call point B (`atB`) or A.
void CGimmickGlobal::setElvGim(s32 id, int atB) {
    cf::CfGimmick* gimmick;
    for (s32 i = 0; i < mGimmickCount; i++) {
        gimmick = mGimmicks[i];
        if (gimmick->mGimmickType == cf::CfGimmick::GIMMICK_ELV && id == gimmick->mRowId) {
            return ((cf::CfGimmickElv*)mGimmicks[i])->setLiftAtB(atB);
        }
    }
}

// Closes the areas of all lock gimmicks.
void CGimmickGlobal::deactivateLocks() {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* gimmick = mGimmicks[i];
        if (gimmick->mGimmickType == cf::CfGimmick::GIMMICK_LOCK)
            ((cf::CfGimmickLock*)gimmick)->hideArea();
    }
}

// Hands an enemy to the enemy gimmicks.
void CGimmickGlobal::bindEnemyActor(cf::CfObjectEne* actor) {
    if (mFlags & FLAG_HAS_ENEMIES) {
        for (s32 i = mEneBegin; i < mEneEnd; i++) {
            cf::CfGimmick* gimmick = mGimmicks[i];
            if (gimmick->mGimmickType != cf::CfGimmick::GIMMICK_ENE)
                break;
            ((cf::CfGimmickEne*)gimmick)->bindActor(actor);
        }
    }
}

// Takes an enemy from the enemy gimmicks.
void CGimmickGlobal::unbindEnemyActor(cf::CfObjectEne* actor) {
    if (mFlags & FLAG_HAS_ENEMIES) {
        for (s32 i = mEneBegin; i < mGimmickCount; i++) {
            cf::CfGimmick* gimmick = mGimmicks[i];
            if (gimmick->mGimmickType != cf::CfGimmick::GIMMICK_ENE)
                break;
            ((cf::CfGimmickEne*)gimmick)->unbindActor(actor);
        }
    }
}

// Position of the gimmick of row `id`, or zero.
const ml::CVec3& CGimmickGlobal::findPosByRow(s32 id) const {
    if (mFlags & FLAG_OBJECT_TABLE) {
        for (s32 i = 0; i < mObjectCount; i++) {
            cf::CfGimmick* gimmick = mGimmicks[i];
            if (id == gimmick->mRowId)
                return mGimmicks[i]->mPos;
        }
    }
    return ml::CVec3(0.0f, 0.0f, 0.0f);
}

// Whether the position is in the area of an active lock gimmick.
int CGimmickGlobal::isInLockArea(const ml::CVec3* pos) {
    for (s32 i = 0; i < mGimmickCount; i++) {
        cf::CfGimmick* gimmick = mGimmicks[i];
        if (gimmick->mGimmickType == cf::CfGimmick::GIMMICK_LOCK && ((cf::CfGimmickLock*)gimmick)->isInActiveArea(pos))
            return 1;
    }
    return 0;
}
