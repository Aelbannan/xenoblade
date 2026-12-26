#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"  // IScnEnvCtl map controller + CScnEnvLgtCtrlResList (CScn::mLgtCtrl)
#include "kyoshin/cf/CTaskCulling.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemId.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

// Loads the map of the resource id; 1 when there is none.
int cf::CfObjectMap::initialize(CfObjectImpl* impl) {
    int ret = 1;
    if (this->mResToken) {
        ret = this->requestModel(this->mResToken);
    }
    return ret;
}

void cf::CfObjectMap::release() {
    this->releaseModel();
    if (this->mIdItem != nullptr) {
        CScn::releaseItem(this->mIdItem);
        this->mIdItem = nullptr;
    }
    this->mNodePool.resetPoolState();
    if (this->mMpfData != nullptr) {
        this->mMpfData = nullptr;
        CDeviceVI::waitForDrawDone();
        this->mMpf.detach();
        this->mLoadFlags &= ~cf::CfObject::LOAD_MAP_PARTS;
    }
    if (this->mHasLod != 0) {
        CTaskLOD::closeLODFile(0);
        this->mHasLod = 0;
    }
    IScnEnvCtl* resource = this->mEnvLgtCtrl;
    if (resource != nullptr) {
        gmScene->mLgtCtrl->removeController(resource);
        this->mEnvLgtCtrl = nullptr;
    }
    cf::CTaskCulling::clearOccFrustums();
}

// Shows or hides the map model, its map parts and its lights.
void cf::CfObjectMap::setVisible(int flag) {
    if (mModel) {
        mModel->setVisible(flag);
        if (mLoadFlags & cf::CfObject::LOAD_MAP_PARTS) {
            if (flag) {
                mMpf.mFlags |= MpfMapPart::FLAG_VISIBLE;
            } else {
                mMpf.mFlags &= ~MpfMapPart::FLAG_VISIBLE;
            }
        }
        if (mEnvLgtCtrl) {
            mEnvLgtCtrl->setSuspended(flag == 0);
        }
    }
}

// Hands the camera to the map parts, which decide by it what is drawn.
void cf::CfObjectMap::refreshRegion() {
    if (mLoadFlags & cf::CfObject::LOAD_MAP_PARTS) {
        CScnItemCamera* camera = gmScene->findViewCamera(gmCurrentView);
        mMpf.update(&camera->mTransform.mLocalMat);
    }
}

void cf::CfObjectMap::resetState() {
    mUpdateStep = 0;
}

// Update state 0 (no map bound): nothing to do.
void cf::CfObjectMap::updateNone() {}

int cf::CfObjectMap::resolveResource(u32 mapId, u32 areaId) {
    this->releaseModel();
    if (this->mIdItem != nullptr) {
        CScn::releaseItem(this->mIdItem);
        this->mIdItem = nullptr;
    }
    int handle = CfRes::tryLoadMap(mapId, areaId, 3);
    if (handle != 0) {
        this->mMapId = packMapToken(mapId, areaId);
        this->mObjectFlags &= OBJ_IN_SCRIPT;
        this->mUpdateStep = 1;
        this->mResToken = handle;
    }
    u32 packed = this->mMapId;
    if (packed != 0) {
        ml::FixStr<64> buf;
        int mapId = Tok_GetParam1(packed);
        int areaId = Tok_GetParam2(packed);
        formatToken(buf, packed, 1, 0);
        buf += ".lod";
        int size = CDeviceFile::getFileSize(buf.c_str(), 1);
        if (size > 0) {
            u32 rounded = (size + 0x7FF) & ~0x7FF;
            ResInfoEntry* res = CfRes::tryGetMapLodEntry();
            if (res->mInfo->isResource(res, packMapToken(mapId, areaId)) && KyoshinHeap::getLodBuffer() != nullptr) {
                this->mLodData = KyoshinHeap::getLodBuffer();
                this->mHasLod = 1;
            } else {
                res->mInfo->cancelPendingRead(res);
                res->mResId = 0;
                res->mData = nullptr;
                res->mFile = nullptr;
                res->mFlags = 0;
                res->mEventId = 0;
                res->field_0x20 = 0;
                this->mLodData = KyoshinHeap::allocLodBuffer(rounded);
                if (CfRes::tryLoadMapLod(this->mLodData, mapId, areaId, 4) != 0) {
                    this->mHasLod = 1;
                }
            }
        }
    }
    return handle != 0;
}

// Load the map for a packed id (bits 20..26 / 10..19).
int cf::CfObjectMap::requestModel(u32 id) {
    return resolveResource(Tok_GetParam1(id), Tok_GetParam2(id));
}

void cf::CfObjectMap::updateEvents() {
    ml::CVec3* pDir1;
    ml::CVec3* pDir2;
    ResInfoEntry* archiveRes = CfRes::tryGetPreloadMapEntry();
    ResInfoEntry* mapRes = CfRes::tryGetMapEntry();
    ResInfoEntry* idRes = CfRes::tryGetMapIdEntry();
    u32 packed = this->mMapId;
    u32 mapId = Tok_GetParam1(packed);
    u32 areaId = Tok_GetParam2(packed);

    if ((mapRes->mFlags & ResInfoEntry::RES_COPYING) != 0) {
        // Unpack the files of the map archive, once it has been read.
        if (archiveRes->mInfo->isLoaded(archiveRes)) {
            CfResNameRec* archive = static_cast<CfResNameRec*>(archiveRes->mInfo->getResourceBase(archiveRes, 0));
            int count = getNameRecCount(archive);
            for (s32 i = 0; i < count; i++) {
                u32 type;
                u32 packedSize;
                u32 size;
                void* buffer = nullptr;
                u32 isBdat = 0;
                CfPackedFile* file = getArchiveEntry(archive, (s16)i, &type, &packedSize, &size);
                if (type == MAP_FILE_MAP) {
                    KyoshinHeap::allocMapBuffer(size);
                    buffer = mapRes->mInfo->getResourceBase(mapRes, 0);
                } else if (type == MAP_FILE_MPF) {
                    buffer = KyoshinHeap::allocMapMpfBuffer(size);
                    this->mMpfData = buffer;
                } else if (type == MAP_FILE_ID) {
                    buffer = idRes->mInfo->getIdBuffer(idRes);
                    this->mIdData = buffer;
                } else if (type == MAP_FILE_LGT) {
                    buffer = KyoshinHeap::getLgtEnvBuffer();
                    this->mLgtEnvData = buffer;
                } else if (type == MAP_FILE_OBJECTS) {
                    buffer = KyoshinHeap::allocObjBuffer(size);
                    CfRes::trySetMapObjLoaded(size);
                } else if (type == MAP_FILE_OCC) {
                    buffer = cf::CTaskCulling::getOccBuffer();
                } else if (type == MAP_FILE_BDAT) {
                    buffer = KyoshinHeap::getMapBdatBuffer();
                    isBdat = 1;
                }
                if (buffer != nullptr) {
                    unpackBuffer(buffer, file, packedSize);
                    if (isBdat != 0) {
                        CBdat::setBdatEntry(1, buffer);
                    }
                }
            }
            mapRes->mFlags &= ~ResInfoEntry::RES_COPYING;
            if (this->mIdData == nullptr) {
                CfRes::tryLoadMapId(mapId, areaId, 3);
            }
        }
        return;
    }

    // Wait until the map and its files have been read, then build the map.
    if (!mapRes->mInfo->isLoaded(mapRes)) {
        return;
    }
    if (this->mIdData == nullptr && !idRes->mInfo->isLoaded(idRes)) {
        return;
    }
    int loadedFlag;
    if (this->mHasLod != 0) {
        ResInfoEntry* res = CfRes::tryGetMapLodEntry();
        loadedFlag = res->mInfo->isLoaded(res);
    } else {
        loadedFlag = 1;
    }
    if (loadedFlag == 0) {
        return;
    }
    {
        this->mUpdateStep++;
        ml::FixStr<64> buf;
        formatToken(buf, mapRes->mResId, 1, 0);
        this->mModelData = static_cast<nw4r::g3d::ResFileData*>(mapRes->mInfo->getMapBuffer(mapRes));
        this->mIdData = idRes->mInfo->getIdBuffer(idRes);
        CScnItemModelNw4r* sub = createScnItemModelNw4r(gmScene, this->mModelData, 5, 1, 0, 0x30);
        this->setModel(sub);
        this->mNodePool.clearPoolData();
        if (this->mIdData != nullptr) {
            this->mIdItem = gmScene->createItemId(this->mIdData, buf.c_str());
            this->mNodePool.initWalkers(mtl::MemManager::getHandleMEM1(), 0xAF000, 0x32);
            this->mNodePool.attachGraph(static_cast<ScnWpoiHeader*>(this->mIdData));
        }
        if (this->mMpfData != nullptr) {
            if (this->mMpf.attach(static_cast<MpfFileHeader*>(this->mMpfData),
                                               gmScene, gmCurrentView) != 0) {
                this->mLoadFlags |= cf::CfObject::LOAD_MAP_PARTS;
            }
        }
        if (this->mLodData != nullptr) {
            CTaskLOD::openLODFile(this->mLodData, 0);
            CTaskLOD::setLODPaletteModel(this->mModel);
            CTaskLOD::setLODColiLeadFrames(0.0f);
        }
        if (this->mLgtEnvData != nullptr) {
            this->mEnvLgtCtrl = gmScene->mLgtCtrl->createController(this->mLgtEnvData, 7);
            if (this->mEnvLgtCtrl != nullptr) {
                this->mEnvLgtCtrl->enableSlots(1, 1);

                ml::CVec3 dir1(0.0f, 1.0f, 1.0f);
                pDir1 = &dir1;
                pDir1->normalizeSub();
                ml::CCol3 scale1(0.5f, 0.5f, 0.5f);
                this->mEnvLgtCtrl->setDirectionalSlot(1, 0, pDir1, &scale1);

                ml::CVec3 dir2(0.0f, 1.0f, -1.0f);
                pDir2 = &dir2;
                pDir2->normalizeSub();
                ml::CCol3 scale2(0.5f, 0.5f, 0.5f);
                this->mEnvLgtCtrl->setDirectionalSlot(1, 1, pDir2, &scale2);

                BdatValue attr = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, "mapATR", gCurFldMapRow);
                if ((attr.b & 1) == 0) {
                    this->mEnvLgtCtrl->enableSlots(1, 0);
                    ml::CCol3 col3(0.15f, 0.15f, 0.15f);
                    this->mEnvLgtCtrl->setPointSlot(0, 0, &col3, 46.0f);
                    this->mEnvLgtCtrl->setSlotWindow(0, 0, 0x12, 0x1E, 5, 0x1E, 0x1E);
                }
                this->mDimLight = 0;
            }
        }
    }
    this->mSettleFrames = 10;
    cf::CTaskCulling::reloadOccFrustums();
    if (gmScene->getFrameDelta() > 0.05f) {
        gmScene->setTimeScale(1.0f);
    }
    CfSoundMan::clearFxEffect(0, 0);
    CfSoundMan::clearFxEffect(1, 0);
}

void cf::CfObjectMap::updateFrame() {
    float scale = gmScene->getFrameDelta();
    float value = this->mPlaySpeed * scale;
    if (gmGameFlags & GAME_FLAG_VISION_EVENT) {
        value = 0.0f;
    }
    if (&this->mMpf != nullptr) {
        this->mMpf.setTimeScale(value);
    }
    CTaskLOD::setLODPlaySpeed(value);
    u32 v = getWeatherArea();
    if (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_AREA_WEATHER) {
        v = getGimmickGlobal()->mWeatherArea & 0xFFFF;
    }
    value = 60.0f;
    this->mSettleFrames--;
    if ((s32)this->mSettleFrames < 0) {
        this->mSettleFrames = 0;
    } else {
        value = 0.0f;
    }
    CTaskLOD::setLODWeather(v, value);
    gmScene->mLgtCtrl->setWeather((u16)v, value);
    if (gmPauseFlags & PAUSE_FLAG_PAUSE_MODE) {
        v = 2;
    } else {
        v = getWeatherWind() & 0xFFFF;
    }
    CTaskLOD::setLODWind(v);
    if (&this->mMpf != nullptr) {
        this->mMpf.setWind(v);
    }
    IScnEnvCtl* fx = this->mEnvLgtCtrl;
    if (fx != nullptr) {
        if (gmGameFlags & GAME_FLAG_REALTIME_EVENT) {
            if (this->mDimLight == 0) {
                ml::CCol3 vec(0.085f, 0.111f, 0.19f);
                fx->setPointSlot(0, 0, &vec, 10000.0f);
                this->mDimLight = !this->mDimLight;
            }
        } else if (this->mDimLight != 0) {
            ml::CCol3 vec(0.15f, 0.15f, 0.15f);
            fx->setPointSlot(0, 0, &vec, 46.0f);
            this->mDimLight = !this->mDimLight;
        }
    }
}

// Update-state table indexed by mUpdateStep: 0 = no map, 1 = loading
// (resolveResource sets it), 2 = running (updateEvents advances to it).
static void (cf::CfObjectMap::*sUpdateFuncs[])() = {
    &cf::CfObjectMap::updateNone,
    &cf::CfObjectMap::updateEvents,
    &cf::CfObjectMap::updateFrame,
};

void cf::CfObjectMap::update() {
    u16 idx = this->mUpdateStep;
    if (idx < 3) {
        (this->*sUpdateFuncs[idx])();
    }
}

void cf::CfObjectMap::setActSpeed(float f) {
    CScnItemModel* model = this->mModel;
    this->mPlaySpeed = f;
    if (model != nullptr) {
        model->setAnimSpeed(f);
    }
}

// Turns the map grey or back: the model, the map parts, the distant view and
// the map effects.
void cf::CfObjectMap::setMono(u32 enable) {
    if (mModel != nullptr) {
        mModel->setMonochrome(enable);
    }
    MpfMapPart* sub = &mMpf;
    if (sub != nullptr) {
        if (enable != 0) {
            sub->mFlags |= MpfMapPart::FLAG_GREY;
        } else {
            sub->mFlags &= ~MpfMapPart::FLAG_GREY;
        }
    }
    CTaskLOD::setLODRedOnly(enable);
    if (cf::CfGameManager::getMapEffectManager() != nullptr) {
        cf::CfGameManager::getMapEffectManager()->setMono(enable);
    }
}

void cf::CfObjectModel::setWeaponVisible(int visible) {
    if (visible != 0)
        mObjectFlags |= OBJ_WEAPON_VISIBLE;
    else
        mObjectFlags &= ~OBJ_WEAPON_VISIBLE;
}

ActParamStream* cf::CfObjectModel::getWeaponMotionData() { return nullptr; }

ActParamStream* cf::CfObjectModel::getBattleMotionData() { return nullptr; }

void cf::CfObjectModel::snapRotYDeg(float value) {
    this->setRotYDeg(value);
}

void cf::CfObjectModel::snapRotY(float value) {
    this->setRotY(value);
}

void cf::CfObjectMap::vfunc6C(const ml::CVec3* vec) {}

cf::CfObjectMap::~CfObjectMap() {
    release();
}
