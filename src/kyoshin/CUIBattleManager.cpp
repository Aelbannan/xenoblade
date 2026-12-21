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
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/CEquipItemBox.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"  // evtIsActiveSeq
// --- CTTask<CUIBattleManager> out-of-line specializations ---
// The canonical declared-only template emits no bodies; these explicit
// specializations produce the retail standalone Move/Draw/dtor symbols.
template<>
void CTTask<CUIBattleManager>::Move() {
    if (mMoveFunc) {
        (static_cast<CUIBattleManager*>(this)->*mMoveFunc)();
    }
}

template<>
void CTTask<CUIBattleManager>::Draw() {
    if (mDrawFunc) {
        (static_cast<CUIBattleManager*>(this)->*mDrawFunc)();
    }
}

template<>
CTTask<CUIBattleManager>::~CTTask() {}

// Retail __dt__34CTTask<Q216CUIBattleManager5CTest>Fv: empty body; MWCC emits
// the CProcess dtor call + deleting-flag delete (0x58-byte shape).
template<>
CTTask<CUIBattleManager::CTest>::~CTTask() {}

// Retail __dt__Q216CUIBattleManager5CTestFv. Empty body; MWCC inlines the
// CTTask<CTest> dtor above (CProcess dtor + delete), reusing the outer null
// check's CR0 for the inlined guard -> the retail double-beq shape.
CUIBattleManager::CTest::~CTest() {}

template<>
void CTTask<CUIBattleManager::CTest>::Move() {
    if (mMoveFunc) {
        (static_cast<CUIBattleManager::CTest*>(this)->*mMoveFunc)();
    }
}

template<>
void CTTask<CUIBattleManager::CTest>::Draw() {
    if (mDrawFunc) {
        (static_cast<CUIBattleManager::CTest*>(this)->*mDrawFunc)();
    }
}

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

u32 UIBattleArtsSelectHandle;
u32 gmPauseFlags;

CUIBattleManager* CUIBattleManager::spInstance;

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// The CTTask / IWorkEvent / reslist base constructors run first; the body
// clears the per-party slots, allocates the 8-node child pool from the
// scene's heap, installs the initial move hook and creates the face heap.
CUIBattleManager::CUIBattleManager(CScnNw4r* pScene, mtl::ALLOC_HANDLE handle)
    : unk58(pScene), unk7C(NULL), unk80(0), unk81(0),
      mFileArtsElem(NULL), mFileArtsElemDone(NULL), mFileArtsSys(NULL),
      mFileArtsSysDone(NULL), unkE8(0), unkE9(0),
      mHeap(static_cast<mtl::ALLOC_HANDLE>(-1)) {
    for (int i = 0; i < 3; i++) {
        mFileArtsPc[i] = NULL;
        mFileArtsPcBusy[i] = NULL;
        mFileFacePc[i] = NULL;
        mFaceTex[i][0] = NULL;
        mFaceTex[i][1] = NULL;
        mFaceTex[i][2] = NULL;
        mFaceAccessor[i] = NULL;
    }
    unk82 = 0;
    unk82 |= 8;
    mChildList.allocate(pScene->getAllocHandle(), 8);
    mMoveFunc = UIBattleInitialMovePmf;
    mtl::MemManager::getHandleMEM2();
    mHeap = mtl::MemManager::create(mtl::MemManager::getHandleMEM1(), 0x44800, "ARTS_FACE");
    CMenuArtsSelect_clearArtsRef();
    UIBattleArtsSelectHandle = 0;
}

void CUIBattleManager::Init() {
    unk7C = new (CWorkThreadSystem::getWorkMem()) CUIBattleManager::CTest();
    unk7C->Regist(CUIBattleManager::spInstance, false);
}

// Insert helper shape used six times below (retail inlines it each site):
// find the first free child-pool slot, link the created child into the list.
void CUIBattleManager::Move() {
    char pathBuf178[0x8C];
    char pathBufF8[0x80];
    _reslist_node<IUIBattle*>* pending[16];
    CMenuBattleDamage* retCreate96B8;
    CMenuVision* retCreateACCE0;
    CMenuPTGauge* retCreate87694;
    CMenuBattleCommu* retCreateB0E0C;
    CMenuArtsSelect* retMarkA;
    CMenuArtsSelect* retMarkB;
    _reslist_node<IUIBattle*>* temp;
    _reslist_node<IUIBattle*>* node;
    _reslist_node<IUIBattle*>* prev;
    _reslist_node<IUIBattle*>* next;
    _reslist_node<IUIBattle*>* it;
    cf::CfObjectMove* player;
    cf::CfObjectActor* actor;
    cf::CActParamAnimGame* anim;
    cf::CfObject* obj;
    u32 handle;
    int partyId;
    u8 faceId;
    int i;
    int count;

    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }

    mtl::MemManager::getHandleMEM2();

    if ((unk82 & 1) != 0 && getPackedFont() != 0) {
        unk82 &= ~1;
        UIBattleCreatePlayerState();
    }

    if ((unk82 & 2) != 0 && getPackedFont() != 0) {
        unk82 &= 0xfd;
        if (CUIBattleManager::spInstance != NULL) {
            if (CUICfManager_getArcResourceAccessor() == NULL) {
                CUIBattleManager::spInstance->unk82 |= 2;
            } else {
                CUIBattleManager::spInstance->unk82 &= 0xfd;
                retCreate96B8 =
                    BtlDmg_Create(CUIBattleManager::spInstance->unk7C, CUIBattleManager::spInstance->unk58);
                if (retCreate96B8 != NULL) {
                    CUIBattleManager::spInstance->mChildList.push_back(retCreate96B8);
                }
            }
        }
    }

    if ((unk82 & 8) != 0 && getPackedFont() != 0) {
        unk82 &= 0xf7;
        if (CUIBattleManager::spInstance != NULL) {
            if (CUICfManager_getArcResourceAccessor() == NULL) {
                CUIBattleManager::spInstance->unk82 |= 8;
            } else {
                CUIBattleManager::spInstance->unk82 &= 0xf7;
                retCreateACCE0 =
                    createVisionMenu(CUIBattleManager::spInstance->unk7C, CUIBattleManager::spInstance->unk58);
                if (retCreateACCE0 != NULL) {
                    CUIBattleManager::spInstance->mChildList.push_back(retCreateACCE0);
                }
            }
        }
    }

    if ((unk82 & 0x10) != 0 && getPackedFont() != 0) {
        unk82 &= 0xef;
        if (CUIBattleManager::spInstance != NULL) {
            bool locked = CtrlRemote_TouchBitByArg(0x3357) == 0;
            if (locked) {
                CUIBattleManager::spInstance->unk82 |= 0x10;
            } else if (CUICfManager_getArcResourceAccessor() == NULL) {
                CUIBattleManager::spInstance->unk82 |= 0x10;
            } else {
                CUIBattleManager::spInstance->unk82 &= 0xef;
                retCreate87694 =
                    PTGaugeCreate(CUIBattleManager::spInstance->unk7C,
                                  CUIBattleManager::spInstance->unk58);
                if (retCreate87694 != NULL) {
                    CUIBattleManager::spInstance->mChildList.push_back(retCreate87694);
                }
            }
        }
    }

    if ((unk82 & 0x20) != 0 && getPackedFont() != 0) {
        unk82 &= 0xdf;
        if (CUIBattleManager::spInstance != NULL) {
            if (CUICfManager_getArcResourceAccessor() == NULL) {
                CUIBattleManager::spInstance->unk82 |= 0x20;
            } else {
                CUIBattleManager::spInstance->unk82 &= 0xdf;
                retCreateB0E0C =
                    battleCommuCreateRegister(CUIBattleManager::spInstance->unk7C, CUIBattleManager::spInstance->unk58);
                if (retCreateB0E0C != NULL) {
                    CUIBattleManager::spInstance->mChildList.push_back(retCreateB0E0C);
                }
            }
        }
    }

    if (unkE9 == 0 && evtIsActiveSeq() == 0) {
        if (cf::CfGameManager::getPlayer(0) != NULL) {
            if (mFileArtsElemDone == NULL) {
                mFileArtsElem = CDeviceFile::readFile(
                    mHeap, "menu/jp/tpl/arts_elem.arc", this, 0, 0);
            }
            if (mFileArtsSysDone == NULL) {
                mFileArtsSys = CDeviceFile::readFile(
                    mHeap, "menu/jp/tpl/arts_sys.arc", this, 0, 0);
            }
            for (i = 0; i < 3; i++) {
                partyId = CtrlObjectParam_GetSlotTableBase()->ids.arr1[i];
                if (partyId > 0) {
                    if (mFileArtsPcBusy[i] == NULL) {
                        faceId = (u8)partyId;
                        // Party slot 4 remaps to slot 12 while the 0x20
                        // system flag is under 0x21 and 0x3508 is unset.
                        if (faceId == 4 && CtrlRemote_TouchBitByArg(0x20) < 0x21 &&
                            CtrlRemote_TouchBitByArg(0x3508) == 0) {
                            faceId = 0xC;
                        }
                        sprintf(pathBuf178, "menu/jp/tpl/arts_pc%02d.arc", faceId);
                        mFileArtsPc[i] = CDeviceFile::readFile(
                            mHeap, pathBuf178, this, 0, 0);
                    }
                    sprintf(pathBufF8, "menu/jp/tpl/face_pc%02d.arc", partyId);
                    mFileFacePc[i] = CDeviceFile::readFile(
                        mHeap, pathBufF8, this, 0, 0);
                }
            }
            unkE9 = 1;
        }
    } else {
        // A request pass ran on an earlier frame: fold load completion into
        // unkE8 (all handles cleared -> assets ready).
        if (unkE8 == 0) {
            unkE8 = 1;
            if (mFileArtsElem != NULL) {
                unkE8 = 0;
            }
            if (mFileArtsSys != NULL) {
                unkE8 = 0;
            }
            for (i = 0; i < 3; i++) {
                if (mFileArtsPc[i] != NULL) {
                    unkE8 = 0;
                    break;
                }
                if (mFileFacePc[i] != NULL) {
                    unkE8 = 0;
                    break;
                }
            }
        }
    }

    if (CUIBattleManager::spInstance->unkE8 != 0 && CMenuArtsSelect_isFinished() == 0) {
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000) == 0) {
            player = cf::CfGameManager::getPlayer(0);
            if (player != NULL) {
                actor = MapFx_ResolveOwner(player);
                if (!actor->hasActorStatus(0x803)) {
                    anim = actor->mTarget[0];
                    if (anim != NULL && (anim->field530 & 1) == 0) {
                        handle = getCfObjectPc(player)->CObjectParam_getSelfObjectId();
                        if (handle != 0) {
                            obj = findObjectById(handle);
                            if (obj != NULL && (obj->unk64 & 4) != 0) {
                                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) == 0 &&
                                    CMainMenu_IsOpen() == 0) {
                                    if (UIBattleArtsSelectHandle != handle ||
                                        CMenuArtsSelect_isCreated() == 0) {
                                        UIBattleArtsSelectHandle = handle;
                                        if (CUIBattleManager::spInstance != NULL) {
                                            retMarkA = CMenuArtsSelect_CreateMenu(
                                                CUIBattleManager::spInstance->unk7C,
                                                CUIBattleManager::spInstance->unk58);
                                            if (retMarkA != NULL) {
                                                CUIBattleManager::spInstance->mChildList.push_back(retMarkA);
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
                    if (CMenuArtsSelect_isCreated() == 0) {
                        UIBattleArtsSelectHandle = actor->CObjectParam_getSelfObjectId();
                        if (CUIBattleManager::spInstance != NULL) {
                            retMarkB = CMenuArtsSelect_CreateMenu(CUIBattleManager::spInstance->unk7C,
                                                     CUIBattleManager::spInstance->unk58);
                            if (retMarkB != NULL) {
                                CUIBattleManager::spInstance->mChildList.push_back(retMarkB);
                            }
                        }
                    }
                }
            }
        }
    }

    // Propagate update marks: once any child requests an update (or a global
    // mark-all is armed), stamp every remaining child from the front.
    node = mChildList.mStartNodePtr->mNext;
    for (it = node; it != mChildList.mStartNodePtr; it = it->mNext) {
        if (it->mItem->unk55 != 0 || unk81 != 0) {
            for (; node != mChildList.mStartNodePtr; node = node->mNext) {
                node->mItem->unk55 = 1;
            }
            break;
        }
    }

    // Collect pending removals, then unlink them (MWCC unrolls x8).
    count = 0;
    for (node = mChildList.mStartNodePtr->mNext;
         node != mChildList.mStartNodePtr; node = node->mNext) {
        if (node->mItem->unk54 != 0 || unk80 != 0) {
            node->mItem->SetRemove();
            pending[count++] = node;
        }
    }
    for (i = 0; i < count; i++) {
        temp = pending[i];
        prev = temp->mPrev;
        next = temp->mNext;
        prev->mNext = next;
        next->mPrev = prev;
        temp->mNext = NULL;
    }

    unk80 = 0;
    unk81 = 0;
}

int UIBattleHasPendingLoads() {
    CUIBattleManager* self = CUIBattleManager::spInstance;
    int i;

    if (self == NULL) return 0;
    if (self->mFileArtsElem != NULL) return 1;
    if (self->mFileArtsSys != NULL) return 1;
    // Retail unrolls this loop, folding the last iteration's i*4 into the base.
    for (i = 0; i < 3; i++) {
        if (self->mFileArtsPc[i] != NULL) return 1;
        if (self->mFileFacePc[i] != NULL) return 1;
    }
    return 0;
}
void CUIBattleManager::parkMoveHandler() {
    // Swap the Move callback to the retail no-op pmf {0, -1, fn}.
    // (Reached via the pmf installed by __ct__CUIBattleManager.)
    mMoveFunc = UIBattleParkMovePmf;
}
void CUIBattleManager::UIBattleMoveNoopMember() {}
void UIBattleMarkFlags82() {
    if (CUIBattleManager::spInstance != 0) {
        CUIBattleManager::spInstance->unk82 |= 0x3b;
    }
}
// Retail UIBattleRemoveAll: remove-request processor. arg != 0 defers removal to
// a mark-all (unk81); arg == 0 unlinks every child from the list immediately.
// Do NOT cache the singleton in a local: retail re-spells CUIBattleManager::spInstance for
// the null check, every walk-condition test, and the final clear, and a cached
// local collapses those into one SDA21 load (reloc drift).
void UIBattleRemoveAll(u32 arg) {
    _reslist_node<IUIBattle*>* removed[16];
    int count;
    _reslist_node<IUIBattle*>* node;

    if (CUIBattleManager::spInstance == NULL) {
        return;
    }
    if (arg != 0) {
        CUIBattleManager::spInstance->unk81 = 1;
        return;
    }
    count = 0;
    node = CUIBattleManager::spInstance->mChildList.mStartNodePtr->mNext;
    while (node != CUIBattleManager::spInstance->mChildList.mStartNodePtr) {
        node->mItem->SetRemove();
        removed[count++] = node;
        node = node->mNext;
    }
    for (int i = 0; i < count; i++) {
        _reslist_node<IUIBattle*>* cur = removed[i];
        _reslist_node<IUIBattle*>* prev = cur->mPrev;
        _reslist_node<IUIBattle*>* next = cur->mNext;
        prev->mNext = next;
        next->mPrev = prev;
        cur->mNext = NULL;
    }
    // Final request-bit clear re-reads the singleton in retail.
    CUIBattleManager::spInstance->unk82 = 0;
}
int UIBattleGetFlagE8() {
    return CUIBattleManager::spInstance == 0 ? 0 : CUIBattleManager::spInstance->unkE8;
}
TPLPalette* (*UIBattleGetTableB8())[3] {
    CUIBattleManager* p = CUIBattleManager::spInstance;
    if (p == 0) return 0;
    if (p->unkE8 != 0) return p->mFaceTex;
    return 0;
}
mtl::ALLOC_HANDLE UIBattleGetWordEC() {
    if (CUIBattleManager::spInstance == 0) return mtl::INVALID_HANDLE;
    return CUIBattleManager::spInstance->mHeap;
}
void CUIBattleManager::CTest::Draw() {}
void CUIBattleManager::CTest::Move() {}
void CUIBattleManager::CTest::Term() {}
void CUIBattleManager::CTest::Init() {}

// Retail __dt__8012E534: battle-UI teardown helper (the Term virtual).
// Cancels pending file loads, destroys every arc accessor, marks the init
// child for removal, clears the child list, and releases the manager heap.
void CUIBattleManager::Term() {
    int i;

    cancelPendingLoads();
    for (i = 0; i < 3; i++) {
        mFaceTex[i][0] = NULL;
        mFaceTex[i][1] = NULL;
        mFaceTex[i][2] = NULL;
        releaseArcResourceAccessor(mFaceAccessor[i]);
        releaseArcResourceAccessor(mFileArtsPcBusy[i]);
    }
    releaseArcResourceAccessor(mFileArtsSysDone);
    releaseArcResourceAccessor(mFileArtsElemDone);
    unk7C->SetRemove();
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

// CUIBattleManager::OnFileEvent: dispatches a completed file load. Elem/sys arcs get an
// ArcResourceAccessor attached immediately; per-party arts arcs (kind 1) also
// pull the three face 'timg' textures out of the face accessor. getData()
// detaches the arc buffer (reads +4, stores NULL back).
bool CUIBattleManager::OnFileEvent(CEventFile* evt) {
    int i;
    u32 partyId;
    TPLPalette* tex;
    nw4r::lyt::ArcResourceAccessor* acc;
    CFileHandle* fh;

    if (mFileArtsElem == evt->mFileHandle) {
        void* buf = mFileArtsElem->getData();
        acc = CLibLayout::createArcResourceAccessor();
        mFileArtsElemDone = acc;
        acc->Attach(buf, "arc");
        mFileArtsElem = NULL;
        return true;
    }
    if (mFileArtsSys == evt->mFileHandle) {
        void* buf = mFileArtsSys->getData();
        acc = CLibLayout::createArcResourceAccessor();
        mFileArtsSysDone = acc;
        acc->Attach(buf, "arc");
        mFileArtsSys = NULL;
        return true;
    }
    for (i = 0; i < 3; i++) {
        if (mFileArtsPc[i] == evt->mFileHandle) {
            if (evt->unk0 == 1) {
                void* buf = mFileArtsPc[i]->getData();
                acc = CLibLayout::createArcResourceAccessor();
                mFileArtsPcBusy[i] = acc;
                acc->Attach(buf, "arc");
            }
            mFileArtsPc[i] = NULL;
            return true;
        }
        if (mFileFacePc[i] != evt->mFileHandle) {
            continue;
        }
        void* buf = mFileFacePc[i]->getData();
        mFileFacePc[i] = NULL;
        acc = CLibLayout::createArcResourceAccessor();
        mFaceAccessor[i] = acc;
        acc->Attach(buf, "arc");
        partyId = CtrlObjectParam_GetSlotTableBase()->ids.arr1[i];
        partyId &= 0xFF;
        if (partyId == 0) {
            continue;
        }
        tex = static_cast<TPLPalette*>(acc->GetResource(
            0x74696D67,
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2",
                                        (int)(u8)partyId)),
            0));
        if (tex != NULL) {
            mFaceTex[i][0] = tex;
        }
        tex = static_cast<TPLPalette*>(acc->GetResource(
            0x74696D67,
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type3",
                                        (int)(u8)partyId)),
            0));
        if (tex != NULL) {
            mFaceTex[i][1] = tex;
        }
        tex = static_cast<TPLPalette*>(acc->GetResource(
            0x74696D67,
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type",
                                        (int)(u8)partyId)),
            0));
        if (tex != NULL) {
            mFaceTex[i][2] = tex;
        }
        return true;
    }
    return false;
}
CUIBattleManager* UIBattleGetOrCreate(CProcess* pParent, CScnNw4r* pScene,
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
// Retail UIBattleCreatePlayerState: create/bind request for the main battle window.
// Returns the created child, or NULL (re-arming the unk82 bit 1 request on
// any failure path). push_back takes the child as IUIBattle*: the converted
// pointer is a temporary bound to push_back's const reference, which is the
// stack-homed value retail reloads across the setItem try region.
CUIBattleChild* UIBattleCreatePlayerState() {
    CMenuBattlePlayerState* savedRet;

    if (CUIBattleManager::spInstance == NULL) {
        return NULL;
    }
    if (CUICfManager_getArcResourceAccessor() == NULL) {
        CUIBattleManager::spInstance->unk82 |= 1;
        return NULL;
    }
    if (CUIBattleManager::spInstance->unkE8 == 0) {
        CUIBattleManager::spInstance->unk82 |= 1;
        return NULL;
    }
    if (evtIsActiveSeq() != 0) {
        CUIBattleManager::spInstance->unk82 |= 1;
        return NULL;
    }
    CUIBattleManager::spInstance->unk82 &= ~1u;
    savedRet = BpsStateCreateSingleton(CUIBattleManager::spInstance->unk7C,
                                       CUIBattleManager::spInstance->unk58);
    if (savedRet == NULL) {
        return NULL;
    }
    CUIBattleManager::spInstance->mChildList.push_back(savedRet);
    return savedRet;
}

// Retail UIBattleCreateVisionMenu: create/bind request variant using bit 3 of unk82 and
// the createVisionMenu factory (no assets-ready gating, unlike UIBattleCreatePlayerState).
// Same push_back of the derived pointer as UIBattleCreatePlayerState.
CUIBattleChild* UIBattleCreateVisionMenu(u32 arg) {
    CMenuVision* savedRet;

    if (CUIBattleManager::spInstance == NULL) {
        return NULL;
    }
    if (CUICfManager_getArcResourceAccessor() == NULL) {
        CUIBattleManager::spInstance->unk82 |= 8;
        return NULL;
    }
    CUIBattleManager::spInstance->unk82 &= ~8u;
    savedRet = createVisionMenu(CUIBattleManager::spInstance->unk7C, CUIBattleManager::spInstance->unk58);
    if (savedRet == NULL) {
        return NULL;
    }
    CUIBattleManager::spInstance->mChildList.push_back(savedRet);
    return savedRet;
}

// Retail UIBattleReleaseAll: full battle-UI release. Waits for draw done, cancels
// pending reads, removes the active move's mark window, then destroys the
// face/party accessors and re-arms the create request.
void UIBattleReleaseAll() {
    CDeviceVI::waitForDrawDone();
    if (CUIBattleManager::spInstance == NULL) {
        return;
    }
    CUIBattleManager::spInstance->cancelPendingLoads();
    {
        CMenuBattlePlayerState* matchItem = BpsStateSingletonToInt();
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
            // Detach returns the arc buffer; deleting dtor frees the object,
            // then the detached buffer is released back to the heap. Retail
            // re-spells the singleton for every access so MWCC reloads the
            // SDA21 base each time.
            if (CUIBattleManager::spInstance->mFaceAccessor[i] != NULL) {
                void* arcBuf = CUIBattleManager::spInstance->mFaceAccessor[i]->Detach();
                if (CUIBattleManager::spInstance->mFaceAccessor[i] != NULL) {
                    delete CUIBattleManager::spInstance->mFaceAccessor[i];
                    CUIBattleManager::spInstance->mFaceAccessor[i] = NULL;
                }
                if (arcBuf != NULL) {
                    mtl::MemManager::deallocate(arcBuf);
                }
            }
            if (CUIBattleManager::spInstance->mFileArtsPcBusy[i] != NULL) {
                void* arcBuf = CUIBattleManager::spInstance->mFileArtsPcBusy[i]->Detach();
                if (CUIBattleManager::spInstance->mFileArtsPcBusy[i] != NULL) {
                    delete CUIBattleManager::spInstance->mFileArtsPcBusy[i];
                    CUIBattleManager::spInstance->mFileArtsPcBusy[i] = NULL;
                }
                if (arcBuf != NULL) {
                    mtl::MemManager::deallocate(arcBuf);
                }
            }
        }
    }
    CUIBattleManager::spInstance->unkE9 = 0;
    CUIBattleManager::spInstance->unkE8 = 0;
    UIBattleCreatePlayerState();
}
// Check the arts-sys arc accessor (0x90) for a named 'timg' texture resource.
// Returns the resource pointer, or NULL if the accessor is not ready / missing.
void* UIBattleFindSysTimg(const char* name) {
    nw4r::lyt::ArcResourceAccessor* acc = CUIBattleManager::spInstance->mFileArtsSysDone;
    if (acc != NULL) {
        void* result = acc->GetResource(0x74696D67 /* 'timg' */, name, 0);
        if (result != NULL) {
            return result;
        }
    }
    return NULL;
}

// Same as UIBattleFindSysTimg but for the arts-elem arc accessor (0x88).
void* UIBattleFindElemTimg(const char* name) {
    nw4r::lyt::ArcResourceAccessor* acc = CUIBattleManager::spInstance->mFileArtsElemDone;
    if (acc != NULL) {
        void* result = acc->GetResource(0x74696D67 /* 'timg' */, name, 0);
        if (result != NULL) {
            return result;
        }
    }
    return NULL;
}

// Search the three per-party arts accessors (0xA0 + i*4) for a named 'timg'
// texture resource. Returns the first hit, or NULL.
void* UIBattleFindPartyTimg(const char* name) {
    u8 i;
    for (i = 0; i < 3; i++) {
        nw4r::lyt::ArcResourceAccessor* acc = CUIBattleManager::spInstance->mFileArtsPcBusy[i];
        if (acc != NULL) {
            void* result = acc->GetResource(0x74696D67 /* 'timg' */, name, 0);
            if (result != NULL) {
                return result;
            }
        }
    }
    return NULL;
}

// Retail __dt__16CUIBattleManagerFv. Empty user body; MWCC generates the
// implicit teardown: inlined ~reslist/~_reslist_base for mChildList followed by
// the inlined empty CTTask<CUIBattleManager> dtor's __dt__8CProcessFv call.
CUIBattleManager::~CUIBattleManager() {}

