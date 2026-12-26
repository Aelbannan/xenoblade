#include "nw4r_g3d.mch"

#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "kyoshin/cf/CfCamBase.hpp"
#include <types.h>
#include "kyoshin/CMapSounds.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CInfoCf.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "nw4r/g3d/res/g3d_resfile.h"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/scn/CScn.hpp"
#include <string.h>

#include "kyoshin/cf/CTaskCulling.hpp"

#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CMiniMap.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/ResToken.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include "kyoshin/menu/CMenuEnemyState.hpp"

#include "kyoshin/realtimeevt/CREvtModelMap.hpp"
#include "kyoshin/realtimeevt/CREvtModelObj.hpp"
#include "kyoshin/realtimeevt/CREvtModelPc.hpp"
#include "kyoshin/cf/CTaskGameEffAfter.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/math/CCol4.hpp"
#include "kyoshin/CGame.hpp"
#include "libs/monolib/src/scn/IScnEnvCtl.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/realtimeevt/CREvtLight.hpp"
#include "nw4r/g3d/res/g3d_resdict.h"
#include "nw4r/g3d/res/g3d_resuser.h"
#include "nw4r/db/db_assert.h"
#include "revolution/cx/CXStreamingUncompression.h"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "kyoshin/menu/CMenuVision.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

cf::CTaskREvtSequence* spEvtSeqState;

// Becomes the live sequence. Three events need something special, found by their numbers.
cf::CTaskREvtSequence::CTaskREvtSequence(const char* name)
    : mSeqFlags(0), mPath(name), mObjects(mtl::INVALID_HANDLE) {
    field_0xB4 = 0;
    mHeaderFile = nullptr;
    mDataFile = nullptr;
    mHeader = nullptr;
    mData = nullptr;
    field_0xC8 = 0;
    mInfo = nullptr;
    mSteps = nullptr;
    mModelParams = nullptr;
    mEffectParams = nullptr;
    mCameraParams = nullptr;
    mStream = nullptr;
    mResources = nullptr;
    mSoundEvents = nullptr;
    mLightParams = nullptr;
    mLodParts = nullptr;
    mMovieScripts = nullptr;
    mStep = 0;
    mStepFile = nullptr;
    mStepFrame = 0;
    mFrame = 0;
    mBgmChanged = 0;
    mFirstUpdate = 1;
    mSortedModels = nullptr;
    mSortedModelCount = 0;
    mModelReset = 0;
    mStopped = 0;
    mOldHour = 0;
    mOldMinute = 0;
    mStepChunk = nullptr;
    mStepData = nullptr;
    mStepSource = nullptr;
    mChunkSize = 0;
    mOldShadowLift = 0.0f;
    mChunkIndex = 1;
    mOldWeatherArea = 0;
    mWaitFrames = 0;
    spEvtSeqState = this;
    memset(&mModelBinds, 0, 0x14);
    memset(mClaims, 0, 0x100);
    if (strstr(name, "vs17240100") != nullptr) {
        mSeqFlags |= FLAG_FIXED_OUTFITS;
    }
    if (CMenuEnemyState::getInstance() != nullptr && !isEventPending() &&
        strstr(name, "vs17220100") != nullptr) {
        CMenuEnemyState::getInstance()->requestRemove();
    }
    if (strstr(name, "vs16010100") != nullptr) {
        mSeqFlags |= FLAG_RESTORE_MENUS | FLAG_RESET_AT_ONCE;
    }
}

cf::CTaskREvtSequence::~CTaskREvtSequence() {
    spEvtSeqState = nullptr;
}

u32 cf::CTaskREvtSequence::usesOptimalAlloc() {
    return (spEvtSeqState->mSeqFlags & FLAG_OPTIMAL_ALLOC) != 0;
}

u32 cf::CTaskREvtSequence::usesFixedOutfits() {
    return (spEvtSeqState->mSeqFlags & FLAG_FIXED_OUTFITS) != 0;
}

// Puts the clock back to the time before the event.
void cf::CTaskREvtSequence::restoreClock() {
    cf::CfGameManager::setClock(spEvtSeqState->mOldHour, spEvtSeqState->mOldMinute, 0);
    CTaskEnvironment::getInstance()->SetClock(spEvtSeqState->mOldHour, spEvtSeqState->mOldMinute, 0);
}

u32 cf::CTaskREvtSequence::usesSceneHeap() {
    return (spEvtSeqState->mSeqFlags & FLAG_SCENE_HEAP) != 0;
}

cf::CTaskREvtSequence* cf::CTaskREvtSequence::getInstance() { return spEvtSeqState; }
// Ends the event at the next opportunity; `stopBgm` stops the BGM at once.
void cf::CTaskREvtSequence::requestFinish(int stopBgm) {
    cf::CTaskREvtSequence* p = spEvtSeqState;
    p->mSeqFlags |= cf::CTaskREvtSequence::FLAG_FINISH;
    p = spEvtSeqState;
    if (stopBgm != 0) {
        p->mSeqFlags |= cf::CTaskREvtSequence::FLAG_MUTE;
    } else {
        p->mSeqFlags &= ~cf::CTaskREvtSequence::FLAG_MUTE;
    }
    if (stopBgm != 0) {
        MenuSndManager::stopBgm(0, 0.0f);
        MenuSndManager::stopSubBgm(0.0f);
    }
}

bool cf::CTaskREvtSequence::isStarted() {
    if (spEvtSeqState == nullptr) {
        return false;
    }
    return (spEvtSeqState->mSeqFlags & FLAG_STARTED) != 0;
}

// Whether the model may be reset for the steps from mLastStep on. Without
// FLAG_RESET_AT_ONCE only one model is reset in a frame. One step before its turn its
// animations may already be released.
int cf::CREvtModel::releaseAfterLastStep() {
    if (mFlags & cf::CREvtModel::FLAG_RESET) {
        return 0;
    }
    if (mFlags & cf::CREvtModel::FLAG_UNLOADED) {
        return 0;
    }
    if (spEvtSeqState->mModelReset != 0 && (spEvtSeqState->mSeqFlags & cf::CTaskREvtSequence::FLAG_RESET_AT_ONCE) == 0) {
        return 0;
    }
    if ((s32)spEvtSeqState->mStepFrame < 5) {
        return 0;
    }
    if (mParam->mLastStep == 0xFFFFFFFF) {
        return 0;
    }
    u32 curStep = spEvtSeqState->mStep;
    if ((s32)(mParam->mLastStep + 1) > (s32)curStep) {
        u32 steps = mParam->mReloadSteps[0];
        if (steps != 0 && (s32)((steps >> 8) & 0xFF) == (s32)curStep) {
            unload();
        }
        return 0;
    }
    if (reset()) {
        spEvtSeqState->mModelReset = 1;
    }
    return 1;
}

// Waits for the battle UI and the resources, then takes note of the clock and the weather.
void cf::CTaskREvtSequence::BootSequence() {
    if (CUIBattleManager::hasPendingLoads()) {
        return;
    }
    if (!CfRes::arePcFilesRead()) {
        return;
    }
    cf::CfGameManager::beginEventSequence();
    cf::CfGameManager::getClockTime(&mOldHour, &mOldMinute);
    mOldWeatherArea = (u16)getWeatherArea();
    mMoveFunc = &CTaskREvtSequence::ReadHeader;
    if (!isEventPending()) {
        return;
    }
    gmManagerFlags.set(MANAGER_FLAG_NO_POP);
    gmRemoveByKind(cf::CfObject::KIND_ENE);
    gmManagerFlags.set(MANAGER_FLAG_EVENT_SEQUENCE);
}

void cf::CTaskREvtSequence::ReadHeader() {
    CInfoCf::setStarted();
    mHeaderFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), mPath.c_str(), this, 0, 0x800);
    mMoveFunc = &CTaskREvtSequence::ReadData;
}

// The header has the sizes of the arena and of the data.
void cf::CTaskREvtSequence::ReadData() {
    if (mHeaderFile != nullptr) {
        return;
    }
    u32 size = mHeader->mDataSize;
    u16 arenaSize = mHeader->mArenaSize;
    mChunkSize = CREvtMem::initArena(arenaSize << 11, size);
    if (mHeader != nullptr) {
        mtl::MemManager::deallocate(mHeader);
        mHeader = nullptr;
    }
    mData = static_cast<EvtSeqData*>(CREvtMem::alloc(size, 0x20, 0));
    mDataFile = CDeviceFile::readFileToBuffer(mData, mPath.c_str(), this, 0, size);
    CDeviceFile::tryUpdateJobPriority(mDataFile, 3);
    mMoveFunc = &CTaskREvtSequence::CreateObjects;
}

// The data is there: finds the first record of each kind and creates the objects.
void cf::CTaskREvtSequence::CreateObjects() {
    if (mDataFile != nullptr) {
        return;
    }
    mData->FindRecord(EvtSeqData::RECORD_INFO, mInfo);
    mSortedModels = static_cast<cf::CREvtModel**>(mtl::MemManager::allocate_head(
        mtl::MemManager::getHandleMEM2(), 0x400, 4));
    mData->FindRecord(EvtSeqData::RECORD_STEP, mSteps);
    mData->FindRecord(EvtSeqData::RECORD_MODEL, mModelParams);
    mData->FindRecord(EvtSeqData::RECORD_EFFECT, mEffectParams);
    mData->FindRecord(EvtSeqData::RECORD_CAMERA, mCameraParams);
    if (mCameraParams == nullptr) {
        // Without a camera there is nothing to play.
        requestFinish(0);
    }
    mData->FindRecord(EvtSeqData::RECORD_STREAM, mStream);
    mData->FindRecord(EvtSeqData::RECORD_SOUND_EVENT, mSoundEvents);
    mData->FindRecord(EvtSeqData::RECORD_LIGHT, mLightParams);
    mData->FindRecord(EvtSeqData::RECORD_LOD_PART, mLodParts);
    mData->FindRecord(EvtSeqData::RECORD_MOVIE, mMovieScripts);
    mData->FindRecord(EvtSeqData::RECORD_RESOURCE, mResources);
    // Room for every camera, model, effect, light and movie; the light and movie counts only
    // count when their tables are there.
    EvtSeqData* data = mData;
    u32 lights = data->mLightCount;
    u32 movies = data->mMovieCount;
    if (mLightParams == nullptr) {
        lights = 0;
    }
    if (mMovieScripts == nullptr) {
        movies = 0;
    }
    mObjects.reserve(mtl::MemManager::getHandleMEM2(),
                     data->mCameraCount + (lights + movies) + (data->mModelCount + data->mEffectCount));
    if (mCameraParams != nullptr && mData->mCameraCount != 0) {
        for (u32 i = 0; i < mData->mCameraCount; i++) {
            CREvtCameraParam* entry = EVT_SEQ_RECORD(CREvtCameraParam, mCameraParams, i);
            mObjects.push_back(new CREvtCamera(entry));
        }
    }
    // In a second playthrough two party members are played by npc models.
    if (mModelParams != nullptr && mData->mModelCount != 0) {
        for (u32 i = 0; i < mData->mModelCount; i++) {
            CREvtModelParam* entry = EVT_SEQ_RECORD(CREvtModelParam, mModelParams, i);
            if (cf::CfGameManager::isNewGamePlus()) {
                if (strcmp(entry->mName, "pc100101") == 0) {
                    strcpy(entry->mName, "np620109");
                    entry->mResId = ((u32)RES_KIND_MODEL_NPC << 27) | (62 << 20) | (1 << 10) | 9;
                    entry->mKind = CREvtModelParam::KIND_NPC;
                } else if (strcmp(entry->mName, "pc090101") == 0) {
                    strcpy(entry->mName, "np730109");
                    entry->mResId = ((u32)RES_KIND_MODEL_NPC << 27) | (73 << 20) | (1 << 10) | 9;
                    entry->mKind = CREvtModelParam::KIND_NPC;
                }
            }
            mObjects.push_back(cf::CREvtModel::create(entry));
        }
    }
    if (mEffectParams != nullptr && mData->mEffectCount != 0) {
        for (u32 i = 0; i < mData->mEffectCount; i++) {
            CREvtParam* entry = EVT_SEQ_RECORD(CREvtParam, mEffectParams, i);
            mObjects.push_back(new CREvtEffect(entry));
        }
    }
    if (mLightParams != nullptr && mData->mLightCount != 0) {
        for (u32 i = 0; i < mData->mLightCount; i++) {
            CREvtLightParam* entry = EVT_SEQ_RECORD(CREvtLightParam, mLightParams, i);
            mObjects.push_back(new CREvtLight(entry));
        }
    }
    if (mMovieScripts != nullptr && mData->mMovieCount != 0) {
        for (u32 i = 0; i < mData->mMovieCount; i++) {
            CREvtMovieScript* entry = EVT_SEQ_RECORD(CREvtMovieScript, mMovieScripts, i);
            mObjects.push_back(new CREvtMovie(entry));
        }
    }
    u32 flags = mData->mFlags;
    if (flags & (EvtSeqData::FLAG_WEATHER_AREA_1 | EvtSeqData::FLAG_WEATHER_AREA_2 | EvtSeqData::FLAG_WEATHER_AREA_0)) {
        if (flags & EvtSeqData::FLAG_WEATHER_AREA_1) {
            setCurWeatherArea(1);
        } else if (flags & EvtSeqData::FLAG_WEATHER_AREA_2) {
            setCurWeatherArea(2);
        } else if (flags & EvtSeqData::FLAG_WEATHER_AREA_0) {
            setCurWeatherArea(0);
        }
        cf::CfGameManager::updateWeather();
    }
    if (mSeqFlags & FLAG_FINISH) {
        mMoveFunc = &CTaskREvtSequence::FinishSequence;
    } else {
        mMoveFunc = &CTaskREvtSequence::WaitForObjects;
    }
    if (CMenuMiniMap2::isCreated()) {
        CMenuMiniMap2::requestClose();
    }
    if (mSeqFlags & FLAG_RESTORE_MENUS) {
        if (CMenuVision::isCreated()) {
            CMenuVision::requestClose();
        }
        if (CMenuEnemyState::getInstance() != nullptr) {
            CMenuEnemyState::getInstance()->requestRemove();
        }
    }
    // The movies are the last objects. Those of the first step are loaded now.
    u32 firstMovie = (mData->mLightCount + mData->mEffectCount) + (mData->mCameraCount + mData->mModelCount);
    for (u32 i = firstMovie; i < firstMovie + mData->mMovieCount; i++) {
        static_cast<CREvtMovie*>(mObjects[i])->preload();
    }
    if (0.0f != mInfo->mShadowLift) {
        setMaruShadowLift(mInfo->mShadowLift);
    }
}

// Updates the objects until all are ready, for 60 seconds at most, then loads the first step.
void cf::CTaskREvtSequence::WaitForObjects() {
    for (u32 n = 0; n < mObjects.size(); n++) {
        mObjects[n]->updateFrame();
    }
    u32 timedOut = 0;
    u32 timeout = CDeviceVI::getTargetFramerate() * 60;
    mWaitFrames++;
    if (mWaitFrames > timeout) {
        timedOut = 1;
    }
    if (timedOut == 0) {
        for (u32 m = 0; m < mObjects.size(); m++) {
            if (!mObjects[m]->isReady()) {
                return;
            }
        }
    }
    CCharVoiceMan::flushAll();
    LoadStep(mStep);
    mMoveFunc = &CTaskREvtSequence::WaitForStep;
    mModelReset = 0;
}

bool cf::CREvtObj::isReady() { return true; }

// Waits for the data of the first step and, while FLAG_HOLD is set, for
// CTaskREvtSequence::releaseStart. Then fades out the BGM of the game, unless the sequence itself stops
// it at the start.
void cf::CTaskREvtSequence::WaitForStep() {
    if ((mSeqFlags & FLAG_STEP_READ) == 0) {
        return;
    }
    if (mSeqFlags & FLAG_UNCOMPRESSING) {
        finishUncompress();
    }
    if (checkFinish()) {
        return;
    }
    mSeqFlags |= FLAG_LOADED;
    if (mSeqFlags & FLAG_HOLD) {
        return;
    }
    mMoveFunc = &CTaskREvtSequence::StartSequence;
    u32 stopsBgm = 0;
    u32 stopsAtStart = 0;
    if (mSoundEvents != nullptr) {
        for (u32 j = 0; j < mData->mSoundEventCount; j++) {
            EvtSeqSoundEvent* entry = EVT_SEQ_RECORD(EvtSeqSoundEvent, mSoundEvents, j);
            switch (entry->mKind) {
            case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_BGM_STOP:
                if (entry->mFrame == 0) {
                    stopsAtStart = 1;
                }
                stopsBgm = 1;
                break;
            case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_HOLD_FIELD_BGM:
                gMenuSndFlags.set(MenuSndFlags::EVENT_BGM);
                break;
            }
        }
    }
    if (stopsBgm == 0 || stopsAtStart == 0 || isEventPending()) {
        MenuSndManager::stopBgm(0, 0.16666667f);
        MenuSndManager::stopSubBgm(0.16666667f);
        cf::CfGameManager::clearBgmEntries();
    }
    if (isEventPending()) {
        gmPauseFlags |= PAUSE_FLAG_FIELD_BGM_OFF;
        cf::CfGameManager::setDebugFlag(0x1000, 1);
        CMapSounds::setDisabled(1);
    }
}

// Starts once no object is loading: plays the sound stream, sets the clock and hides the
// actors of the map.
void cf::CTaskREvtSequence::StartSequence() {
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }
    for (u32 n = 0; n < mObjects.size(); n++) {
        if (mObjects[n]->isBusy()) {
            return;
        }
    }
    if (mStream != nullptr) {
        ml::FixStr<32> path(evtGetBaseNameAddr());
        path += "jp/";
        path += mStream->mName;
        u32 handle = gmScene->getBaseHandle();
        if ((mData->mFlags & EvtSeqData::FLAG_STREAM_MEM1) != 0) {
            handle = static_cast<u32>(mtl::MemManager::getHandleMEM1());
        }
        if ((mData->mFlags & EvtSeqData::FLAG_STREAM_MEM2) != 0) {
            handle = static_cast<u32>(mtl::MemManager::getHandleMEM2());
        }
        f32 vol = evtCalcStreamVolume() * 0.7f;
        CTaskGame::openStream(1, path.c_str(), vol, handle, 1, 0, 0);
    }
    gmScene->mVirtualLight->mGroundRange = 20.0f;
    if (mData->mHour >= 0 && mData->mMinute >= 0) {
        cf::CfGameManager::setClock(
            (u16)mData->mHour, (u16)mData->mMinute, 0);
        CTaskEnvironment::getInstance()->SetClock((u16)mData->mHour,
                      (u16)mData->mMinute, 0);
    }
    // Hide the party with its weapons, and the enemies.
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
         it != cf::CfGameManager::getPcList()->end(); it++) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        actor->setVisible(0);
        actor->setWeaponVisible(0);
        if (actor->mModel != nullptr) {
            actor->mModel->setHidden(1);
        }
    }
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getEnemyList()->begin();
         it != cf::CfGameManager::getEnemyList()->end(); it++) {
        static_cast<cf::CfObjectActor*>(*it)->setVisible(0);
    }
    u32 hasMap = 0;
    for (u32 i = spEvtSeqState->mData->mCameraCount;
         i < spEvtSeqState->mData->mModelCount + spEvtSeqState->mData->mCameraCount; i++) {
        cf::CREvtModelMap* e = static_cast<cf::CREvtModelMap*>(spEvtSeqState->mObjects[i]);
        if (e->mModelKind == cf::CREvtModel::MODEL_MAP && e->isMapModel()) {
            hasMap = 1;
        }
    }
    if (hasMap != 0) {
        spEvtSeqState->mSeqFlags |= FLAG_HAS_MAP_MODEL;
    } else {
        spEvtSeqState->mSeqFlags &= ~FLAG_HAS_MAP_MODEL;
    }
    if (hasMap == 0) {
        // The event brings no map of its own: hide the objects and effects of the map.
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getObjList()->begin();
             it != cf::CfGameManager::getObjList()->end(); it++) {
            cf::CfObjectModel* model = static_cast<cf::CfObjectModel*>(*it);
            if (model->mModel != nullptr) {
                model->mModel->setSuppressed(1);
            }
        }
        cf::CfMapEffectManager::setVisible(0);
    }
    if (isEventPending()) {
        gmSetMapItemEnable(0);
    }
    for (u32 n = 0; n < mObjects.size(); n++) {
        mObjects[n]->start();
    }
    cf::CREvtModelMap::hideFieldMap();
    StartStep();
    for (u32 n = 0; n < mObjects.size(); n++) {
        mObjects[n]->updateFrame();
    }
    CREvtCamera::hideLods(1);
    CREvtCamera::showLods();
    if (mStep + 1 >= mInfo->mStepCount) {
        mMoveFunc = &CTaskREvtSequence::UpdateLastStep;
    } else {
        mMoveFunc = &CTaskREvtSequence::UpdateStep;
    }
    gmScene->startFade(0xF, ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    gmScene->setPalFixed(1);
    mFrame = 0;
    mSeqFlags |= FLAG_STARTED;
}

bool cf::CREvtObj::isBusy() { return false; }

// Moves the sequence on by a frame, unless the sound stream has to catch up or the scene stands still. True at the end
// of the step.
inline u32 cf::CTaskREvtSequence::advanceFrame() {
    u32 isWaitingForStream;
    if (spEvtSeqState == nullptr) {
        isWaitingForStream = 1;
    } else {
        isWaitingForStream = (spEvtSeqState->mSeqFlags & FLAG_WAIT_FOR_STREAM) != 0;
    }
    if (isWaitingForStream) {
        gmScene->setTimeScale(0.00001f);
        return 0;
    }
    gmScene->setTimeScale(1.0f);
    EvtSeqStep* step = getStep();
    if (gmScene->getFrameDelta() > 0.0f) {
        mFrame += 1;
        mStepFrame += 1;
    }
    return mStepFrame >= step->mLength;
}

// One frame of a step that has another one behind it. When the next step is not loaded in
// time, everything stands still at the last frame.
void cf::CTaskREvtSequence::UpdateStep() {
    UpdateSoundEvents();
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }
    if (checkFinish()) {
        return;
    }
    u32 oldFrame = mFrame;
    u32 oldStepFrame = mStepFrame;
    u32 ended = advanceFrame();
    if (ended) {
        if (!isFlag(FLAG_STEP_READ)) {
            gmScene->setTimeScale(0.00001f);
            mFrame = oldFrame;
            mSeqFlags |= FLAG_WAIT_FOR_STEP;
            mStepFrame = oldStepFrame;
            return;
        }
        mSeqFlags &= ~FLAG_WAIT_FOR_STEP;
        gmScene->setTimeScale(1.0f);
        if (isFlag(FLAG_UNCOMPRESSING)) {
            finishUncompress();
        }
        mStep += 1;
        StartStep();
        if (mStep + 1 >= mInfo->mStepCount) {
            mMoveFunc = &CTaskREvtSequence::UpdateLastStep;
        } else {
            mMoveFunc = &CTaskREvtSequence::UpdateStep;
        }
    } else {
        s32 cnt = mStepFrame;
        if (cnt >= 1 && !isFlag(FLAG_STEP_BEGUN)) {
            for (u32 n = 0; n < mObjects.size(); n++) {
                mObjects[n]->releasePrevAnim();
            }
            mSeqFlags |= FLAG_STEP_BEGUN;
        } else if (cnt >= 2 && !isFlag(FLAG_NEXT_REQUESTED)) {
            if (mStep + 1 < mInfo->mStepCount) {
                LoadStep(mStep + 1);
            }
            mSeqFlags |= FLAG_NEXT_REQUESTED;
        }
    }
    for (u32 n = 0; n < mObjects.size(); n++) {
        mObjects[n]->updateFrame();
    }
    if (ended) {
        CREvtCamera::hideLods(1);
    }
    if (ended || mFirstUpdate != 0) {
        HideLodParts();
    }
    mFirstUpdate = 0;
    if (ended) {
        CREvtCamera::showLods();
    }
    mModelReset = 0;
}

void cf::CREvtObj::releasePrevAnim() {}

// One frame of the last step. The scene fades out during its last 15 frames.
void cf::CTaskREvtSequence::UpdateLastStep() {
    UpdateSoundEvents();
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }
    if (checkFinish()) {
        return;
    }
    u32 ended = advanceFrame();
    if (ended) {
        mMoveFunc = &CTaskREvtSequence::FinishSequence;
    } else if ((s32)mStepFrame >= 1 && !isFlag(FLAG_LAST_STEP_BEGUN)) {
        for (u32 n = 0; n < mObjects.size(); n++) {
            mObjects[n]->releasePrevAnim();
        }
        mSeqFlags |= FLAG_LAST_STEP_BEGUN;
    }
    for (u32 n = 0; n < mObjects.size(); n++) {
        mObjects[n]->updateFrame();
    }
    if (mStepFrame >= getStep()->mLength - 0xF && !isFlag(FLAG_END_FADE)) {
        startEndFade(0xF);
        mSeqFlags |= FLAG_END_FADE;
    }
    if (ended) {
        HideLodParts();
    }
    mModelReset = 0;
}

// Puts the clock, the weather and the camera back and ends the event.
void cf::CTaskREvtSequence::FinishSequence() {
    cf::CfGameManager::setClock(mOldHour, mOldMinute, 0);
    CTaskEnvironment::getInstance()->SetClock(mOldHour, mOldMinute, 0);
    setCurWeatherArea(mOldWeatherArea);
    gmScene->mVirtualLight->mGroundRange = 5.0f;
    if (isEventPending() && (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
        gmScene->startFade(0xF, ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    StopSequence();
    CTaskREvent::getInstance();
    CTaskREvent::endSequence();
    if (cf::CfGameManager::getCamera() != nullptr && cf::CfGameManager::getCamera()->mCamera != nullptr) {
        cf::CfGameManager::getCamera()->setFov(30.0f);
        CScnItemCamera* camera = cf::CfGameManager::getCamera()->mCamera;
        camera->mNearZ = 0.1f;
        camera->mFarZ = 85000.0f;
        camera->updateViewEdges();
    }
}

// Gets the data of a step: either it follows the current one in the same chunk or it is read
// into the end of the other chunk, to be uncompressed towards its start. Then tells the
// models that are for this step.
void cf::CTaskREvtSequence::LoadStep(u32 idx) {
    if (mStepFile != nullptr) {
        return;
    }
    mSeqFlags &= ~FLAG_STEP_READ;
    EvtSeqStep* entry = EVT_SEQ_RECORD(EvtSeqStep, mSteps, idx);
    if (mStepData != nullptr && mStepData->mNextOffset != 0) {
        mStepData = mStepData->GetData<EvtSeqStepData>(mStepData->mNextOffset);
        mSeqFlags |= FLAG_STEP_READ;
    } else {
        u8* alloc = CREvtMem::getChunk(mChunkIndex == 0);
        mStepChunk = alloc;
        // Files are read in blocks of 0x800 bytes.
        s32 readSize = entry->mDataSize;
        s32 rem = readSize % 0x800;
        if (rem != 0) {
            readSize += 0x800 - rem;
        }
        u8* dest = alloc + mChunkSize - readSize;
        mStepFile = CDeviceFile::readFileToBuffer(
            dest, mPath.c_str(), this, entry->mFileOffset,
            entry->mDataSize);
        CDeviceFile::tryUpdateJobPriority(mStepFile, 2);
    }
    if (idx != 0) {
        for (s32 k = 0; k < spEvtSeqState->mSortedModelCount; k++) {
            cf::CREvtModel* e = spEvtSeqState->mSortedModels[k];
            if ((u32)idx == e->mParam->mLoadStep) {
                e->load();
            }
        }
    }
}

void cf::CREvtModel::load() {}

// Gives each object its data and its bind entry for the current step.
void cf::CTaskREvtSequence::StartStep() {
    mStepFrame = 0;
    EvtSeqStep* entry = EVT_SEQ_RECORD(EvtSeqStep, mSteps, mStep);
    EvtSeqStepData* stepData = mStepData;
    u32 n = 0;
    mStepResources = stepData->GetData<EvtSeqResource>(stepData->mResourceOffset);
    mModelBinds = stepData->GetBindList<EvtSeqModelBind>(stepData->mModelBindOffset);
    mEffectBinds = stepData->GetBindList<EvtSeqEffectBind>(stepData->mEffectBindOffset);
    mCameraBinds = stepData->GetBindList<EvtSeqCamBind>(stepData->mCameraBindOffset);
    mLightBinds = stepData->GetBindList<EvtSeqLightBind>(stepData->mLightBindOffset);

    // Cameras: a step without a length lasts as long as the camera animation.
    for (u32 i = 0; i < mData->mCameraCount; i++, n++) {
        nw4r::g3d::ResFileData* data = getStepResource<nw4r::g3d::ResFileData>(stepData, mCameraBinds[i].mDataIdx);
        static_cast<CREvtCamera*>(mObjects[n])->setEventData(data, &mCameraBinds[i]);
        if (entry->mLength == 0xFFFFFFFF) {
            entry->mLength = static_cast<CREvtCamera*>(mObjects[n])->mAnimLength;
        }
    }
    // Models.
    for (u32 i = 0; i < mData->mModelCount; i++) {
        nw4r::g3d::ResFileData* data = getStepResource<nw4r::g3d::ResFileData>(stepData, mModelBinds[i].mDataIdx);
        static_cast<cf::CREvtModel*>(mObjects[n++])->setEventData(data, &mModelBinds[i]);
    }
    // Effects.
    for (u32 i = 0; i < mData->mEffectCount; i++) {
        nw4r::g3d::ResFileData* data = getStepResource<nw4r::g3d::ResFileData>(stepData, mEffectBinds[i].mDataIdx);
        static_cast<CREvtEffect*>(mObjects[n++])->setEventData(data, &mEffectBinds[i]);
    }
    // Lights (only when the sequence has a light table).
    if (mLightParams != nullptr) {
        for (u32 i = 0; i < mData->mLightCount; i++) {
            void* data = getStepResource<void>(stepData, mLightBinds[i].mDataIdx);
            static_cast<CREvtLight*>(mObjects[n++])->setEventData(data, &mLightBinds[i]);
        }
    }
    // Movies.
    for (u32 i = 0; i < mData->mMovieCount; i++) {
        static_cast<CREvtMovie*>(mObjects[n++])->play();
    }

    if (entry->mFlags & EvtSeqStep::FLAG_ROOF_ON) {
        gmScene->mLgtCtrl->mFlags.set(CScnEnvLgtCtrlResList::FLAG_INDOOR);
    }
    if (entry->mFlags & EvtSeqStep::FLAG_ROOF_OFF) {
        gmScene->mLgtCtrl->mFlags.reset(CScnEnvLgtCtrlResList::FLAG_INDOOR);
    }
    if (0.0f != entry->mShadowLift) {
        setMaruShadowLift(entry->mShadowLift);
    }
    cf::CTaskCulling::setOccDisabled((entry->mFlags & EvtSeqStep::FLAG_OCCLUSION_OFF) != 0);
    mSeqFlags &= ~FLAG_STEP_MASK;
}

void* cf::CTaskREvtSequence::getResource(int idx) {
    if (spEvtSeqState->mResources == nullptr) {
        return nullptr;
    }
    return EvtSeqOffsetPtr<void>(spEvtSeqState->mData, spEvtSeqState->mResources[idx].mDataOffset);
}

// What an effect can be bound to in the first model with this name id.
IEffectAct* cf::CTaskREvtSequence::findEffectAct(u32 nameId) {
    for (u32 i = spEvtSeqState->mData->mCameraCount;
         i < spEvtSeqState->mData->mModelCount + spEvtSeqState->mData->mCameraCount; i++) {
        cf::CREvtModel* entry = static_cast<cf::CREvtModel*>(spEvtSeqState->mObjects[i]);
        if (nameId == entry->mParam->mNameId) {
            if (entry->getModel() != nullptr) {
                return entry->getModel()->getEffectAct();
            }
        }
    }
    return nullptr;
}

CScnItemModel* cf::CREvtModel::getModel() { return mModel; }

int cf::CTaskREvtSequence::getStepFrame() {
    if (spEvtSeqState == nullptr) {
        return 0;
    }
    return spEvtSeqState->mStepFrame;
}

u32 cf::CTaskREvtSequence::getStepLength() {
    if (spEvtSeqState == nullptr) {
        return 0;
    }
    return spEvtSeqState->getStep()->mLength;
}

int cf::CTaskREvtSequence::getFrame() {
    if (spEvtSeqState == nullptr) {
        return 0;
    }
    return spEvtSeqState->mFrame;
}

int cf::CTaskREvtSequence::getStepIndex() {
    if (spEvtSeqState == nullptr) {
        return 0;
    }
    return spEvtSeqState->mStep;
}

void cf::CTaskREvtSequence::Init() {
    mOldShadowLift = getMaruShadowLift();
    mMoveFunc = &CTaskREvtSequence::BootSequence;
}

void cf::CTaskREvtSequence::Term() {
    gmScene->setPalFixed(0);
    if (mStopped == 0) {
        StopSequence();
    }
    CTaskCulling::setOccDisabled(0);
    gmManagerFlags.reset(MANAGER_FLAG_EVENT_SEQUENCE);
    setMaruShadowLift(mOldShadowLift);
}

// name-guess, stripped. Evidence: .data holds a pointer to FinishSequence that nothing uses, behind the one that Init
// stores.
void cf::CTaskREvtSequence::RequestFinish() {
    mMoveFunc = &CTaskREvtSequence::FinishSequence;
}

// Frees everything and shows the actors, the map and the menus again.
void cf::CTaskREvtSequence::StopSequence() {
    CDeviceVI::waitForDrawDone();
    mStopped = 1;
    if (isEventPending()) {
        gmPauseFlags &= ~PAUSE_FLAG_FIELD_BGM_OFF;
        cf::CfGameManager::setDebugFlag(0x1000, 0);
    }
    cf::CREvtModelMap::showFieldMap();
    if (mSortedModels != nullptr) {
        mtl::MemManager::deallocate(mSortedModels);
        mSortedModels = nullptr;
    }
    cf::CTaskREvent* mgr = CTaskREvent::getInstance();
    mgr->mFlushDelay = 1;
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
         it != cf::CfGameManager::getPcList()->end(); it++) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        actor->setVisible(1);
        actor->setWeaponVisible(1);
        if (actor->mModel != nullptr) {
            actor->mModel->setHidden(0);
        }
    }
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getEnemyList()->begin();
         it != cf::CfGameManager::getEnemyList()->end(); it++) {
        static_cast<cf::CfObjectActor*>(*it)->setVisible(1);
    }
    if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) != 0 ||
        (spEvtSeqState->mSeqFlags & FLAG_HAS_MAP_MODEL) == 0) {
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getObjList()->begin();
             it != cf::CfGameManager::getObjList()->end(); it++) {
            cf::CfObjectModel* model = static_cast<cf::CfObjectModel*>(*it);
            if (model->mModel != nullptr) {
                model->mModel->setSuppressed(0);
            }
        }
        cf::CfMapEffectManager::setVisible(1);
    }
    if (isEventPending()) {
        gmSetMapItemEnable(1);
    }
    // Cancelling the read of the data frees its buffer too.
    if (mHeaderFile != nullptr) {
        CDeviceFile::cancel(mHeaderFile);
        mHeaderFile = nullptr;
    }
    if (mDataFile != nullptr) {
        CDeviceFile::cancel(mDataFile);
        mDataFile = nullptr;
        mData = nullptr;
    }
    if (mStepFile != nullptr) {
        CDeviceFile::cancel(mStepFile);
        mStepFile = nullptr;
    }
    if (mData != nullptr) {
        // A model can only be deleted once it is reset (FLAG_RESET).
        bool busy;
        cf::CREvtModel* model;
        do {
            busy = false;
            for (u32 i = 0; i < mObjects.size(); i++) {
                model = static_cast<cf::CREvtModel*>(mObjects[i]);
                if (model != nullptr && model->mType == cf::CREvtObj::TYPE_MODEL) {
                    model->reset();
                    if ((model->mFlags & cf::CREvtModel::FLAG_RESET) != 0) {
                        if (mObjects[i] != nullptr) {
                            delete mObjects[i];
                            mObjects[i] = nullptr;
                        }
                    }
                    busy = true;
                }
            }
        } while (busy);
        CREvtCamera::hideLods(0);
        for (u32 i = 0; i < mObjects.size(); i++) {
            if (mObjects[i] != nullptr) {
                delete mObjects[i];
                mObjects[i] = nullptr;
            }
        }
        // Show the map parts that were visible before the event.
        for (u32 i = 0; i < mData->mLodPartCount; i++) {
            EvtSeqLodPart* row = EVT_SEQ_RECORD(EvtSeqLodPart, mLodParts, i);
            if (row->mWasVisible != 0 && row->mWasVisible != 0xFF) {
                CTaskLOD::showLOD(row->mLod);
            }
        }
        if (!isFlag(FLAG_MUTE)) {
            // BGM changes the sequence has not reached yet.
            if (mBgmChanged == 0 && mSoundEvents != nullptr) {
                for (u32 i = 0; i < mData->mSoundEventCount; i++) {
                    EvtSeqSoundEvent* e = EVT_SEQ_RECORD(EvtSeqSoundEvent, mSoundEvents, i);
                    if (e->mFrame != 0 && e->mFrame >= (s32)mFrame) {
                        switch (e->mKind) {
                        case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_SUB_BGM_PLAY:
                            MenuSndManager::playSubBgm(e->mBgmName, 1, e->GetFadeSec(), 1.0f);
                            break;
                        case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_BGM_PLAY:
                            if (e->mCondition == EvtSeqSoundEvent::CONDITION_NONE ||
                                (e->mCondition == EvtSeqSoundEvent::CONDITION_NOT_AT_NIGHT && !isNight()) ||
                                (e->mCondition == EvtSeqSoundEvent::CONDITION_AT_NIGHT && isNight())) {
                                MenuSndManager::playBgm(e->mBgmName, e->GetFadeSec(), 1.0f, 1);
                            }
                            break;
                        }
                    }
                }
            }
            if (mSoundEvents != nullptr) {
                for (u32 i = 0; i < mData->mSoundEventCount; i++) {
                    EvtSeqSoundEvent* e = EVT_SEQ_RECORD(EvtSeqSoundEvent, mSoundEvents, i);
                    switch (e->mKind) {
                    case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_KEEP_EVENT_BGM:
                        gMenuSndFlags.set(MenuSndFlags::EVENT_BGM);
                        break;
                    case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_HOLD_FIELD_BGM:
                        gMenuSndFlags.clear(MenuSndFlags::EVENT_BGM);
                        break;
                    }
                }
            }
        }
    }
    if (isFlag(FLAG_MUTE)) {
        if ((gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
            CTaskGame::closeStream();
        }
        MenuSndManager::stopBgm(0, 0.0f);
        MenuSndManager::stopSubBgm(0.0f);
    } else {
        if (isEventPending() && (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) == 0) {
            CTaskGame::closeStream();
        }
    }
    if (!isEventPending() && mData != nullptr &&
        mData->mEndFade == EvtSeqData::END_FADE_NONE) {
        gmScene->startFade(0, ml::CCol4::black);
    }
    if (mHeader != nullptr) {
        mtl::MemManager::deallocate(mHeader);
        mHeader = nullptr;
    }
    if (isFlag(FLAG_HAS_TEXT)) {
        gmScene->removeRenderCB(this);
        releaseSubtitles();
    }
    CREvtMem::freeChunks();
    cf::CfGameManager::endEventSequence();
    if (cf::CfGameManager::getMap() != nullptr && cf::CfGameManager::getMap()->mEnvLgtCtrl != nullptr) {
        cf::CfGameManager::getMap()->mEnvLgtCtrl->setActive(1);
    }
    if (isEventPending()) {
        CMapSounds::setDisabled(0);
    }
    CMapSounds::setKeepWeather(0);
    CGame::setTaskManagerUpdateCount(1);
    mData = nullptr;
    if (isFlag(FLAG_SCENE_HEAP)) {
        holdTexWork(0);
    }
    if (!CMenuMiniMap2::isCreated()) {
        if (isEventPending() ||
            strstr(mPath.c_str(), "vs17210100") == nullptr) {
            CUICfManager::createMiniMap();
        }
    }
    if (isFlag(FLAG_RESTORE_MENUS)) {
        if (!CMenuVision::isCreated()) {
            CUIBattleManager::createVisionMenu();
        }
        if (CMenuEnemyState::getInstance() == nullptr) {
            CUICfManager::createEnemyStateMenu();
        }
    }
}

void cf::CTaskREvtSequence::Draw() {}

bool cf::CTaskREvtSequence::OnFileEvent(CEventFile* ev) {
    if (ev->mFileHandle == mHeaderFile) {
        if (ev->mResult == CBM_DONE) {
            mSeqFlags |= FLAG_HEADER_READ;
            mHeader = reinterpret_cast<EvtSeqData*>(mHeaderFile->getData());
            EvtSeqDecode(ev->mName,
                static_cast<EvtSeqData*>(ev->mData), 0x800);
        }
        mHeaderFile = nullptr;
        return true;
    }
    if (ev->mFileHandle == mDataFile) {
        if (ev->mResult == CBM_DONE) {
            mSeqFlags |= FLAG_DATA_READ;
            EvtSeqDecode(ev->mName,
                static_cast<EvtSeqData*>(ev->mData), 0xFFFFFFFF);
            s32 lang = CDeviceSC::getLanguage();
            if ((u8)lang > 5) {
                lang = 1;
            }
            u32 v = mData->mTexts[lang].mOffset;
            if (lang <= 5 && v < ev->mLength) {
                mSeqFlags |= FLAG_HAS_TEXT;
                gmScene->addRenderCB(this, 0x12, 0);
                initSubtitles(gmScene->getView(-1));
                setSubtitles(EvtSeqOffsetPtr<u8>(mData, v));
            }
        }
        mDataFile = nullptr;
        return true;
    }
    if (ev->mFileHandle == mStepFile) {
        if (ev->mResult == CBM_DONE) {
            mSeqFlags |= FLAG_STEP_READ;
            mChunkIndex = mChunkIndex == 0;
            memset(&mCxBuffer, 0, sizeof(mCxBuffer));
            CXInitUncompContextLH(&mCxBuffer, mStepChunk);
            mSeqFlags |= FLAG_UNCOMPRESSING;
            mStepSource = mStepFile->mDest;
        }
        mStepFile = nullptr;
        return true;
    }
    return false;
}

// Another object model of the sequence with the same name.
cf::CREvtModelObj* cf::CREvtModelObj::findSameName() {
    EvtSeqData* data = spEvtSeqState->mData;
    u32 limit = spEvtSeqState->mObjects.mCount;
    u32 end;
    u32 i = data->mCameraCount;
    end = i + data->mModelCount;
    if (end > limit) {
        end = limit;
    }
    for (; i < end; i++) {
        cf::CREvtModel* entry = static_cast<cf::CREvtModel*>(spEvtSeqState->mObjects[i]);
        if (entry->mModelKind == cf::CREvtModel::MODEL_OBJ && entry != this) {
            if (strcmp(getName(), entry->getName()) == 0) {
                return static_cast<cf::CREvtModelObj*>(entry);
            }
        }
    }
    return nullptr;
}

// Whether another object model with the same name is loading or loaded.
bool cf::CREvtModelObj::isSameNameBusy() {
    EvtSeqData* data = spEvtSeqState->mData;
    u32 limit = spEvtSeqState->mObjects.mCount;
    u32 end;
    u32 i = data->mCameraCount;
    end = i + data->mModelCount;
    if (end > limit) {
        end = limit;
    }
    for (; i < end; i++) {
        cf::CREvtModelObj* entry = static_cast<cf::CREvtModelObj*>(spEvtSeqState->mObjects[i]);
        if (entry->mModelKind == cf::CREvtModel::MODEL_OBJ && entry != this) {
            if (strcmp(getName(), entry->getName()) == 0) {
                int busy =
                    entry->mFileData != nullptr || entry->mFile != nullptr;
                if (busy) {
                    return true;
                }
            }
        }
    }
    return false;
}

cf::CTaskREvtSequence* cf::CTaskREvtSequence::create(CProcess* parent, const char* name) {
    cf::CTaskREvtSequence* task = new (CWorkThreadSystem::getWorkMem()) cf::CTaskREvtSequence(name);
    task->Regist(parent, false);
    return task;
}

// The next functions look `name` up in the user data of the character animations and return 0 when it is not there.
// Only the first animation that has user data counts.
int EvtSeqGetUserInt(CScnItemAnim* anim, const char* name, s32* out) {
    int numAnmChr = anim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(anim->getChr(i));
        nw4r::g3d::ResUserData userData(anmChr.GetResUserData());
        if (userData.IsValid()) {
            nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(name);
            if (item.IsValid()) {
                nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
                u32 numData = item.GetNumData();
                *out = item.GetValueS32Array()[0];
                return 1;
            }
            break;
        }
    }
    return 0;
}

int EvtSeqGetUserInts(CScnItemAnim* anim, const char* name, const s32** out, s32* count) {
    int numAnmChr = anim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(anim->getChr(i));
        nw4r::g3d::ResUserData userData(anmChr.GetResUserData());
        if (userData.IsValid()) {
            nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(name);
            if (item.IsValid()) {
                nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
                *count = item.GetNumData();
                *out = item.GetValueS32Array();
                return 1;
            }
            break;
        }
    }
    return 0;
}

int EvtSeqGetUserFloat(CScnItemAnim* anim, const char* name, f32* out) {
    int numAnmChr = anim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(anim->getChr(i));
        nw4r::g3d::ResUserData userData(anmChr.GetResUserData());
        if (userData.IsValid()) {
            nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(name);
            if (item.IsValid()) {
                nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
                u32 numData = item.GetNumData();
                *out = item.GetValueF32Array()[0];
                return 1;
            }
            break;
        }
    }
    return 0;
}

int EvtSeqGetUserString(CScnItemAnim* anim, const char* name, const char** out) {
    int numAnmChr = anim->mResFile.GetResAnmChrNumEntries();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(anim->getChr(i));
        nw4r::g3d::ResUserData userData(anmChr.GetResUserData());
        if (userData.IsValid()) {
            nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(name);
            if (item.IsValid()) {
                nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
                *out = item.GetValueString();
                return 1;
            }
            break;
        }
    }
    return 0;
}

// name-guess, stripped, and the body is a guess. Evidence: the texts "%d:", "0" and "%d" stand unused in the string
// pool between "vs17210100" and "timevis".
void EvtSeqMakeTimeText(char* text, int minute, int second) {
    sprintf(text, "%d:", minute);
    if (second < 10) {
        strcat(text, "0");
    }
    char number[8];
    sprintf(number, "%d", second);
    strcat(text, number);
}

// Whether the model is hidden at this time. "timevis" of the animation: 1 it is there only by day, 2 only in the
// evening, 3 only at night, 4 not at night.
int EvtSeqIsHiddenNow(CScnItemAnim* anim) {
    if (CTaskEnvironment::getInstance() == nullptr) {
        return 0;
    }
    s32 timeVisible = 0;
    EvtSeqGetUserInt(anim, "timevis", &timeVisible);
    CTaskEnvironment::getInstance();
    int dayPart = (int)CTaskEnvironment::getDayPart();
    switch (timeVisible) {
    case 1:
        return dayPart != 0;
    case 2:
        return dayPart != 1;
    case 3:
        return dayPart != 2;
    case 4:
        return dayPart == 2;
    }
    return 0;
}

// Uncompresses a piece of the next step and runs the sound events of the current frame.
void cf::CTaskREvtSequence::UpdateSoundEvents() {
    if (CMenuMiniMap2::isCreated()) {
        CMenuMiniMap2::requestClose();
    }
    if (isEventPending()) {
        cf::CfGameManager::setDebugFlag(0x1000, 1);
    }
    if (isFlag(FLAG_UNCOMPRESSING)) {
        if (CXReadUncompLH(&mCxBuffer, mStepSource, 0x2000) <= 0) {
            mSeqFlags &= ~FLAG_UNCOMPRESSING;
            mStepData = EvtSeqOffsetPtr<EvtSeqStepData>(mStepChunk, 0);
        } else {
            mStepSource += 0x2000;
        }
    }
    seekSubtitle(mFrame);
    if (mSoundEvents == nullptr) {
        return;
    }
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }
    for (u32 i = 0; i < mData->mSoundEventCount; i++) {
        EvtSeqSoundEvent* e = EVT_SEQ_RECORD(EvtSeqSoundEvent, mSoundEvents, i);
        if (e->mFrame != 0 && e->mFrame == (s32)mFrame) {
            f32 fadeSec = e->GetFadeSec();
            switch (e->mKind) {
            case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_SUB_BGM_PLAY:
                MenuSndManager::playSubBgm(e->mBgmName, 1, fadeSec, 1.0f);
                mBgmChanged = 1;
                break;
            case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_BGM_PLAY:
                if (e->mCondition == EvtSeqSoundEvent::CONDITION_NONE ||
                    (e->mCondition == EvtSeqSoundEvent::CONDITION_NOT_AT_NIGHT && !isNight()) ||
                    (e->mCondition == EvtSeqSoundEvent::CONDITION_AT_NIGHT && isNight())) {
                    MenuSndManager::playBgm(e->mBgmName, fadeSec, 1.0f, 1);
                }
                cf::CfGameManager::clearBgmEntries();
                mBgmChanged = 1;
                break;
            case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_BGM_STOP:
                MenuSndManager::stopBgm(0, fadeSec);
                break;
            case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_BGM_VOLUME:
                MenuSndManager::setVolume(MenuSndManager::SLOT_BGM, SoundSlot::FADE_ACTION_NONE,
                                          0.01f * e->mVolume, fadeSec);
                MenuSndManager::setVolume(MenuSndManager::SLOT_SUB_BGM, SoundSlot::FADE_ACTION_NONE,
                                          0.01f * e->mVolume, fadeSec);
                break;
            case EvtSeqSoundEvent::EVT_SEQ_ENTRY_TYPE_KEEP_WEATHER_SOUNDS:
                CMapSounds::setKeepWeather(1);
                break;
            }
        }
    }
}

// Hides the map parts that belong to the visible map models.
void cf::CTaskREvtSequence::HideLodParts() {
    if (mLodParts == nullptr) {
        return;
    }
    for (u32 i = 0; i < mData->mModelCount; i++) {
        cf::CREvtModelMap* entry = static_cast<cf::CREvtModelMap*>(mObjects[mData->mCameraCount + i]);
        if (entry->mModelKind == cf::CREvtModel::MODEL_MAP) {
            if (entry->mVisible == 0) {
                return;
            }
            for (u32 j = 0; j < mData->mLodPartCount; j++) {
                EvtSeqLodPart* e = EVT_SEQ_RECORD(EvtSeqLodPart, mLodParts, j);
                if (strcmp(e->mName, entry->getName()) == 0) {
                    if (e->mWasVisible == 0xFF) {
                        e->mWasVisible = (u8)CTaskLOD::isLODVisible(e->mLod);
                    }
                    CTaskLOD::hideLOD(e->mLod);
                }
            }
        }
    }
}

// Sorts the sequence's model list by the step the models are for (mLoadStep).
static inline void sortModels() {
    bool swapped;
    do {
        swapped = false;
        for (s32 i = 0; i < spEvtSeqState->mSortedModelCount - 1; i++) {
            if (spEvtSeqState->mSortedModels[i]->mParam->mLoadStep > spEvtSeqState->mSortedModels[i + 1]->mParam->mLoadStep) {
                cf::CREvtModel* next = spEvtSeqState->mSortedModels[i + 1];
                spEvtSeqState->mSortedModels[i + 1] = spEvtSeqState->mSortedModels[i];
                spEvtSeqState->mSortedModels[i] = next;
                swapped = true;
            }
        }
    } while (swapped);
}

// Adds this model to the sequence's sorted list. It takes the place of a model with the same name that is for a later
// step.
void cf::CREvtModel::insertIntoModelList() {
    s32 count;
    CREvtModelParam* other;
    CREvtModelParam* param;
    cf::CTaskREvtSequence& seq = *spEvtSeqState;
    count = seq.mSortedModelCount;
    for (s32 i = 0; i < count; i++) {
        param = mParam;
        other = seq.getModel(i)->mParam;
        if (strcmp(other->mName, param->mName) == 0 && other->mLoadStep > param->mLoadStep) {
            seq.getModels()[i] = this;
            sortModels();
            return;
        }
    }
    spEvtSeqState->mSortedModels[seq.mSortedModelCount++] = this;
    sortModels();
}

// Counts the claim of the current step (a pc model weighs 6) and reports the claimed step.
inline int cf::CREvtModel::claimStep(cf::CTaskREvtSequence* seq, u32 step, s32* out) {
    if (mModelKind == cf::CREvtModel::MODEL_PC) {
        seq->mClaims[step] += 6;
    } else {
        seq->mClaims[step] += 1;
    }
    if (out != nullptr) {
        *out = mParam->mLoadStep;
    }
    return 1;
}

// Tells whether the model has to be loaded in the current step; `out` receives the step it is for.
bool cf::CREvtModel::isLoadDue(s32* out) {
    if ((s32)spEvtSeqState->mStep >= 1 && (s32)spEvtSeqState->mStepFrame < 3) {
        return false;
    }
    if (isFlag(cf::CREvtModel::FLAG_UNLOADED)) {
        for (int i = 0; i < 8; i++) {
            u16 steps = mParam->mReloadSteps[i];
            if (steps == 0) {
                break;
            }
            u32 step = steps & 0xFF;
            if ((s32)spEvtSeqState->mStep == (s32)(step - (spEvtSeqState->mData->mLoadAhead + 2))) {
                if (out != nullptr) {
                    *out = step;
                }
                return true;
            }
        }
        return false;
    }
    if (mParam->mLoadStep < 2) {
        if (out != nullptr) {
            *out = mParam->mLoadStep;
        }
        return true;
    }
    if ((mParam->mFlags & CREvtModelParam::FLAG_ALWAYS_DUE) != 0) {
        return true;
    }
    s32 frames = 0;
    if (!isNotLoadedAhead()) {
        u32 target = mParam->mLoadStep;
        s32 step = spEvtSeqState->mStep;
        if (target - step < spEvtSeqState->mData->mLoadAhead + 3) {
            for (s32 i = mParam->mLoadStep - 1; i >= step; i--) {
                frames += EVT_SEQ_RECORD(EvtSeqStep, spEvtSeqState->mSteps, i)->mLength;
                if (spEvtSeqState->getClaims(i) < 8 && frames >= 150) {
                    return claimStep(spEvtSeqState, step, out);
                }
            }
        }
        if (target - step < spEvtSeqState->mData->mLoadAhead + 5) {
            for (s32 i = mParam->mLoadStep - 1; i >= step; i--) {
                if (spEvtSeqState->getClaims(i) < 8) {
                    return claimStep(spEvtSeqState, step, out);
                }
            }
        }
    }
    if (spEvtSeqState->mStep == mParam->mLoadStep - 1) {
        return claimStep(spEvtSeqState, spEvtSeqState->mStep, out);
    }
    return false;
}

// The weapon to show in place of the one with the token: the one its owner carries in the party, else the one in the
// owner's equipment, else the token itself. The tens of the first number of a weapon are its owner.
u32 EvtSeqGetWeaponToken(u32 token) {
    u32 kind, number1, number2, number3;
    unpackToken(token, &kind, &number1, &number2, &number3);
    u32 weaponKind, weaponNumber1, weaponNumber2, weaponNumber3;
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
         it != cf::CfGameManager::getPcList()->end(); it++) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(*it);
        CScnItemModel* weapon = actor->mWeaponModels[0];
        if (weapon != nullptr) {
            u32 weaponToken = parseTokenFile(weapon->getName());
            unpackToken(weaponToken, &weaponKind, &weaponNumber1, &weaponNumber2, &weaponNumber3);
            if (weaponNumber1 / 10 == number1 / 10) {
                return weaponToken;
            }
        }
        weapon = actor->mWeaponModels[1];
        if (weapon != nullptr) {
            u32 weaponToken = parseTokenFile(weapon->getName());
            unpackToken(weaponToken, &weaponKind, &weaponNumber1, &weaponNumber2, &weaponNumber3);
            if (weaponNumber1 / 10 == number1 / 10) {
                return weaponToken;
            }
        }
    }
    u32 equipped = cf::CfGameManager::getCharSlotRes(number1 / 10, cf::CtrlObjectParamEquipStats::SLOT_WEAPON);
    unpackToken(equipped, &weaponKind, &weaponNumber1, &weaponNumber2, &weaponNumber3);
    u32 result = token;
    if (weaponNumber1 / 10 == number1 / 10) {
        result = equipped;
    }
    return result;
}

void cf::CTaskREvtSequence::cbRenderBefore(CScn*) {
    if (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) {
        return;
    }
    drawSubtitle();
}

void cf::CTaskREvtSequence::holdStart() {
    if (spEvtSeqState != nullptr) {
        spEvtSeqState->mSeqFlags |= cf::CTaskREvtSequence::FLAG_HOLD;
    }
}

void cf::CTaskREvtSequence::releaseStart() {
    if (spEvtSeqState != nullptr) {
        spEvtSeqState->mSeqFlags &= ~cf::CTaskREvtSequence::FLAG_HOLD;
    }
}

// name-guess. Whether the first other pc model of the event is Fiora, too. When it is someone else, every later call
// says yes.
int cf::CREvtModelPc::needsOwnFiles() {
    if (spEvtSeqState->mSeqFlags & cf::CTaskREvtSequence::FLAG_PC_OWN_FILES) {
        return 1;
    }
    u32 end = spEvtSeqState->mData->mCameraCount + spEvtSeqState->mData->mModelCount;
    if (end > spEvtSeqState->mObjects.size()) {
        end = spEvtSeqState->mObjects.size();
    }
    for (u32 i = spEvtSeqState->mData->mCameraCount; i < end; i++) {
        cf::CREvtModel* model =
            static_cast<cf::CREvtModel*>(spEvtSeqState->mObjects[i]);
        if (model->mModelKind == cf::CREvtModel::MODEL_PC && model != this) {
            u32 kind, charaId, variant, part;
            unpackToken(model->mParam->mResId, &kind, &charaId, &variant, &part);
            if (charaId == cf::CHARA_FIORA || charaId == cf::CHARA_FIORA_MECHON) {
                return 1;
            }
            spEvtSeqState->mSeqFlags |= cf::CTaskREvtSequence::FLAG_PC_OWN_FILES;
            break;
        }
    }
    return 0;
}

u32 cf::CTaskREvtSequence::moviesUseMem2() {
    if (spEvtSeqState == nullptr) {
        return 0;
    }
    EvtSeqData* data = spEvtSeqState->mData;
    if (data == nullptr) {
        return 0;
    }
    return (data->mFlags & EvtSeqData::FLAG_MOVIE_MEM2) != 0;
}

bool cf::CTaskREvtSequence::isNight() {
    if (spEvtSeqState == nullptr) {
        return false;
    }
    return cf::CfGameManager::getTimeOfDay() == TIME_OF_DAY_NIGHT;
}

// XOR cipher keyed on the file's base name: byte = seed ^ ~(byte ^ key[i]), with seed
// counting up per byte. The head is always decoded, the rest up to `limit`.
void EvtSeqDecode(const char* path, EvtSeqData* buf, s32 limit) {
    ml::FixStr<32> name;
    name = ml::CPathUtil::getFilePtrFromPath(path);
    ml::CPathUtil::removeExt(name);

    u8* data = reinterpret_cast<u8*>(buf);
    u8 seed = 0xC2;
    u8 keyIdx = 0;
    int i;
    for (i = 0; i < 0x84; i++) {
        u8 c = data[i];
        data[i] = seed ^ (u8)~(c ^ name.mString[keyIdx++]);
        seed++;
        if (keyIdx >= name.mLength) {
            keyIdx = 0;
        }
    }

    int end = buf->mCipherSize + 0x800;
    for (; i < end; i++) {
        if (limit >= 0 && i >= limit) {
            break;
        }
        u8 c = data[i];
        data[i] = seed ^ (u8)~(c ^ name.mString[keyIdx++]);
        seed++;
        if (keyIdx >= name.mLength) {
            keyIdx = 0;
        }
    }
}

void cf::CTaskREvtSequence::setWaitForStream(bool flag) {
    if (spEvtSeqState == nullptr) {
        return;
    }
    if (flag) {
        spEvtSeqState->mSeqFlags |= cf::CTaskREvtSequence::FLAG_WAIT_FOR_STREAM;
    } else {
        spEvtSeqState->mSeqFlags &= ~cf::CTaskREvtSequence::FLAG_WAIT_FOR_STREAM;
    }
}

bool cf::CTaskREvtSequence::isWaitingForStep() {
    if (spEvtSeqState == nullptr) {
        return false;
    }
    return (spEvtSeqState->mSeqFlags & FLAG_WAIT_FOR_STEP) != 0;
}

// Whether the sequence may be moved several frames at once: not at the very start of a step
// and not in its last 3 frames.
bool cf::CTaskREvtSequence::canCatchUp() {
    if ((int)mStepFrame <= 1 && (int)mStep > 0) {
        return false;
    }
    if (mStepFrame >= getStep()->mLength - 3) {
        return false;
    }
    return true;
}
