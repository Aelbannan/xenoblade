#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/menu/CMenuVision.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"
#include "kyoshin/menu/CMenuPTGauge.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <types.h>
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/CEquipItemBox.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CTaskGameImports.hpp"
#include "kyoshin/menu/CMenuBattleCommu.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"

#include "decomp.h"
#include "functions.hpp"
#include <cstdio>
#include <new>

CUIBattleManager::MoveFunc UIBattleInitialMovePmf = &CUIBattleManager::parkMoveHandler;
CUIBattleManager::MoveFunc UIBattleParkMovePmf = &CUIBattleManager::UIBattleMoveNoopMember;

CUIBattleManager* CUIBattleManager::spInstance;
u32 UIBattleArtsSelectHandle;

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CMainMenu.hpp"

CUIBattleManager::CUIBattleManager(CScnNw4r* pScene, mtl::ALLOC_HANDLE handle)
    : mScene(pScene), mUiParent(nullptr), mRemoveAll(0), mCloseAll(0),
      mFileArtsElem(nullptr), mArtsElemArcResAcc(nullptr), mFileArtsSys(nullptr),
      mArtsSysArcResAcc(nullptr), mReady(false), mRequested(0),
      mHeap(static_cast<mtl::ALLOC_HANDLE>(-1)) {
    for (int i = 0; i < 3; i++) {
        mFileArtsPc[i] = nullptr;
        mArtsPcArcResAcc[i] = nullptr;
        mFileFacePc[i] = nullptr;
        mFaceTex[i][0] = nullptr;
        mFaceTex[i][1] = nullptr;
        mFaceTex[i][2] = nullptr;
        mFaceArcResAcc[i] = nullptr;
    }
    mRequests = 0;
    mRequests |= REQ_VISION;
    mChildList.allocate(pScene->getAllocHandle(), 8);
    mMoveFunc = UIBattleInitialMovePmf;
    mtl::MemManager::getHandleMEM2();
    mHeap = mtl::MemManager::create(mtl::MemManager::getHandleMEM1(), 0x44800, "ARTS_FACE");
    CMenuArtsSelect::clearArtsRef();
    UIBattleArtsSelectHandle = 0;
}

CUIBattleManager::~CUIBattleManager() {}

void CUIBattleManager::Init() {
    mUiParent = new (CWorkThreadSystem::getWorkMem()) CTest();
    mUiParent->Regist(spInstance, false);
}

void CUIBattleManager::Term() {
    cancelPendingLoads();
    for (int i = 0; i < 3; i++) {
        mFaceTex[i][0] = nullptr;
        mFaceTex[i][1] = nullptr;
        mFaceTex[i][2] = nullptr;
        releaseArcResourceAccessor(mFaceArcResAcc[i]);
        releaseArcResourceAccessor(mArtsPcArcResAcc[i]);
    }
    releaseArcResourceAccessor(mArtsSysArcResAcc);
    releaseArcResourceAccessor(mArtsElemArcResAcc);
    mUiParent->SetRemove();
    mChildList.destroy();
    mtl::MemManager::erase(mHeap);
    mHeap = mtl::INVALID_HANDLE;
    spInstance = nullptr;
}

void CUIBattleManager::cancelPendingLoads() {
    if (mFileArtsElem != nullptr) {
        CDeviceFile::cancel(mFileArtsElem);
        mFileArtsElem = nullptr;
    }
    if (mFileArtsSys != nullptr) {
        CDeviceFile::cancel(mFileArtsSys);
        mFileArtsSys = nullptr;
    }
    for (int i = 0; i < 3; i++) {
        if (mFileArtsPc[i] != nullptr) {
            CDeviceFile::cancel(mFileArtsPc[i]);
            mFileArtsPc[i] = nullptr;
        }
        if (mFileFacePc[i] != nullptr) {
            CDeviceFile::cancel(mFileFacePc[i]);
            mFileFacePc[i] = nullptr;
        }
    }
}

bool CUIBattleManager::hasPendingLoads() {
    CUIBattleManager* manager = CUIBattleManager::spInstance;

    if (manager == nullptr) return false;
    if (manager->mFileArtsElem != nullptr) return true;
    if (manager->mFileArtsSys != nullptr) return true;
    for (int i = 0; i < 3; i++) {
        if (manager->mFileArtsPc[i] != nullptr) return true;
        if (manager->mFileFacePc[i] != nullptr) return true;
    }
    return false;
}

void CUIBattleManager::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }

    mtl::MemManager::getHandleMEM2();

    if ((mRequests & REQ_PLAYER_STATE) != 0 && CUICfManager::getBattleFont01() != nullptr) {
        mRequests &= ~REQ_PLAYER_STATE;
        createPlayerState();
    }

    if ((mRequests & REQ_DAMAGE) != 0 && CUICfManager::getBattleFont01() != nullptr) {
        mRequests &= ~REQ_DAMAGE;
        if (spInstance != nullptr) {
            if (CUICfManager::getArcResourceAccessor() == nullptr) {
                spInstance->mRequests |= REQ_DAMAGE;
            } else {
                spInstance->mRequests &= ~REQ_DAMAGE;
                CMenuBattleDamage* menu =
                    CMenuBattleDamage::create(spInstance->mUiParent, spInstance->mScene);
                if (menu != nullptr) {
                    spInstance->mChildList.push_back(menu);
                }
            }
        }
    }

    if ((mRequests & REQ_VISION) != 0 && CUICfManager::getBattleFont01() != nullptr) {
        mRequests &= ~REQ_VISION;
        if (spInstance != nullptr) {
            if (CUICfManager::getArcResourceAccessor() == nullptr) {
                spInstance->mRequests |= REQ_VISION;
            } else {
                spInstance->mRequests &= ~REQ_VISION;
                CMenuVision* menu =
                    CMenuVision::create(spInstance->mUiParent, spInstance->mScene);
                if (menu != nullptr) {
                    spInstance->mChildList.push_back(menu);
                }
            }
        }
    }

    if ((mRequests & REQ_PT_GAUGE) != 0 && CUICfManager::getBattleFont01() != nullptr) {
        mRequests &= ~REQ_PT_GAUGE;
        if (spInstance != nullptr) {
            bool locked = getGameFlag(FLAG_TUTORIAL_CHAIN) == 0;
            if (locked) {
                spInstance->mRequests |= REQ_PT_GAUGE;
            } else if (CUICfManager::getArcResourceAccessor() == nullptr) {
                spInstance->mRequests |= REQ_PT_GAUGE;
            } else {
                spInstance->mRequests &= ~REQ_PT_GAUGE;
                CMenuPTGauge* menu =
                    CMenuPTGauge::create(spInstance->mUiParent,
                                  spInstance->mScene);
                if (menu != nullptr) {
                    spInstance->mChildList.push_back(menu);
                }
            }
        }
    }

    if ((mRequests & REQ_COMMU) != 0 && CUICfManager::getBattleFont01() != nullptr) {
        mRequests &= ~REQ_COMMU;
        if (spInstance != nullptr) {
            if (CUICfManager::getArcResourceAccessor() == nullptr) {
                spInstance->mRequests |= REQ_COMMU;
            } else {
                spInstance->mRequests &= ~REQ_COMMU;
                CMenuBattleCommu* menu =
                    CMenuBattleCommu::create(spInstance->mUiParent, spInstance->mScene);
                if (menu != nullptr) {
                    spInstance->mChildList.push_back(menu);
                }
            }
        }
    }

    if (mRequested == 0 && !cf::CTaskREvent::isActiveSeq()) {
        if (cf::CfGameManager::getPlayer(0) != nullptr) {
            if (mArtsElemArcResAcc == nullptr) {
                mFileArtsElem = CDeviceFile::readFile(
                    mHeap, "menu/jp/tpl/arts_elem.arc", this, 0, 0);
            }
            if (mArtsSysArcResAcc == nullptr) {
                mFileArtsSys = CDeviceFile::readFile(
                    mHeap, "menu/jp/tpl/arts_sys.arc", this, 0, 0);
            }
            for (int i = 0; i < 3; i++) {
                int partyId = cf::CtrlObjectParamWork::getSlots()->ids.arr1[i];
                if (partyId > 0) {
                    if (mArtsPcArcResAcc[i] == nullptr) {
                        u8 faceId = partyId;
                        // Character 4 has the arts of 12 until late in the story.
                        if (faceId == 4 && getGameFlag(FLAG_SCENARIO) < 0x21 &&
                            getGameFlag(FLAG_GAME_CLEAR) == 0) {
                            faceId = 0xC;
                        }
                        char artsPath[0x80];
                        sprintf(artsPath, "menu/jp/tpl/arts_pc%02d.arc", faceId);
                        mFileArtsPc[i] = CDeviceFile::readFile(
                            mHeap, artsPath, this, 0, 0);
                    }
                    char facePath[0x80];
                    sprintf(facePath, "menu/jp/tpl/face_pc%02d.arc", partyId);
                    mFileFacePc[i] = CDeviceFile::readFile(
                        mHeap, facePath, this, 0, 0);
                }
            }
            mRequested = 1;
        }
    } else {
        if (!mReady) {
            mReady = true;
            if (mFileArtsElem != nullptr) {
                mReady = false;
            }
            if (mFileArtsSys != nullptr) {
                mReady = false;
            }
            for (int i = 0; i < 3; i++) {
                if (mFileArtsPc[i] != nullptr) {
                    mReady = false;
                    break;
                }
                if (mFileFacePc[i] != nullptr) {
                    mReady = false;
                    break;
                }
            }
        }
    }

    if (spInstance->mReady && !CMenuArtsSelect::isFinished()) {
        if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != nullptr) {
                cf::CfObjectActor* actor = getObjectActor(player);
                u32 state = *actor->mObjectState->getObjState();
                if (!testActorStatus(actor, &state, cf::ACTOR_STATE_IN_BATTLE)) {
                    cf::CActParamAnimGame* anim = actor->mTarget[0];
                    if (anim != nullptr && (anim->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) == 0) {
                        u32 handle = getCfObjectPc(player)->getTargetId();
                        if (handle != 0) {
                            cf::CfObject* obj = findObjectById(handle);
                            if (obj != nullptr && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
                                if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT) &&
                                    !CMainMenu::isOpen()) {
                                    if (UIBattleArtsSelectHandle != handle ||
                                        !CMenuArtsSelect::isCreated()) {
                                        UIBattleArtsSelectHandle = handle;
                                        if (spInstance != nullptr) {
                                            CMenuArtsSelect* menu = CMenuArtsSelect::create(
                                                spInstance->mUiParent,
                                                spInstance->mScene);
                                            if (menu != nullptr) {
                                                spInstance->mChildList.push_back(menu);
                                            }
                                        }
                                    }
                                }
                            }
                        } else {
                            UIBattleArtsSelectHandle = 0;
                        }
                    }
                } else {
                    if (!CMenuArtsSelect::isCreated()) {
                        UIBattleArtsSelectHandle = actor->getTargetId();
                        if (spInstance != nullptr) {
                            CMenuArtsSelect* menu = CMenuArtsSelect::create(spInstance->mUiParent,
                                                     spInstance->mScene);
                            if (menu != nullptr) {
                                spInstance->mChildList.push_back(menu);
                            }
                        }
                    }
                }
            }
        }
    }

    // One menu that wants to close closes them all.
    for (reslist<IUIBattle*>::iterator it = mChildList.begin(); it != mChildList.end(); ++it) {
        if ((*it)->mCloseRequest != 0 || mCloseAll != 0) {
            for (reslist<IUIBattle*>::iterator mark = mChildList.begin(); mark != mChildList.end(); ++mark) {
                (*mark)->mCloseRequest = 1;
            }
            break;
        }
    }

    // Unlink the children to be removed after the walk.
    reslist<IUIBattle*>::iterator pending[16];
    int count = 0;
    for (reslist<IUIBattle*>::iterator it = mChildList.begin(); it != mChildList.end(); ++it) {
        if ((*it)->mRemoveRequest != 0 || mRemoveAll != 0) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        mChildList.erase(pending[i]);
    }

    mRemoveAll = 0;
    mCloseAll = 0;
}

void CUIBattleManager::parkMoveHandler() {
    mMoveFunc = UIBattleParkMovePmf;
}

void CUIBattleManager::UIBattleMoveNoopMember() {}

bool CUIBattleManager::OnFileEvent(CEventFile* evt) {
    nw4r::lyt::ArcResourceAccessor* acc;

    if (mFileArtsElem == evt->mFileHandle) {
        u8* buf = mFileArtsElem->getData();
        acc = CLibLayout::createArcResourceAccessor();
        mArtsElemArcResAcc = acc;
        acc->Attach(buf, "arc");
        mFileArtsElem = nullptr;
        return true;
    }
    if (mFileArtsSys == evt->mFileHandle) {
        u8* buf = mFileArtsSys->getData();
        acc = CLibLayout::createArcResourceAccessor();
        mArtsSysArcResAcc = acc;
        acc->Attach(buf, "arc");
        mFileArtsSys = nullptr;
        return true;
    }
    for (int i = 0; i < 3; i++) {
        if (mFileArtsPc[i] == evt->mFileHandle) {
            if (evt->mResult == CBM_DONE) {
                u8* buf = mFileArtsPc[i]->getData();
                mArtsPcArcResAcc[i] = CLibLayout::createArcResourceAccessor();
                mArtsPcArcResAcc[i]->Attach(buf, "arc");
            }
            mFileArtsPc[i] = nullptr;
            return true;
        }
        if (mFileFacePc[i] == evt->mFileHandle) {
            u8* buf = mFileFacePc[i]->getData();
            mFileFacePc[i] = nullptr;
            mFaceArcResAcc[i] = CLibLayout::createArcResourceAccessor();
            mFaceArcResAcc[i]->Attach(buf, "arc");
            u8 partyId = cf::CtrlObjectParamWork::getSlots()->ids.arr1[i];
            if (partyId != 0) {
                const char* name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", partyId));
                TPLPalette* tex = static_cast<TPLPalette*>(mFaceArcResAcc[i]->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                if (tex != nullptr) {
                    mFaceTex[i][0] = tex;
                }
                name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type3", partyId));
                tex = static_cast<TPLPalette*>(mFaceArcResAcc[i]->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                if (tex != nullptr) {
                    mFaceTex[i][1] = tex;
                }
                name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type", partyId));
                tex = static_cast<TPLPalette*>(mFaceArcResAcc[i]->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                if (tex != nullptr) {
                    mFaceTex[i][2] = tex;
                }
                return true;
            }
        }
    }
    return false;
}

CUIBattleManager* CUIBattleManager::create(CProcess* pParent, CScnNw4r* pScene,
                                mtl::ALLOC_HANDLE handle) {
    if (CUIBattleManager::spInstance != nullptr) {
        return CUIBattleManager::spInstance;
    }
    if (handle == mtl::INVALID_HANDLE) {
        handle = mtl::MemManager::getHandleMEM2();
    }
    CUIBattleManager* mgr = new (CWorkThreadSystem::getWorkMem()) CUIBattleManager(pScene, handle);
    CUIBattleManager::spInstance = mgr;
    mgr->Regist(pParent, false);
    return spInstance;
}

// Asks again in the next frame when the menu cannot be created yet.
CUIBattleChild* CUIBattleManager::createPlayerState() {
    if (CUIBattleManager::spInstance == nullptr) {
        return nullptr;
    }
    if (CUICfManager::getArcResourceAccessor() == nullptr) {
        spInstance->mRequests |= REQ_PLAYER_STATE;
        return nullptr;
    }
    if (!spInstance->mReady) {
        spInstance->mRequests |= REQ_PLAYER_STATE;
        return nullptr;
    }
    if (cf::CTaskREvent::isActiveSeq()) {
        spInstance->mRequests |= REQ_PLAYER_STATE;
        return nullptr;
    }
    CUIBattleManager::spInstance->mRequests &= ~CUIBattleManager::REQ_PLAYER_STATE;
    CMenuBattlePlayerState* savedRet = CMenuBattlePlayerState::create(CUIBattleManager::spInstance->mUiParent,
                                       CUIBattleManager::spInstance->mScene);
    if (savedRet == nullptr) {
        return nullptr;
    }
    spInstance->mChildList.push_back(savedRet);
    return savedRet;
}

CUIBattleChild* CUIBattleManager::createVisionMenu() {
    if (CUIBattleManager::spInstance == nullptr) {
        return nullptr;
    }
    if (CUICfManager::getArcResourceAccessor() == nullptr) {
        spInstance->mRequests |= REQ_VISION;
        return nullptr;
    }
    CUIBattleManager::spInstance->mRequests &= ~CUIBattleManager::REQ_VISION;
    CMenuVision* savedRet = CMenuVision::create(CUIBattleManager::spInstance->mUiParent, CUIBattleManager::spInstance->mScene);
    if (savedRet == nullptr) {
        return nullptr;
    }
    spInstance->mChildList.push_back(savedRet);
    return savedRet;
}

void CUIBattleManager::requestAll() {
    if (spInstance != nullptr) {
        spInstance->mRequests |= REQ_ALL;
    }
}

// Every menu closes for 1 and goes at once for 0.
void CUIBattleManager::removeAll(u32 withAnim) {
    if (spInstance == nullptr) {
        return;
    }
    if (withAnim != 0) {
        spInstance->mCloseAll = 1;
    } else {
        reslist<IUIBattle*>::iterator removed[16];
        int count = 0;
        for (reslist<IUIBattle*>::iterator it = spInstance->mChildList.begin();
             it != spInstance->mChildList.end(); ++it) {
            (*it)->SetRemove();
            removed[count++] = it;
        }
        for (int i = 0; i < count; i++) {
            spInstance->mChildList.erase(removed[i]);
        }
    }
    spInstance->mRequests = 0;
}

bool CUIBattleManager::isReady() {
    return spInstance == nullptr ? false : spInstance->mReady;
}

TPLPalette* (*UIBattleGetFaceTextures())[3] {
    CUIBattleManager* p = CUIBattleManager::spInstance;
    if (p == nullptr) return nullptr;
    if (p->mReady) return p->mFaceTex;
    return nullptr;
}

// Drops the pictures of the party, which has changed, and asks for the menus again.
void CUIBattleManager::releaseAll() {
    CDeviceVI::waitForDrawDone();
    if (spInstance == nullptr) {
        return;
    }
    spInstance->cancelPendingLoads();
    {
        CMenuBattlePlayerState* matchItem = CMenuBattlePlayerState::getInstance();
        if (matchItem != nullptr) {
            matchItem->setSkipRender();
            {
                reslist<IUIBattle*>::iterator it =
                    spInstance->mChildList.begin();
                while (it != spInstance->mChildList.end()) {
                    if (*it == matchItem) {
                        (*it)->SetRemove();
                        reslist<IUIBattle*>::iterator next = it;
                        ++next;
                        spInstance->mChildList.erase(it);
                        it = next;
                    } else {
                        ++it;
                    }
                }
            }
        }
    }
    {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                CUIBattleManager::spInstance->mFaceTex[i][j] = nullptr;
            }
            if (spInstance->mFaceArcResAcc[i] != nullptr) {
                void* arcBuf = spInstance->mFaceArcResAcc[i]->Detach();
                if (spInstance->mFaceArcResAcc[i] != nullptr) {
                    delete spInstance->mFaceArcResAcc[i];
                    spInstance->mFaceArcResAcc[i] = nullptr;
                }
                if (arcBuf != nullptr) {
                    mtl::MemManager::deallocate(arcBuf);
                }
            }
            if (spInstance->mArtsPcArcResAcc[i] != nullptr) {
                void* arcBuf = spInstance->mArtsPcArcResAcc[i]->Detach();
                if (spInstance->mArtsPcArcResAcc[i] != nullptr) {
                    delete spInstance->mArtsPcArcResAcc[i];
                    spInstance->mArtsPcArcResAcc[i] = nullptr;
                }
                if (arcBuf != nullptr) {
                    mtl::MemManager::deallocate(arcBuf);
                }
            }
        }
    }
    spInstance->mRequested = 0;
    spInstance->mReady = false;
    createPlayerState();
}

TPLPalette* CUIBattleManager::findPartyTimg(const char* name) {
    for (u8 i = 0; i < 3; i++) {
        nw4r::lyt::ArcResourceAccessor* acc = CUIBattleManager::spInstance->mArtsPcArcResAcc[i];
        if (acc != nullptr) {
            TPLPalette* result = static_cast<TPLPalette*>(acc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
            if (result != nullptr) {
                return result;
            }
        }
    }
    return nullptr;
}

TPLPalette* CUIBattleManager::findSysTimg(const char* name) {
    nw4r::lyt::ArcResourceAccessor* acc = spInstance->mArtsSysArcResAcc;
    if (acc != nullptr) {
        TPLPalette* result = static_cast<TPLPalette*>(acc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
        if (result != nullptr) {
            return result;
        }
    }
    return nullptr;
}

TPLPalette* CUIBattleManager::findElemTimg(const char* name) {
    nw4r::lyt::ArcResourceAccessor* acc = spInstance->mArtsElemArcResAcc;
    if (acc != nullptr) {
        TPLPalette* result = static_cast<TPLPalette*>(acc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
        if (result != nullptr) {
            return result;
        }
    }
    return nullptr;
}

mtl::ALLOC_HANDLE CUIBattleManager::getHeap() {
    if (spInstance == nullptr) return mtl::INVALID_HANDLE;
    return spInstance->mHeap;
}

void CUIBattleManager::CTest::Draw() {}

void CUIBattleManager::CTest::Move() {}

void CUIBattleManager::CTest::Term() {}

void CUIBattleManager::CTest::Init() {}
