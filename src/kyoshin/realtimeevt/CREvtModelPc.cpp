// The model of a character of the party in a realtime event.

#include "kyoshin/cf/CTaskREvent.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CMdlAnmEye.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/realtimeevt/CREvtModelPc.hpp"
#include "kyoshin/ResToken.hpp"

#include <cstring>
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene (CScn)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"

// The outfits of an event that does not show the equipment (usesFixedOutfits), by character. name-guess
static const u32 sFixedOutfits[12] = {0, 2, 3, 2, 2, 2, 3, 2, 4};


// Resource token of a part of a character, see packPcToken.
static inline u32 packToken(u32 kind, u32 charaId, u32 variant, u32 part) {
    return (kind << 27) | (charaId << 20) | (variant << 10) | part;
}

typedef void (cf::CREvtObj::*CREvtObjCallback)();

namespace cf {

CREvtModelPc::CREvtModelPc(CREvtModelParam* pData) : CREvtModel(pData, MODEL_PC) {
    mSpeed = 0.0f;
    mLoaded = 0;
    mLoadStep = -1;

    for (int i = 0; i < 6; i++) {
        mResIds[i] = 0;
        mFileReq[i] = nullptr;
        mFileData[i] = nullptr;
        mFileState[i] = FILE_MEM_NONE;
    }

    mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepWaitForLoad);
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
        if (mFileState[i] == FILE_MEM_HEAP) {
            if (mFileData[i] != nullptr) {
                if (mFileData[i] != nullptr) {
                    mtl::MemManager::deallocate(mFileData[i]);
                    mFileData[i] = nullptr;
                }
            }
        } else if (mFileState[i] == FILE_MEM_PRELOAD) {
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
        if (mFileState[i] == FILE_MEM_EVENT) {
            return;
        }
    }

    if (isFlag(FLAG_UNLOADED)) {
        return;
    }
    setFlag(FLAG_UNLOADED);

    CREvtModel::unload();

    for (u32 i = 0; i < 6; i++) {
        if (mFileState[i] == FILE_MEM_HEAP) {
            if (mFileData[i] != nullptr) {
                if (mFileData[i] != nullptr) {
                    mtl::MemManager::deallocate(mFileData[i]);
                    mFileData[i] = nullptr;
                }
            }
        } else if (mFileState[i] == FILE_MEM_PRELOAD) {
            if (mFileData[i] != nullptr) {
                KyoshinHeap::freePreload(mFileData[i], 0);
            }
        }
    }

    mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepWaitForLoad);
    mFlags = (mFlags | FLAG_READY | FLAG_WAITS) & ~(FLAG_LOAD_STARTED | FLAG_LOADED);

    for (int i = 0; i < 6; i++) {
        mResIds[i] = 0;
        mFileReq[i] = nullptr;
        mFileData[i] = nullptr;
        mFileState[i] = FILE_MEM_NONE;
    }
    mLoaded = 0;
}

void CREvtModelPc::stepWaitForLoad() {
    mLoadStep = -1;

    if (isLoadDue(&mLoadStep)) {
        if (isFlag(FLAG_UNLOADED)) {
            clrFlag(FLAG_UNLOADED);
        }
        mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepLoad);
    }
}

void CREvtModelPc::stepLoad() {
    u32 kind, charaId, variant, part;
    u32 pcKind, pcCharaId, pcVariant, pcPart;
    int resState;

    mFlags |= FLAG_LOAD_STARTED;
    unpackToken(mParam->mResId, &kind, &charaId, &variant, &part);

    // Fiora before and after: when the other one is there, too, the event reads its own files.
    int readsOwnFiles = 0;
    if (charaId == CHARA_FIORA || charaId == CHARA_FIORA_MECHON) {
        readsOwnFiles = needsOwnFiles();
        if (readsOwnFiles == 0) {
            for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
                 it != cf::CfGameManager::getPcList()->end(); it++) {
                u16 id = static_cast<cf::CfObjectActor*>(*it)->mDataIndex;
                if ((id == CHARA_FIORA_MECHON && charaId == CHARA_FIORA) ||
                    (id == CHARA_FIORA && charaId == CHARA_FIORA_MECHON)) {
                    readsOwnFiles = 1;
                    break;
                }
            }
        }
    }

    if (charaId <= 10) {
        // The same character in the party.
        cf::CfObjectActor* pc = nullptr;
        for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
             it != cf::CfGameManager::getPcList()->end(); it++) {
            unpackToken((*it)->mResToken, &pcKind, &pcCharaId, &pcVariant, &pcPart);
            if (charaId == pcCharaId && variant == 1) {
                pc = static_cast<cf::CfObjectActor*>(*it);
                break;
            }
        }

        int hasOutfit = 0;
        if (mParam->mOutfitEvent[0] != 0 && !CTaskREvtSequence::usesFixedOutfits()) {
            mResIds[0] = evtGetOutfitToken(mParam->mOutfitEvent, charaId, ResInfoTable::PC_FILE_HEAD);
            mResIds[1] = evtGetOutfitToken(mParam->mOutfitEvent, charaId, ResInfoTable::PC_FILE_BODY);
            mResIds[2] = evtGetOutfitToken(mParam->mOutfitEvent, charaId, ResInfoTable::PC_FILE_ARM);
            mResIds[3] = evtGetOutfitToken(mParam->mOutfitEvent, charaId, ResInfoTable::PC_FILE_WAIST);
            mResIds[4] = evtGetOutfitToken(mParam->mOutfitEvent, charaId, ResInfoTable::PC_FILE_LEG);
            if (mResIds[0] != 0 && mResIds[1] != 0 && mResIds[2] != 0 &&
                mResIds[3] != 0 && mResIds[4] != 0) {
                hasOutfit = 1;
            }
        }

        int isRequested = 0;
        if (!hasOutfit) {
            if (pc != nullptr && !CTaskREvtSequence::usesFixedOutfits()) {
                mResIds[0] = pc->getResId(ResInfoTable::PC_FILE_HEAD);
                mResIds[1] = pc->getResId(ResInfoTable::PC_FILE_BODY);
                mResIds[2] = pc->getResId(ResInfoTable::PC_FILE_ARM);
                mResIds[3] = pc->getResId(ResInfoTable::PC_FILE_WAIST);
                mResIds[4] = pc->getResId(ResInfoTable::PC_FILE_LEG);
            } else if (variant == 1 && !CTaskREvtSequence::usesFixedOutfits()) {
                if (readsOwnFiles == 0) {
                    cf::CfGameManager::requestCharResources(charaId, 0);
                    isRequested = 1;
                }
                mResIds[0] = cf::CfGameManager::getCharSlotRes(charaId, cf::CtrlObjectParamEquipStats::SLOT_HEAD);
                mResIds[1] = cf::CfGameManager::getCharSlotRes(charaId, cf::CtrlObjectParamEquipStats::SLOT_BODY);
                mResIds[2] = cf::CfGameManager::getCharSlotRes(charaId, cf::CtrlObjectParamEquipStats::SLOT_ARM);
                mResIds[3] = cf::CfGameManager::getCharSlotRes(charaId, cf::CtrlObjectParamEquipStats::SLOT_WAIST);
                mResIds[4] = cf::CfGameManager::getCharSlotRes(charaId, cf::CtrlObjectParamEquipStats::SLOT_LEGG);
            } else {
                u32 outfit = variant;
                if (CTaskREvtSequence::usesFixedOutfits()) {
                    outfit = sFixedOutfits[charaId];
                }
                u32 outfit1 = outfit;
                u32 outfit3 = outfit;
                if (charaId == CHARA_FIORA_MECHON && outfit == 1) {
                    outfit3 = 4;
                    outfit = 4;
                    outfit1 = 4;
                }
                if (CTaskREvtSequence::usesFixedOutfits()) {
                    if (charaId == CHARA_SHULK && outfit == 2) outfit1 = 1;
                    if (charaId == CHARA_REYN && outfit == 3) outfit1 = 1;
                    if (charaId == CHARA_SHARLA && outfit == 2) outfit1 = 1;
                    if (charaId == CHARA_RIKI && outfit == 3) outfit3 = 1;
                }
                mResIds[0] = packToken(kind, charaId, outfit1, ResInfoTable::PC_FILE_HEAD);
                mResIds[1] = packToken(kind, charaId, outfit, ResInfoTable::PC_FILE_BODY);
                mResIds[2] = packToken(kind, charaId, outfit3, ResInfoTable::PC_FILE_ARM);
                mResIds[3] = packToken(kind, charaId, outfit, ResInfoTable::PC_FILE_WAIST);
                mResIds[4] = packToken(kind, charaId, outfit, ResInfoTable::PC_FILE_LEG);
            }
        }

        if (!isRequested) {
            for (u32 i = 0; i <= 4; i++) {
                if (mResIds[i] == 0) {
                    continue;
                }

                ml::FixStr<32> name = formatResToken(mResIds[i])->c_str(); // not used, but retail makes the copy
                CfRes::tryGetResData(mResIds[i], &resState);
                if (readsOwnFiles != 0) {
                    resState = -1;
                }
                if (resState != -1) {
                    continue;
                }

                ml::FixStr<64> path(true);
                formatToken(path, mResIds[i], 1, 1);
                u32 size = CDeviceFile::getFileSize(path.c_str(), 1);
                void* mem = CREvtMem::alloc(size, 0x20, 0);
                if (mem != nullptr) {
                    mFileState[i] = FILE_MEM_EVENT;
                } else {
                    mem = KyoshinHeap::allocPreload(size, 1) != nullptr ? KyoshinHeap::allocPreload(size, 0) : nullptr;
                    if (mem != nullptr) {
                        mFileState[i] = FILE_MEM_PRELOAD;
                    }
                }

                if (mem != nullptr) {
                    mFileReq[i] = CDeviceFile::readFileToBuffer(mem, path.c_str(), this, 0, 0);
                } else {
                    mtl::ALLOC_HANDLE heap = mtl::MemManager::getHandleMEM2();
                    mtl::ALLOC_HANDLE fallback = gmScene->getBaseHandle();
                    if (mParam->mFlags & CREvtModelParam::FLAG_SCENE_HEAP) {
                        heap = gmScene->getBaseHandle();
                        fallback = mtl::MemManager::getHandleMEM2();
                    }
                    mFileReq[i] = CDeviceFile::readFile(heap, path.c_str(), this, 0, 0);
                    CDeviceFile::addHandleFallback(mFileReq[i], fallback);
                    if (mParam->mFlags & CREvtModelParam::FLAG_TAIL_ALLOC) {
                        CDeviceFile::setHandleTailAlloc(mFileReq[i]);
                    }
                    if (CTaskREvtSequence::usesOptimalAlloc()) {
                        CDeviceFile::setHandleOptimalAlloc(mFileReq[i]);
                    }
                    mFileState[i] = FILE_MEM_HEAP;
                }
            }
        }
    }

    // No outfit: one model for the whole character.
    if (mResIds[0] == 0) {
        mResIds[0] = packPcToken(charaId, variant, part);
        ml::FixStr<64> path0(true);
        formatToken(path0, mResIds[0], 1, 1);
        u32 size = CDeviceFile::getFileSize(path0.c_str(), 1);
        void* mem = CREvtMem::alloc(size, 0x20, 0);
        if (mem != nullptr) {
            mFileState[0] = FILE_MEM_EVENT;
        } else {
            mem = KyoshinHeap::allocPreload(size, 1) != nullptr ? KyoshinHeap::allocPreload(size, 0) : nullptr;
            if (mem != nullptr) {
                mFileState[0] = FILE_MEM_PRELOAD;
            }
        }

        if (mem != nullptr) {
            mFileReq[0] = CDeviceFile::readFileToBuffer(mem, path0.c_str(), this, 0, 0);
        } else {
            mtl::ALLOC_HANDLE heap = mtl::MemManager::getHandleMEM2();
            mtl::ALLOC_HANDLE fallback = gmScene->getBaseHandle();
            if (mParam->mFlags & CREvtModelParam::FLAG_SCENE_HEAP) {
                heap = gmScene->getBaseHandle();
                fallback = mtl::MemManager::getHandleMEM2();
            }
            mFileReq[0] = CDeviceFile::readFile(heap, path0.c_str(), this, 0, 0);
            CDeviceFile::addHandleFallback(mFileReq[0], fallback);
            if (mParam->mFlags & CREvtModelParam::FLAG_TAIL_ALLOC) {
                CDeviceFile::setHandleTailAlloc(mFileReq[0]);
            }
            if (CTaskREvtSequence::usesOptimalAlloc()) {
                CDeviceFile::setHandleOptimalAlloc(mFileReq[0]);
            }
            mFileState[0] = FILE_MEM_HEAP;
        }
    }

    // With part 9 goes a sixth file, which createModel couples to the model.
    if (part == 9) {
        mResIds[5] = packPcToken(charaId, 1, part);
        ml::FixStr<64> path5(true);
        formatToken(path5, mResIds[5], 1, 1);
        u32 size = CDeviceFile::getFileSize(path5.c_str(), 1);
        void* mem = CREvtMem::alloc(size, 0x20, 0);
        if (mem != nullptr) {
            mFileState[5] = FILE_MEM_EVENT;
        } else {
            mem = KyoshinHeap::allocPreload(size, 0);
            if (mem != nullptr) {
                mFileState[5] = FILE_MEM_PRELOAD;
            }
        }

        if (mem != nullptr) {
            mFileReq[5] = CDeviceFile::readFileToBuffer(mem, path5.c_str(), this, 0, 0);
        } else {
            mtl::ALLOC_HANDLE heap = mtl::MemManager::getHandleMEM2();
            mtl::ALLOC_HANDLE fallback = gmScene->getBaseHandle();
            if (mParam->mFlags & CREvtModelParam::FLAG_SCENE_HEAP) {
                heap = gmScene->getBaseHandle();
                fallback = mtl::MemManager::getHandleMEM2();
            }
            mFileReq[5] = CDeviceFile::readFile(heap, path5.c_str(), this, 0, 0);
            CDeviceFile::addHandleFallback(mFileReq[5], fallback);
            if (mParam->mFlags & CREvtModelParam::FLAG_TAIL_ALLOC) {
                CDeviceFile::setHandleTailAlloc(mFileReq[5]);
            }
            if (CTaskREvtSequence::usesOptimalAlloc()) {
                CDeviceFile::setHandleOptimalAlloc(mFileReq[5]);
            }
            mFileState[5] = FILE_MEM_HEAP;
        }
    }

    mCallback = static_cast<CREvtObjCallback>(&CREvtModelPc::stepSetup);
}

// name-guess: the model of a file, read for the event or loaded already.
inline nw4r::g3d::ResFileData* CREvtModelPc::getPartFile(u32 file, int* resState) {
    return mFileData[file] != nullptr ? mFileData[file]
                                : static_cast<nw4r::g3d::ResFileData*>(CfRes::tryGetResData(mResIds[file], resState));
}

void CREvtModelPc::stepSetup() {
    int resState; // not used

    nw4r::g3d::ResFileData* headData = getPartFile(0, &resState);

    bool allLoaded = true;
    for (u32 i = 1; i <= 5; i++) {
        if (mResIds[i] != 0) {
            nw4r::g3d::ResFileData* data = getPartFile(i, &resState);
            if (data == nullptr) {
                allLoaded = false;
            }
        }
    }

    if (headData == nullptr || !allLoaded) {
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
    int resState; // not used

    if (!(mFlags & FLAG_READY)) {
        return;
    }

    nw4r::g3d::ResFileData* headData = getPartFile(0, &resState);

    int allLoaded = 1;
    for (u32 i = 1; i <= 5; i++) {
        if (mResIds[i] != 0) {
            nw4r::g3d::ResFileData* data = getPartFile(i, &resState);
            if (data == nullptr) {
                allLoaded = 0;
            }
        }
    }

    if (headData != nullptr && allLoaded) {
        mModel = gmScene->loadModel(headData, -1, 1);
        mModel->setAnimSpeed(0.0f);
        mModel->setWholeFrames(1);
        mModel->setLeafFlag4000(1);
        mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);

        for (u32 i = 1; i <= 5; i++) {
            if (mResIds[i] != 0) {
                ml::FixStr<32> name = formatResToken(mResIds[i])->c_str(); // not used, but retail makes the copy
                nw4r::g3d::ResFileData* data = getPartFile(i, &resState);
                if (i != 5) {
                    mModel->attachModel(data);
                } else {
                    mModel->coupleModel(data);
                }
            }
        }

        mModel->setEyeState(CMdlAnmEye::EYE_OPEN);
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
    u32 kind, charaId, variant, part;
    unpackToken(mParam->mResId, &kind, &charaId, &variant, &part);

    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
         it != cf::CfGameManager::getPcList()->end(); it++) {
        u32 pcKind, pcCharaId, pcVariant, pcPart;
        unpackToken((*it)->mResToken, &pcKind, &pcCharaId, &pcVariant, &pcPart);

        // One file when the character is in the party in its usual form.
        if (charaId == pcCharaId && variant == 1) {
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
