// TU: kyoshin/realtimeevt/CREvtModelObj
// Class: cf::CREvtModelObj (derives from cf::CREvtModel, kind 3) - object
// model of a realtime event. Loads the model archive (".kp"/".chr"), sets
// the scene model up and drives it through the mCallback state ptmfs
// (stepProbe -> stepLoad -> stepSetup -> stepUpdate).


#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/code_800AA008.hpp"
#include "kyoshin/cf/CfResTag.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include "kyoshin/realtimeevt/CREvtModelObj.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/EvtSeqApi.hpp"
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

// "KYP" archive: a header followed by the entry table. Offsets count from the start of the file.
struct KypEntry {
    /* 0x0 */ u32 mOffset;
    /* 0x4 */ u32 mSize;
    /* 0x8 */ char mName[8];
};
struct KypHeader {
    /* 0x00 */ char mMagic[8];
    /* 0x08 */ u32 mCount;
    /* 0x0C */ u32 _0C;
    /* 0x10 */ KypEntry mEntries[1];
};

// Model archive section names tried in stepSetup.
static const char* sModelExts[] = {"en", "np", "oj", nullptr};
// Weapon model names; the two digits select the player slot.
static const char* sWeaponNames[] = {"wp42", "wp82", "wp83", "wp84", "np62"};

// Weapon effect file shared by all object models.
static void* sWeaponEffectData;
static CFileHandle* sWeaponEffectFile;
static s32 sWeaponEffectUsers;

namespace cf {

typedef void (CREvtObj::*EvtStep)();

CREvtModelObj::CREvtModelObj(CREvtModelParam* pData)
    : CREvtModel(pData, 3), mFileHandle(nullptr), mFileState(0), mAllocData(nullptr), mRefCount(0),
      mModelType(0), mRefOwner(nullptr), mFileId(-1), mResId(0), mCoupledResId(0), mIsArchive(0),
      mExtractData(nullptr), mFileHandle2(nullptr), mAllocData2(nullptr), mLoadStep(-1),
      mAllocData3(nullptr), mSchedule(nullptr), mWeaponEffectNo(0), mWeaponEffectState(0) {
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepProbe);
    insertIntoModelList();

    u32 mode = mParam->mLoadStep;
    if (mode == 0xFFFFFFFF) {
        setFlag(0x50);
        mCallback = static_cast<EvtStep>(&CREvtModelObj::stepUpdate);
    } else if (mode != 0) {
        setFlag(0x30);
    }
}

CREvtModelObj::~CREvtModelObj() {
    if (mSchedule != nullptr) {
        mSchedule->Retire();
        mSchedule = nullptr;
    }

    if (sWeaponEffectFile != nullptr) {
        CDeviceFile::cancel(sWeaponEffectFile);
        sWeaponEffectFile = nullptr;
    }

    reset();

    if (mWeaponEffectNo != 0) {
        if (sWeaponEffectUsers > 0) {
            if (--sWeaponEffectUsers == 0) {
                if (sWeaponEffectData != nullptr) {
                    gEffectSystem.EffSched_ReleaseRes(sWeaponEffectData);
                    if (sWeaponEffectData != nullptr) {
                        mtl::MemManager::deallocate(sWeaponEffectData);
                        sWeaponEffectData = nullptr;
                    }
                }
            }
        }
        mWeaponEffectNo = 0;
    }
}

void CREvtModelObj::setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind) {
    if (mSchedule != nullptr) {
        mSchedule->Retire();
        mSchedule = nullptr;
    }

    CREvtModel::setEventData(pData, pBind);

    if (mWeaponEffectState == 1) {
        if (sWeaponEffectData != nullptr && mModel != nullptr && pData != nullptr && mSchedule == nullptr &&
            mWeaponEffectNo != 0) {
            mSchedule = static_cast<CSchedule*>(
            gEffectSystem.EffRoot_AddSchedReq(sWeaponEffectData, gmScene, mWeaponEffectNo - 1, 1, 0));
            if (mSchedule != nullptr) {
                mSchedule->AttachChild(static_cast<CScheduleChild*>(this));
                mSchedule->mAct = mModel->getEffectAct();
                mSchedule->setSkip(40.0f, 1.0f);
            }
        }
    }

    if ((mParam->mFlags & 0x80) && mModel != nullptr) {
        if (cf::CfGameManager::isNewGamePlus()) {
            mModel->setVisible(0);
        }
    }
}

int CREvtModelObj::reset() {
    if (isFlag(0x80)) {
        return 0;
    } else if (mRefCount > 0) {
        return 0;
    }

    if (mSchedule != nullptr) {
        mSchedule->Retire();
        mSchedule = nullptr;
    }

    CREvtModel::reset();

    if (mFileState == 3) {
        if (mAllocData != nullptr) {
            if (mAllocData != nullptr) {
                mtl::MemManager::deallocate(mAllocData);
                mAllocData = nullptr;
            }
        }
    } else if (mFileState == 2) {
        if (mAllocData3 != nullptr) {
            KyoshinHeap::freePreload(mAllocData3, 0);
            mAllocData3 = nullptr;
            mAllocData = nullptr;
        }
    } else {
        mAllocData = nullptr;
    }

    if (mFileHandle != nullptr) {
        CDeviceFile::cancel(mFileHandle);
        mFileHandle = nullptr;
    }

    if (mAllocData2 != nullptr) {
        if (mAllocData2 != nullptr) {
            mtl::MemManager::deallocate(mAllocData2);
            mAllocData2 = nullptr;
        }
    }

    if (mFileHandle2 != nullptr) {
        CDeviceFile::cancel(mFileHandle2);
        mFileHandle2 = nullptr;
    }

    if (mRefOwner != nullptr) {
        if (mRefOwner->mAllocData != nullptr) {
            mRefOwner->mRefCount--;
        }
        mRefOwner = nullptr;
    }

    return 1;
}

void CREvtModelObj::unload() {
    if (mFileState == 1) return;
    if (isFlag(0x100)) return;
    if (mRefCount > 0) return;

    CSchedule* sched = mSchedule;
    setFlag(0x100);
    if (sched != nullptr) {
        sched->Retire();
        mSchedule = nullptr;
    }

    CREvtModel::unload();

    if (mFileState == 3) {
        if (mAllocData != nullptr) {
            if (mAllocData != nullptr) {
                mtl::MemManager::deallocate(mAllocData);
                mAllocData = nullptr;
            }
        }
    } else if (mFileState == 2) {
        if (mAllocData3 != nullptr) {
            KyoshinHeap::freePreload(mAllocData3, 0);
            mAllocData3 = nullptr;
            mAllocData = nullptr;
        }
    } else {
        mAllocData = nullptr;
    }

    if (mAllocData2 != nullptr) {
        if (mAllocData2 != nullptr) {
            mtl::MemManager::deallocate(mAllocData2);
            mAllocData2 = nullptr;
        }
    }

    if (mRefOwner != nullptr) {
        if (mRefOwner->mAllocData != nullptr) {
            mRefOwner->mRefCount--;
        }
        mRefOwner = nullptr;
    }

    mExtractData = nullptr;
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepProbe);
    mFlags = (mFlags | 0x30) & ~0x243;
}

void CREvtModelObj::stepProbe() {
    updateWeaponEffect();
    mLoadStep = -1;
    if (isLoadDue(&mLoadStep)) {
        if (isFlag(0x100)) {
            clrFlag(0x100);
        }
        mCallback = static_cast<EvtStep>(&CREvtModelObj::stepLoad);
    }
}

int CREvtModelObj::isReady() {
    int result = 0;
    if (isFlag(0x10)) {
        if (mCallback == static_cast<EvtStep>(&CREvtModelObj::stepProbe) ||
            mCallback == static_cast<EvtStep>(&CREvtModelObj::stepUpdate)) {
            result = 1;
        }
    }
    return result;
}

// Lets the scene allocator take large requests, falling back to MEM2/MEM1.
static inline void setFileHeaps(CFileHandle*& handle, u32 flags, u32 scnLimit) {
    if (flags & 2) {
        if (mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle()) > scnLimit) {
            CDeviceFile::addHandleFallback(handle, gmScene->getBaseHandle());
        }
        CDeviceFile::addHandleFallback(handle, mtl::MemManager::getHandleMEM2());
    } else if (flags & 0x20) {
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
    setFlag(0x40);
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepSetup);
    mResId = mParam->mResId;

    u32 kind, chara, sub, ext;
    unpackToken(mResId, &kind, &chara, &sub, &ext);
    if (kind == 3 && ext == 9) {
        mResId = (kind << 27) | (chara << 20) | (sub << 10) | 1;
        mCoupledResId = mParam->mResId;
    }

    if (kind == 5) {
        u32 resId = EvtSeqResolvePackedResId(mResId);
        if (resId != mResId) {
            mResId = resId;
        }
        char* suffix = mParam->mSuffix;
        if (suffix[0] != 0) {
            int word = evtLookupEntryWord(suffix, chara / 10);
            if (word != 0) {
                mResId = word;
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

    int delegated = 0;
    if (mParam->mKind != 2) {
        int resKind;
        delegated = CfRes::tryDelegateLoad1(mResId, 4);
        CfRes::tryResolveToken(mResId, &resKind);
    }

    if (delegated == 0) {
        ml::FixStr<32> resName(formatResToken(mResId)->c_str());
        setFlag(2);
        ml::FixStr<32> base(true);
        base = resName;
        ml::CPathUtil::removeExt(base);

        u32 type = mParam->mKind;
        if (type - 3 <= 3) {
            ml::FixStr<64> path(true);
            if (mParam->mKind == 4) {
                path = "/chr/jp/en/";
                mModelType = 2;
            } else if (mParam->mKind == 3) {
                path = "/chr/jp/np/";
                mModelType = 1;
            } else if (mParam->mKind == 5) {
                path = "/chr/jp/wp/";
                mModelType = 1;
            } else {
                path = "/obj/";
                mModelType = 1;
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
                setFlag(4);
            } else if (isSameNameBusy() == 0) {
                void* buf = CREvtMem::alloc(size, 0x20, 0);
                if (buf != nullptr) {
                    mFileState = 1;
                } else {
                    buf = KyoshinHeap::allocPreload(size, 1) != nullptr ? KyoshinHeap::allocPreload(size, 0) : nullptr;
                    if (buf != nullptr) {
                        mAllocData3 = buf;
                        mFileState = 2;
                    }
                }

                if (buf != nullptr) {
                    mFileHandle = CDeviceFile::readCommonArchiveFile(buf, path.c_str(), this, 0, 0);
                } else {
                    mtl::ALLOC_HANDLE heap = CLibLayout::getAllocHandle();
                    mFileHandle = CDeviceFile::readFile(heap, path.c_str(), this, 0, 0);
                    if (CTaskREvtSequence::usesSceneHeap()) {
                        CDeviceFile::addHandleFallback(mFileHandle, getScnCounter());
                    }
                    setFileHeaps(mFileHandle, mParam->mFlags, 0x40000);
                    if (mParam->mFlags & 1) {
                        CDeviceFile::setHandleTailAlloc(mFileHandle);
                    }
                    if (CTaskREvtSequence::usesOptimalAlloc()) {
                        CDeviceFile::setHandleOptimalAlloc(mFileHandle);
                    }
                    mFileState = 3;
                }

                if (mFileHandle == nullptr) {
                    setFlag(4);
                }
            } else {
                setFlag(0x200);
            }
        } else {
            setFlag(4);
        }
    }

    if (mCoupledResId != 0 && mParam->mKind == 3) {
        ml::FixStr<64> path("/chr/jp/np/");
        path += mParam->mName;
        path += ".chr";
        mtl::ALLOC_HANDLE heap = CLibLayout::getAllocHandle();
        mFileHandle2 = CDeviceFile::readFile(heap, path.c_str(), this, 0, 0);
        setFileHeaps(mFileHandle2, mParam->mFlags, 0x20000);
        if (mParam->mFlags & 1) {
            CDeviceFile::setHandleTailAlloc(mFileHandle2);
        }
        if (CTaskREvtSequence::usesOptimalAlloc()) {
            CDeviceFile::setHandleOptimalAlloc(mFileHandle2);
        }
    }
}

// When `data` is an archive ("KYP"), sets `model` to its first model section.
inline void CREvtModelObj::findPackModel(u8* data, u8*& model) {
    if (data[0] == 'K' && data[1] == 'Y' && data[2] == 'P') {
        KypHeader* header = reinterpret_cast<KypHeader*>(data);
        const char** ext;
        u32 i = 0;
        KypEntry* entry = header->mEntries;
        for (; i < header->mCount; i++, entry++) {
            const char* name;
            for (ext = sModelExts; (name = *ext) != nullptr; ext++) {
                if (memcmp(entry->mName, name, strlen(name)) == 0) {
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
    if (mFileHandle2 != nullptr) return;

    if (isFlag(2)) {
        if (isFlag(0x200) && isSameNameBusy() == 0) {
            clrFlag(0x200);
            mCallback = static_cast<EvtStep>(&CREvtModelObj::stepLoad);
            return;
        }

        CREvtModelObj* other = findSameName();
        u8* otherData = nullptr;
        if (other != nullptr) {
            otherData = other->mAllocData;
        }
        if ((mFileHandle == nullptr && mAllocData != nullptr) || otherData != nullptr) {
            if (mFileHandle2 != nullptr) return;

            u8* data = mAllocData;
            setFlag(0x11);
            if (data == nullptr) {
                CREvtModelObj* owner = findSameName();
                mRefOwner = owner;
                if (owner->mAllocData == nullptr) {
                    data = nullptr;
                } else {
                    owner->mRefCount++;
                    data = owner->mAllocData;
                }
            }

            nw4r::g3d::ResFile resFile(data);

            findPackModel(data, mExtractData);

            if (mExtractData == nullptr) {
                mExtractData = data;
            }

            CScn* scn = gmScene;
            u8* modelData = mExtractData;
            int priority = 7;
            if (mParam->mFlags & 4) {
                priority = 8;
            }
            mModel = scn->loadModel((nw4r::g3d::ResFileData*)modelData, priority, 1);
            if (mModel != nullptr) {
                mModel->mFlags.set(SCN_MODEL_ALWAYS_SCALED);
                mModel->setAnimSpeed(0.0f);
                mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);
                CScnItemModel* model = mModel;
                if (mParam->mFlags & 8) {
                    model->mFlags2.set(SCN_MODEL2_NO_CULLING);
                } else {
                    model->mFlags2.reset(SCN_MODEL2_NO_CULLING);
                }
                if (mParam->mKind - 2 <= 1) {
                    if (mParam->mFlags & 0x400) {
                        mModel->setEyeState(4);
                    } else {
                        mModel->setEyeState(0);
                    }
                }
                if (mModel->mFlags.test(SCN_MODEL_BIND_FAILED)) {
                    if (CfGameManager::getMap() != nullptr &&
                        CfGameManager::getMap()->mModel != nullptr) {
                        mModel->bindResource(CfGameManager::getMap()->mModel);
                    }
                }
                if (mAllocData2 != nullptr) {
                    mModel->coupleModel((nw4r::g3d::ResFileData*)mAllocData2);
                    mModel->setEyeState(4);
                }
                if (mWeaponEffectNo == 0 && !(mParam->mFlags & 8)) {
                    mModel->setHidden(1);
                }
                mModel->setVisible(0);
            }

            u32 kind, chara, sub, ext;
            unpackToken(mResId, &kind, &chara, &sub, &ext);
            if (kind - 2 <= 1) {
                mModelType = 1;
            } else if (kind == 4) {
                mModelType = 2;
            } else if (kind == 6) {
                mModelType = 3;
            }
        } else {
            if (isFlag(4)) {
                setFlag(0x11);
            } else {
                return;
            }
        }
    } else {
        int resKind;
        u8* data = static_cast<u8*>(CfRes::tryResolveToken(mResId, &resKind));
        if (resKind == -1) {
            setFlag(0x11);
        } else {
            if (resKind == 0) return;
            setFlag(0x11);

            // Same search as findPackModel; here the section replaces the file pointer itself.
            u8* base = data;
            if (data[0] == 'K' && data[1] == 'Y' && data[2] == 'P') {
                KypHeader* header = reinterpret_cast<KypHeader*>(data);
                KypEntry* entry = header->mEntries;
                const char* name;
                u32 count = header->mCount;
                for (u32 i = 0; i < count; i++, entry++) {
                    for (const char** ext = sModelExts; (name = *ext) != nullptr; ext++) {
                        if (memcmp(entry->mName, name, strlen(name)) == 0) {
                            data = reinterpret_cast<u8*>(entry->mOffset + reinterpret_cast<u32>(data));
                            break;
                        }
                    }
                    if (data != base) break;
                }
                mIsArchive = 1;
            }

            if (mExtractData == nullptr) {
                mExtractData = data;
            }

            mModel = gmScene->loadModel((nw4r::g3d::ResFileData*)mExtractData, -1, 1);
            if (mModel != nullptr) {
                mModel->setAnimSpeed(0.0f);
                mModel->mFlags.set(SCN_MODEL_ALWAYS_SCALED);
                mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);
                if (mParam->mKind - 2 <= 1) {
                    if (mParam->mFlags & 0x400) {
                        mModel->setEyeState(4);
                    } else {
                        mModel->setEyeState(0);
                    }
                }
                if (mModel->mFlags.test(SCN_MODEL_BIND_FAILED)) {
                    if (CfGameManager::getMap() != nullptr &&
                        CfGameManager::getMap()->mModel != nullptr) {
                        mModel->bindResource(CfGameManager::getMap()->mModel);
                    }
                }
                if (mAllocData2 != nullptr) {
                    mModel->coupleModel((nw4r::g3d::ResFileData*)mAllocData2);
                    mModel->setEyeState(4);
                }
                if (mWeaponEffectNo == 0 && !(mParam->mFlags & 8)) {
                    mModel->setHidden(1);
                }
                mModel->setVisible(0);
            }

            u32 kind, chara, sub, ext;
            unpackToken(mResId, &kind, &chara, &sub, &ext);
            if (kind - 2 <= 1) {
                mModelType = 1;
            } else if (kind == 4) {
                mModelType = 2;
            } else if (kind == 6) {
                mModelType = 3;
            }
        }
    }

    if (mModel != nullptr) {
        if (mModelType == 0 || mModelType == 1) {
            mModel->setFixedLight(0, 0);
        } else if (mModelType == 2) {
            mModel->setFixedLight(1, 0);
        } else if (mModelType == 3) {
            mModel->setFixedLight(2, 0);
        }
    }
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepUpdate);
}

// CScnItemModel slot 0x78 default: retail keeps this TU's copy (see
// CScnItemModel.hpp).
void CScnItemModel::bindResource(CScnItemModel* parent) {}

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

    // State 0 or 2: scan for a player joining. Any other state: scan for a
    // player leaving. Both scans always run all 4 slots (no early exit).
    if (mWeaponEffectState == 0 || mWeaponEffectState == 2) {
        if (mSchedule != nullptr) return;

        int found = 0;
        int peer = -1;
        for (int i = 0; i < 4; i++) {
            s16 start = mParam->mSlots[i].mStart;
            if (start > 0 && start <= CTaskREvtSequence::getFrame() + 1) {
                found = 1;
                peer = mParam->mSlots[i].mPeer;
            } else if (start < 0) {
                int count = labs(start);
                if (count <= CTaskREvtSequence::getFrame() + 1) {
                    found = 0;
                }
            }
        }
        if (!found) return;

        mWeaponEffectState = 1;
        if (mModel == nullptr || mAnim == nullptr) {
            return;
        }

        mSchedule = static_cast<CSchedule*>(
            gEffectSystem.EffRoot_AddSchedReq(sWeaponEffectData, gmScene, mWeaponEffectNo - 1, 1, 0));
        if (mSchedule == nullptr) return;

        mSchedule->AttachChild(static_cast<CScheduleChild*>(this));
        if ((float)peer > 1.0f) {
            mSchedule->setSkip((float)peer, 1.0f);
        }
        mSchedule->mAct = mModel->getEffectAct();
        return;
    }

    for (int i = 0; i < 4; i++) {
        s16 start = mParam->mSlots[i].mStart;
        if (start >= 0) continue;
        int count = labs(start);
        if (count == CTaskREvtSequence::getFrame() + 1) {
            CSchedule* sched = mSchedule;
            mWeaponEffectState = 2;
            if (sched == nullptr) return;
            if (mParam->mSlots[i].mPeer != 0) {
                sched->mChannel = 1;
            } else {
                sched->Retire();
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
    // Only active while multiple players are running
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
    clrFlag(0x20);
}

bool CREvtModelObj::OnFileEvent(CEventFile* pEvent) {
    if (pEvent->mFileHandle == mFileHandle) {
        if (pEvent->mResult == CBM_DONE) {
            mAllocData = static_cast<u8*>(mFileHandle->getData());
            mFileId = pEvent->mLength;
        } else {
            setFlag(4);
        }
        mFileHandle = nullptr;
        return true;
    }

    if (pEvent->mFileHandle == mFileHandle2) {
        if (pEvent->mResult == CBM_DONE) {
            mAllocData2 = static_cast<u8*>(mFileHandle2->getData());
        } else {
            setFlag(4);
        }
        mFileHandle2 = nullptr;
        return true;
    }

    if (pEvent->mFileHandle == sWeaponEffectFile) {
        if (pEvent->mResult == CBM_DONE) {
            sWeaponEffectData = sWeaponEffectFile->getData();
            gEffectSystem.EffSched_LoadRes(sWeaponEffectData);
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

int CREvtModelObj::isLoaded() {
    u32 flags = mFlags;
    int result = 0;
    if (flags & 1) {
        if (flags & 0x40) {
            result = 1;
        }
    }
    return result;
}

} // namespace cf
