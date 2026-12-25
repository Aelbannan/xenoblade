#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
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
#include "kyoshin/cf/CTaskREvent.hpp"  // CTaskREvent::isActiveSeq

// CfGameManager.hpp and CAIAction.hpp (via CfObjectPc.hpp) declare clashing
// return types for this import; the single canonical copy now lives in
// kyoshin/cf/CBattleManager.hpp (pulled in by both headers).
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

// Initial Move-callback pmf pool (retail .data 0x8052E0A8, the first user
// object of this unit's slice): the {delta = 0, index = -1, fn} record MWCC
// emits for a constant pointer-to-member-function. CUIBattleManager's
// constructor copies it into CTTask<CUIBattleManager>::mMoveFunc.
CUIBattleManager::MoveFunc UIBattleInitialMovePmf = &CUIBattleManager::parkMoveHandler;
CUIBattleManager::MoveFunc UIBattleParkMovePmf = &CUIBattleManager::UIBattleMoveNoopMember;

CUIBattleManager* CUIBattleManager::spInstance;
u32 UIBattleArtsSelectHandle;

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CMainMenu.hpp"

CUIBattleManager::CUIBattleManager(CScnNw4r* pScene, mtl::ALLOC_HANDLE handle)
    : mScene(pScene), mUiParent(NULL), mRemoveAll(0), mCloseAll(0),
      mFileArtsElem(NULL), mArtsElemArcResAcc(NULL), mFileArtsSys(NULL),
      mArtsSysArcResAcc(NULL), mReady(0), mRequested(0),
      mHeap(static_cast<mtl::ALLOC_HANDLE>(-1)) {
    for (int i = 0; i < 3; i++) {
        mFileArtsPc[i] = NULL;
        mArtsPcArcResAcc[i] = NULL;
        mFileFacePc[i] = NULL;
        mFaceTex[i][0] = NULL;
        mFaceTex[i][1] = NULL;
        mFaceTex[i][2] = NULL;
        mFaceArcResAcc[i] = NULL;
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

// Retail __dt__16CUIBattleManagerFv. Empty user body; MWCC generates the
// implicit teardown: inlined ~reslist/~_reslist_base for mChildList followed by
// the inlined empty CTTask<CUIBattleManager> dtor's __dt__8CProcessFv call.
CUIBattleManager::~CUIBattleManager() {}

void CUIBattleManager::Init() {
    mUiParent = new (CWorkThreadSystem::getWorkMem()) CUIBattleManager::CTest();
    mUiParent->Regist(CUIBattleManager::spInstance, false);
}

void CUIBattleManager::Term() {
    int i;

    cancelPendingLoads();
    for (i = 0; i < 3; i++) {
        mFaceTex[i][0] = NULL;
        mFaceTex[i][1] = NULL;
        mFaceTex[i][2] = NULL;
        releaseArcResourceAccessor(mFaceArcResAcc[i]);
        releaseArcResourceAccessor(mArtsPcArcResAcc[i]);
    }
    releaseArcResourceAccessor(mArtsSysArcResAcc);
    releaseArcResourceAccessor(mArtsElemArcResAcc);
    mUiParent->SetRemove();
    mChildList.destroy();
    mtl::MemManager::erase(mHeap);
    mHeap = mtl::INVALID_HANDLE;
    CUIBattleManager::spInstance = NULL;
}

void CUIBattleManager::cancelPendingLoads() {
    int i;

    if (mFileArtsElem != NULL) {
        CDeviceFile::cancel(mFileArtsElem);
        mFileArtsElem = NULL;
    }
    if (mFileArtsSys != NULL) {
        CDeviceFile::cancel(mFileArtsSys);
        mFileArtsSys = NULL;
    }
    for (i = 0; i < 3; i++) {
        if (mFileArtsPc[i] != NULL) {
            CDeviceFile::cancel(mFileArtsPc[i]);
            mFileArtsPc[i] = NULL;
        }
        if (mFileFacePc[i] != NULL) {
            CDeviceFile::cancel(mFileFacePc[i]);
            mFileFacePc[i] = NULL;
        }
    }
}

int CUIBattleManager::hasPendingLoads() {
    CUIBattleManager* manager = CUIBattleManager::spInstance;
    int i;

    if (manager == NULL) return 0;
    if (manager->mFileArtsElem != NULL) return 1;
    if (manager->mFileArtsSys != NULL) return 1;
    // Retail unrolls this loop, folding the last iteration's i*4 into the base.
    for (i = 0; i < 3; i++) {
        if (manager->mFileArtsPc[i] != NULL) return 1;
        if (manager->mFileFacePc[i] != NULL) return 1;
    }
    return 0;
}

void CUIBattleManager::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }

    mtl::MemManager::getHandleMEM2();

    if ((mRequests & REQ_PLAYER_STATE) != 0 && CUICfManager::getBattleFont01() != 0) {
        mRequests &= ~REQ_PLAYER_STATE;
        createPlayerState();
    }

    if ((mRequests & REQ_DAMAGE) != 0 && CUICfManager::getBattleFont01() != 0) {
        mRequests &= ~REQ_DAMAGE;
        if (CUIBattleManager::spInstance != NULL) {
            if (CUICfManager::getArcResourceAccessor() == NULL) {
                CUIBattleManager::spInstance->mRequests |= REQ_DAMAGE;
            } else {
                CUIBattleManager::spInstance->mRequests &= ~REQ_DAMAGE;
                CMenuBattleDamage* menu =
                    CMenuBattleDamage::create(CUIBattleManager::spInstance->mUiParent, CUIBattleManager::spInstance->mScene);
                if (menu != NULL) {
                    CUIBattleManager::spInstance->mChildList.push_back(menu);
                }
            }
        }
    }

    if ((mRequests & REQ_VISION) != 0 && CUICfManager::getBattleFont01() != 0) {
        mRequests &= ~REQ_VISION;
        if (CUIBattleManager::spInstance != NULL) {
            if (CUICfManager::getArcResourceAccessor() == NULL) {
                CUIBattleManager::spInstance->mRequests |= REQ_VISION;
            } else {
                CUIBattleManager::spInstance->mRequests &= ~REQ_VISION;
                CMenuVision* menu =
                    CMenuVision::create(CUIBattleManager::spInstance->mUiParent, CUIBattleManager::spInstance->mScene);
                if (menu != NULL) {
                    CUIBattleManager::spInstance->mChildList.push_back(menu);
                }
            }
        }
    }

    if ((mRequests & REQ_PT_GAUGE) != 0 && CUICfManager::getBattleFont01() != 0) {
        mRequests &= ~REQ_PT_GAUGE;
        if (CUIBattleManager::spInstance != NULL) {
            bool locked = getGameFlag(FLAG_TUTORIAL_CHAIN) == 0;
            if (locked) {
                CUIBattleManager::spInstance->mRequests |= REQ_PT_GAUGE;
            } else if (CUICfManager::getArcResourceAccessor() == NULL) {
                CUIBattleManager::spInstance->mRequests |= REQ_PT_GAUGE;
            } else {
                CUIBattleManager::spInstance->mRequests &= ~REQ_PT_GAUGE;
                CMenuPTGauge* menu =
                    CMenuPTGauge::create(CUIBattleManager::spInstance->mUiParent,
                                  CUIBattleManager::spInstance->mScene);
                if (menu != NULL) {
                    CUIBattleManager::spInstance->mChildList.push_back(menu);
                }
            }
        }
    }

    if ((mRequests & REQ_COMMU) != 0 && CUICfManager::getBattleFont01() != 0) {
        mRequests &= ~REQ_COMMU;
        if (CUIBattleManager::spInstance != NULL) {
            if (CUICfManager::getArcResourceAccessor() == NULL) {
                CUIBattleManager::spInstance->mRequests |= REQ_COMMU;
            } else {
                CUIBattleManager::spInstance->mRequests &= ~REQ_COMMU;
                CMenuBattleCommu* menu =
                    CMenuBattleCommu::create(CUIBattleManager::spInstance->mUiParent, CUIBattleManager::spInstance->mScene);
                if (menu != NULL) {
                    CUIBattleManager::spInstance->mChildList.push_back(menu);
                }
            }
        }
    }

    if (mRequested == 0 && cf::CTaskREvent::isActiveSeq() == 0) {
        if (cf::CfGameManager::getPlayer(0) != NULL) {
            if (mArtsElemArcResAcc == NULL) {
                mFileArtsElem = CDeviceFile::readFile(
                    mHeap, "menu/jp/tpl/arts_elem.arc", this, 0, 0);
            }
            if (mArtsSysArcResAcc == NULL) {
                mFileArtsSys = CDeviceFile::readFile(
                    mHeap, "menu/jp/tpl/arts_sys.arc", this, 0, 0);
            }
            for (int i = 0; i < 3; i++) {
                int partyId = cf::CtrlObjectParamWork::getSlots()->ids.arr1[i];
                if (partyId > 0) {
                    if (mArtsPcArcResAcc[i] == NULL) {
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
        if (mReady == 0) {
            mReady = 1;
            if (mFileArtsElem != NULL) {
                mReady = 0;
            }
            if (mFileArtsSys != NULL) {
                mReady = 0;
            }
            for (int i = 0; i < 3; i++) {
                if (mFileArtsPc[i] != NULL) {
                    mReady = 0;
                    break;
                }
                if (mFileFacePc[i] != NULL) {
                    mReady = 0;
                    break;
                }
            }
        }
    }

    if (CUIBattleManager::spInstance->mReady != 0 && CMenuArtsSelect::isFinished() == 0) {
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000) == 0) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != NULL) {
                cf::CfObjectActor* actor = getObjectActor(player);
                u32 state = *actor->mObjectState->getStateData();
                if (!testActorStatus(actor, &state, 0x803)) {
                    cf::CActParamAnimGame* anim = actor->mTarget[0];
                    if (anim != NULL && (anim->mClimbFlags & 1) == 0) {
                        u32 handle = getCfObjectPc(player)->getTargetId();
                        if (handle != 0) {
                            cf::CfObject* obj = findObjectById(handle);
                            if (obj != NULL && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
                                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) == 0 &&
                                    CMainMenu::isOpen() == 0) {
                                    if (UIBattleArtsSelectHandle != handle ||
                                        CMenuArtsSelect::isCreated() == 0) {
                                        UIBattleArtsSelectHandle = handle;
                                        if (CUIBattleManager::spInstance != NULL) {
                                            CMenuArtsSelect* menu = CMenuArtsSelect::create(
                                                CUIBattleManager::spInstance->mUiParent,
                                                CUIBattleManager::spInstance->mScene);
                                            if (menu != NULL) {
                                                CUIBattleManager::spInstance->mChildList.push_back(menu);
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
                    if (CMenuArtsSelect::isCreated() == 0) {
                        UIBattleArtsSelectHandle = actor->getTargetId();
                        if (CUIBattleManager::spInstance != NULL) {
                            CMenuArtsSelect* menu = CMenuArtsSelect::create(CUIBattleManager::spInstance->mUiParent,
                                                     CUIBattleManager::spInstance->mScene);
                            if (menu != NULL) {
                                CUIBattleManager::spInstance->mChildList.push_back(menu);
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
    TPLPalette* tex;
    nw4r::lyt::ArcResourceAccessor* acc;

    if (mFileArtsElem == evt->mFileHandle) {
        void* buf = mFileArtsElem->getData();
        acc = CLibLayout::createArcResourceAccessor();
        mArtsElemArcResAcc = acc;
        acc->Attach(buf, "arc");
        mFileArtsElem = NULL;
        return true;
    }
    if (mFileArtsSys == evt->mFileHandle) {
        void* buf = mFileArtsSys->getData();
        acc = CLibLayout::createArcResourceAccessor();
        mArtsSysArcResAcc = acc;
        acc->Attach(buf, "arc");
        mFileArtsSys = NULL;
        return true;
    }
    for (int i = 0; i < 3; i++) {
        if (mFileArtsPc[i] == evt->mFileHandle) {
            if (evt->mResult == CBM_DONE) {
                void* buf = mFileArtsPc[i]->getData();
                mArtsPcArcResAcc[i] = CLibLayout::createArcResourceAccessor();
                mArtsPcArcResAcc[i]->Attach(buf, "arc");
            }
            mFileArtsPc[i] = NULL;
            return true;
        }
        if (mFileFacePc[i] == evt->mFileHandle) {
            void* buf = mFileFacePc[i]->getData();
            mFileFacePc[i] = NULL;
            mFaceArcResAcc[i] = CLibLayout::createArcResourceAccessor();
            mFaceArcResAcc[i]->Attach(buf, "arc");
            u8 partyId = cf::CtrlObjectParamWork::getSlots()->ids.arr1[i];
            if (partyId != 0) {
                const char* name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", partyId));
                tex = static_cast<TPLPalette*>(mFaceArcResAcc[i]->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
                if (tex != NULL) {
                    mFaceTex[i][0] = tex;
                }
                name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type3", partyId));
                tex = static_cast<TPLPalette*>(mFaceArcResAcc[i]->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
                if (tex != NULL) {
                    mFaceTex[i][1] = tex;
                }
                name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type", partyId));
                tex = static_cast<TPLPalette*>(mFaceArcResAcc[i]->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
                if (tex != NULL) {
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
    CUIBattleManager* mgr;

    if (CUIBattleManager::spInstance != NULL) {
        return CUIBattleManager::spInstance;
    }
    if (handle == mtl::INVALID_HANDLE) {
        handle = mtl::MemManager::getHandleMEM2();
    }
    mgr = new (CWorkThreadSystem::getWorkMem()) CUIBattleManager(pScene, handle);
    CUIBattleManager::spInstance = mgr;
    mgr->Regist(pParent, false);
    return CUIBattleManager::spInstance;
}

// Asks again in the next frame when the menu cannot be created yet.
CUIBattleChild* CUIBattleManager::createPlayerState() {
    CMenuBattlePlayerState* savedRet;

    if (CUIBattleManager::spInstance == NULL) {
        return NULL;
    }
    if (CUICfManager::getArcResourceAccessor() == NULL) {
        CUIBattleManager::spInstance->mRequests |= CUIBattleManager::REQ_PLAYER_STATE;
        return NULL;
    }
    if (CUIBattleManager::spInstance->mReady == 0) {
        CUIBattleManager::spInstance->mRequests |= CUIBattleManager::REQ_PLAYER_STATE;
        return NULL;
    }
    if (cf::CTaskREvent::isActiveSeq() != 0) {
        CUIBattleManager::spInstance->mRequests |= CUIBattleManager::REQ_PLAYER_STATE;
        return NULL;
    }
    CUIBattleManager::spInstance->mRequests &= ~CUIBattleManager::REQ_PLAYER_STATE;
    savedRet = CMenuBattlePlayerState::create(CUIBattleManager::spInstance->mUiParent,
                                       CUIBattleManager::spInstance->mScene);
    if (savedRet == NULL) {
        return NULL;
    }
    CUIBattleManager::spInstance->mChildList.push_back(savedRet);
    return savedRet;
}

CUIBattleChild* CUIBattleManager::createVisionMenu() {
    CMenuVision* savedRet;

    if (CUIBattleManager::spInstance == NULL) {
        return NULL;
    }
    if (CUICfManager::getArcResourceAccessor() == NULL) {
        CUIBattleManager::spInstance->mRequests |= CUIBattleManager::REQ_VISION;
        return NULL;
    }
    CUIBattleManager::spInstance->mRequests &= ~CUIBattleManager::REQ_VISION;
    savedRet = CMenuVision::create(CUIBattleManager::spInstance->mUiParent, CUIBattleManager::spInstance->mScene);
    if (savedRet == NULL) {
        return NULL;
    }
    CUIBattleManager::spInstance->mChildList.push_back(savedRet);
    return savedRet;
}

void CUIBattleManager::requestAll() {
    if (CUIBattleManager::spInstance != 0) {
        CUIBattleManager::spInstance->mRequests |= CUIBattleManager::REQ_ALL;
    }
}

// Every menu closes for 1 and goes at once for 0.
void CUIBattleManager::removeAll(u32 arg) {
    if (CUIBattleManager::spInstance == NULL) {
        return;
    }
    if (arg != 0) {
        CUIBattleManager::spInstance->mCloseAll = 1;
    } else {
        reslist<IUIBattle*>::iterator removed[16];
        int count = 0;
        for (reslist<IUIBattle*>::iterator it = CUIBattleManager::spInstance->mChildList.begin();
             it != CUIBattleManager::spInstance->mChildList.end(); ++it) {
            (*it)->SetRemove();
            removed[count++] = it;
        }
        for (int i = 0; i < count; i++) {
            CUIBattleManager::spInstance->mChildList.erase(removed[i]);
        }
    }
    CUIBattleManager::spInstance->mRequests = 0;
}

int CUIBattleManager::isReady() {
    return CUIBattleManager::spInstance == 0 ? 0 : CUIBattleManager::spInstance->mReady;
}

TPLPalette* (*UIBattleGetFaceTextures())[3] {
    CUIBattleManager* p = CUIBattleManager::spInstance;
    if (p == 0) return 0;
    if (p->mReady != 0) return p->mFaceTex;
    return 0;
}

// Drops the pictures of the party, which has changed, and asks for the menus again.
void CUIBattleManager::releaseAll() {
    CDeviceVI::waitForDrawDone();
    if (CUIBattleManager::spInstance == NULL) {
        return;
    }
    CUIBattleManager::spInstance->cancelPendingLoads();
    {
        CMenuBattlePlayerState* matchItem = CMenuBattlePlayerState::getInstance();
        if (matchItem != NULL) {
            matchItem->setSkipRender();
            {
                reslist<IUIBattle*>::iterator it =
                    CUIBattleManager::spInstance->mChildList.begin();
                while (it != CUIBattleManager::spInstance->mChildList.end()) {
                    if (*it == matchItem) {
                        (*it)->SetRemove();
                        reslist<IUIBattle*>::iterator next = it;
                        ++next;
                        CUIBattleManager::spInstance->mChildList.erase(it);
                        it = next;
                    } else {
                        ++it;
                    }
                }
            }
        }
    }
    {
        int i;
        for (i = 0; i < 3; i++) {
            int j;
            for (j = 0; j < 3; j++) {
                CUIBattleManager::spInstance->mFaceTex[i][j] = NULL;
            }
            if (CUIBattleManager::spInstance->mFaceArcResAcc[i] != NULL) {
                void* arcBuf = CUIBattleManager::spInstance->mFaceArcResAcc[i]->Detach();
                if (CUIBattleManager::spInstance->mFaceArcResAcc[i] != NULL) {
                    delete CUIBattleManager::spInstance->mFaceArcResAcc[i];
                    CUIBattleManager::spInstance->mFaceArcResAcc[i] = NULL;
                }
                if (arcBuf != NULL) {
                    mtl::MemManager::deallocate(arcBuf);
                }
            }
            if (CUIBattleManager::spInstance->mArtsPcArcResAcc[i] != NULL) {
                void* arcBuf = CUIBattleManager::spInstance->mArtsPcArcResAcc[i]->Detach();
                if (CUIBattleManager::spInstance->mArtsPcArcResAcc[i] != NULL) {
                    delete CUIBattleManager::spInstance->mArtsPcArcResAcc[i];
                    CUIBattleManager::spInstance->mArtsPcArcResAcc[i] = NULL;
                }
                if (arcBuf != NULL) {
                    mtl::MemManager::deallocate(arcBuf);
                }
            }
        }
    }
    CUIBattleManager::spInstance->mRequested = 0;
    CUIBattleManager::spInstance->mReady = 0;
    createPlayerState();
}

TPLPalette* CUIBattleManager::findPartyTimg(const char* name) {
    u8 i;
    for (i = 0; i < 3; i++) {
        nw4r::lyt::ArcResourceAccessor* acc = CUIBattleManager::spInstance->mArtsPcArcResAcc[i];
        if (acc != NULL) {
            TPLPalette* result = static_cast<TPLPalette*>(acc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
            if (result != NULL) {
                return result;
            }
        }
    }
    return NULL;
}

TPLPalette* CUIBattleManager::findSysTimg(const char* name) {
    nw4r::lyt::ArcResourceAccessor* acc = CUIBattleManager::spInstance->mArtsSysArcResAcc;
    if (acc != NULL) {
        TPLPalette* result = static_cast<TPLPalette*>(acc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
        if (result != NULL) {
            return result;
        }
    }
    return NULL;
}

TPLPalette* CUIBattleManager::findElemTimg(const char* name) {
    nw4r::lyt::ArcResourceAccessor* acc = CUIBattleManager::spInstance->mArtsElemArcResAcc;
    if (acc != NULL) {
        TPLPalette* result = static_cast<TPLPalette*>(acc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0));
        if (result != NULL) {
            return result;
        }
    }
    return NULL;
}

mtl::ALLOC_HANDLE CUIBattleManager::getHeap() {
    if (CUIBattleManager::spInstance == 0) return mtl::INVALID_HANDLE;
    return CUIBattleManager::spInstance->mHeap;
}

void CUIBattleManager::CTest::Draw() {}

void CUIBattleManager::CTest::Move() {}

void CUIBattleManager::CTest::Term() {}

void CUIBattleManager::CTest::Init() {}
