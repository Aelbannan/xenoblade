// Decompiled CREvtModelMap - realtime event model map
// High-level C++ reconstruction.

#include <string.h>
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/realtimeevt/CREvtModelMap.hpp"
#include <decomp.h>
#include "kyoshin/realtimeevt/CREvtLight.hpp"
#include "libs/monolib/src/scn/IScnEnvCtl.hpp"  // +0x2F3C map env-light controller (CfObjectMap::mEnvLgtCtrl)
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
#include "kyoshin/cf/EvtSeqApi.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"

#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"  // env-controller list owner (CScn::mLgtCtrl)

#include "monolib/scn/CScnTexWorkMan.hpp"

namespace cf {

CREvtModelMap* CREvtModelMap::sFieldMapModel;
CREvtModelMap* CREvtModelMap::sVisibleModel;

CREvtModelMap::CREvtModelMap(CREvtModelParam* pData)
    : CREvtModel(pData, 1),
      mVisible(1),
      mIsFieldMap(0),
      mFileHandle1(0),
      mFileData1(0),
      mFileHandle2(0),
      mFileData2(0),
      mFileHandle3(0),
      mFileData3(0),
      mLightCtrl(0),
      mMapModel(0),
      mObjCount(0),
      mLoadStep(-1)
{
    memset(mObjVisible, 0, sizeof(mObjVisible));
    u32 out0, out1, out2, out3;
    unpackToken(mParam->mResId, &out0, &out1, &out2, &out3);
    if (out0 == 1) {
        mIsFieldMap = 1;
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepLoad);
        mFlags |= 0x10;
        sVisibleModel = this;
    } else {
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepProbe);
        insertIntoModelList();
        if (mParam->mLoadStep != 0) {
            mFlags |= 0x30;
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
        sFieldMapModel = 0;
        if (cf::CfGameManager::getMapEffectManager()) {
            cf::CfGameManager::getMapEffectManager();
            cf::CfMapEffectManager::setVisible(1);
        }
    }
    reset();
    CTaskLOD::restorePrimaryLOD();
}

int CREvtModelMap::isMapModel() {
    return (mParam->mName[0] == 'm' && mParam->mName[1] == 'a') ? 1 : 0;
}

bool CREvtModelMap::isBusy()
{
    return mFileHandle1 || mFileHandle2 || mFileHandle3;
}

int CREvtModelMap::reset()
{
    if (mFlags & 0x80) {
        return 0;
    }
    CREvtModel::reset();
    if (mMapModel) {
        Scn_ReleaseItem(mMapModel);
        mMapModel = nullptr;
    }
    if (mLightCtrl) {
        gmScene->mLgtCtrl->removeController(mLightCtrl);
        mLightCtrl = nullptr;
    }
    nw4r::g3d::ResFileData* p1 = mFileData1;
    if (p1) {
        if (p1) {
            mtl::MemManager::deallocate(p1);
            mFileData1 = 0;
        }
    }
    void* p2 = mFileData2;
    if (p2) {
        if (p2) {
            mtl::MemManager::deallocate(p2);
            mFileData2 = 0;
        }
    }
    void* p3 = mFileData3;
    if (p3) {
        if (p3) {
            mtl::MemManager::deallocate(p3);
            mFileData3 = 0;
        }
    }
    if (mFileHandle1) {
        CDeviceFile::cancel(mFileHandle1);
    }
    if (mFileHandle2) {
        CDeviceFile::cancel(mFileHandle2);
    }
    if (mFileHandle3) {
        CDeviceFile::cancel(mFileHandle3);
    }
    mFileHandle1 = 0;
    mFileHandle2 = 0;
    mFileHandle3 = 0;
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

void CREvtModelMap::stepProbe()
{
    s32* pId = &mLoadStep;
    *pId = -1;
    if (isLoadDue(pId)) {
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepLoad);
    }
}

void CREvtModelMap::stepLoad()
{
    mFlags |= 0x40;
    if (mIsFieldMap) {
        sFieldMapModel = this;
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepUpdate);
        mFlags |= 0x11;
        cf::CfObjectMap* mgr = cf::CfGameManager::getMap();
        formatToken(mBasePath, mgr->mResToken, 1, 0);
        mBasePath += ".lod";
    } else {
        ml::FixStr<32> baseBuf;
        ml::FixStr<32> filePath;
        baseBuf = "/obj/";
        filePath = baseBuf;
        filePath += mParam->mName;
        filePath += ".map";
        if (CDeviceFile::getFileSize(filePath.mString, 1) > 0) {
            u32 innerFlags = mParam->mFlags;
            if ((innerFlags & CREvtModelParam::FLAG_ARCHIVE_READ) &&
                !(innerFlags & CREvtModelParam::FLAG_EXTERNAL_PACK)) {
                mtl::ALLOC_HANDLE handle = gmScene->getBaseHandle();
                mFileHandle1 = CDeviceFile::readFile(
                    handle, filePath.mString, this, 0, 0);
                CDeviceFile::addHandleFallback(mFileHandle1, mtl::MemManager::getHandleMEM2());
            } else {
                mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
                mFileHandle1 = CDeviceFile::readFile(
                    handle, filePath.mString, this, 0, 0);
                CDeviceFile::addHandleFallback(mFileHandle1, gmScene->getBaseHandle());
            }
            if (CTaskREvtSequence::usesSceneHeap()) {
                CDeviceFile::addHandleFallback(mFileHandle1, getScnCounter());
            }
            CDeviceFile::addHandleFallback(mFileHandle1, mtl::MemManager::getHandleMEM1());
            if (mParam->mFlags & CREvtModelParam::FLAG_KEEP_HANDLE) {
                CDeviceFile::setHandleTailAlloc(mFileHandle1);
            }
            filePath = baseBuf;
            filePath += mParam->mName;
            filePath += ".lod";
            if (CDeviceFile::getFileSize(filePath.mString, 1) > 0) {
                if (mParam->mFlags & CREvtModelParam::FLAG_ARCHIVE_READ) {
                    mtl::ALLOC_HANDLE handle = gmScene->getBaseHandle();
                    mFileHandle2 = CDeviceFile::readFile(
                        handle, filePath.mString, this, 0, 0);
                    CDeviceFile::addHandleFallback(mFileHandle2, mtl::MemManager::getHandleMEM2());
                } else {
                    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
                    mFileHandle2 = CDeviceFile::readFile(
                        handle, filePath.mString, this, 0, 0);
                    CDeviceFile::addHandleFallback(mFileHandle2, gmScene->getBaseHandle());
                }
                if (CTaskREvtSequence::usesSceneHeap()) {
                    CDeviceFile::addHandleFallback(mFileHandle2, getScnCounter());
                }
                CDeviceFile::addHandleFallback(mFileHandle2, mtl::MemManager::getHandleMEM1());
                if (mParam->mFlags & CREvtModelParam::FLAG_KEEP_HANDLE) {
                    CDeviceFile::setHandleTailAlloc(mFileHandle2);
                }
            }
            filePath = baseBuf;
            filePath += mParam->mName;
            filePath += ".lgt";
            if (CDeviceFile::getFileSize(filePath.mString, 1) > 0) {
                u32 innerFlags = mParam->mFlags;
                if ((innerFlags & CREvtModelParam::FLAG_ARCHIVE_READ) &&
                    !(innerFlags & CREvtModelParam::FLAG_EXTERNAL_PACK)) {
                    mFileHandle3 = CDeviceFile::readFile(
                        gmScene->getBaseHandle(), filePath.mString, this, 0, 0);
                    CDeviceFile::addHandleFallback(mFileHandle3, mtl::MemManager::getHandleMEM2());
                } else {
                    mFileHandle3 = CDeviceFile::readFile(
                        mtl::MemManager::getHandleMEM2(), filePath.mString, this, 0, 0);
                    CDeviceFile::addHandleFallback(mFileHandle3, gmScene->getBaseHandle());
                }
                if (CTaskREvtSequence::usesSceneHeap()) {
                    CDeviceFile::addHandleFallback(mFileHandle2, getScnCounter());
                }
                CDeviceFile::addHandleFallback(mFileHandle3, mtl::MemManager::getHandleMEM1());
                if (mParam->mFlags & CREvtModelParam::FLAG_KEEP_HANDLE) {
                    CDeviceFile::setHandleTailAlloc(mFileHandle3);
                }
            }
            mFlags |= 0x2;
            mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepSetup);
        } else {
            mFlags |= 0x11;
            mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepUpdate);
        }
    }
}

void CREvtModelMap::stepSetup()
{
    if (mFlags & 2) {
        if (!mFileHandle1 && mFileData1 && !mMapModel) {
            mMapModel = gmScene->loadModel(mFileData1, 7, 1);
            mMapModel->setVisible(0);
            mMapModel->setAnimSpeed(0.0f);
            mMapModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);
            mVisible = 0;
            if (sVisibleModel == this) {
                sVisibleModel = 0;
            }
        }
        if (mFileHandle2 || mFileHandle3 || mFileHandle1) {
            if (!(mFlags & 4)) {
                return;
            }
        }
        mFlags |= 0x11;
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepUpdate);
    } else {
        mCallback = static_cast<void (CREvtObj::*)()>(&CREvtModelMap::stepUpdate);
    }
}

void CREvtModelMap::stepUpdate()
{
    if (mMapModel) {
        f32 fTime = (f32)(s32)CTaskREvtSequence::getStepFrame();
        mMapModel->setAnimFrame(fTime);
    }
    setMono(CREvtCamera::isMonochrome());
    releaseAfterLastStep();
}

void CREvtModelMap::setModelVisible(u32 visible)
{
    if (mIsFieldMap) {
        cf::CfObjectMap* map = cf::CfGameManager::getMap();
        if (map) {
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
                    sVisibleModel = 0;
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
                    int v = (*it)->isVisible();
                    mObjVisible[i] = (u8)v;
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
                if (mFileData2) {
                    CTaskLOD::acquireLODResource(mFileData2, 1);
                }
                if (mFileData3) {
                    mLightCtrl = gmScene->mLgtCtrl->createController(mFileData3, 7);
                    if (cf::CfGameManager::getMap() &&
                        cf::CfGameManager::getMap()->mEnvLgtCtrl) {
                        IScnEnvCtl* fx = cf::CfGameManager::getMap()->mEnvLgtCtrl;
                        fx->setActive(0);
                    }
                }
                sVisibleModel = this;
            } else {
                if (sVisibleModel == this) {
                    CTaskLOD::disableLOD();
                    sVisibleModel = 0;
                }
                if (mLightCtrl) {
                    gmScene->mLgtCtrl->removeController(mLightCtrl);
                    mLightCtrl = 0;
                    if (cf::CfGameManager::getMap() &&
                        cf::CfGameManager::getMap()->mEnvLgtCtrl) {
                        IScnEnvCtl* fx = cf::CfGameManager::getMap()->mEnvLgtCtrl;
                        fx->setActive(1);
                    }
                }
            }
            mMapModel->setVisible(visible);
        }
        mVisible = (u8)visible;
    }
    if (mIsFieldMap) {
        s32 isZero = (CREvtCamera::hidesMpfPaint() == 0);
        cf::CfObjectMap* m3 = cf::CfGameManager::getMap();
        if (isZero) {
            m3->mMpf.mFlags |= MpfMapPart::FLAG_PAINT_MODE;
        } else {
            m3->mMpf.mFlags &= ~MpfMapPart::FLAG_PAINT_MODE;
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
    if (pEvent->mFileHandle == mFileHandle1) {
        if (pEvent->mResult == CBM_DONE) {
            mFileData1 = static_cast<nw4r::g3d::ResFileData*>(mFileHandle1->getData());
        } else {
            mFlags |= 4;
        }
        mFileHandle1 = 0;
        return 1;
    }
    if (pEvent->mFileHandle == mFileHandle2) {
        if (pEvent->mResult == CBM_DONE) {
            mFileData2 = mFileHandle2->getData();
        }
        mFileHandle2 = 0;
        return 1;
    }
    if (pEvent->mFileHandle == mFileHandle3) {
        if (pEvent->mResult == CBM_DONE) {
            mFileData3 = mFileHandle3->getData();
        }
        mFileHandle3 = 0;
        return 1;
    }
    return 0;
}

} // namespace cf
