// Realtime event model map.

#include <string.h>
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/realtimeevt/CREvtModelMap.hpp"
#include <decomp.h>
#include "kyoshin/realtimeevt/CREvtLight.hpp"
#include "libs/monolib/src/scn/IScnEnvCtl.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfGimmick.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/FixStr.hpp"
#include "include/kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"

#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"

#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"  // env-controller list owner (CScn::mLgtCtrl)

#include "monolib/scn/CScnTexWorkMan.hpp"

namespace cf {

CREvtModelMap* CREvtModelMap::sFieldMapModel;
CREvtModelMap* CREvtModelMap::sVisibleModel;

CREvtModelMap::CREvtModelMap(CREvtModelParam* pData)
    : CREvtModel(pData, MODEL_MAP),
      mVisible(1),
      mIsFieldMap(0),
      mMapFile(nullptr),
      mMapData(nullptr),
      mLodFile(nullptr),
      mLodData(nullptr),
      mLightFile(nullptr),
      mLightData(nullptr),
      mLightCtrl(nullptr),
      mMapModel(nullptr),
      mObjCount(0),
      mLoadStep(-1)
{
    memset(mObjVisible, 0, sizeof(mObjVisible));
    u32 kind, mapId, areaId, number3;
    unpackToken(mParam->mResId, &kind, &mapId, &areaId, &number3);
    if (kind == RES_KIND_MAP) {
        mIsFieldMap = 1;
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepLoad);
        mFlags |= FLAG_READY;
        sVisibleModel = this;
    } else {
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepWaitForLoad);
        insertIntoModelList();
        if (mParam->mLoadStep != 0) {
            mFlags |= FLAG_READY | FLAG_WAITS;
        }
    }
}

CREvtModelMap::~CREvtModelMap()
{
    if (mIsFieldMap) {
        setMono(0);
        if (cf::CfGameManager::getMap()) {
            cf::CfGameManager::getMap()->setVisible(1);
        }
        CTaskLOD::enableLOD();
        if (mObjCount > 0) {
            s32 i = 0;
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getObjList()->begin();
                 it != cf::CfGameManager::getObjList()->end(); it++, i++) {
                (*it)->setVisible(mObjVisible[i] != 0);
            }
        }
        sFieldMapModel = nullptr;
        if (cf::CfGameManager::getMapEffectManager()) {
            cf::CfGameManager::getMapEffectManager();
            cf::CfMapEffectManager::setVisible(1);
        }
    }
    reset();
    CTaskLOD::restorePrimaryLOD();
}

bool CREvtModelMap::isMapModel() {
    return mParam->mName[0] == 'm' && mParam->mName[1] == 'a';
}

bool CREvtModelMap::isBusy()
{
    return mMapFile || mLodFile || mLightFile;
}

int CREvtModelMap::reset()
{
    if (mFlags & FLAG_RESET) {
        return 0;
    }
    CREvtModel::reset();
    if (mMapModel) {
        CScn::releaseItem(mMapModel);
        mMapModel = nullptr;
    }
    if (mLightCtrl) {
        gmScene->mLgtCtrl->removeController(mLightCtrl);
        mLightCtrl = nullptr;
    }
    nw4r::g3d::ResFileData* mapData = mMapData;
    if (mapData) {
        if (mapData) {
            mtl::MemManager::deallocate(mapData);
            mMapData = nullptr;
        }
    }
    u8* lodData = mLodData;
    if (lodData) {
        if (lodData) {
            mtl::MemManager::deallocate(lodData);
            mLodData = nullptr;
        }
    }
    u8* lightData = mLightData;
    if (lightData) {
        if (lightData) {
            mtl::MemManager::deallocate(lightData);
            mLightData = nullptr;
        }
    }
    if (mMapFile) {
        CDeviceFile::cancel(mMapFile);
    }
    if (mLodFile) {
        CDeviceFile::cancel(mLodFile);
    }
    if (mLightFile) {
        CDeviceFile::cancel(mLightFile);
    }
    mMapFile = nullptr;
    mLodFile = nullptr;
    mLightFile = nullptr;
    return 1;
}

void CREvtModelMap::hideFieldMap()
{
    if (CREvtModelMap::sFieldMapModel) {
        return;
    }
    if (cf::CfGameManager::getMap()) {
        cf::CfObjectMap* map = cf::CfGameManager::getMap();
        map->setVisible(0);
        CTaskLOD::disableLOD();
    }
}

void CREvtModelMap::showFieldMap()
{
    if (CREvtModelMap::sFieldMapModel) {
        return;
    }
    cf::CfObjectMap* map = cf::CfGameManager::getMap();
    map->setVisible(1);
    CTaskLOD::enableLOD();
}

void CREvtModelMap::stepWaitForLoad()
{
    s32* loadStep = &mLoadStep;
    *loadStep = -1;
    if (isLoadDue(loadStep)) {
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepLoad);
    }
}

void CREvtModelMap::stepLoad()
{
    mFlags |= FLAG_LOAD_STARTED;
    if (mIsFieldMap) {
        sFieldMapModel = this;
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepUpdate);
        mFlags |= FLAG_LOADED | FLAG_READY;
        cf::CfObjectMap* map = cf::CfGameManager::getMap();
        formatToken(mBasePath, map->mResToken, 1, 0);
        mBasePath += ".lod";
    } else {
        ml::FixStr<32> baseBuf;
        ml::FixStr<32> filePath;
        baseBuf = "/obj/";
        filePath = baseBuf;
        filePath += mParam->mName;
        filePath += ".map";
        if (CDeviceFile::getFileSize(filePath.mString, 1) > 0) {
            u32 paramFlags = mParam->mFlags;
            if ((paramFlags & CREvtModelParam::FLAG_SCENE_HEAP) &&
                !(paramFlags & CREvtModelParam::FLAG_EXTERNAL_PACK)) {
                mtl::ALLOC_HANDLE handle = gmScene->getBaseHandle();
                mMapFile = CDeviceFile::readFile(
                    handle, filePath.mString, this, 0, 0);
                CDeviceFile::addHandleFallback(mMapFile, mtl::MemManager::getHandleMEM2());
            } else {
                mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
                mMapFile = CDeviceFile::readFile(
                    handle, filePath.mString, this, 0, 0);
                CDeviceFile::addHandleFallback(mMapFile, gmScene->getBaseHandle());
            }
            if (CTaskREvtSequence::usesSceneHeap()) {
                CDeviceFile::addHandleFallback(mMapFile, getTexWorkMemHandle());
            }
            CDeviceFile::addHandleFallback(mMapFile, mtl::MemManager::getHandleMEM1());
            if (mParam->mFlags & CREvtModelParam::FLAG_TAIL_ALLOC) {
                CDeviceFile::setHandleTailAlloc(mMapFile);
            }
            filePath = baseBuf;
            filePath += mParam->mName;
            filePath += ".lod";
            if (CDeviceFile::getFileSize(filePath.mString, 1) > 0) {
                if (mParam->mFlags & CREvtModelParam::FLAG_SCENE_HEAP) {
                    mtl::ALLOC_HANDLE handle = gmScene->getBaseHandle();
                    mLodFile = CDeviceFile::readFile(
                        handle, filePath.mString, this, 0, 0);
                    CDeviceFile::addHandleFallback(mLodFile, mtl::MemManager::getHandleMEM2());
                } else {
                    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
                    mLodFile = CDeviceFile::readFile(
                        handle, filePath.mString, this, 0, 0);
                    CDeviceFile::addHandleFallback(mLodFile, gmScene->getBaseHandle());
                }
                if (CTaskREvtSequence::usesSceneHeap()) {
                    CDeviceFile::addHandleFallback(mLodFile, getTexWorkMemHandle());
                }
                CDeviceFile::addHandleFallback(mLodFile, mtl::MemManager::getHandleMEM1());
                if (mParam->mFlags & CREvtModelParam::FLAG_TAIL_ALLOC) {
                    CDeviceFile::setHandleTailAlloc(mLodFile);
                }
            }
            filePath = baseBuf;
            filePath += mParam->mName;
            filePath += ".lgt";
            if (CDeviceFile::getFileSize(filePath.mString, 1) > 0) {
                u32 paramFlags = mParam->mFlags;
                if ((paramFlags & CREvtModelParam::FLAG_SCENE_HEAP) &&
                    !(paramFlags & CREvtModelParam::FLAG_EXTERNAL_PACK)) {
                    mLightFile = CDeviceFile::readFile(
                        gmScene->getBaseHandle(), filePath.mString, this, 0, 0);
                    CDeviceFile::addHandleFallback(mLightFile, mtl::MemManager::getHandleMEM2());
                } else {
                    mLightFile = CDeviceFile::readFile(
                        mtl::MemManager::getHandleMEM2(), filePath.mString, this, 0, 0);
                    CDeviceFile::addHandleFallback(mLightFile, gmScene->getBaseHandle());
                }
                if (CTaskREvtSequence::usesSceneHeap()) {
                    // Retail gives the heap to the LOD file once more, not to the light file.
                    CDeviceFile::addHandleFallback(mLodFile, getTexWorkMemHandle());
                }
                CDeviceFile::addHandleFallback(mLightFile, mtl::MemManager::getHandleMEM1());
                if (mParam->mFlags & CREvtModelParam::FLAG_TAIL_ALLOC) {
                    CDeviceFile::setHandleTailAlloc(mLightFile);
                }
            }
            mFlags |= FLAG_FILES_ASKED;
            mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepSetup);
        } else {
            mFlags |= FLAG_LOADED | FLAG_READY;
            mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepUpdate);
        }
    }
}

void CREvtModelMap::stepSetup()
{
    if (mFlags & FLAG_FILES_ASKED) {
        if (!mMapFile && mMapData && !mMapModel) {
            mMapModel = gmScene->loadModel(mMapData, 7, 1);
            mMapModel->setVisible(0);
            mMapModel->setAnimSpeed(0.0f);
            mMapModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);
            mVisible = 0;
            if (sVisibleModel == this) {
                sVisibleModel = nullptr;
            }
        }
        if (mLodFile || mLightFile || mMapFile) {
            if (!(mFlags & FLAG_FILE_MISSING)) {
                return;
            }
        }
        mFlags |= FLAG_LOADED | FLAG_READY;
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepUpdate);
    } else {
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepUpdate);
    }
}

void CREvtModelMap::stepUpdate()
{
    if (mMapModel) {
        f32 frame = (f32)(s32)CTaskREvtSequence::getStepFrame();
        mMapModel->setAnimFrame(frame);
    }
    setMono(CREvtCamera::isMonochrome());
    releaseAfterLastStep();
}

void CREvtModelMap::setModelVisible(u32 visible)
{
    if (mIsFieldMap) {
        if (cf::CfGameManager::getMap()) {
            if (CREvtCamera::hidesMpf()) {
                cf::CfGameManager::getMap()->mMpf.mFlags &= ~MpfMapPart::FLAG_VISIBLE;
            } else if (visible) {
                cf::CfGameManager::getMap()->mMpf.mFlags |= MpfMapPart::FLAG_VISIBLE;
            }
        }
    }
    if (mVisible != visible) {
        if (mIsFieldMap) {
            if (cf::CfGameManager::getMap()) {
                cf::CfGameManager::getMap()->setVisible(visible);
            }
            if (visible) {
                CTaskLOD::restorePrimaryLOD();
                sVisibleModel = this;
            } else {
                if (sVisibleModel == this) {
                    CTaskLOD::disableLOD();
                    sVisibleModel = nullptr;
                }
            }
            if (cf::CfGameManager::getMapEffectManager()) {
                cf::CfGameManager::getMapEffectManager();
                cf::CfMapEffectManager::setVisible(visible);
            }
            s32 i = 0;
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getObjList()->begin();
                 it != cf::CfGameManager::getObjList()->end(); it++) {
                if (!visible) {
                    int isVisible = (*it)->isVisible();
                    mObjVisible[i] = (u8)isVisible;
                    mObjCount++;
                    (*it)->setVisible(0);
                } else {
                    (*it)->setVisible(mObjVisible[i] != 0);
                }
                i++;
            }
            if (visible) {
                mObjCount = 0;
            }
        } else if (mMapModel) {
            if (visible) {
                if (mLodData) {
                    CTaskLOD::openLODFile(mLodData, 1);
                }
                if (mLightData) {
                    mLightCtrl = gmScene->mLgtCtrl->createController(mLightData, 7);
                    if (cf::CfGameManager::getMap() &&
                        cf::CfGameManager::getMap()->mEnvLgtCtrl) {
                        IScnEnvCtl* mapLight = cf::CfGameManager::getMap()->mEnvLgtCtrl;
                        mapLight->setActive(0);
                    }
                }
                sVisibleModel = this;
            } else {
                if (sVisibleModel == this) {
                    CTaskLOD::disableLOD();
                    sVisibleModel = nullptr;
                }
                if (mLightCtrl) {
                    gmScene->mLgtCtrl->removeController(mLightCtrl);
                    mLightCtrl = nullptr;
                    if (cf::CfGameManager::getMap() &&
                        cf::CfGameManager::getMap()->mEnvLgtCtrl) {
                        IScnEnvCtl* mapLight = cf::CfGameManager::getMap()->mEnvLgtCtrl;
                        mapLight->setActive(1);
                    }
                }
            }
            mMapModel->setVisible(visible);
        }
        mVisible = (u8)visible;
    }
    if (mIsFieldMap) {
        s32 showsPaint = (CREvtCamera::hidesMpfPaint() == 0);
        cf::CfObjectMap* map = cf::CfGameManager::getMap();
        if (showsPaint) {
            map->mMpf.mFlags |= MpfMapPart::FLAG_PLACE;
        } else {
            map->mMpf.mFlags &= ~MpfMapPart::FLAG_PLACE;
        }
    }
}

void CREvtModelMap::setMono(int mono)
{
    if (mIsFieldMap) {
        if (cf::CfGameManager::getMap()) {
            cf::CfGameManager::getMap()->setMono(mono);
        }
        if (CTaskEnvironment::getInstance()) {
            CTaskEnvironment* env = CTaskEnvironment::getInstance();
            env->mMonochrome = mono;
        }
        gmScene->mFogMan->mMonochrome = mono;
    } else if (mMapModel) {
        mMapModel->setMonochrome(CREvtCamera::isMonochrome());
    }
}

int CREvtModelMap::getLoadFileCount() { return mIsFieldMap != 0 ? 0 : 3; }

bool CREvtModelMap::OnFileEvent(CEventFile* pEvent)
{
    if (pEvent->mFileHandle == mMapFile) {
        if (pEvent->mResult == CBM_DONE) {
            mMapData = reinterpret_cast<nw4r::g3d::ResFileData*>(mMapFile->getData());
        } else {
            mFlags |= FLAG_FILE_MISSING;
        }
        mMapFile = nullptr;
        return 1;
    }
    if (pEvent->mFileHandle == mLodFile) {
        if (pEvent->mResult == CBM_DONE) {
            mLodData = mLodFile->getData();
        }
        mLodFile = nullptr;
        return 1;
    }
    if (pEvent->mFileHandle == mLightFile) {
        if (pEvent->mResult == CBM_DONE) {
            mLightData = mLightFile->getData();
        }
        mLightFile = nullptr;
        return 1;
    }
    return 0;
}

} // namespace cf
