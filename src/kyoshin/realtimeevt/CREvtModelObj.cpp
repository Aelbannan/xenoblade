// The model of an object in a realtime event: loads its archive (".kp" or ".chr"), builds the model and plays its
// animations.


#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CfResTag.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include "kyoshin/realtimeevt/CREvtModelObj.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include <nw4r/db/db_assert.h>

#include "monolib/scn/CScnTexWorkMan.hpp"

// The models in an archive, by the start of their names.
static const char* sModelExts[] = {"en", "np", "oj", nullptr};
// Weapons with an effect; the two digits are its number. name-guess
static const char* sWeaponNames[] = {"wp42", "wp82", "wp83", "wp84", "np62"};

// The effects of the weapons, shared by all object models.
static SchedResData* sWeaponEffectData;
static CFileHandle* sWeaponEffectFile;
static s32 sWeaponEffectUsers;

namespace cf {

typedef void (CREvtObj::*EvtStep)();

CREvtModelObj::CREvtModelObj(CREvtModelParam* pData)
    : CREvtModel(pData, MODEL_OBJ), mFile(nullptr), mFileState(FILE_MEM_NONE), mFileData(nullptr), mFileUsers(0),
      mLightType(LIGHT_UNSET), mFileOwner(nullptr), mFileSize(-1), mResId(0), mCoupledResId(0), mIsArchive(0),
      mModelData(nullptr), mCoupledFile(nullptr), mCoupledData(nullptr), mLoadStep(-1),
      mPreloadData(nullptr), mSchedule(nullptr), mWeaponEffectNo(0), mWeaponEffectState(0) {
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepWaitForLoad);
    insertIntoModelList();

    u32 loadStep = mParam->mLoadStep;
    if (loadStep == 0xFFFFFFFF) {
        setFlag(FLAG_READY | FLAG_LOAD_STARTED);
        mCallback = static_cast<EvtStep>(&CREvtModelObj::stepUpdate);
    } else if (loadStep != 0) {
        setFlag(FLAG_READY | FLAG_WAITS);
    }
}

// name-guess: frees the file of the model where it was allocated.
inline void CREvtModelObj::freeFile() {
    if (mFileState == FILE_MEM_HEAP) {
        if (mFileData != nullptr) {
            DELETE_OBJ(mFileData);
        }
    } else if (mFileState == FILE_MEM_PRELOAD) {
        if (mPreloadData != nullptr) {
            KyoshinHeap::freePreload(mPreloadData, 0);
            mPreloadData = nullptr;
            mFileData = nullptr;
        }
    } else {
        mFileData = nullptr;
    }
}

// name-guess: frees the file of the model that is coupled to this one.
inline void CREvtModelObj::freeCoupledFile() {
    if (mCoupledData != nullptr) {
        DELETE_OBJ(mCoupledData);
    }
}

// name-guess: ends the effect of the weapon.
inline void CREvtModelObj::retireEffect() {
    if (mSchedule != nullptr) {
        mSchedule->Retire();
        mSchedule = nullptr;
    }
}

// name-guess: eyes, coupled model and visibility of a model that was just made.
inline void CREvtModelObj::setupModel() {
    if (mParam->mKind >= CREvtModelParam::KIND_PC && mParam->mKind <= CREvtModelParam::KIND_NPC) {
        if (mParam->mFlags & CREvtModelParam::FLAG_EYES_OFF) {
            mModel->setEyeState(CMdlAnmEye::EYE_OFF);
        } else {
            mModel->setEyeState(CMdlAnmEye::EYE_BLINK);
        }
    }
    if (mModel->mFlags.test(SCN_MODEL_BIND_FAILED)) {
        if (CfGameManager::getMap() != nullptr &&
            CfGameManager::getMap()->mModel != nullptr) {
            mModel->bindResource(CfGameManager::getMap()->mModel);
        }
    }
    if (mCoupledData != nullptr) {
        mModel->coupleModel(mCoupledData);
        mModel->setEyeState(CMdlAnmEye::EYE_OFF);
    }
    if (mWeaponEffectNo == 0 && !(mParam->mFlags & CREvtModelParam::FLAG_NO_CULLING)) {
        mModel->setHidden(1);
    }
    mModel->setVisible(0);
}

CREvtModelObj::~CREvtModelObj() {
    retireEffect();

    if (sWeaponEffectFile != nullptr) {
        CDeviceFile::cancel(sWeaponEffectFile);
        sWeaponEffectFile = nullptr;
    }

    reset();

    if (mWeaponEffectNo != 0) {
        if (sWeaponEffectUsers > 0) {
            if (--sWeaponEffectUsers == 0) {
                if (sWeaponEffectData != nullptr) {
                    gEffectSystem.releaseRes(sWeaponEffectData);
                    DELETE_OBJ(sWeaponEffectData);
                }
            }
        }
        mWeaponEffectNo = 0;
    }
}

void CREvtModelObj::setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind) {
    retireEffect();

    CREvtModel::setEventData(pData, pBind);

    if (mWeaponEffectState == EFFECT_ON) {
        if (sWeaponEffectData != nullptr && mModel != nullptr && pData != nullptr && mSchedule == nullptr &&
            mWeaponEffectNo != 0) {
            mSchedule = static_cast<CSchedule*>(
            gEffectSystem.addSchedReq(sWeaponEffectData, gmScene, mWeaponEffectNo - 1, 1, 0));
            if (mSchedule != nullptr) {
                mSchedule->AttachChild(this);
                mSchedule->mAct = mModel->getEffectAct();
                mSchedule->setSkip(40.0f, 1.0f);
            }
        }
    }

    if ((mParam->mFlags & CREvtModelParam::FLAG_NOT_IN_NEW_GAME_PLUS) && mModel != nullptr) {
        if (cf::CfGameManager::isNewGamePlus()) {
            mModel->setVisible(0);
        }
    }
}

int CREvtModelObj::reset() {
    if (isFlag(FLAG_RESET)) {
        return 0;
    } else if (mFileUsers > 0) {
        return 0;
    }

    retireEffect();

    CREvtModel::reset();

    freeFile();

    if (mFile != nullptr) {
        CDeviceFile::cancel(mFile);
        mFile = nullptr;
    }

    freeCoupledFile();

    if (mCoupledFile != nullptr) {
        CDeviceFile::cancel(mCoupledFile);
        mCoupledFile = nullptr;
    }

    if (mFileOwner != nullptr) {
        if (mFileOwner->mFileData != nullptr) {
            mFileOwner->mFileUsers--;
        }
        mFileOwner = nullptr;
    }

    return 1;
}

void CREvtModelObj::unload() {
    if (mFileState == FILE_MEM_EVENT) return;
    if (isFlag(FLAG_UNLOADED)) return;
    if (mFileUsers > 0) return;

    setFlag(FLAG_UNLOADED);
    retireEffect();

    CREvtModel::unload();

    freeFile();

    freeCoupledFile();

    if (mFileOwner != nullptr) {
        if (mFileOwner->mFileData != nullptr) {
            mFileOwner->mFileUsers--;
        }
        mFileOwner = nullptr;
    }

    mModelData = nullptr;
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepWaitForLoad);
    mFlags = (mFlags | FLAG_READY | FLAG_WAITS) &
        ~(FLAG_WAITS_FOR_OTHER | FLAG_LOAD_STARTED | FLAG_FILES_ASKED | FLAG_LOADED);
}

void CREvtModelObj::stepWaitForLoad() {
    updateWeaponEffect();
    mLoadStep = -1;
    if (isLoadDue(&mLoadStep)) {
        if (isFlag(FLAG_UNLOADED)) {
            clrFlag(FLAG_UNLOADED);
        }
        mCallback = static_cast<EvtStep>(&CREvtModelObj::stepLoad);
    }
}

bool CREvtModelObj::isReady() {
    bool result = false;
    if (isFlag(FLAG_READY)) {
        if (mCallback == static_cast<EvtStep>(&CREvtModelObj::stepWaitForLoad) ||
            mCallback == static_cast<EvtStep>(&CREvtModelObj::stepUpdate)) {
            result = true;
        }
    }
    return result;
}

// The heaps a file may go to when the first one is full, by the flags of the model.
static inline void setFileHeaps(CFileHandle*& handle, u32 flags, u32 scnLimit) {
    if (flags & CREvtModelParam::FLAG_SCENE_HEAP) {
        if (mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle()) > scnLimit) {
            CDeviceFile::addHandleFallback(handle, gmScene->getBaseHandle());
        }
        CDeviceFile::addHandleFallback(handle, mtl::MemManager::getHandleMEM2());
    } else if (flags & CREvtModelParam::FLAG_MEM1) {
        if (mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM1()) > 0x40000) {
            CDeviceFile::addHandleFallback(handle, mtl::MemManager::getHandleMEM1());
        }
        CDeviceFile::addHandleFallback(handle, gmScene->getBaseHandle());
        CDeviceFile::addHandleFallback(handle, mtl::MemManager::getHandleMEM2());
    } else {
        CDeviceFile::addHandleFallback(handle, mtl::MemManager::getHandleMEM2());
        if (mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle()) > 0x40000) {
            CDeviceFile::addHandleFallback(handle, gmScene->getBaseHandle());
        }
    }
    CDeviceFile::addHandleFallback(handle, mtl::MemManager::getHandleMEM1());
}

// Size of the file `path` with the extension `ext` added.
static inline int getFileSizeWithExt(const ml::FixStr<64>& path, const char* ext) {
    ml::FixStr<64> fullPath = path;
    fullPath += ext;
    return CDeviceFile::getFileSize(fullPath.c_str(), 1);
}

void CREvtModelObj::stepLoad() {
    updateWeaponEffect();
    setFlag(FLAG_LOAD_STARTED);
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepSetup);
    mResId = mParam->mResId;

    u32 kind, number1, number2, number3;
    unpackToken(mResId, &kind, &number1, &number2, &number3);
    if (kind == RES_KIND_MODEL_NPC && number3 == 9) {
        mResId = (kind << 27) | (number1 << 20) | (number2 << 10) | 1; // of the parts of the token: 01 in place of 09
        mCoupledResId = mParam->mResId;
    }

    if (kind == RES_KIND_MODEL_WEAPON) {
        u32 weapon = EvtSeqGetWeaponToken(mResId);
        if (weapon != mResId) {
            mResId = weapon;
        }
        char* eventName = mParam->mOutfitEvent;
        if (eventName[0] != 0) {
            int recorded = evtGetWeaponToken(eventName, number1 / 10);
            if (recorded != 0) {
                mResId = recorded;
            }
        }
    }

    ml::FixStr<64> name(true);
    if (formatToken(name, mResId, 0, 0)) {
        u32 i = 0;
        for (const char** weapon = sWeaponNames; i < 5; i++, weapon++) {
            if (strstr(name.c_str(), *weapon) != nullptr) {
                if (mWeaponEffectNo == 0) {
                    sWeaponEffectUsers++;
                }
                mWeaponEffectNo = (sWeaponNames[i][2] - '0') * 10 + (sWeaponNames[i][3] - '0');
                if (sWeaponEffectFile == nullptr && sWeaponEffectData == nullptr) {
                    sWeaponEffectFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "eff/rec/ev/evwpn01.rec",
                                                        this, 0, 0);
                    CDeviceFile::tryUpdateJobPriority(sWeaponEffectFile, 3);
                    if (CTaskREvtSequence::usesOptimalAlloc()) {
                        CDeviceFile::setHandleOptimalAlloc(sWeaponEffectFile);
                    }
                }
                break;
            }
        }
    }

    int isPreloaded = 0;
    if (mParam->mKind != CREvtModelParam::KIND_PC) {
        int resState;
        isPreloaded = CfRes::tryPreload(mResId, CfRes::PRIORITY_NORMAL);
        CfRes::tryGetResData(mResId, &resState);
    }

    if (isPreloaded == 0) {
        ml::FixStr<32> resName(formatResToken(mResId)->c_str());
        setFlag(FLAG_FILES_ASKED);
        ml::FixStr<32> base(true);
        base = resName;
        ml::CPathUtil::removeExt(base);

        u32 modelKind = mParam->mKind;
        if (modelKind >= CREvtModelParam::KIND_NPC && modelKind <= CREvtModelParam::KIND_OBJ) {
            ml::FixStr<64> path(true);
            if (mParam->mKind == CREvtModelParam::KIND_ENE) {
                path = "/chr/jp/en/";
                mLightType = LIGHT_ENEMY;
            } else if (mParam->mKind == CREvtModelParam::KIND_NPC) {
                path = "/chr/jp/np/";
                mLightType = LIGHT_CHARACTER;
            } else if (mParam->mKind == CREvtModelParam::KIND_WEAPON) {
                path = "/chr/jp/wp/";
                mLightType = LIGHT_CHARACTER;
            } else {
                path = "/obj/";
                mLightType = LIGHT_CHARACTER;
            }
            path += base.c_str();

            int kpSize = getFileSizeWithExt(path, ".kp");
            int size = getFileSizeWithExt(path, ".chr");
            if (size <= 0) {
                path += ".kp";
                size = kpSize;
            } else {
                path += ".chr";
            }

            if (size < 0) {
                setFlag(FLAG_FILE_MISSING);
            } else if (!isSameNameBusy()) {
                void* buf = CREvtMem::alloc(size, 0x20, 0);
                if (buf != nullptr) {
                    mFileState = FILE_MEM_EVENT;
                } else {
                    buf = KyoshinHeap::allocPreload(size, 1) != nullptr ? KyoshinHeap::allocPreload(size, 0) : nullptr;
                    if (buf != nullptr) {
                        mPreloadData = buf;
                        mFileState = FILE_MEM_PRELOAD;
                    }
                }

                if (buf != nullptr) {
                    mFile = CDeviceFile::readFileToBuffer(buf, path.c_str(), this, 0, 0);
                } else {
                    mtl::ALLOC_HANDLE heap = CLibLayout::getAllocHandle();
                    mFile = CDeviceFile::readFile(heap, path.c_str(), this, 0, 0);
                    if (CTaskREvtSequence::usesSceneHeap()) {
                        CDeviceFile::addHandleFallback(mFile, getTexWorkMemHandle());
                    }
                    setFileHeaps(mFile, mParam->mFlags, 0x40000);
                    if (mParam->mFlags & CREvtModelParam::FLAG_TAIL_ALLOC) {
                        CDeviceFile::setHandleTailAlloc(mFile);
                    }
                    if (CTaskREvtSequence::usesOptimalAlloc()) {
                        CDeviceFile::setHandleOptimalAlloc(mFile);
                    }
                    mFileState = FILE_MEM_HEAP;
                }

                if (mFile == nullptr) {
                    setFlag(FLAG_FILE_MISSING);
                }
            } else {
                setFlag(FLAG_WAITS_FOR_OTHER);
            }
        } else {
            setFlag(FLAG_FILE_MISSING);
        }
    }

    if (mCoupledResId != 0 && mParam->mKind == CREvtModelParam::KIND_NPC) {
        ml::FixStr<64> path("/chr/jp/np/");
        path += mParam->mName;
        path += ".chr";
        mtl::ALLOC_HANDLE heap = CLibLayout::getAllocHandle();
        mCoupledFile = CDeviceFile::readFile(heap, path.c_str(), this, 0, 0);
        setFileHeaps(mCoupledFile, mParam->mFlags, 0x20000);
        if (mParam->mFlags & CREvtModelParam::FLAG_TAIL_ALLOC) {
            CDeviceFile::setHandleTailAlloc(mCoupledFile);
        }
        if (CTaskREvtSequence::usesOptimalAlloc()) {
            CDeviceFile::setHandleOptimalAlloc(mCoupledFile);
        }
    }
}

// When `data` is an archive ("KYP"), sets `model` to its first model section.
inline void CREvtModelObj::findPackModel(u8* data, u8*& model) {
    if (data[0] == 'K' && data[1] == 'Y' && data[2] == 'P') {
        CfResArchive* header = reinterpret_cast<CfResArchive*>(data);
        const char** ext;
        u32 i = 0;
        CfResArchiveFile* entry = header->entries;
        for (; i < header->mCount; i++, entry++) {
            const char* name;
            for (ext = sModelExts; (name = *ext) != nullptr; ext++) {
                if (memcmp(entry->name, name, strlen(name)) == 0) {
                    model = reinterpret_cast<u8*>(entry->mOffset + reinterpret_cast<u32>(data));
                    break;
                }
            }
            if (model != data) break;
        }
        mIsArchive = 1;
    }
}

void CREvtModelObj::stepSetup() {
    updateWeaponEffect();
    if (mCoupledFile != nullptr) return;

    if (isFlag(FLAG_FILES_ASKED)) {
        if (isFlag(FLAG_WAITS_FOR_OTHER) && !isSameNameBusy()) {
            clrFlag(FLAG_WAITS_FOR_OTHER);
            mCallback = static_cast<EvtStep>(&CREvtModelObj::stepLoad);
            return;
        }

        CREvtModelObj* other = findSameName();
        u8* otherData = nullptr;
        if (other != nullptr) {
            otherData = other->mFileData;
        }
        if ((mFile == nullptr && mFileData != nullptr) || otherData != nullptr) {
            if (mCoupledFile != nullptr) return;

            u8* data = mFileData;
            setFlag(FLAG_LOADED | FLAG_READY);
            if (data == nullptr) {
                CREvtModelObj* owner = findSameName();
                mFileOwner = owner;
                if (owner->mFileData == nullptr) {
                    data = nullptr;
                } else {
                    owner->mFileUsers++;
                    data = owner->mFileData;
                }
            }

            nw4r::g3d::ResFile resFile(data);

            findPackModel(data, mModelData);

            if (mModelData == nullptr) {
                mModelData = data;
            }

            CScn* scn = gmScene;
            u8* modelData = mModelData;
            int priority = 7;
            if (mParam->mFlags & CREvtModelParam::FLAG_LATE_DRAW) {
                priority = 8;
            }
            mModel = scn->loadModel((nw4r::g3d::ResFileData*)modelData, priority, 1);
            if (mModel != nullptr) {
                mModel->mFlags.set(SCN_MODEL_ALWAYS_SCALED);
                mModel->setAnimSpeed(0.0f);
                mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);
                CScnItemModel* model = mModel;
                if (mParam->mFlags & CREvtModelParam::FLAG_NO_CULLING) {
                    model->mFlags2.set(SCN_MODEL2_NO_CULLING);
                } else {
                    model->mFlags2.reset(SCN_MODEL2_NO_CULLING);
                }
                setupModel();
            }

            u32 kind, number1, number2, number3;
            unpackToken(mResId, &kind, &number1, &number2, &number3);
            if (kind >= RES_KIND_MODEL_PC && kind <= RES_KIND_MODEL_NPC) {
                mLightType = LIGHT_CHARACTER;
            } else if (kind == RES_KIND_MODEL_ENE) {
                mLightType = LIGHT_ENEMY;
            } else if (kind == RES_KIND_MODEL_OBJ) {
                mLightType = LIGHT_OBJECT;
            }
        } else {
            if (isFlag(FLAG_FILE_MISSING)) {
                setFlag(FLAG_LOADED | FLAG_READY);
            } else {
                return;
            }
        }
    } else {
        int resState;
        u8* data = static_cast<u8*>(CfRes::tryGetResData(mResId, &resState));
        if (resState == -1) {
            setFlag(FLAG_LOADED | FLAG_READY);
        } else {
            if (resState == 0) return;
            setFlag(FLAG_LOADED | FLAG_READY);

            // Same search as findPackModel; here the section replaces the file pointer itself.
            u8* base = data;
            if (data[0] == 'K' && data[1] == 'Y' && data[2] == 'P') {
                CfResArchive* header = reinterpret_cast<CfResArchive*>(data);
                CfResArchiveFile* entry = header->entries;
                const char* name;
                u32 count = header->mCount;
                for (u32 i = 0; i < count; i++, entry++) {
                    for (const char** ext = sModelExts; (name = *ext) != nullptr; ext++) {
                        if (memcmp(entry->name, name, strlen(name)) == 0) {
                            data = reinterpret_cast<u8*>(entry->mOffset + reinterpret_cast<u32>(data));
                            break;
                        }
                    }
                    if (data != base) break;
                }
                mIsArchive = 1;
            }

            if (mModelData == nullptr) {
                mModelData = data;
            }

            mModel = gmScene->loadModel((nw4r::g3d::ResFileData*)mModelData, -1, 1);
            if (mModel != nullptr) {
                mModel->setAnimSpeed(0.0f);
                mModel->mFlags.set(SCN_MODEL_ALWAYS_SCALED);
                mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);
                setupModel();
            }

            u32 kind, number1, number2, number3;
            unpackToken(mResId, &kind, &number1, &number2, &number3);
            if (kind >= RES_KIND_MODEL_PC && kind <= RES_KIND_MODEL_NPC) {
                mLightType = LIGHT_CHARACTER;
            } else if (kind == RES_KIND_MODEL_ENE) {
                mLightType = LIGHT_ENEMY;
            } else if (kind == RES_KIND_MODEL_OBJ) {
                mLightType = LIGHT_OBJECT;
            }
        }
    }

    if (mModel != nullptr) {
        if (mLightType == LIGHT_UNSET || mLightType == LIGHT_CHARACTER) {
            mModel->setFixedLight(0, 0);
        } else if (mLightType == LIGHT_ENEMY) {
            mModel->setFixedLight(1, 0);
        } else if (mLightType == LIGHT_OBJECT) {
            mModel->setFixedLight(2, 0);
        }
    }
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepUpdate);
}

} // namespace cf

// This copy of the function is emitted here (see CScnItemModel.hpp).
void CScnItemModel::bindResource(CScnItemModel* parent) {}

namespace cf {

void CREvtModelObj::stepUpdate() {
    if (mModel != nullptr) {
        mModel->setAnimFrame(CTaskREvtSequence::getStepFrame());
    }
    releaseAfterLastStep();
    updateWeaponEffect();
}

void CREvtModelObj::updateWeaponEffect() {
    if (sWeaponEffectData == nullptr || mWeaponEffectNo == 0) {
        return;
    }

    // Off: look for a start that has no end yet. On: look for an end in this frame.
    if (mWeaponEffectState == EFFECT_NONE || mWeaponEffectState == EFFECT_ENDED) {
        if (mSchedule != nullptr) return;

        int isOn = 0;
        int skippedFrames = -1;
        for (int i = 0; i < 4; i++) {
            s16 frame = mParam->mEffectTimes[i].mFrame;
            if (frame > 0 && frame <= CTaskREvtSequence::getFrame() + 1) {
                isOn = 1;
                skippedFrames = mParam->mEffectTimes[i].mValue;
            } else if (frame < 0) {
                int endFrame = labs(frame);
                if (endFrame <= CTaskREvtSequence::getFrame() + 1) {
                    isOn = 0;
                }
            }
        }
        if (!isOn) return;

        mWeaponEffectState = EFFECT_ON;
        if (mModel == nullptr || mAnim == nullptr) {
            return;
        }

        mSchedule = static_cast<CSchedule*>(
            gEffectSystem.addSchedReq(sWeaponEffectData, gmScene, mWeaponEffectNo - 1, 1, 0));
        if (mSchedule == nullptr) return;

        mSchedule->AttachChild(this);
        if ((float)skippedFrames > 1.0f) {
            mSchedule->setSkip((float)skippedFrames, 1.0f);
        }
        mSchedule->mAct = mModel->getEffectAct();
        return;
    }

    for (int i = 0; i < 4; i++) {
        s16 frame = mParam->mEffectTimes[i].mFrame;
        if (frame >= 0) continue;
        int endFrame = labs(frame);
        if (endFrame == CTaskREvtSequence::getFrame() + 1) {
            CSchedule* schedule = mSchedule;
            mWeaponEffectState = EFFECT_ENDED;
            if (schedule == nullptr) return;
            if (mParam->mEffectTimes[i].mValue != 0) {
                schedule->mChannel = 1;
            } else {
                schedule->Retire();
                mSchedule = nullptr;
            }
            return;
        }
    }
}

bool CREvtModelObj::isBusy() {
    if (mLoadStep != CTaskREvtSequence::getStepIndex() + 1) {
        return false;
    }

    bool result;
    if (mParam->mLoadStep <= 1) {
        result = false;
    } else {
        result = mCallback == static_cast<EvtStep>(&CREvtModelObj::stepLoad) ||
                 mCallback == static_cast<EvtStep>(&CREvtModelObj::stepSetup);
    }
    return result;
}

int CREvtModelObj::getLoadFileCount() { return 1; }

void CREvtModelObj::load() {
    clrFlag(FLAG_WAITS);
}

bool CREvtModelObj::OnFileEvent(CEventFile* pEvent) {
    if (pEvent->mFileHandle == mFile) {
        if (pEvent->mResult == CBM_DONE) {
            mFileData = mFile->getData();
            mFileSize = pEvent->mLength;
        } else {
            setFlag(FLAG_FILE_MISSING);
        }
        mFile = nullptr;
        return true;
    }

    if (pEvent->mFileHandle == mCoupledFile) {
        if (pEvent->mResult == CBM_DONE) {
            mCoupledData = reinterpret_cast<nw4r::g3d::ResFileData*>(mCoupledFile->getData());
        } else {
            setFlag(FLAG_FILE_MISSING);
        }
        mCoupledFile = nullptr;
        return true;
    }

    if (pEvent->mFileHandle == sWeaponEffectFile) {
        if (pEvent->mResult == CBM_DONE) {
            sWeaponEffectData = reinterpret_cast<SchedResData*>(sWeaponEffectFile->getData());
            gEffectSystem.loadRes(sWeaponEffectData);
        }
        sWeaponEffectFile = nullptr;
    }

    return false;
}

void CREvtModelObj::OnScheduleDelete(CSchedule* pSchedule) {
    if (mSchedule == pSchedule) {
        mSchedule = nullptr;
    }
}

bool CREvtModelObj::isLoaded() {
    bool result = false;
    if (mFlags & FLAG_LOADED) {
        if (mFlags & FLAG_LOAD_STARTED) {
            result = true;
        }
    }
    return result;
}

} // namespace cf
