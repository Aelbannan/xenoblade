// TU: kyoshin/realtimeevt/CREvtModelObj
// Class: cf::CREvtModelObj (derives from cf::CREvtModel, kind 3) - object
// model of a realtime event. Loads the model archive (".kp"/".chr"), sets
// the scene model up and drives it through the mCallback state ptmfs
// (stepProbe -> stepLoad -> stepSetup -> stepUpdate).


#include "kyoshin/code_800AA008.hpp"
#include "kyoshin/cf/CfResTag.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include "kyoshin/realtimeevt/CREvtModelObj.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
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

extern "C" {
// CTaskREvtSequence.cpp helpers that take the model as `this` (still C-linkage there).



extern int evtLookupEntryWord(const char* key, u32 slot);

extern int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);





}
extern int EvtSeqGetStateBit14(void);
extern int EvtSeqGetStateBit5(void);

// "KYP" archive: a header followed by the entry table. Offsets count from the start of the file.
struct KypEntry {
    /* 0x0 */ u32 mOffset;
    /* 0x4 */ u32 mSize;
    /* 0x8 */ char mName[8];
};
struct KypHeader {
    /* 0x00 */ char mMagic[8];
    /* 0x08 */ u32 mCount;
    /* 0x0C */ u32 unk0C;
    /* 0x10 */ KypEntry mEntries[1];
};

// Model archive section names tried in stepSetup.
static const char* sModelExts[] = {"en", "np", "oj", nullptr};
// Weapon model names; the two digits select the player slot.
static const char* sWeaponNames[] = {"wp42", "wp82", "wp83", "wp84", "np62"};

// Weapon effect file shared by all object models.
static void* sWeaponData;
static CFileHandle* sWeaponFile;
static s32 sWeaponUsers;

namespace cf {

typedef void (CREvtObj::*EvtStep)();

CREvtModelObj::CREvtModelObj(CREvtModelParam* pData)
    : CREvtModel(pData, 3), mFileHandle(nullptr), mFileState(0), mAllocData(nullptr), mRefCount(0),
      mModelType(0), mRefOwner(nullptr), mFileId(-1), mResId5C(0), mResId60(0), mFlag64(0),
      mExtractData(nullptr), mFileHandle2(nullptr), mAllocData2(nullptr), mField74(-1),
      mAllocData3(nullptr), mSchedule(nullptr), mCount80(0), mState84(0) {
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepProbe);
    insertRtEvent();

    u32 mode = mPtr1C->mField30;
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

    if (sWeaponFile != nullptr) {
        CDeviceFile::cancel(sWeaponFile);
        sWeaponFile = nullptr;
    }

    reset();

    if (mCount80 != 0) {
        if (sWeaponUsers > 0) {
            if (--sWeaponUsers == 0) {
                if (sWeaponData != nullptr) {
                    gEffectSystem.EffSched_ReleaseRes(sWeaponData);
                    if (sWeaponData != nullptr) {
                        mtl::MemManager::deallocate(sWeaponData);
                        sWeaponData = nullptr;
                    }
                }
            }
        }
        mCount80 = 0;
    }
}

void CREvtModelObj::setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind) {
    if (mSchedule != nullptr) {
        mSchedule->Retire();
        mSchedule = nullptr;
    }

    CREvtModel::setEventData(pData, pBind);

    if (mState84 == 1) {
        if (sWeaponData != nullptr && mModel != nullptr && pData != nullptr && mSchedule == nullptr &&
            mCount80 != 0) {
            mSchedule = static_cast<CSchedule*>(
            gEffectSystem.EffRoot_AddSchedReq(sWeaponData, gmScene, mCount80 - 1, 1, 0));
            if (mSchedule != nullptr) {
                mSchedule->AttachChild(static_cast<CScheduleChild*>(this));
                mSchedule->field_0x14 = mModel->vfuncA8();
                mSchedule->SetStepIntervals(40.0f, 1.0f);
            }
        }
    }

    if ((mPtr1C->mFlags & 0x80) && mModel != nullptr) {
        if (cf::CfGameManager::isVisionPackLoaded()) {
            mModel->setFlag2OnTree(0);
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

void CREvtModelObj::releaseAnims() {
    if (mFileState == 1) return;
    if (isFlag(0x100)) return;
    if (mRefCount > 0) return;

    CSchedule* sched = mSchedule;
    setFlag(0x100);
    if (sched != nullptr) {
        sched->Retire();
        mSchedule = nullptr;
    }

    CREvtModel::releaseAnims();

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
    scanPlayers();
    mField74 = -1;
    if (probeEvtSlot(reinterpret_cast<u32*>(&mField74))) {
        if (isFlag(0x100)) {
            clrFlag(0x100);
        }
        mCallback = static_cast<EvtStep>(&CREvtModelObj::stepLoad);
    }
}

int CREvtModelObj::vfunc_10() {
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
    scanPlayers();
    setFlag(0x40);
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepSetup);
    mResId5C = mPtr1C->mResId;

    u32 kind, chara, sub, ext;
    Tok_Unpack(mResId5C, &kind, &chara, &sub, &ext);
    if (kind == 3 && ext == 9) {
        mResId5C = (kind << 27) | (chara << 20) | (sub << 10) | 1;
        mResId60 = mPtr1C->mResId;
    }

    if (kind == 5) {
        u32 resId = EvtSeqResolvePackedResId(mResId5C);
        if (resId != mResId5C) {
            mResId5C = resId;
        }
        char* suffix = mPtr1C->mSuffix;
        if (suffix[0] != 0) {
            int word = evtLookupEntryWord(suffix, chara / 10);
            if (word != 0) {
                mResId5C = word;
            }
        }
    }

    ml::FixStr<64> name(true);
    if (Tok_FormatStr(name, mResId5C, 0, 0)) {
        u32 i = 0;
        for (const char** weapon = sWeaponNames; i < 5; i++, weapon++) {
            if (strstr(name.c_str(), *weapon) != nullptr) {
                if (mCount80 == 0) {
                    sWeaponUsers++;
                }
                mCount80 = (sWeaponNames[i][2] - '0') * 10 + (sWeaponNames[i][3] - '0');
                if (sWeaponFile == nullptr && sWeaponData == nullptr) {
                    sWeaponFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "eff/rec/ev/evwpn01.rec",
                                                        this, 0, 0);
                    CDeviceFile::tryUpdateJobPriority(sWeaponFile, 3);
                    if (EvtSeqGetStateBit14()) {
                        CDeviceFile::setHandleOptimalAlloc(sWeaponFile);
                    }
                }
                break;
            }
        }
    }

    int delegated = 0;
    if (mPtr1C->mKind != 2) {
        int resKind;
        delegated = CfRes_tryDelegateLoad1(mResId5C, 4);
        CfRes_tryResolveToken(mResId5C, &resKind);
    }

    if (delegated == 0) {
        ml::FixStr<32> resName(Tok_FormatRes(mResId5C)->c_str());
        setFlag(2);
        ml::FixStr<32> base(true);
        base = resName;
        ml::CPathUtil::removeExt(base);

        u32 type = mPtr1C->mKind;
        if (type - 3 <= 3) {
            ml::FixStr<64> path(true);
            if (mPtr1C->mKind == 4) {
                path = "/chr/jp/en/";
                mModelType = 2;
            } else if (mPtr1C->mKind == 3) {
                path = "/chr/jp/np/";
                mModelType = 1;
            } else if (mPtr1C->mKind == 5) {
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
                    if (EvtSeqGetStateBit5()) {
                        CDeviceFile::addHandleFallback(mFileHandle, getScnCounter());
                    }
                    setFileHeaps(mFileHandle, mPtr1C->mFlags, 0x40000);
                    if (mPtr1C->mFlags & 1) {
                        CDeviceFile::setHandleTailAlloc(mFileHandle);
                    }
                    if (EvtSeqGetStateBit14()) {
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

    if (mResId60 != 0 && mPtr1C->mKind == 3) {
        ml::FixStr<64> path("/chr/jp/np/");
        path += mPtr1C->mName;
        path += ".chr";
        mtl::ALLOC_HANDLE heap = CLibLayout::getAllocHandle();
        mFileHandle2 = CDeviceFile::readFile(heap, path.c_str(), this, 0, 0);
        setFileHeaps(mFileHandle2, mPtr1C->mFlags, 0x20000);
        if (mPtr1C->mFlags & 1) {
            CDeviceFile::setHandleTailAlloc(mFileHandle2);
        }
        if (EvtSeqGetStateBit14()) {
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
        mFlag64 = 1;
    }
}

void CREvtModelObj::stepSetup() {
    scanPlayers();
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
            if (mPtr1C->mFlags & 4) {
                priority = 8;
            }
            mModel = scn->loadModel((nw4r::g3d::ResFileData*)modelData, priority, 1);
            if (mModel != nullptr) {
                mModel->flags7A4.set(0x20000000);
                mModel->setLeafDist7B0(0.0f);
                mModel->flags7A8.set(4);
                CScnItemModel* model = mModel;
                if (mPtr1C->mFlags & 8) {
                    model->flags7A8.set(0x80);
                } else {
                    model->flags7A8.reset(0x80);
                }
                if (mPtr1C->mKind - 2 <= 1) {
                    if (mPtr1C->mFlags & 0x400) {
                        mModel->vfunc64(4);
                    } else {
                        mModel->vfunc64(0);
                    }
                }
                if (mModel->flags7A4.test(0x800000)) {
                    if (CfGameManager::getGameSubManager() != nullptr &&
                        reinterpret_cast<void**>(CfGameManager::getGameSubManager())[0x98 / 4] != nullptr) {
                        mModel->vfunc78(reinterpret_cast<CScnItemModel**>(CfGameManager::getGameSubManager())[0x98 / 4]);
                    }
                }
                if (mAllocData2 != nullptr) {
                    mModel->coupleModel((nw4r::g3d::ResFileData*)mAllocData2);
                    mModel->vfunc64(4);
                }
                if (mCount80 == 0 && !(mPtr1C->mFlags & 8)) {
                    mModel->vfunc84(1);
                }
                mModel->setFlag2OnTree(0);
            }

            u32 kind, chara, sub, ext;
            Tok_Unpack(mResId5C, &kind, &chara, &sub, &ext);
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
        u8* data = static_cast<u8*>(CfRes_tryResolveToken(mResId5C, &resKind));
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
                mFlag64 = 1;
            }

            if (mExtractData == nullptr) {
                mExtractData = data;
            }

            mModel = gmScene->loadModel((nw4r::g3d::ResFileData*)mExtractData, -1, 1);
            if (mModel != nullptr) {
                mModel->setLeafDist7B0(0.0f);
                mModel->flags7A4.set(0x20000000);
                mModel->flags7A8.set(4);
                if (mPtr1C->mKind - 2 <= 1) {
                    if (mPtr1C->mFlags & 0x400) {
                        mModel->vfunc64(4);
                    } else {
                        mModel->vfunc64(0);
                    }
                }
                if (mModel->flags7A4.test(0x800000)) {
                    if (CfGameManager::getGameSubManager() != nullptr &&
                        reinterpret_cast<void**>(CfGameManager::getGameSubManager())[0x98 / 4] != nullptr) {
                        mModel->vfunc78(reinterpret_cast<CScnItemModel**>(CfGameManager::getGameSubManager())[0x98 / 4]);
                    }
                }
                if (mAllocData2 != nullptr) {
                    mModel->coupleModel((nw4r::g3d::ResFileData*)mAllocData2);
                    mModel->vfunc64(4);
                }
                if (mCount80 == 0 && !(mPtr1C->mFlags & 8)) {
                    mModel->vfunc84(1);
                }
                mModel->setFlag2OnTree(0);
            }

            u32 kind, chara, sub, ext;
            Tok_Unpack(mResId5C, &kind, &chara, &sub, &ext);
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
            mModel->vfunc9C(0, 0);
        } else if (mModelType == 2) {
            mModel->vfunc9C(1, 0);
        } else if (mModelType == 3) {
            mModel->vfunc9C(2, 0);
        }
    }
    mCallback = static_cast<EvtStep>(&CREvtModelObj::stepUpdate);
}

// CScnItemModel slot 0x78 default: retail keeps this TU's copy (see
// CScnItemModel.hpp).
void CScnItemModel::vfunc78(CScnItemModel* parent) {}

void CREvtModelObj::stepUpdate() {
    if (mModel != nullptr) {
        mModel->refreshFlag8(EvtSeqGetCounter100());
    }
    checkRunGuard();
    scanPlayers();
}

void CREvtModelObj::scanPlayers() {
    if (sWeaponData == nullptr || mCount80 == 0) {
        return;
    }

    // State 0 or 2: scan for a player joining. Any other state: scan for a
    // player leaving. Both scans always run all 4 slots (no early exit).
    if (mState84 == 0 || mState84 == 2) {
        if (mSchedule != nullptr) return;

        int found = 0;
        int peer = -1;
        for (int i = 0; i < 4; i++) {
            s16 start = mPtr1C->mSlots[i].mStart;
            if (start > 0 && start <= EvtSeqGetCounter104() + 1) {
                found = 1;
                peer = mPtr1C->mSlots[i].mPeer;
            } else if (start < 0) {
                int count = labs(start);
                if (count <= EvtSeqGetCounter104() + 1) {
                    found = 0;
                }
            }
        }
        if (!found) return;

        mState84 = 1;
        if (mModel == nullptr || mData == nullptr) {
            return;
        }

        mSchedule = static_cast<CSchedule*>(
            gEffectSystem.EffRoot_AddSchedReq(sWeaponData, gmScene, mCount80 - 1, 1, 0));
        if (mSchedule == nullptr) return;

        mSchedule->AttachChild(static_cast<CScheduleChild*>(this));
        if ((float)peer > 1.0f) {
            mSchedule->SetStepIntervals((float)peer, 1.0f);
        }
        mSchedule->field_0x14 = mModel->vfuncA8();
        return;
    }

    for (int i = 0; i < 4; i++) {
        s16 start = mPtr1C->mSlots[i].mStart;
        if (start >= 0) continue;
        int count = labs(start);
        if (count == EvtSeqGetCounter104() + 1) {
            CSchedule* sched = mSchedule;
            mState84 = 2;
            if (sched == nullptr) return;
            if (mPtr1C->mSlots[i].mPeer != 0) {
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
    if (mField74 != EvtSeqGetWalkIndex() + 1) {
        return false;
    }

    bool result;
    // Only active while multiple players are running
    if (mPtr1C->mField30 <= 1) {
        result = false;
    } else {
        result = mCallback == static_cast<EvtStep>(&CREvtModelObj::stepLoad) ||
                 mCallback == static_cast<EvtStep>(&CREvtModelObj::stepSetup);
    }
    return result;
}

int CREvtModelObj::vfunc_20() { return 1; }

void CREvtModelObj::vfunc_24() {
    clrFlag(0x20);
}

bool CREvtModelObj::OnFileEvent(CEventFile* pEvent) {
    if (pEvent->mFileHandle == mFileHandle) {
        if (pEvent->unk0 == 1) {
            mAllocData = static_cast<u8*>(mFileHandle->getData());
            mFileId = pEvent->field_14;
        } else {
            setFlag(4);
        }
        mFileHandle = nullptr;
        return true;
    }

    if (pEvent->mFileHandle == mFileHandle2) {
        if (pEvent->unk0 == 1) {
            mAllocData2 = static_cast<u8*>(mFileHandle2->getData());
        } else {
            setFlag(4);
        }
        mFileHandle2 = nullptr;
        return true;
    }

    if (pEvent->mFileHandle == sWeaponFile) {
        if (pEvent->unk0 == 1) {
            sWeaponData = sWeaponFile->getData();
            gEffectSystem.EffSched_LoadRes(sWeaponData);
        }
        sWeaponFile = nullptr;
    }

    return false;
}

void CREvtModelObj::OnScheduleDelete(CSchedule* pSchedule) {
    if (mSchedule == pSchedule) {
        mSchedule = nullptr;
    }
}

int CREvtModelObj::vfunc_14() {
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
