// The model of a character of the party in a realtime event.

#include "kyoshin/cf/CTaskREvent.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/realtimeevt/CREvtModelPc.hpp"
#include "kyoshin/ResToken.hpp"

#include <cstring>
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene (CScn)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"

// Per-character body variant used in co-op mode (indexed by character id).
static const u32 sCoopVariant[12] = {0, 2, 3, 2, 2, 2, 3, 2, 4};

#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/EvtSeqApi.hpp"

// Packed resource token: kind:5 | chara:7 | variant:10 | slot:10.
static inline u32 packToken(u32 kind, u32 chara, u32 variant, u32 slot) {
    return (kind << 27) | (chara << 20) | (variant << 10) | slot;
}

typedef void (cf::CREvtObj::*CREvtObjCallback)();

namespace cf {

CREvtModelPc::CREvtModelPc(CREvtModelParam* pData) : CREvtModel(pData, 2) {
    mSpeed = 0.0f;
    mLoaded = 0;
    mLoadStep = -1;

    for (int i = 0; i < 6; i++) {
        mResIds[i] = 0;
        mFileReq[i] = nullptr;
        mFileData[i] = nullptr;
        mStatus[i] = 0;
    }

    mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepProbe);
    insertIntoModelList();

    u32 loadStep = mParam->mLoadStep;
    if (loadStep == 0xFFFFFFFF) {
        mFlags |= FLAG_READY | FLAG_LOAD_STARTED;
        mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepUpdate);
    } else if (loadStep > 1) {
        mFlags |= FLAG_READY | FLAG_WAITS;
    }
}

CREvtModelPc::~CREvtModelPc() {
    reset();
}

bool CREvtModelPc::isBusy() {
    if (mLoadStep != CTaskREvtSequence::getStepIndex() + 1) {
        return false;
    }

    bool result;
    if (mParam->mLoadStep <= 1) {
        result = false;
    } else {
        result = false;
        if (mCallback == static_cast<CREvtObjCallback>(&CREvtModelPc::stepLoad) ||
            mCallback == static_cast<CREvtObjCallback>(&CREvtModelPc::stepSetup)) {
            result = true;
        }
    }
    return result;
}

int CREvtModelPc::reset() {
    if (mFlags & FLAG_RESET) {
        return 0;
    }

    CREvtModel::reset();

    for (u32 i = 0; i < 6; i++) {
        if (mStatus[i] == 3) {
            if (mFileData[i] != nullptr) {
                if (mFileData[i] != nullptr) {
                    mtl::MemManager::deallocate(mFileData[i]);
                    mFileData[i] = nullptr;
                }
            }
        } else if (mStatus[i] == 2) {
            if (mFileData[i] != nullptr) {
                KyoshinHeap::freePreload(mFileData[i], 0);
            }
        }

        if (mFileReq[i] != nullptr) {
            CDeviceFile::cancel(mFileReq[i]);
            mFileReq[i] = nullptr;
        }
    }

    return 1;
}

void CREvtModelPc::unload() {
    if (mParam->mLoadStep == 0xFFFFFFFF) {
        mFlags |= FLAG_READY | FLAG_LOAD_STARTED;
        mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepUpdate);
        return;
    }

    for (int i = 0; i < 6; i++) {
        if (mStatus[i] == 1) {
            return;
        }
    }

    if (isFlag(FLAG_UNLOADED)) {
        return;
    }
    setFlag(FLAG_UNLOADED);

    CREvtModel::unload();

    for (u32 i = 0; i < 6; i++) {
        if (mStatus[i] == 3) {
            if (mFileData[i] != nullptr) {
                if (mFileData[i] != nullptr) {
                    mtl::MemManager::deallocate(mFileData[i]);
                    mFileData[i] = nullptr;
                }
            }
        } else if (mStatus[i] == 2) {
            if (mFileData[i] != nullptr) {
                KyoshinHeap::freePreload(mFileData[i], 0);
            }
        }
    }

    mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepProbe);
    mFlags = (mFlags | FLAG_READY | FLAG_WAITS) & ~(FLAG_LOAD_STARTED | FLAG_LOADED);

    for (int i = 0; i < 6; i++) {
        mResIds[i] = 0;
        mFileReq[i] = nullptr;
        mFileData[i] = nullptr;
        mStatus[i] = 0;
    }
    mLoaded = 0;
}

void CREvtModelPc::stepProbe() {
    mLoadStep = -1;

    if (isLoadDue(&mLoadStep)) {
        if (isFlag(FLAG_UNLOADED)) {
            clrFlag(FLAG_UNLOADED);
        }
        mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepLoad);
    }
}

void CREvtModelPc::stepLoad() {
    u32 decA, decB, decC, decD;
    u32 objA, objB, objC, objD;
    int typeOut;

    mFlags |= FLAG_LOAD_STARTED;
    unpackToken(mParam->mResId, &decA, &decB, &decC, &decD);

    // Characters 3 and 8 share a model: force a fresh load when the other one
    // is already on the field.
    int forceLoad = 0;
    if (decB == 3 || decB == 8) {
        forceLoad = checkRunGate();
        if (forceLoad == 0) {
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
                 it != cf::CfGameManager::getPcList()->end(); it++) {
                u16 id = static_cast<cf::CfObjectActor*>(*it)->mDataIndex;
                if ((id == 8 && decB == 3) || (id == 3 && decB == 8)) {
                    forceLoad = 1;
                    break;
                }
            }
        }
    }

    if (decB <= 10) {
        // Find the live party character this model mirrors.
        cf::CfObjectActor* live = nullptr;
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
             it != cf::CfGameManager::getPcList()->end(); it++) {
            unpackToken((*it)->mResToken, &objA, &objB, &objC, &objD);
            if (decB == objB && decC == 1) {
                live = static_cast<cf::CfObjectActor*>(*it);
                break;
            }
        }

        int haveTokens = 0;
        if (mParam->mSuffix[0] != 0 && !CTaskREvtSequence::usesFixedOutfits()) {
            mResIds[0] = evtLookupCmdWord(mParam->mSuffix, decB, 1);
            mResIds[1] = evtLookupCmdWord(mParam->mSuffix, decB, 2);
            mResIds[2] = evtLookupCmdWord(mParam->mSuffix, decB, 3);
            mResIds[3] = evtLookupCmdWord(mParam->mSuffix, decB, 4);
            mResIds[4] = evtLookupCmdWord(mParam->mSuffix, decB, 5);
            if (mResIds[0] != 0 && mResIds[1] != 0 && mResIds[2] != 0 &&
                mResIds[3] != 0 && mResIds[4] != 0) {
                haveTokens = 1;
            }
        }

        int skipLoad = 0;
        if (!haveTokens) {
            if (live != nullptr && !CTaskREvtSequence::usesFixedOutfits()) {
                mResIds[0] = live->getResId(1);
                mResIds[1] = live->getResId(2);
                mResIds[2] = live->getResId(3);
                mResIds[3] = live->getResId(4);
                mResIds[4] = live->getResId(5);
            } else if (decC == 1 && !CTaskREvtSequence::usesFixedOutfits()) {
                if (forceLoad == 0) {
                    cf::CfGameManager::requestCharResources(decB, 0);
                    skipLoad = 1;
                }
                mResIds[0] = cf::CfGameManager::getCharSlotRes(decB, 0);
                mResIds[1] = cf::CfGameManager::getCharSlotRes(decB, 1);
                mResIds[2] = cf::CfGameManager::getCharSlotRes(decB, 2);
                mResIds[3] = cf::CfGameManager::getCharSlotRes(decB, 3);
                mResIds[4] = cf::CfGameManager::getCharSlotRes(decB, 4);
            } else {
                u32 idx0 = decC;
                if (CTaskREvtSequence::usesFixedOutfits()) {
                    idx0 = sCoopVariant[decB];
                }
                u32 idx1 = idx0;
                u32 idx2 = idx0;
                if (decB == 8 && idx0 == 1) {
                    idx2 = 4;
                    idx0 = 4;
                    idx1 = 4;
                }
                if (CTaskREvtSequence::usesFixedOutfits()) {
                    if (decB == 1 && idx0 == 2) idx1 = 1;
                    if (decB == 2 && idx0 == 3) idx1 = 1;
                    if (decB == 5 && idx0 == 2) idx1 = 1;
                    if (decB == 6 && idx0 == 3) idx2 = 1;
                }
                mResIds[0] = packToken(decA, decB, idx1, 1);
                mResIds[1] = packToken(decA, decB, idx0, 2);
                mResIds[2] = packToken(decA, decB, idx2, 3);
                mResIds[3] = packToken(decA, decB, idx0, 4);
                mResIds[4] = packToken(decA, decB, idx0, 5);
            }
        }

        if (!skipLoad) {
            for (u32 i = 0; i <= 4; i++) {
                if (mResIds[i] == 0) {
                    continue;
                }

                ml::FixStr<32> name = formatResToken(mResIds[i])->c_str(); // not used, but retail makes the copy
                CfRes::tryResolveToken(mResIds[i], &typeOut);
                if (forceLoad != 0) {
                    typeOut = -1;
                }
                if (typeOut != -1) {
                    continue;
                }

                ml::FixStr<64> path(true);
                formatToken(path, mResIds[i], 1, 1);
                u32 size = CDeviceFile::getFileSize(path.c_str(), 1);
                void* mem = CREvtMem::alloc(size, 0x20, 0);
                if (mem != nullptr) {
                    mStatus[i] = 1;
                } else {
                    mem = KyoshinHeap::allocPreload(size, 1) != nullptr ? KyoshinHeap::allocPreload(size, 0) : nullptr;
                    if (mem != nullptr) {
                        mStatus[i] = 2;
                    }
                }

                if (mem != nullptr) {
                    mFileReq[i] = CDeviceFile::readCommonArchiveFile(mem, path.c_str(), this, 0, 0);
                } else {
                    mtl::ALLOC_HANDLE heap = mtl::MemManager::getHandleMEM2();
                    mtl::ALLOC_HANDLE fallback = gmScene->getBaseHandle();
                    if (mParam->mFlags & CREvtModelParam::FLAG_ARCHIVE_READ) {
                        heap = gmScene->getBaseHandle();
                        fallback = mtl::MemManager::getHandleMEM2();
                    }
                    mFileReq[i] = CDeviceFile::readFile(heap, path.c_str(), this, 0, 0);
                    CDeviceFile::addHandleFallback(mFileReq[i], fallback);
                    if (mParam->mFlags & CREvtModelParam::FLAG_KEEP_HANDLE) {
                        CDeviceFile::setHandleTailAlloc(mFileReq[i]);
                    }
                    if (CTaskREvtSequence::usesOptimalAlloc()) {
                        CDeviceFile::setHandleOptimalAlloc(mFileReq[i]);
                    }
                    mStatus[i] = 3;
                }
            }
        }
    }

    // No body token: load the plain character model.
    if (mResIds[0] == 0) {
        mResIds[0] = packToken10(decB, decC, decD);
        ml::FixStr<64> path0(true);
        formatToken(path0, mResIds[0], 1, 1);
        u32 size = CDeviceFile::getFileSize(path0.c_str(), 1);
        void* mem = CREvtMem::alloc(size, 0x20, 0);
        if (mem != nullptr) {
            mStatus[0] = 1;
        } else {
            mem = KyoshinHeap::allocPreload(size, 1) != nullptr ? KyoshinHeap::allocPreload(size, 0) : nullptr;
            if (mem != nullptr) {
                mStatus[0] = 2;
            }
        }

        if (mem != nullptr) {
            mFileReq[0] = CDeviceFile::readCommonArchiveFile(mem, path0.c_str(), this, 0, 0);
        } else {
            mtl::ALLOC_HANDLE heap = mtl::MemManager::getHandleMEM2();
            mtl::ALLOC_HANDLE fallback = gmScene->getBaseHandle();
            if (mParam->mFlags & CREvtModelParam::FLAG_ARCHIVE_READ) {
                heap = gmScene->getBaseHandle();
                fallback = mtl::MemManager::getHandleMEM2();
            }
            mFileReq[0] = CDeviceFile::readFile(heap, path0.c_str(), this, 0, 0);
            CDeviceFile::addHandleFallback(mFileReq[0], fallback);
            if (mParam->mFlags & CREvtModelParam::FLAG_KEEP_HANDLE) {
                CDeviceFile::setHandleTailAlloc(mFileReq[0]);
            }
            if (CTaskREvtSequence::usesOptimalAlloc()) {
                CDeviceFile::setHandleOptimalAlloc(mFileReq[0]);
            }
            mStatus[0] = 3;
        }
    }

    // Special id 9 also loads the extra slot 5.
    if (decD == 9) {
        mResIds[5] = packToken10(decB, 1, decD);
        ml::FixStr<64> path5(true);
        formatToken(path5, mResIds[5], 1, 1);
        u32 size = CDeviceFile::getFileSize(path5.c_str(), 1);
        void* mem = CREvtMem::alloc(size, 0x20, 0);
        if (mem != nullptr) {
            mStatus[5] = 1;
        } else {
            mem = KyoshinHeap::allocPreload(size, 0);
            if (mem != nullptr) {
                mStatus[5] = 2;
            }
        }

        if (mem != nullptr) {
            mFileReq[5] = CDeviceFile::readCommonArchiveFile(mem, path5.c_str(), this, 0, 0);
        } else {
            mtl::ALLOC_HANDLE heap = mtl::MemManager::getHandleMEM2();
            mtl::ALLOC_HANDLE fallback = gmScene->getBaseHandle();
            if (mParam->mFlags & CREvtModelParam::FLAG_ARCHIVE_READ) {
                heap = gmScene->getBaseHandle();
                fallback = mtl::MemManager::getHandleMEM2();
            }
            mFileReq[5] = CDeviceFile::readFile(heap, path5.c_str(), this, 0, 0);
            CDeviceFile::addHandleFallback(mFileReq[5], fallback);
            if (mParam->mFlags & CREvtModelParam::FLAG_KEEP_HANDLE) {
                CDeviceFile::setHandleTailAlloc(mFileReq[5]);
            }
            if (CTaskREvtSequence::usesOptimalAlloc()) {
                CDeviceFile::setHandleOptimalAlloc(mFileReq[5]);
            }
            mStatus[5] = 3;
        }
    }

    mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepSetup);
}

// name-guess: the model of a part, read for the event or loaded already.
inline nw4r::g3d::ResFileData* CREvtModelPc::getPartFile(u32 part, int* type) {
    return mFileData[part] != nullptr ? mFileData[part]
                                : static_cast<nw4r::g3d::ResFileData*>(CfRes::tryResolveToken(mResIds[part], type));
}

void CREvtModelPc::stepSetup() {
    int type;

    nw4r::g3d::ResFileData* data0 = getPartFile(0, &type);

    bool allLoaded = true;
    for (u32 i = 1; i <= 5; i++) {
        if (mResIds[i] != 0) {
            nw4r::g3d::ResFileData* data = getPartFile(i, &type);
            if (data == nullptr) {
                allLoaded = false;
            }
        }
    }

    if (data0 == nullptr || !allLoaded) {
        return;
    }

    mFlags |= FLAG_LOADED | FLAG_READY;
    mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepUpdate);
}

void CREvtModelPc::stepUpdate() {
    if (mModel != nullptr) {
        mModel->setAnimFrame(CTaskREvtSequence::getStepFrame());
    }

    if (mFlags & FLAG_MODEL_MADE) {
        releaseAfterLastStep();
    }
}

CScnItemModel* CREvtModelPc::getModel() {
    return mModel;
}

void CREvtModelPc::createModel() {
    int type;

    if (!(mFlags & FLAG_READY)) {
        return;
    }

    nw4r::g3d::ResFileData* data0 = getPartFile(0, &type);

    int allLoaded = 1;
    for (u32 i = 1; i <= 5; i++) {
        if (mResIds[i] != 0) {
            nw4r::g3d::ResFileData* data = getPartFile(i, &type);
            if (data == nullptr) {
                allLoaded = 0;
            }
        }
    }

    if (data0 != nullptr && allLoaded) {
        mModel = gmScene->loadModel(data0, -1, 1);
        mModel->setAnimSpeed(0.0f);
        mModel->setWholeFrames(1);
        mModel->setLeafFlag4000(1);
        mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);

        for (u32 i = 1; i <= 5; i++) {
            if (mResIds[i] != 0) {
                ml::FixStr<32> name = formatResToken(mResIds[i])->c_str(); // not used, but retail makes the copy
                nw4r::g3d::ResFileData* data = getPartFile(i, &type);
                if (i != 5) {
                    mModel->attachModel(data);
                } else {
                    mModel->coupleModel(data);
                }
            }
        }

        mModel->setEyeState(1);
        mModel->setFixedLight(0, 0);
        mLoaded = 1;
        mFlags |= FLAG_MODEL_MADE;
    }
}

void CREvtModelPc::setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind) {
    if (mResIds[0] == 0) {
        return;
    }

    if (pData != nullptr && mLoaded == 0) {
        createModel();
    }

    if (mLoaded != 0) {
        CREvtModel::setEventData(pData, pBind);
    }
}

void CREvtModelPc::load() {
    mFlags &= ~FLAG_WAITS;
}

int CREvtModelPc::getLoadFileCount() {
    u32 entryId, number1, number2, number3;
    unpackToken(mParam->mResId, &entryId, &number1, &number2, &number3);

    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
         it != cf::CfGameManager::getPcList()->end(); it++) {
        u32 objEntryId, objNumber1, objNumber2, objNumber3;
        unpackToken((*it)->mResToken, &objEntryId, &objNumber1, &objNumber2, &objNumber3);

        // Already loaded if a live character object matches this request.
        if (number1 == objNumber1 && number2 == 1) {
            return 1;
        }
    }

    return 6;
}

bool CREvtModelPc::OnFileEvent(CEventFile* ev) {
    // For each file slot, if the completed request matches the event's
    // handle, record the loaded data (or drop the token on error).
    for (int i = 0; i < 6; i++) {
        if (mFileReq[i] == ev->mFileHandle) {
            if (ev->mResult == CBM_DONE) {
                mFileData[i] = reinterpret_cast<nw4r::g3d::ResFileData*>(ev->mFileHandle->getData());
            } else {
                mResIds[i] = 0;
            }
            mFileReq[i] = nullptr;
        }
    }

    return false;
}

bool CREvtModelPc::isLoaded() {
    bool result = false;
    if (mFlags & FLAG_LOADED) {
        if (mFlags & FLAG_LOAD_STARTED) {
            result = true;
        }
    }
    return result;
}

} // namespace cf
