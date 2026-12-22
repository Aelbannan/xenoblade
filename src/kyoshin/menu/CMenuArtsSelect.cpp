#define CTTASK_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR

// The base classes are declared in this order (IScnRender last): MWCC emits their RTTI
// names in reverse order of declaration.
#include "monolib/work/CProcess.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/menu/CMenuBattleDamageSymbols.hpp"
#include "kyoshin/menu/CMenuBattlePlayerState.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/CQuestWindowApi.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/menu/CMenuEnemyState.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "kyoshin/CUIBattleManager.hpp"
#include <nw4r/math.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

// CVision.hpp's gmGameFlags copy is volatile, which clashes with
// CfObjectMove.hpp's non-volatile extern (recently aligned with
// CSystemWindow.hpp); this TU reads E24 via the CfObjectMove copy, so rename
// CVision's copy out of the way. (CVision.hpp's CScn::getFrameDelta copy is gone;
// the symbol now has a single unified decl.)
#include "kyoshin/cf/CVision.hpp"
// CSuddenCommu.hpp's import signatures now match the chain / CfObjectActor
// headers (see CSuddenCommu.hpp); its battle-manager singleton copy is now
// unified in kyoshin/cf/CBattleManager.hpp.
// CSuddenCommu.hpp declares GetZealObjPtr with the unified no-arg form
// (retail callers never materialize r3 before this call).
#include "kyoshin/cf/CSuddenCommu.hpp"
// CChain.hpp's gmGameFlags copy is volatile and clashes with
// CfObjectMove.hpp's non-volatile extern (excluded symbol, other agent).
// (checkSlotUsable: the TU-local decl now matches CChain.hpp's (void*, s32)
// form - no guard needed.)
// CChainActorList.hpp (via CChain.hpp) declares GetZealObjPtr with the
// unified no-arg form - no guard needed.
#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include "decomp.h"
#include <revolution/GX.h>
#include <stdio.h>
#include "kyoshin/cf/chain/CChainImports.hpp"  // TU imports formerly reached via the fat CBattleManager/chain headers
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"

#include "kyoshin/cf/CfObjectEnumList.hpp"

// Fake vtables folded onto real owners (Wave 31):
// +0x30 -> cf::CObjectState::getStateData (party status)
// +0x4C -> cf::CObjectParam::CObjectParam_getSelfObjectId (move id)
// +0xAC -> cf::CfObject::CfObject_getPosVector (position)
// +0x54 -> cf::CBattleState::CBattleState_getEntryByIndex (arts slot)
// +0x128/+0x160/+0x278/+0x27C/+0x158 -> cf::CActorParam getHp/getArtsGaugeRatio/getArtsSetBlock/getArtsSet/getArtsGauge
// +0x14 -> cf::CAttackParam::getArtsGaugeMax (vptr at +0x84)

CMenuArtsSelect* CMenuArtsSelect::spInstance;
cf::CfObjectEff* CMenuArtsSelect::spGaugeEffect;

// Cursor position and scale for each slot; slot 4 is the talent art.
static const s16 sCursorPosX[9] = {-214, -164, -114, -64, 0, 64, 114, 164, 214};
static const s16 sCursorPosY[9] = {-154, -154, -154, -154, -146, -154, -154, -154, -154};
static const f32 sCursorScale[9] = {0.8f, 0.8f, 0.8f, 0.8f, 0.9f, 0.8f, 0.8f, 0.8f, 0.8f};
// MNU_battle row with the name and help text of each talent slot mode.
static const s16 sModeTextIds[5] = {1, 2, 3, 4, 1};

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CTagProcessorBase.hpp"

#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/menu/CMenuPTGauge.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/menu/CMenuSelectShop.hpp"

// Plain member-init ctor: IUIBattle/CTTask base init, interface vptrs, then
// the per-slot pointer clears.
CMenuArtsSelect::CMenuArtsSelect(CScn* scn)
    : mScn(scn), mAccessor(NULL), mSelState(), unk80(NULL),
      unk84(NULL), unk88(NULL), unk8C(NULL), unk90(NULL), unk94(NULL),
      unk98(NULL), unk9C(NULL), unkA0(NULL), unk288(0), unk291(0),
      unk294(NULL), unk298(0), unk29C(9), unk324(4), unk328(0), unk32C(0),
      unk330(0), unk334(0), unk335(0), unk336(0), unk340(0), unk344(0.0f),
      unk348(0) {
    for (u8 i = 0; i < 9; i++) {
        if (i < 8) {
            unkA4[i] = NULL;
        }
        if (i < 8) {
            unkC4[i] = NULL;
        }
        if (i < 8) {
            unkE4[i] = NULL;
        }
        if (i < 8) {
            unk2A0[i] = 0xB;
        }
        if (i < 8) {
            unk289[i] = 0;
        }
        unk104[i] = NULL;
        unk128[i] = NULL;
        unk14C[i] = NULL;
        unk2C0[i] = 0xC;
        unk170[i] = NULL;
        unk194[i] = NULL;
        unk2E4[i] = 0x10;
        unk1B8[i] = NULL;
        unk1DC[i] = NULL;
    }
    for (int i = 0; i < 9; i++) {
        unk200[i] = NULL;
        unk224[i] = NULL;
        unk248[i] = NULL;
    }
    mSelState.mKind = -1;
    mSelState.mIndex = -1;
    mSelState.mTarget = -1;
    CMenuArtsSelect::spGaugeEffect = NULL;
    unk31C = 0;
    unk320 = 0;
}

CMenuArtsSelect::~CMenuArtsSelect() {}

// ---------------------------------------------------------------------------
// CTTask<IUIBattle> out-of-line specializations (retail standalone symbols).
// Move/Draw test the ptmf hook at +0x3C / +0x48 through __ptmf_test and
// dispatch via __ptmf_scall.
// ---------------------------------------------------------------------------
template<>
void CTTask<IUIBattle>::Move() {
    if (mMoveFunc) {
        (static_cast<IUIBattle*>(this)->*mMoveFunc)();
    }
}

template<>
void CTTask<IUIBattle>::Draw() {
    if (mDrawFunc) {
        (static_cast<IUIBattle*>(this)->*mDrawFunc)();
    }
}

// Puts the cursor pane onto the selected slot.
inline void CMenuArtsSelect::placeCursor(nw4r::lyt::Pane* pane) {
    nw4r::math::VEC3 trans = pane->GetTranslate();
    trans.x = sCursorPosX[unk324];
    trans.y = sCursorPosY[unk324];
    pane->SetTranslate(trans);
    f32 scale = sCursorScale[unk324];
    pane->SetScale(nw4r::math::VEC2(scale, scale));
}

void CMenuArtsSelect::Init() {
    unk6C.createRegion(mtl::MemManager::getHandleMEM2(), 0x17a00, "CMenuArtsSelect", 0);
    Class_8045F858 regionGuard(&unk6C);

    mtl::MemManager::setMemInitFlag(0);
    unk294 = new (CLibLayout::getAllocHandle()) CTagProcessor();

    mAccessor = CUICfManager_getArcResourceAccessor();

    buildLayout(&unk80, mAccessor, "mf15_arts20_base.brlyt");
    bindLayoutAnimTransform(unk80, &unk84, mAccessor, "mf15_arts20_base_in.brlan");
    bindLayoutAnimTransform(unk80, &unk88, mAccessor, "mf15_arts20_base_out.brlan");

    {
        nw4r::lyt::Pane* rootPane = unk80->GetRootPane();
        IDeviceFontInfo* fontObj = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1));
        ApplyFontToTxtPanes(rootPane, fontObj->getFont());
    }

    {
        nw4r::lyt::Pane* pane = unk80->GetRootPane()->FindPaneByName("txt_helpmess", true);
        if (pane != NULL) {
            static_cast<nw4r::lyt::TextBox*>(pane)->SetTagProcessor(unk294);
        }
    }

    LayoutSetTextBoxFmtValue(unk80, "txt_suject", NULL, 0);
    LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", NULL, unk294);

    unk80->SetAnimationEnable(unk88, false);
    unk80->SetAnimationEnable(unk84, true);
    unk80->Animate(0);

    buildLayout(&unk8C, mAccessor, "mf15_arts22_cursor.brlyt");
    bindLayoutAnimTransform(unk8C, &unk90, mAccessor, "mf15_arts22_cursor_on.brlan");
    bindLayoutAnimTransform(unk8C, &unk94, mAccessor, "mf15_arts22_cursor_roop.brlan");

    placeCursor(unk8C->GetRootPane()->FindPaneByName("nul_arts00", true));
    unk8C->GetRootPane()->SetVisible(false);

    unk8C->SetAnimationEnable(unk90, false);
    unk8C->SetAnimationEnable(unk94, true);
    unk8C->Animate(0);

    buildLayout(&unk98, mAccessor, "mf15_arts26_effect_gage.brlyt");
    bindLayoutAnimTransform(unk98, &unk9C, mAccessor, "mf15_arts26_effect_gage_full.brlan");
    bindLayoutAnimTransform(unk98, &unkA0, mAccessor, "mf15_arts26_effect_gage_full_in.brlan");

    {
        nw4r::math::VEC3 trans = unk98->GetRootPane()->FindPaneByName("nul_gage", true)->GetTranslate();
        trans.x = static_cast<f32>(sCursorPosX[4]);
        trans.y = static_cast<f32>(sCursorPosY[4]);
        unk98->GetRootPane()->FindPaneByName("nul_gage", true)->SetTranslate(trans);
        f32 s = sCursorScale[4];
        unk98->GetRootPane()->FindPaneByName("nul_gage", true)->SetScale(nw4r::math::VEC2(s, s));
    }

    unk98->SetAnimationEnable(unkA0, false);
    unk98->SetAnimationEnable(unk9C, true);
    unk9C->SetFrame(0.0f);
    unk98->Animate(0);

    for (s32 i = 0; i < 8; i++) {
        buildLayout(&unkA4[i], mAccessor, "mf15_arts26_effect_gage.brlyt");
        bindLayoutAnimTransform(unkA4[i], &unkC4[i], mAccessor, "mf15_arts26_effect_gage_full.brlan");
        bindLayoutAnimTransform(unkA4[i], &unkE4[i], mAccessor, "mf15_arts26_effect_gage_full_in.brlan");

        nw4r::math::VEC3 trans =
            unkA4[i]->GetRootPane()->FindPaneByName("nul_gage", true)->GetTranslate();
        s32 lookupIdx = i;
        if (i >= 4) lookupIdx = i + 1;
        trans.x = static_cast<f32>(sCursorPosX[lookupIdx]);
        trans.y = static_cast<f32>(sCursorPosY[lookupIdx]);
        unkA4[i]->GetRootPane()->FindPaneByName("nul_gage", true)->SetTranslate(trans);
        f32 s = sCursorScale[lookupIdx];
        unkA4[i]->GetRootPane()->FindPaneByName("nul_gage", true)->SetScale(nw4r::math::VEC2(s, s));

        unkA4[i]->SetAnimationEnable(unkE4[i], false);
        unkA4[i]->SetAnimationEnable(unkC4[i], true);

        f32 frame = static_cast<f32>(unkC4[i]->GetFrameSize()) - 1.0f;
        unkC4[i]->SetFrame(frame);

        unkA4[i]->Animate(0);

        unk337[i] = 1;
    }

    unk318 = 0;

    for (s32 i = 0; i < 9; i++) {
        buildLayout(&unk104[i], mAccessor, "mf15_arts28_effect_lock.brlyt");
        bindLayoutAnimTransform(unk104[i], &unk128[i], mAccessor, "mf15_arts28_effect_lock_in.brlan");
        bindLayoutAnimTransform(unk104[i], &unk14C[i], mAccessor, "mf15_arts28_effect_lock_out.brlan");

        nw4r::math::VEC3 trans =
            unk104[i]->GetRootPane()->FindPaneByName("nul_lock", true)->GetTranslate();
        // Position 4 is the talent slot, which comes last here.
        s32 lookupIdx = i;
        if (lookupIdx == 8) {
            lookupIdx = 4;
        } else if (lookupIdx >= 4) {
            lookupIdx++;
        }
        trans.x = static_cast<f32>(sCursorPosX[lookupIdx]);
        trans.y = static_cast<f32>(sCursorPosY[lookupIdx]);
        unk104[i]->GetRootPane()->FindPaneByName("nul_lock", true)->SetTranslate(trans);
        f32 s = sCursorScale[lookupIdx];
        unk104[i]->GetRootPane()->FindPaneByName("nul_lock", true)->SetScale(nw4r::math::VEC2(s, s));

        unk104[i]->SetAnimationEnable(unk14C[i], false);
        unk104[i]->SetAnimationEnable(unk128[i], true);
        unk128[i]->SetFrame(0.0f);
        unk104[i]->Animate(0);
    }

    unk310 = 0;

    for (u8 i = 0; i < 9; i++) {
        buildLayout(&unk170[i], mAccessor, "mf15_arts29_effect_range.brlyt");
        bindLayoutAnimTransform(unk170[i], &unk194[i], mAccessor, "mf15_arts29_effect_range_in.brlan");

        unk170[i]->SetAnimationEnable(unk194[i], true);
        unk194[i]->SetFrame(0.0f);
        unk170[i]->Animate(0);

        nw4r::math::VEC3 trans =
            unk170[i]->GetRootPane()->FindPaneByName("nul_range", true)->GetTranslate();
        // Position 4 is the talent slot, which comes last here.
        s32 lookupIdx = i;
        if (lookupIdx == 8) {
            lookupIdx = 4;
        } else if (lookupIdx >= 4) {
            lookupIdx++;
        }
        trans.x = static_cast<f32>(sCursorPosX[lookupIdx]);
        trans.y = static_cast<f32>(sCursorPosY[lookupIdx]);
        unk170[i]->GetRootPane()->FindPaneByName("nul_range", true)->SetTranslate(trans);
        f32 s = sCursorScale[lookupIdx];
        unk170[i]->GetRootPane()->FindPaneByName("nul_range", true)->SetScale(nw4r::math::VEC2(s, s));
    }

    unk314 = 0;

    for (s32 i = 0; i < 9; i++) {
        buildLayout(&unk1B8[i], mAccessor, "mf15_arts25_effect_kizuna.brlyt");
        bindLayoutAnimTransform(unk1B8[i], &unk1DC[i], mAccessor, "mf15_arts25_effect_kizuna_in_out.brlan");

        nw4r::math::VEC3 trans =
            unk1B8[i]->GetRootPane()->FindPaneByName("nul_kizuna", true)->GetTranslate();
        // Position 4 is the talent slot, which comes last here.
        s32 lookupIdx = i;
        if (lookupIdx == 8) {
            lookupIdx = 4;
        } else if (lookupIdx >= 4) {
            lookupIdx++;
        }
        trans.x = static_cast<f32>(sCursorPosX[lookupIdx]);
        trans.y = static_cast<f32>(sCursorPosY[lookupIdx]);
        unk1B8[i]->GetRootPane()->FindPaneByName("nul_kizuna", true)->SetTranslate(trans);
        f32 s = sCursorScale[lookupIdx];
        unk1B8[i]->GetRootPane()->FindPaneByName("nul_kizuna", true)->SetScale(nw4r::math::VEC2(s, s));

        unk1B8[i]->SetAnimationEnable(unk1DC[i], true);

        f32 frame = static_cast<f32>(unk1DC[i]->GetFrameSize()) - 1.0f;
        unk1DC[i]->SetFrame(frame);

        unk1B8[i]->Animate(0);
    }

    unk30C = 0;
    unk308 = 4;

    bindEntryPanes();
    BuildSlotItemLists(0);
    unk31C = code80135FDC_getByte_64077();

    mScn->addRenderCB(this, 0xa, 0);

    unk6C.validateHeap();
}

void CMenuArtsSelect::Term() {
    if (CMenuArtsSelect::spGaugeEffect != NULL) {
        CMenuArtsSelect::spGaugeEffect->mFieldB0 = NULL;
        CMenuArtsSelect::spGaugeEffect->mFlags68 |= 0x40u;
        CMenuArtsSelect::spGaugeEffect = NULL;
    }

    CDeviceVI::waitForDrawDone();

    mScn->removeRenderCB(this);

    s32 i = 0;
    do {
        if (unk1B8[i] != NULL) {
            delete unk1B8[i];
            unk1B8[i] = NULL;
        }
        if (unk170[i] != NULL) {
            delete unk170[i];
            unk170[i] = NULL;
        }
        if (unk104[i] != NULL) {
            delete unk104[i];
            unk104[i] = NULL;
        }
        if (i < 8) {
            if (unkA4[i] != NULL) {
                delete unkA4[i];
                unkA4[i] = NULL;
            }
        }
        i++;
    } while (i < 9);

    if (unk98 != NULL) {
        delete unk98;
        unk98 = NULL;
    }
    if (unk8C != NULL) {
        delete unk8C;
        unk8C = NULL;
    }
    if (unk80 != NULL) {
        delete unk80;
        unk80 = NULL;
    }
    if (unk294 != NULL) {
        delete unk294;
        unk294 = NULL;
    }

    unk6C.deleteRegion();

    CMenuArtsSelect::spInstance = NULL;

    // Retail calls each getter twice when non-null.
    if (EneSt_GetSingleton() != NULL) {
        EneSt_GetSingleton()->selectCursor.reset();
    }
    if (BpsStateSingletonToInt() != NULL) {
        BpsStateSingletonToInt()->mCursor.reset();
    }
    if (unk334 != 0) {
        CUICfManager_queueMoveBaseMenu();
    }
}

void CMenuArtsSelect::Move() {
    char* helpStr;
    char* nameStr;
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!IsMenuState621F0()) {
        return;
    }

    mSelState.mKind = -1;
    mSelState.mIndex = -1;
    mSelState.mTarget = -1;

    if ((gmGameFlags & 0xAFA40000) || cf::CfGameManager::isSceneLoading() || ShopSel_GetSingleton() ||
        getQuestWindow() || CSysWinBuff::getInstance() != NULL || EneSt_GetSingleton() == NULL ||
        BpsStateSingletonToInt() == NULL) {
        return;
    }

    updateSlotStates();

    {
        bool visible = GetSysStateFlag21();
        unk26C[0]->SetVisible(visible);
        unk26C[1]->SetVisible(visible);
        unk26C[2]->SetVisible(visible);
        unk26C[3]->SetVisible(visible);
        unk26C[4]->SetVisible(visible);
        unk26C[5]->SetVisible(visible);
        unk26C[6]->SetVisible(visible);
    }

    if (unk298 >= 2) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != NULL) {
            cf::CObjectState* sub = actor->CActorState::unk4;
            u32* pVal = sub->getStateData();
            u32 localVal = pVal[0];
            if (testActorStatus(actor, &localVal, 0x803) != 0) {
                if (unk348 == 0) {
                    unk348 = 1;
                    unk328 = 4;
                    refreshPaneTextures();
                    if (unk324 == 4) {
                        refreshHelpText();
                    }
                }
            } else {
                unk348 = 0;
            }
        }
    }

    switch (unk298) {
    case 0:
        unk308 |= 0x10;
        if (UIBattleGetFlagE8() != 0) {
            refreshPaneTextures();
            playUISound(0x42);
            unk298 = 1;
        }
        break;
    case 1:
        unk308 |= 0x10;
        if (advanceAnimTransform(unk84, 1.0f) != 0) {
            nw4r::lyt::Pane* rootPane8C = unk8C->GetRootPane();
            rootPane8C->SetVisible(true);
            nameStr =
                BdatTouchStringCell("MNU_battle", "name", 1);
            helpStr =
                BdatTouchStringCell("MNU_battle", "help", 1);
            LayoutSetTextBoxFmtValue(unk80, "txt_suject", nameStr, 0);
            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", helpStr,
                          unk294);
            unk298 = 2;
        }
        break;
    case 2:
        func_80104454();
        break;
    case 3:
        unk308 |= 0x90;
        if (advanceAnimTransform(unk88, 1.0f) != 0) {
            unk54 = 1;
        }
        if (unk308 & 0x2) {
            f32 frame = unk88->GetFrame();
            unk98->GetRootPane()->SetTranslate(nw4r::math::VEC2(0.0f, -80.0f * frame));
            unk308 |= 0x1;
        }
        break;
    case 4:
        updatePageMode();
        break;
    case 5:
        if (EneSt_GetSingleton() != NULL) {
            if (BpsStateSingletonToInt() != NULL) {
                if (EneSt_GetSingleton()->selectCursor.getFlag() !=
                    0) {
                    if (BpsStateSingletonToInt()->mCursor.getFlag() != 0) {
                        unk298 = 6;
                    }
                }
            }
        }
        break;
    case 6:
        handleConfirm();
        break;
    case 7:
        if (EneSt_GetSingleton() != NULL) {
            if (BpsStateSingletonToInt() != NULL) {
                if (EneSt_GetSingleton()->selectCursor.getFlag() !=
                    0) {
                    if (BpsStateSingletonToInt()->mCursor.getFlag() != 0) {
                        unk8C->GetRootPane()->SetVisible(true);
                        unk298 = 2;
                    }
                }
            }
        }
        break;
    case 8:
        advanceConfirmState();
        break;
    }

    if (unk298 != 0) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != NULL) {
            if (unk298 >= 2 && !(unk308 & 0x80)) {
                if (unk328 == 4) {
                    switch (unk29C) {
                    case 9:
                        driveArtsGauge();
                        break;
                    case 10:
                        unk308 |= 0x3;
                        if (advanceAnimTransform(unkA0, 1.0f) != 0) {
                            unk29C = 0xb;
                        }
                        break;
                    case 11:
                        driveTalentGauge();
                        break;
                    }
                }

                for (s32 i = 0; i < 8; i++) {
                    switch (unk2A0[i]) {
                    case 9:
                        updateSlotGauge(i);
                        break;
                    case 10: {
                        unk318 |= (1 << i) | (1 << (i + 9));
                        cf::CfObjectActor* player = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
                        // The recast effect is cut short once the player's arts are
                        // silenced or the art starts to recharge.
                        bool stop = false;
                        if (player != NULL && player->CActorParam_getArtsSet()->unk0 != 0) stop = true;
                        cf::CArtsParam* param = getArtsParamAtCnt(player->CActorParam_getArtsSetBlock(), i);
                        if (!stop && param->unk74 != 0) {
                            f32 ratio;
                            if (param->getArtsGaugeMax()) {
                                ratio = param->unk80 / param->getArtsGaugeMax();
                            } else {
                                ratio = -1.0f;
                            }
                            if (ratio > 0.0f) stop = true;
                        }
                        if (advanceAnimTransform(unkE4[i], 1.0f) != 0 || stop) {
                            unk2A0[i] = 0xb;
                            unkA4[i]->SetAnimationEnable(unkE4[i], false);
                            unkA4[i]->SetAnimationEnable(unkC4[i], true);
                        }
                        break;
                    }
                    case 11:
                        updateSlotHighlight(i);
                        break;
                    }
                }
            }

            {
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                if (bm->mActorList1.size() == 0) {
                    CPad* pad = cf::CfGameManager::getCurrentPad();
                    u32 bit;
                    if (cf::CfGameManager::isClassicController(-1) != 0) {
                        bit = (pad->mPressedButtonFlags >> 23) & 1;
                    } else {
                        bit = (pad->mPressedButtonFlags >> 10) & 1;
                    }
                    if (bit != 0) {
                        f32 v = actor->CActorParam_getHp();
                        if (v > 0.0f) {
                            unk334 = 1;
                        }
                    }
                }
            }
        }

        if (unk298 >= 2 && !(unk308 & 0x80)) {
            for (s32 i = 0; i < 9; i++) {
                switch (unk2C0[i]) {
                case 0xc: {
                    u32 mask = (1 << i) | (1 << (i + 9));
                    unk310 &= ~mask;
                    s32 nextIdx = (i == 8) ? 0 : i + 1;
                    if (unk200[nextIdx]->IsVisible()) {
                        if (checkSlotUsable(i) != 0) {
                            unk104[i]->SetAnimationEnable(unk14C[i], false);
                            unk104[i]->SetAnimationEnable(unk128[i], true);
                            unk128[i]->SetFrame(0.0f);
                            unk2C0[i] = 0xd;
                            unk310 |= mask;
                        }
                    }
                    break;
                }
                case 0xd: {
                    s32 nextIdx = (i == 8) ? 0 : i + 1;
                    if (unk200[nextIdx]->IsVisible()) {
                        unk310 |= (1 << i) | (1 << (i + 9));
                        if (advanceAnimTransform(unk128[i], 1.0f) != 0) {
                            unk2C0[i] = 0xe;
                        }
                    } else {
                        unk310 &= ~((1 << i) | (1 << (i + 9)));
                        unk2C0[i] = 0xc;
                    }
                    break;
                }
                case 0xe:
                    advanceSlotToggle(i);
                    break;
                case 0xf:
                    unk310 |= (1 << i) | (1 << (i + 9));
                    if (advanceAnimTransform(unk14C[i], 1.0f) != 0) {
                        unk2C0[i] = 0xc;
                    }
                    break;
                }

                switch (unk2E4[i]) {
                case 0x10:
                    unk314 &= ~((1 << i) | (1 << (i + 9)));
                    if (isSlotAvailable(i) != 0) {
                        unk2E4[i] = 0x11;
                    }
                    break;
                case 0x11:
                    unk314 |= (1 << i) | (1 << (i + 9));
                    if (advanceAnimTransform(unk194[i], 1.0f) != 0) {
                        unk2E4[i] = 0x12;
                    }
                    break;
                case 0x12:
                    unk314 |= 1 << i;
                    unk314 &= ~(1 << (i + 9));
                    if (isSlotAvailable(i) == 0) {
                        unk2E4[i] = 0x13;
                    }
                    break;
                case 0x13:
                    unk314 |= (1 << i) | (1 << (i + 9));
                    if (AnimRewindFrame(unk194[i],
                                      1.0f) != 0) {
                        unk2E4[i] = 0x10;
                    }
                    break;
                }
            }
        }

        for (s32 i = 0; i < 9; i++) {
            if (advanceAnimTransform(unk1DC[i], 1.0f) != 0) {
                unk30C &= ~(1 << i);
            } else {
                unk30C |= 1 << i;
            }
        }
    }

    if (unk308 & 0x30) {
        unk80->Animate(0);
    }
    unk8C->Animate(0);
    if (unk308 & 0x1) {
        unk98->Animate(0);
    }

    for (s32 i = 0; i < 9; i++) {
        if (i < 8 && (unk318 & (1 << (i + 9)))) unkA4[i]->Animate(0);
        if (unk310 & (1 << (i + 9))) unk104[i]->Animate(0);
        if (unk314 & (1 << (i + 9))) unk170[i]->Animate(0);
        if (unk30C & (1 << i)) unk1B8[i]->Animate(0);
    }
}

void CMenuArtsSelect::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!IsMenuState621F0()) {
        return;
    }
    if (gmGameFlags & 0xAFA40000u) {
        return;
    }
    if (ShopSel_GetSingleton()) {
        return;
    }
    if (getQuestWindow()) {
        return;
    }

    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);

        // Slot-bit temps shared by the per-slot draw loop below; declared up
        // front (retail register order).
        u32 bit18;
        u32 bitI;
        if (unk298 > 1 && !(unk308 & 0x80u)) {
            for (s32 i = 0; i < 9; i++) {
                if (unk30C & (1u << i)) {
                    drawLayout(unk1B8[i], &drawInfo, 0, 1);
                }
            }
        }

        {
            u32 flags = unk308;
            u32 notBit25 = !(flags & 0x40u);
            u32 merged = (flags & 0x30u) | notBit25;
            int visible = merged != 0;
            drawLayout(unk80, &drawInfo, 0, visible);
        }

        unk308 |= 0x40u;

        if (unk298 > 1) {
            if (unk328 == 4) {
                if (unk308 & 0x2u) {
                    u32 bit0 = unk308 & 0x1u;
                    u32 notBit28 = !(unk308 & 0x8u);
                    u32 merged = bit0 | notBit28;
                    int visible = merged != 0;
                    drawLayout(unk98, &drawInfo, 0, visible);
                    unk308 |= 0x8u;
                } else {
                    unk308 &= ~0x8u;
                }
            } else {
                unk308 &= ~0x8u;
            }

            if (!(unk308 & 0x80u)) {
                for (s32 i = 0; i < 8; i++) {
                    u32 v = unk318;
                    if (v & (1u << i)) {
                        u32 bit18 = 1u << (i + 18);
                        u32 notBit18 = !(v & bit18);
                        u32 merged = notBit18 | (v & (1u << (i + 9)));
                        int visible = merged != 0;
                        if (unk340 == 0) {
                            drawLayout(unkA4[i], &drawInfo, 0, visible);
                        }
                        unk318 |= bit18;
                    } else {
                        unk318 &= ~(1u << (i + 18));
                    }
                }

                for (s32 j = 0; j < 9; j++) {
                    s32 nextIdx = (j == 8) ? 0 : (j + 1);
                    if (unk200[nextIdx]->IsVisible()) {
                        u32 v = unk310;
                        bitI = 1u << j;
                        if (v & bitI) {
                            bit18 = 1u << (j + 18);
                            u32 notBit18 = !(v & bit18);
                            u32 merged = notBit18 | (v & (1u << (j + 9)));
                            int visible = merged != 0;
                            drawLayout(unk104[j], &drawInfo, 0, visible);
                            unk310 |= bit18;
                        } else {
                            bit18 = 1u << (j + 18);
                            unk310 &= ~bit18;
                        }

                        if (unk2C0[j] == 0xC) {
                            u32 w = unk314;
                            if (w & bitI) {
                                u32 notBit18 = !(w & bit18);
                                u32 merged = notBit18 | (w & (1u << (j + 9)));
                                int visible = merged != 0;
                                drawLayout(unk170[j], &drawInfo, 0, visible);
                                unk314 |= bit18;
                            } else {
                                unk314 &= ~bit18;
                            }
                        } else {
                            unk314 &= ~bit18;
                        }
                    } else {
                            unk310 &= ~(1u << (j + 18));
                            unk314 &= ~(1u << (j + 18));
                    }
                }
            }
        }
        drawLayout(unk8C, &drawInfo, 0, 1);
    }
}

void CMenuArtsSelect_clearArtsRef() { CMenuArtsSelect::spGaugeEffect = 0; }
void CMenuArtsSelect::releaseEffect(cf::CfObjectEff* eff) {
    if (CMenuArtsSelect::spGaugeEffect == eff) {
        eff->mFieldB0 = NULL;
        CMenuArtsSelect::spGaugeEffect = 0;
    }
}
void CMenuArtsSelect_setDisabled() { if (CMenuArtsSelect::spInstance != 0) CMenuArtsSelect::spInstance->unk336 = 1; }
bool CMenuArtsSelect_isFinished() { return false; }
CMenuArtsSelect* CMenuArtsSelect_getInstance() { return CMenuArtsSelect::spInstance; }
bool CMenuArtsSelect_isCreated() { return CMenuArtsSelect::spInstance != 0; }
// CMenuArtsSelect_IsAvailable (us-80104db0): arts-select availability gate.
// Returns 1 once the menu instance exists and its main FSM (unk298) has
// advanced past the pre-open states (< 5), else 0.
int CMenuArtsSelect_IsAvailable() {
    if (CMenuArtsSelect::spInstance != NULL && CMenuArtsSelect::spInstance->unk298 >= 5) {
        return 1;
    }
    return 0;
}
int CMenuArtsSelect_isInteractable() { CMenuArtsSelect* menu = CMenuArtsSelect::spInstance; if (menu != 0) { int value = menu->unk298; if (value != 1 && value != 3) return 1; } return 0; }
CArtsSelectState* CMenuArtsSelect_getSelectState() { if (CMenuArtsSelect::spInstance == 0) return 0; return &CMenuArtsSelect::spInstance->mSelState; }
int CMenuArtsSelect_isNotReady() { return CMenuArtsSelect::spInstance == 0 ? 1 : CMenuArtsSelect::spGaugeEffect == 0; }
// ---------------------------------------------------------------------------
// CMenuArtsSelect_CreateMenu (us-80104cf8) -- lazy factory: create + register the menu.
// Returns NULL if the singleton already exists. Regist(NULL, parent, false)
// is called even when allocation fails (retail has no guard).
// ---------------------------------------------------------------------------
CMenuArtsSelect* CMenuArtsSelect_CreateMenu(CProcess* parent, CScn* scn) {
    if (CMenuArtsSelect::spInstance != NULL) {
        return NULL;
    }
    CMenuArtsSelect* obj = new (CWorkThreadSystem::getWorkMem()) CMenuArtsSelect(scn);
    CMenuArtsSelect::spInstance = obj;
    obj->Regist(parent, false);
    return CMenuArtsSelect::spInstance;
}

// ---------------------------------------------------------------------------
// CMenuArtsSelect_CreateArtsRef (us-80104e24) -- create the arts-select ref object.
// Only runs while the menu exists but the ref does not; the ref's +0xb0 is
// bound to the menu's IObjectInfo slot (+0x60), NULL-safe.
// ---------------------------------------------------------------------------
void CMenuArtsSelect_CreateArtsRef() {
    if (CMenuArtsSelect::spInstance != NULL && CMenuArtsSelect::spGaugeEffect == NULL) {
        cf::CfObjectEff* ref = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(0xb5));
        CMenuArtsSelect::spGaugeEffect = ref;
        if (ref != NULL) {
            // Owner-interface link: the menu's cf::IObjectInfo base (+0x60).
            ref->mFieldB0 = CMenuArtsSelect::spInstance;
        }
    }
}

// ---------------------------------------------------------------------------
// CMenuArtsSelect_ResetSlotAnims (us-80104ea4) -- reset all art-slot anim frames to 0.0f.
// Each slot whose availability probe (isSlotAvailable / checkSlotUsable) passes
// gets its unk1DC anim rewound; then a 0x9e SE plays.
// ---------------------------------------------------------------------------
void CMenuArtsSelect_ResetSlotAnims() {
    if (CMenuArtsSelect::spInstance == NULL) return;
    f32 zero = 0.0f;
    for (u32 i = 0; i < 9; i++) {
        if (CMenuArtsSelect::spInstance->isSlotAvailable((u8)i) != 0) continue;
        if (CMenuArtsSelect::spInstance->checkSlotUsable((u8)i) != 0) continue;
        CMenuArtsSelect::spInstance->unk1DC[(u8)i]->SetFrame(zero);
    }
    playUISound(0x9e);
}

// The menu falls back to the talent art while a chain attack runs or the player is down.
static inline bool isPlayerDown() {
    if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) return true;
    if (cf::CBattleManager::getInstance()->mChain.isBattleType()) return true;
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL && actor->CActorParam_getHp() <= 0.0f) return true;
    return false;
}

// ---------------------------------------------------------------------------
// func_80104454 (us-80104f3c) -- arts-select main per-frame update.
// Called from Move() case 2 (unk298 == 2). Retail symbol is the UNMANGLED
// free function; the header's member declaration is kept for Move's call.
// ---------------------------------------------------------------------------
static inline int hasStatus(cf::CfObjectActor* actor, u32 id) {
    u32 state = *actor->CActorState::unk4->getStateData();
    return testActorStatus(actor, &state, id);
}

// Shulk (member 1) carries battle state 0xEA, which unlocks the extra talent mode.
static inline bool hasPlayerState234() {
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor->unk8C_3 == 1) {
        for (int i = 0; i < 104; i++) {
            if (actor->CBattleState_getEntryByIndex(i)->unk0C == 0xEA) return true;
        }
    }
    return false;
}

// The talent art needs a full arts gauge, except for members 5 and 7.
inline bool CMenuArtsSelect::isTalentGaugeReady() {
    if (unk324 != 4 || unk328 != 4) return true;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != NULL) {
        u8 id = player->unk8C_3;
        if (id == 5 || id == 7) return true;
        if (CtrlObjectParam_GetCharEntry(id)->mParam.CActorParam_getArtsGauge() == 100.0f) return true;
    }
    return false;
}

// Whether every slot's kizuna effect has played to its end.
static inline bool isKizunaAnimEnd() {
    if (CMenuArtsSelect::spInstance == NULL) return true;
    for (int i = 0; i < 9; i++) {
        nw4r::lyt::AnimTransform* anim = CMenuArtsSelect::spInstance->unk1DC[i];
        if (anim->GetFrame() != anim->GetFrameSize() - 1.0f) return false;
    }
    return true;
}

static inline void endKizunaAnim() {
    for (u8 i = 0; i < 9; i++) {
        CMenuArtsSelect::spInstance->unk1DC[i]->SetFrame(CMenuArtsSelect::spInstance->unk1DC[i]->GetFrameSize() - 1.0f);
    }
}

// Per-frame input of the open menu: cursor moves, talent modes and the confirm button.
void CMenuArtsSelect::func_80104454() {
    const char* name;
    const char* help;
    unk308 &= ~0x10;

    if (MenuTutorialIsCreated() != 0) return;

    if (shouldStayOpen() != 0) {
        unk80->SetAnimationEnable(unk84, false);
        unk80->SetAnimationEnable(unk88, true);
        unk8C->GetRootPane()->SetVisible(false);
        LayoutSetTextBoxFmtValue(unk80, "txt_suject", NULL, 0);
        LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", NULL, unk294);
        playUISound(67);
        unk298 = 3;
    }

    if (isPlayerDown()) {
        unk328 = 4;
        refreshPaneTextures();
        if (unk324 == 4) refreshHelpText();
    }

    if (unk335 == 0) {
        if (hasPlayerState234()) unk335 = 1;
    } else {
        if (!hasPlayerState234()) unk335 = 0;
    }

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor == NULL) return;

    if (unk320 != 0) {
        if (!hasStatus(actor, 31)) unk320 = 0;
    }

    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player != NULL && unk320 == 0 && hasStatus(player, 0x803)) {
        bool keep = true;
        if (unk324 == 4 && unk328 == 0) {
            unk328 = 4;
            refreshPaneTextures();
            refreshHelpText();
            keep = false;
        }
        if (keep && unk328 == 2) {
            unk328 = 4;
            refreshPaneTextures();
            refreshHelpText();
        }
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Another menu's shortcut buttons are held down.
    if (cf::CfGameManager::isClassicController(-1)) {
        if ((pad->mHeldButtonFlags & (1 << 27)) || (pad->mHeldButtonFlags & (1 << 28)) ||
            (pad->mHeldButtonFlags & (1 << 25)) || (pad->mHeldButtonFlags & (1 << 26))) {
            return;
        }
    } else {
        if ((pad->mHeldButtonFlags & (1 << 11)) || (pad->mHeldButtonFlags & (1 << 12))) return;
    }

    u32 left, right, up, down, confirm;
    if (cf::CfGameManager::isClassicController(-1)) {
        left = (pad->mTurboPressButtonFlags >> 2) & 1;
        right = (pad->mTurboPressButtonFlags >> 3) & 1;
        up = pad->mTurboPressButtonFlags & 1;
        down = (pad->mTurboPressButtonFlags >> 1) & 1;
        confirm = (pad->mPressedButtonFlags >> 21) & 1;
        if (pad->mHeldButtonFlags & (1 << 22)) confirm = 0;
    } else {
        left = (pad->mTurboPressButtonFlags >> 2) & 1;
        right = (pad->mTurboPressButtonFlags >> 3) & 1;
        up = pad->mTurboPressButtonFlags & 1;
        down = (pad->mTurboPressButtonFlags >> 1) & 1;
        confirm = (pad->mPressedButtonFlags >> 4) & 1;
        if (pad->mHeldButtonFlags & (1 << 5)) confirm = 0;
    }

    if (left && !isPlayerDown()) {
        if (unk324 == 4) {
            // The mode can't be switched while the player is unable to act.
            if (!hasStatus(actor, 11) &&
                (cf::CBattleManager::getInstance()->listHasValue(actor) || !hasStatus(actor, 18))) {
                switch (unk328) {
                case 0:
                    unk328 = 4;
                    break;
                case 1:
                    unk328 = 4;
                    break;
                case 2:
                    unk328 = 0;
                    break;
                case 3:
                    unk328 = 1;
                    break;
                case 4:
                    unk328 = 2;
                    if ((cf::CBattleManager::getInstance()->listHasValue(actor) || hasStatus(actor, 29)) &&
                        unk320 == 0) {
                        unk328 = 3;
                    }
                    break;
                }
                refreshPaneTextures();
                if (unk328 == 4) {
                    refreshHelpText();
                } else {
                    name = BdatTouchStringCell("MNU_battle", "name", sModeTextIds[unk328]);
                    help = BdatTouchStringCell("MNU_battle", "help", sModeTextIds[unk328]);
                    LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                    LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help, unk294);
                }
                playUISound(85);
            } else {
                playUISound(5);
            }
        } else {
            unk324 = 4;
            placeCursor(unk8C->GetRootPane()->FindPaneByName("nul_arts00", true));
            if (unk328 == 4) {
                refreshHelpText();
            } else {
                name = BdatTouchStringCell("MNU_battle", "name", sModeTextIds[unk328]);
                help = BdatTouchStringCell("MNU_battle", "help", sModeTextIds[unk328]);
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help, unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
        }
    } else if (right && !isPlayerDown()) {
        if (unk324 == 4) {
            // The mode can't be switched while the player is unable to act.
            if (!hasStatus(actor, 11) &&
                (cf::CBattleManager::getInstance()->listHasValue(actor) || !hasStatus(actor, 18))) {
                switch (unk328) {
                case 0:
                    unk328 = 2;
                    break;
                case 1:
                    unk328 = 3;
                    break;
                case 2:
                    unk328 = 4;
                    break;
                case 3:
                    unk328 = 4;
                    break;
                case 4:
                    unk328 = 0;
                    if ((cf::CBattleManager::getInstance()->listHasValue(actor) || hasStatus(actor, 29)) &&
                        unk320 == 0) {
                        unk328 = 1;
                    }
                    break;
                }
                refreshPaneTextures();
                if (unk328 == 4) {
                    refreshHelpText();
                } else {
                    name = BdatTouchStringCell("MNU_battle", "name", sModeTextIds[unk328]);
                    help = BdatTouchStringCell("MNU_battle", "help", sModeTextIds[unk328]);
                    LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                    LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help, unk294);
                }
                playUISound(85);
            } else {
                playUISound(5);
            }
        }
    } else if (up) {
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        s8 slot = unk324 - 1;
        while (slot != unk324) {
            if (slot < 0) slot = 8;
            if (slot == 4) {
                unk324 = 4;
                break;
            }
            if (getArtsParamAtCnt(arts, (slot >= 4) ? slot - 1 : slot)->unk74 != 0) {
                unk324 = slot;
                break;
            }
            slot--;
        }
        placeCursor(unk8C->GetRootPane()->FindPaneByName("nul_arts00", true));
        if (unk324 == 4) {
            if (unk328 == 4) {
                refreshHelpText();
            } else {
                name = BdatTouchStringCell("MNU_battle", "name", sModeTextIds[unk328]);
                help = BdatTouchStringCell("MNU_battle", "help", sModeTextIds[unk328]);
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help, unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
        } else {
            cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            if (player != NULL) {
                cf::CArtsSet* playerArts = player->CActorParam_getArtsSetBlock();
                s32 index = unk324;
                if (index > 4) index--;
                cf::CArtsParam* param = getArtsParamAtCnt(playerArts, index);
                help = param->getHelpText();
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", param->mName.c_str(), 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help, unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(false);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(false);
        }
        playUISound(84);
    } else if (down) {
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        s8 slot = unk324 + 1;
        while (slot != unk324) {
            if (slot > 8) slot = 0;
            if (slot == 4) {
                unk324 = 4;
                break;
            }
            if (getArtsParamAtCnt(arts, (slot >= 4) ? slot - 1 : slot)->unk74 != 0) {
                unk324 = slot;
                break;
            }
            slot++;
        }
        placeCursor(unk8C->GetRootPane()->FindPaneByName("nul_arts00", true));
        if (unk324 == 4) {
            if (unk328 == 4) {
                refreshHelpText();
            } else {
                name = BdatTouchStringCell("MNU_battle", "name", sModeTextIds[unk328]);
                help = BdatTouchStringCell("MNU_battle", "help", sModeTextIds[unk328]);
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help, unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
        } else {
            cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            if (player != NULL) {
                cf::CArtsSet* playerArts = player->CActorParam_getArtsSetBlock();
                s32 index = unk324;
                if (index > 4) index--;
                cf::CArtsParam* param = getArtsParamAtCnt(playerArts, index);
                help = param->getHelpText();
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", param->mName.c_str(), 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help, unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(false);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(false);
        }
        playUISound(84);
    } else if (confirm) {
        s32 slot = unk324;
        if (slot == 4) {
            slot = 8;
        } else if (slot >= 4) {
            slot--;
        }
        if (isSlotAvailable(slot) == 0 && checkSlotUsable(slot) == 0 && checkArtUsable() == 0 &&
            isTalentGaugeReady() && checkTalentUse() != 0) {
            cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
            s32 index = unk324;
            if (index > 4) index--;
            cf::CArtsParam* param = getArtsParamAtCnt(arts, index);
            if (unk324 != 4 && isArtsSpecialKind(param)) {
                // The art goes to a party member: pick a target first.
                unk330 = 0;
                if (hasArtsGauge(param)) {
                    cf::CtrlObjectParamSlots* slots = CtrlObjectParam_GetSlotTableBase();
                    for (s32 i = 0; i < 3; i++) {
                        s32 id = slots->ids.arr1[i];
                        if (id != actor->unk8C_3 &&
                            static_cast<cf::CfObjectActor*>(findObjB28ById(id))->CActorParam_getHp() > 0.0f) {
                            unk330 = i;
                            break;
                        }
                    }
                }
                unk8C->GetRootPane()->SetVisible(false);
                playUISound(95);
                unk298 = 5;
                if (EneSt_GetSingleton() != NULL) {
                    EneSt_GetSingleton()->setSelectTarget(unk330);
                    EneSt_GetSingleton()->selectCursor.activate();
                }
                if (BpsStateSingletonToInt() != NULL) {
                    BpsStateSingletonToInt()->setSelectTarget(unk330);
                    BpsStateSingletonToInt()->mCursor.activate();
                }
            } else {
                if (unk324 == 4) {
                    s8 modeActions[5] = {0, 0, 1, 6, 5};
                    s8 action = modeActions[unk328];
                    mSelState.mKind = 0;
                    mSelState.mIndex = action;
                    mSelState.mTarget = -1;
                    unk320 = 0;
                    if (action == 6 && getPTGaugeWord() != 0) PTGaugeTickSP();
                    if (unk328 == 2) unk348 = 1;
                    if (unk328 == 4 && !isKizunaAnimEnd()) endKizunaAnim();
                } else {
                    s32 artIndex = unk324;
                    if (artIndex > 4) artIndex--;
                    mSelState.mKind = 1;
                    mSelState.mIndex = artIndex;
                    mSelState.mTarget = -1;
                }
                playUISound(95);
                unk298 = 4;
                unk8C->SetAnimationEnable(unk94, false);
                unk8C->SetAnimationEnable(unk90, true);
                unk90->SetFrame(0.0f);
                unk8C->Animate(0);
            }
        } else {
            playUISound(5);
        }
    }

    advanceAnimTransform(unk94, 1.0f);
}

void CMenuArtsSelect::updatePageMode() {
    const char* help;
    const char* name;
    // Case-4 page-mode driver: when the party-target latch fires, adopt the
    // talent page (unk328 = 4) or revert to the main arts page, refreshing
    // the name/help text; the unk90 anim completion rewinds the sub-anims.
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        u32* pVal = actor->CActorState::unk4->getStateData();
        u32 localVal = pVal[0];
        if (testActorStatus(actor, &localVal, 0x803) != 0) {
            if (unk324 == 4) {
                if (unk320 == 0) {
                    if (unk328 == 0) {
                        unk328 = 4;
                        refreshPaneTextures();
                        refreshHelpText();
                    } else if (unk328 == 2) {
                        unk320 = 1;
                        unk328 = 0;
                        refreshPaneTextures();
                        name = BdatTouchStringCell("MNU_battle",
                                                    "name", sModeTextIds[unk328]);
                        help = BdatTouchStringCell("MNU_battle",
                                                    "help", sModeTextIds[unk328]);
                        LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                        LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help,
                                      unk294);
                    }
                }
            } else {
                s32 mode = unk328;
                if (mode == 0 || mode == 2) {
                    unk328 = 4;
                    refreshPaneTextures();
                    if (mode == 0) {
                        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                        if (player != NULL) {
                            cf::CArtsSet* playerArts = player->CActorParam_getArtsSetBlock();
                            s32 index = unk324;
                            if (index > 4) index--;
                            cf::CArtsParam* param = getArtsParamAtCnt(playerArts, index);
                            help = param->getHelpText();
                            LayoutSetTextBoxFmtValue(unk80, "txt_suject",
                                          param->mName.c_str(), 0);
                            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help,
                                          unk294);
                        }
                    } else {
                        refreshHelpText();
                    }
                }
            }
        } else if (unk328 == 1) {
            unk328 = 0;
            unk320 = 0;
            refreshPaneTextures();
            name = BdatTouchStringCell("MNU_battle",
                                        "name", sModeTextIds[unk328]);
            help = BdatTouchStringCell("MNU_battle",
                                        "help", sModeTextIds[unk328]);
            LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help,
                          unk294);
        }
    }

    if (advanceAnimTransform(unk90, 1.0f) != 0) {
        unk8C->SetAnimationEnable(unk90, false);
        unk8C->SetAnimationEnable(unk94, true);
        unk94->SetFrame(0.0f);
        unk8C->Animate(0);
        unk298 = 2;
    }
}
// Closes the menu: cancel sound, closing state, and the target cursors back to idle.
inline void CMenuArtsSelect::cancelSelect() {
    playUISound(6);
    unk298 = 7;
    if (EneSt_GetSingleton() != NULL) {
        EneSt_GetSingleton()->selectCursor.toState3();
    }
    if (BpsStateSingletonToInt() != NULL) {
        BpsStateSingletonToInt()->mCursor.toState3();
    }
}

// ---------------------------------------------------------------------------
// handleConfirm (us-8010683c) -- arts-select confirm/target handler.
// First hides the current entry (twice, gated by the open-gate probe and the
// slot probe), then reads the pad: turbo page bits drive a candidate scan of
// the three party slots whose results are distance-sorted; direction bits
// rotate unk330 through the sorted list, and the confirm bit switches the
// selection (mSelState: kind/index/target) and moves to state 8.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::handleConfirm() {
    if (shouldStayOpen() != 0) {
        unk8C->GetRootPane()->SetVisible(true);
        cancelSelect();
    }

    s32 slot = unk324;
    if (slot == 4) {
        slot = 8;
    } else if (slot >= 4) {
        slot--;
    }
    if (checkSlotUsable(slot) != 0) {
        unk8C->GetRootPane()->SetVisible(true);
        cancelSelect();
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Another menu's shortcut buttons are held down.
    if (cf::CfGameManager::isClassicController(-1)) {
        if (pad->mHeldButtonFlags & (1 << 27)) return;
        if (pad->mHeldButtonFlags & (1 << 28)) return;
        if (pad->mHeldButtonFlags & (1 << 25)) return;
        if (pad->mHeldButtonFlags & (1 << 26)) return;
    } else {
        if ((pad->mHeldButtonFlags & (1 << 11)) || (pad->mHeldButtonFlags & (1 << 12))) return;
    }

    u32 left, right, up, down, confirm, cancel;
    if (cf::CfGameManager::isClassicController(-1)) {
        left = (pad->mTurboPressButtonFlags >> 2) & 1;
        right = (pad->mTurboPressButtonFlags >> 3) & 1;
        up = pad->mTurboPressButtonFlags & 1;
        down = (pad->mTurboPressButtonFlags >> 1) & 1;
        confirm = (pad->mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPressedButtonFlags >> 22) & 1;
        if (pad->mHeldButtonFlags & (1 << 22)) confirm = 0;
    } else {
        left = (pad->mTurboPressButtonFlags >> 2) & 1;
        right = (pad->mTurboPressButtonFlags >> 3) & 1;
        up = pad->mTurboPressButtonFlags & 1;
        down = (pad->mTurboPressButtonFlags >> 1) & 1;
        confirm = (pad->mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPressedButtonFlags >> 5) & 1;
        if (pad->mHeldButtonFlags & (1 << 5)) confirm = 0;
    }

    if (left || right || up || down) {
        // Move the target cursor over the living party members, in screen order.
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (unk31C <= 1) return;
        if (player == NULL) return;

        CScnItemCamera* camera = mScn->findCamera(-1);
        cf::CtrlObjectParamSlots* slots = CtrlObjectParam_GetSlotTableBase();
        bool excludeSelf = false;
        s32 count = 0;
        s32 artsIdx = unk324;
        if (artsIdx == 4) {
            artsIdx = 8;
        } else if (artsIdx >= 4) {
            artsIdx--;
        }
        if (artsIdx < 8) {
            if (hasArtsGauge(getArtsParamAtCnt(player->CActorParam_getArtsSetBlock(), artsIdx))) {
                excludeSelf = true;
            }
        }

        u8 order[3];
        f32 screenX[3];
        for (s32 i = 0; i < 3; i++) {
            s32 id = slots->ids.arr1[i];
            cf::CfObjectMove* member = findObjB28ById(id);
            if (member != NULL && static_cast<cf::CfObjectActor*>(member)->CActorParam_getHp() > 0.0f) {
                if (!excludeSelf || id != player->unk8C_3) {
                    ml::CVec3 screen;
                    CamMan_ProjectToScreen(&screen, camera, *member->CfObject_getPosVector());
                    screenX[count] = screen.x;
                    order[count] = i;
                    count++;
                }
            }
        }

        bool moved = false;
        if (count >= 2) {
            if (up || down) {
                u8 next, cur;
                for (s32 pass = 0; pass < count; pass++) {
                    bool sorted = true;
                    for (s32 i = 0; i < count - 1; i++) {
                        next = order[i + 1];
                        cur = order[i];
                        if (screenX[cur] > screenX[next]) {
                            order[i] = next;
                            order[i + 1] = cur;
                            sorted = false;
                        }
                    }
                    if (sorted) break;
                }
            }
            s32 cursor = 0;
            for (s32 i = 0; i < count; i++) {
                if (order[i] == unk330) {
                    cursor = i;
                    break;
                }
            }
            if (up || left) {
                if (--cursor < 0) cursor = count - 1;
            } else {
                if (++cursor >= count) cursor = 0;
            }
            unk330 = order[cursor];
            moved = true;
        } else if (count != 0 && unk330 != order[0]) {
            unk330 = order[0];
            moved = true;
        }
        if (moved) {
            if (EneSt_GetSingleton() != NULL) {
                EneSt_GetSingleton()->setSelectTarget(unk330);
            }
            if (BpsStateSingletonToInt() != NULL) {
                BpsStateSingletonToInt()->setSelectTarget(unk330);
            }
            playUISound(0x54);
        }
    } else if (confirm) {
        if (unk324 == 4) {
            u8 modeActions[5] = {0, 0, 1, 6, 5};
            mSelState.mKind = 0;
            mSelState.mIndex = modeActions[unk328];
            mSelState.mTarget = unk330;
        } else {
            mScn->findCamera(-1);
            u8 target = 0;
            cf::CfObjectMove* member = findObjB28ById(CtrlObjectParam_GetSlotTableBase()->ids.arr1[unk330]);
            if (member != NULL) {
                // Which party enumeration does the chosen member come first in?
                CfEnumListHolder holder;
                const u32 partyKinds[3] = {0x10, 0x100000, 0x200000};
                for (u32 i = 0; i < 3; i++) {
                    holder.get()->startEnumObjects(partyKinds[(u8)i], 0);
                    if (holder.get()->mObjList.mCount != 0) {
                        cf::CfObjectModel* first = static_cast<cf::CfObjectModel*>(holder.get()->getEntryAt(0)->object);
                        if (first != NULL && member->unk8C_3 == first->unk8C_3) {
                            target = i;
                            break;
                        }
                    }
                }
            }
            s32 artsIdx = unk324;
            if (artsIdx > 4) artsIdx--;
            mSelState.mKind = 1;
            mSelState.mIndex = artsIdx;
            mSelState.mTarget = target;
        }

        if (unk324 != 4 || unk328 != 7 || cf::CBattleManager::getInstance()->mChain.CheckActivateReady(0) != 0) {
            unk298 = 8;
            if (EneSt_GetSingleton() != NULL) {
                EneSt_GetSingleton()->selectCursor.toState4();
            }
            if (BpsStateSingletonToInt() != NULL) {
                BpsStateSingletonToInt()->mCursor.toState4();
            }
        }
        playUISound(0x5f);
    } else if (cancel) {
        if (GetZealObjPtr() == NULL) {
            cancelSelect();
        }
    }
}
// ---------------------------------------------------------------------------
// advanceConfirmState (us-80106f38) -- arts-select open frame timer + auto-open.
// unk344 counts up by 1.0f per frame; when it passes the cap the menu jumps
// to state 7 and the frame resets. While the party is battle-capable the
// menu re-opens: page mode is forced to 4 and the target-arts name/help text
// (or the full layout, for mode 2) is refreshed.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::advanceConfirmState() {

    unk344 += 1.0f;
    if (unk344 >= 10.0f) {
        unk298 = 7;
        unk344 = 0.0f;
    }

    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(move);
    if (actor != NULL) {
        cf::CObjectState* sub = actor->CActorState::unk4;
        u32* pVal = sub->getStateData();
        u32 localVal = pVal[0];
        if (testActorStatus(actor, &localVal, 0x803) != 0) {
            if (unk324 != 4) {
                if (unk328 == 0 || unk328 == 2) {
                    s32 mode = unk328;
                    unk328 = 4;
                    refreshPaneTextures();
                    if (mode == 0) {
                        cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
                        cf::CfObjectActor* a2 = static_cast<cf::CfObjectActor*>(pl);
                        if (a2 != NULL) {
                            cf::CArtsSet* arts = a2->CActorParam_getArtsSetBlock();
                            s32 q = unk324;
                            if (q > 4) q--;
                            cf::CArtsParam* p = getArtsParamAtCnt(arts, q);
                            const char* name = p->getHelpText();
                            LayoutSetTextBoxFmtValue(unk80, "txt_suject",
                                          p->mName.c_str(), 0);
                            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", name,
                                          unk294);
                        }
                    } else {
                        refreshHelpText();
                    }
                    unk298 = 7;
                    unk344 = 0.0f;
                }
            }
        }
    }
}

void CMenuArtsSelect::driveArtsGauge() {
    // Case-9 gauge driver: animate the parent arts gauge toward the party
    // gauge ratio; when it maxes out, either advance to the idle case 0xb or
    // rewind the anims and set the window text for the selected art.
    unk308 |= 0x2;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        f32 frameLimit = static_cast<f32>(unk9C->GetFrameSize()) - 1.0f;
        f32 v = frameLimit * actor->CActorParam_getArtsGaugeRatio();
        if (v != unk9C->GetFrame() || (unk308 & 0x4) != 0) {
            unk308 |= 0x1;
        } else {
            unk308 &= ~0x1;
        }
        unk9C->SetFrame(v);
        if (v >= frameLimit) {
            if (unk308 & 0x4) {
                unk29C = 0xb;
                unk308 &= ~0x3;
            } else {
                unk98->SetAnimationEnable(unk9C, false);
                unk98->SetAnimationEnable(unkA0, true);
                playUISound(0x9f);
                unkA0->SetFrame(0.0f);
                unk29C = 0xa;
                unk308 |= 0x3;
            }
        }

        // Talent-art readiness latch: the RC art param's gauge flag, the
        // sub-state flag bit 8 and the talent gate (art id 7) clear it.
        s32 flag = 0;
        cf::CArtsParam* rc = actor->CActorParam_getArtsSetBlock()->getArtsParamRC(2, 0);
        if (rc->unk74 != 0) {
            if (checkArtsFull(rc, actor, 0) & 0x100) flag = 1;
            if (actor->unk8C_3 == 7 && flag != 0 && checkTalentUse() == 0) {
                flag = 0;
            }
        }

        // The gauge glows once the talent art is ready; the pane keeps its alpha.
        CColorS10 back = PaneMatGetS16QuadByName(unk98, "pic_gage", 1);
        GXColorS10 color;
        color.a = back.a;
        color.b = 0;
        color.g = 0;
        color.r = 0;
        unk291 = 0;
        for (int i = 0; i < 8; i++) {
            if (unk289[i] != 0) flag = 0;
        }
        if (flag != 0) {
            color.r = 0x14;
            color.g = 0x58;
            color.b = 0xc6;
            color.a = back.a;
            unk291 = 1;
        }
        PaneMatSetS16QuadByName(unk98, "pic_gage", &color, 1);
        PaneMatSetS16QuadByName(unk98, "pic_gage01", &color, 1);
        unk308 &= ~0x4;
    }
}
void CMenuArtsSelect::driveTalentGauge() {
    // Case-0xb gauge driver (inverse of driveArtsGauge): while the gauge is
    // below the limit, rewind the anims and set the window text; once the
    // talent latch survives, set the highlight rect and replay the anims.
    unk308 &= ~0x3;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        f32 frameLimit = unk9C->GetFrameMax() - 1.0f;
        f32 v;
        v = frameLimit * actor->CActorParam_getArtsGaugeRatio();
        if (v < frameLimit) {
            unk98->SetAnimationEnable(unkA0, false);
            unk98->SetAnimationEnable(unk9C, true);
            unk29C = 0x9;
            CColorS10 back = PaneMatGetS16QuadByName(unk98, "pic_gage", 1);
            GXColorS10 color;
            color.a = back.a;
            color.b = 0;
            color.g = 0;
            color.r = 0;
            unk291 = 0;
            PaneMatSetS16QuadByName(unk98, "pic_gage",
                          &color, 1);
            PaneMatSetS16QuadByName(unk98, "pic_gage01",
                          &color, 1);
        } else {
            s32 flag = 0;
            cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
            cf::CArtsParam* rc = arts->getArtsParamRC(2, 0);
            if (rc->unk74 != 0) {
                if (checkArtsFull(rc, actor, 0) & 0x100) flag = 1;
                if (actor->unk8C_3 == 7 && flag != 0 && checkTalentUse() == 0) {
                    flag = 0;
                }
            }
            for (int i = 0; i < 8; i++) {
                if (unk289[i] != 0) flag = 0;
            }
            if (flag != 0) {
                unk308 |= 0x3;
                CColorS10 back = PaneMatGetS16QuadByName(unk98, "pic_gage", 1);
                GXColorS10 color;
                color.a = back.a;
                color.b = 0xc6;
                color.g = 0x58;
                color.r = 0x14;
                unk291 = 1;
                PaneMatSetS16QuadByName(unk98, "pic_gage",
                              &color, 1);
                PaneMatSetS16QuadByName(unk98, "pic_gage01",
                              &color, 1);
                unk98->SetAnimationEnable(unkA0, false);
                unk98->SetAnimationEnable(unk9C, true);
                unk9C->SetFrame(0.0f);
            }
        }
    }
}
// ---------------------------------------------------------------------------
// updateSlotGauge (us-80107718) -- per-slot arts gauge animation driver.
// Clears the slot's latch bits, then when the slot's art has a gauge
// (mCheckFlag) computes the target frame from the gauge ratio: ratio > 0
// rewinds the anim (stopping it if it was playing), ratio <= 0 starts the
// anim (playing the 0x9f SE once) with the frame frozen at 0. The final
// frame is written back to unkC4[index] and the latch bits are re-set
// depending on where the target frame lands vs the frame size / current
// frame.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::updateSlotGauge(s32 index) {
    u32 bitB = 1u << (index + 9);
    u32 bitA = 1u << index;
    u32 mask = bitA | bitB;
    unk318 &= ~mask;

    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(move);
    if (actor != NULL) {
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        cf::CArtsParam* info =
            getArtsParamAtCnt(arts, index);
        if (info->unk74 != 0) {
            f32 max = info->getArtsGaugeMax();
            f32 ratio;
            if (max) {
                max = info->getArtsGaugeMax();
                ratio = info->unk80 / max;
            } else {
                ratio = -1.0f;
            }

            f32 endFrame = static_cast<f32>(unkC4[index]->GetFrameSize()) -
                      1.0f;
            bool wasRunning = true;
            if (ratio > 0.0f) {
                f32 fs2 = static_cast<f32>(unkC4[index]->GetFrameSize());
                endFrame = endFrame - ratio * fs2;
                if (endFrame < 0.0f) endFrame = 0.0f;
                if (unk337[index] != 0) {
                    unk337[index] = 0;
                }
            } else {
                if (unk337[index] == 0) {
                    if (unk340 == 0) {
                        playUISound(0x9f);
                    }
                    unk337[index] = 1;
                    unkA4[index]->SetAnimationEnable(unkC4[index], false);
                    unkA4[index]->SetAnimationEnable(unkE4[index], true);
                    unkE4[index]->SetFrame(0.0f);
                    wasRunning = false;
                    unk2A0[index] = 0xa;
                    unk318 |= mask;
                }
            }

            f32 fs3 = static_cast<f32>(unkC4[index]->GetFrameSize());
            if (fs3 - 1.0f > endFrame) {
                unk318 |= bitA;
            }
            if (endFrame != unkC4[index]->GetFrame()) {
                unk318 |= bitB;
            } else if (wasRunning) {
                unk318 &= ~bitB;
            }
            unkC4[index]->SetFrame(endFrame);
        }
    }
}
// The slot's art is charged for its special effect.
static inline bool isArtsSpecialReady(s32 index) {
    if (index < 8) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (player != NULL) {
            cf::CfObjectActor* actor = MapFx_ResolveOwner(player);
            cf::CArtsParam* param = getArtsParamAtCnt(actor->CActorParam_getArtsSetBlock(), index);
            if (param->unk74 == 0) return false;
            if (checkArtsFull(param, actor, 0) & 0x100) return true;
        }
    }
    return false;
}
void CMenuArtsSelect::updateSlotHighlight(s32 index) {
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor == NULL) return;
    cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();

    if (isArtsSpecialReady(index)) {
        // Light the slot up.
        unk318 |= (1 << index) | (1 << (index + 9));
        CColorS10 back = PaneMatGetS16QuadByName(unkA4[index], "pic_gage", 1);
        GXColorS10 color;
        color.a = back.a;
        color.b = 0xc6;
        color.g = 0x58;
        color.r = 0x14;
        unk289[index] = 1;
        PaneMatSetS16QuadByName(unkA4[index], "pic_gage", &color, 1);
        PaneMatSetS16QuadByName(unkA4[index], "pic_gage01", &color, 1);
        unkC4[index]->SetFrame(0.0f);
    } else {
        // Turn the light off and show the recast gauge.
        if (unk318 & (1 << index)) {
            CColorS10 back = PaneMatGetS16QuadByName(unkA4[index], "pic_gage", 1);
            GXColorS10 color;
            color.a = back.a;
            color.b = 0;
            color.g = 0;
            color.r = 0;
            unk289[index] = 0;
            PaneMatSetS16QuadByName(unkA4[index], "pic_gage", &color, 1);
            PaneMatSetS16QuadByName(unkA4[index], "pic_gage01", &color, 1);
        }
        unk318 &= ~((1 << index) | (1 << (index + 9)));

        cf::CArtsParam* param = getArtsParamAtCnt(arts, index);
        f32 ratio;
        if (param->getArtsGaugeMax()) {
            ratio = param->unk80 / param->getArtsGaugeMax();
        } else {
            ratio = -1.0f;
        }
        f32 lastFrame = unkC4[index]->GetFrameSize() - 1.0f;
        if (ratio > 0.0f) {
            unk318 |= (1 << index) | (1 << (index + 9));
            unk2A0[index] = 9;
        } else {
            unkC4[index]->SetFrame(lastFrame);
        }
    }
}
// ---------------------------------------------------------------------------
// advanceSlotToggle (us-80107ca0) -- per-slot art-availability update.
// nextIdx wraps (i+1)%9; when the next slot's pane is available the slot's
// anims are rewound (SetAnimationEnable + frame reset) and unk310 bits are
// latched; otherwise the slot is disabled back to mode 0xc.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::advanceSlotToggle(s32 index) {
    s32 nextIdx;
    if (index == 8) {
        nextIdx = 0;
    } else {
        nextIdx = index + 1;
    }
    if (unk200[nextIdx]->IsVisible()) {
        unk310 |= 1 << index;
        unk310 &= ~(1 << (index + 9));
        if (checkSlotUsable(index) == 0) {
            unk104[index]->SetAnimationEnable(unk128[index], false);
            unk104[index]->SetAnimationEnable(unk14C[index], true);
            unk14C[index]->SetFrame(0.0f);
            unk2C0[index] = 0xf;
            unk310 |= (1 << index) | (1 << (index + 9));
        }
    } else {
        unk310 &= ~((1 << index) | (1 << (index + 9)));
        unk2C0[index] = 0xc;
    }
}
// pc_arts row of the member's talent art. Members 1, 4 and 12 have a second one
// while their gem row is set; member 8's follows the type of the equipped arms.
static inline u32 getTalentArtId(u16 memberId) {
    u32 code = 0;
    switch (memberId) {
    case 1:
        if (CtrlObjectParam_GetCharEntry(1)->getCurrentRowKey() == 0) {
            code = 1;
        } else {
            code = 2;
        }
        break;
    case 2:
        code = 0x13;
        break;
    case 3:
        code = 0x24;
        break;
    case 4:
    case 0xc:
        if (CtrlObjectParam_GetCharEntry(memberId)->getCurrentRowKey() == 0) {
            code = 0x29;
        } else {
            code = 0x98;
        }
        break;
    case 5:
        code = 0x3d;
        break;
    case 6:
        code = 0x4f;
        break;
    case 7:
        code = 0x60;
        break;
    case 8: {
        s16 id = CtrlObjectParam_GetCharEntry(8)->equip.items[4];
        if (id == -1) {
            code = 0x77;
            break;
        }
        CItemData* rec = CItem_kindPtr(8, id);
        if (rec == NULL || rec->field_00 == 0) {
            code = 0x77;
            break;
        }
        const BdatHeader* equipList = cf::CfBdat::spItmEquipListFileData;
        switch (BdatGetU8Direct(equipList, "arm_type", BdatGetItemId(rec->field_00 >> 20))) {
        case 4:  code = 0x77; break;
        case 5:  code = 0x78; break;
        case 6:  code = 0x79; break;
        case 7:  code = 0x7a; break;
        case 8:  code = 0x7b; break;
        case 9:  code = 0x7c; break;
        case 10: code = 0x7d; break;
        case 11: code = 0x7e; break;
        case 12: code = 0x7f; break;
        default: code = 0x77; break;
        }
        break;
    }
    }
    return code;
}

// ---------------------------------------------------------------------------
// refreshHelpText (us-80107dc8) -- refresh the arts name/help text panes.
// The player actor's mode u16 (unk8C_3) selects a result code (0 = clear
// text, small codes = fixed ids, 8 probes the item record table for a
// category byte); non-zero results are formatted into the two text panes.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::refreshHelpText() {
    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(move);

    if (actor != NULL) {
        u32 code = getTalentArtId(actor->unk8C_3);
        if (code != 0) {
            BdatGetU16ByTableKey("pc_arts", "name", code);
            char* nameStr = BdatTouchStringCell("pc_arts", "name", code);
            char* helpStr = BdatTouchStringCell("pc_arts", "help", code);
            LayoutSetTextBoxFmtValue(unk80, "txt_suject", nameStr, 0);
            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", helpStr, unk294);
        } else {
            LayoutSetTextBoxFmtValue(unk80, "txt_suject", NULL, 0);
            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", NULL, unk294);
        }
    } else {
        LayoutSetTextBoxFmtValue(unk80, "txt_suject", NULL, 0);
        LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", NULL, unk294);
    }
}

// ---------------------------------------------------------------------------
// refreshPaneTextures (us-80108068) -- set the arts/gauge texture panes.
// Name and gauge ids come either from the rodata per-mode tables (indexed by
// unk328) or, in render-mode 4, from the same switch as refreshHelpText plus two
// table lookups. Each id resolves through MakeTplNameSysFile to a texture name.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::refreshPaneTextures() {
    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);

    if (move == NULL) {
        return;
    }

    // System texture ids per talent slot mode (mode 4 takes both from the art).
    u16 iconIds[8] = {0x8c, 0x8d, 0x8e, 0x8f, 0x8c, 0x8c, 0x8c, 0x8c};
    u16 iconBaseIds[8] = {0x88, 0x89, 0x8a, 0x8b, 0x7d, 0x7d, 0x7d, 0x7d};
    u16 iconId = iconIds[unk328];
    u16 iconBaseId = iconBaseIds[unk328];

    if (unk328 == 4) {
        u32 code = getTalentArtId(move->unk8C_3);
        iconBaseId = BdatGetU16ByTableKey("pc_arts", "icon_base", code);
        iconId = BdatGetU16ByTableKey("pc_arts", "icon", code);
    }

    if (iconBaseId != 0) {
        void* tex = UIBattleFindElemTimg(MakeTplNameSysFile(iconBaseId));
        if (tex != NULL) {
            PaneSetTexPaletteByName(unk80, "pic_arts00", (TPLPalette*)tex);
        }
    }
    if (iconId != 0) {
        char* name = MakeTplNameSysFile(iconId);
        void* tex;
        if (unk328 == 4) {
            tex = UIBattleFindPartyTimg(name);
        } else {
            tex = UIBattleFindSysTimg(name);
        }
        if (tex != NULL) {
            PaneSetTexPaletteByName(unk80, "pic_icon00", (TPLPalette*)tex);
        }
    }
}
// ---------------------------------------------------------------------------
// shouldStayOpen (us-80108334) -- arts-select open gate.
// Returns 1 while the menu may stay open: the event-flag probe returns 0, the
// party is not in a battle-commit state, and the current actor's arts/move
// sub-state has not finished animating out. Otherwise falls back to the
// unk334/unk336 latch bytes.
// ---------------------------------------------------------------------------
int CMenuArtsSelect::shouldStayOpen() {

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000) != 0) return 1;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        if (actor->hasActorStatus(0x803) == 0) {
            cf::CActParamAnimGame* subObj = actor->mTarget[0];
            if (subObj != NULL && (subObj->field530 & 1)) return 1;
            int ret = actor->CObjectParam_getSelfObjectId();
            if (ret == 0) return 1;
            cf::CfObject* src = findObjectById((int)ret);
            if (src == NULL) return 1;
            if ((src->unk64 & 0x4) == 0) return 1;
        }
    }
    if (unk334 != 0) return 1;
    return unk336;
}

int CMenuArtsSelect::isSlotAvailable(s32 index) {
    // Nonzero when the slot is shown as unavailable.
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor == NULL) return 0;

    if (actor->mTarget[0] != NULL && actor->mTarget[0]->field4C0 != 0) return 1;
    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() && (actor->ring.unk4 & 0x2)) return 1;

    if (index < 8) {
        if (actor->CObjectParam_getSelfObjectId() == 0) {
            u32 state = *actor->CActorState::unk4->getStateData();
            return testActorStatus(actor, &state, 0x803);
        }
        cf::CArtsParam* param = getArtsParamAtCnt(actor->CActorParam_getArtsSetBlock(), index);
        if (param->unk74 == 0) return 0;
        if (checkArtsFull(param, actor, 0) & 0x20) return 1;
    } else if (unk328 == 2) {
        int targetId = actor->CObjectParam_getSelfObjectId();
        if (targetId != 0) {
            cf::CfObject* target = findObjectById(targetId);
            if (target != NULL) {
                // Too far from the target: 30 m for a large one, 25 m otherwise.
                ml::CVec3 diff = *actor->CfObject_getPosVector() - *target->CfObject_getPosVector();
                if (target->unk64 & 0x8000000) {
                    if (diff.lenSq() > 900.0f) return 1;
                } else {
                    if (diff.lenSq() > 625.0f) return 1;
                }
            }
        }
    } else if (unk328 == 4) {
        if (actor->CObjectParam_getSelfObjectId() == 0) return 0;
        cf::CArtsParam* param = actor->CActorParam_getArtsSetBlock()->getArtsParamRC(2, 0);
        if (param->unk74 == 0) return 0;
        if (checkArtsFull(param, actor, 0) & 0x20) return 1;
        if (actor->unk8C_3 == 7 && !checkTalentUse()) return 1;
    }
    return 0;
}
int CMenuArtsSelect::checkSlotUsable(s32 index) {
    // Nonzero when the slot cannot be used right now.
    if (getUnk80664658()->mFlags & 0x10000) return 1;

    if (index < 8) {
        cf::CArtsParam* param;
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != NULL) {
            param = getArtsParamAtCnt(actor->CActorParam_getArtsSetBlock(), index);
            if (param->unk74 == 0) return 1;
            if (checkArtsFull(param, actor, 0) & 0xd0) return 1;
            if (actor->mTarget[0] != NULL) {
                u32 flags = actor->mTarget[0]->field4EC;
                if ((flags & 0x2) || (flags & 0x100000)) return 1;
            }
            if (unk31C == 1 && hasArtsGauge(param)) return 1;
            if (cf::CBattleManager::getInstance()->mChain.isValidChain(actor, 0)) return 1;
            if (cf::CBattleManager::getInstance()->unk20C8.Tmr_GateArts(actor, 0, index)) return 1;

            int targetId = actor->CObjectParam_getSelfObjectId();
            if (targetId != 0) {
                cf::CfObject* object = findObjectById(targetId);
                if (object != NULL) {
                    cf::CfObjectActor* target = MapFx_ResolveOwner(object);
                    if (target != NULL && (target->unk3374 & 0x800000)) return 1;
                }
            }
        }
    } else {
        // The talent slot.
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != NULL) {
            if (unk328 == 4) {
                cf::CArtsParam* param = actor->CActorParam_getArtsSetBlock()->getArtsParamRC(2, 0);
                if (param->unk74 == 0) return 1;
                if (checkArtsFull(param, actor, 0) & 0xc0) return 1;
            }
            if (actor->mTarget[0] != NULL) {
                u32 flags = actor->mTarget[0]->field4EC;
                if ((flags & 0x2) || (flags & 0x100000)) return 1;
            }
            if (cf::CBattleManager::getInstance()->mChain.isValidChain(actor, 1)) return 1;
            cf::CChainState& chainState = cf::CBattleManager::getInstance()->unk20C8;
            if (chainState.Tmr_GateArts(actor, 1, 0)) return 1;

            if (unk328 != 1) {
                int targetId = actor->CObjectParam_getSelfObjectId();
                if (targetId != 0) {
                    cf::CfObject* object = findObjectById(targetId);
                    if (object != NULL) {
                        cf::CfObjectActor* target = MapFx_ResolveOwner(object);
                        if (target != NULL && (target->unk3374 & 0x800000)) return 1;
                    }
                }
                if (unk328 == 2) {
                    bool locked = !CtrlRemote_TouchBitByArg(0x3359);
                    if (locked) return 1;
                }
                if (unk328 == 3) {
                    bool locked = !CtrlRemote_TouchBitByArg(0x3357);
                    if (locked) return 1;
                    u32 state = *actor->CActorState::unk4->getStateData();
                    if (testActorStatus(actor, &state, 0xb)) return 1;
                }
            } else {
                if (chainState.field_0 != 0) return 1;
                if (actor->CBattleState_isStatusActive(0x9) || actor->CBattleState_isStatusActive(0xf) ||
                    actor->CBattleState_isStatusActive(0x10) || actor->CBattleState_isStatusActive(0xb)) {
                    return 1;
                }
                if (actor->CBattleState_isStatusActive(0xeb) || actor->CBattleState_isStatusActive(0xf8) ||
                    actor->CBattleState_isStatusActive(0xef) || actor->CBattleState_isStatusActive(0xf0) ||
                    actor->CBattleState_isStatusActive(0xf1)) {
                    return 1;
                }
            }
        }

        if (unk328 == 3) {
            cf::CChain& chain = cf::CBattleManager::getInstance()->mChain;
            if (cf::CBattleManager::getInstance()->unk194.gaugeValue != 300 || !chain.CheckActivateReady(0)) {
                return 1;
            }
        }
    }
    return 0;
}
void CMenuArtsSelect::updateSlotStates() {
    const char* name;
    const char* help;
    // Arts-select per-frame availability sweep. For each of the 8 regular art
    // slots: when the menu is open (unk298 >= 2) and the player's arts list
    // matches (art id in [3,10] for the first adopt, then any slot), adopt the
    // slot (set unk340, refresh name/help, rewind the anims) or the talent
    // page (unk324 = 4). The loop tail syncs the three per-slot panes' flags
    // from the art's stock count (u16 at +0x72) and latches unk308 bit 0x20.
    unk308 &= ~0x20;

    cf::CfObjectActor* actor = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
    cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();

    for (u8 i = 0; i < 8; i++) {
        cf::CArtsParam* param = getArtsParamAtCnt(arts, i);
        u32 artId = param->unk28;
        if (unk298 >= 2 && actor->unk8C_3 == 1 && artId != 0) {
            if (unk340 == 0) {
                if (3 <= artId && artId <= 10) {
                    unk340 = static_cast<u16>(artId);
                    if (unk324 == 4) {
                        if (unk328 == 4) {
                            refreshHelpText();
                        } else {
                            name = BdatTouchStringCell("MNU_battle",
                                                        "name", sModeTextIds[unk328]);
                            help = BdatTouchStringCell("MNU_battle",
                                                        "help", sModeTextIds[unk328]);
                            LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help,
                                          unk294);
                        }
                    } else {
                        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                        if (player != NULL) {
                            cf::CArtsSet* playerArts = player->CActorParam_getArtsSetBlock();
                            s32 index = unk324;
                            if (index > 4) index--;
                            cf::CArtsParam* param = getArtsParamAtCnt(playerArts, index);
                            help = param->getHelpText();
                            LayoutSetTextBoxFmtValue(unk80, "txt_suject",
                                          param->mName.c_str(), 0);
                            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help,
                                          unk294);
                        }
                    }
                    if (EneSt_GetSingleton() != NULL) {
                        EneSt_GetSingleton()->selectCursor.reset();
                    }
                    if (BpsStateSingletonToInt() != NULL) {
                        BpsStateSingletonToInt()->mCursor.reset();
                    }
                    unk8C->GetRootPane()->SetVisible(true);
                    unk298 = 2;
                    unk8C->SetAnimationEnable(unk90, false);
                    unk8C->SetAnimationEnable(unk94, true);
                    unk94->SetFrame(0.0f);
                    unk8C->Animate(0);
                }
            } else if (!(3 <= artId && artId <= 10)) {
                if (EneSt_GetSingleton() != NULL) {
                    EneSt_GetSingleton()->selectCursor.reset();
                }
                if (BpsStateSingletonToInt() != NULL) {
                    BpsStateSingletonToInt()->mCursor.reset();
                }
                unk8C->GetRootPane()->SetVisible(true);
                unk8C->SetAnimationEnable(unk90, false);
                unk8C->SetAnimationEnable(unk94, true);
                unk94->SetFrame(0.0f);
                unk8C->Animate(0);
                unk340 = 0;
                unk324 = 4;
                placeCursor(unk8C->GetRootPane()->FindPaneByName("nul_arts00", true));
                if (unk328 == 4) {
                    refreshHelpText();
                } else {
                    name = BdatTouchStringCell("MNU_battle",
                                                "name", sModeTextIds[unk328]);
                    help = BdatTouchStringCell("MNU_battle",
                                                "help", sModeTextIds[unk328]);
                    LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                    LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help,
                                  unk294);
                }
                unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
                unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
            }
        }

        // Show the slot's icon panes while it holds an art (entry 0 is the talent slot's).
        bool b = param->unk72;
        unk200[i + 1]->SetVisible(b);
        unk224[i + 1]->SetVisible(b);
        unk248[i + 1]->SetVisible(b);
        if (b) {
            if (!((1 << (i + 8)) & unk308)) {
                unk308 = (unk308 | (1 << (i + 8))) | 0x20;
            }
            char* tex = MakeTplNameSysFile(param->unk74);
            TPLPalette* res = static_cast<TPLPalette*>(UIBattleFindElemTimg(tex));
            if (res != NULL) {
                PaneSetTexPalette(unk200[i + 1], res);
            }
            tex = MakeTplNameSysFile(param->unk72);
            res = static_cast<TPLPalette*>(UIBattleFindPartyTimg(tex));
            if (res != NULL) {
                PaneSetTexPalette(unk224[i + 1], res);
            }
        } else {
            if ((1 << (i + 8)) & unk308) {
                unk308 = (unk308 & ~(1 << (i + 8))) | 0x20;
            }
        }
    }
}
// ---------------------------------------------------------------------------
// checkArtUsable (us-801091b8) -- arts-use gate for non-talent slots.
// Rejects the talent slot (unk324==4), the talent art id (0xeb + id 0x16),
// and any art while the battle/commit conditions are mid-flight (battle mode
// 1..24, party gauge drained, or a pending skill action); then requires the
// art's gauge ratio (current/max) to be positive.
// ---------------------------------------------------------------------------
int CMenuArtsSelect::checkArtUsable() {
    s32 idx = unk324;
    if (idx == 4) return 0;
    if (idx >= 4) idx--;

    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        cf::CArtsParam* p = getArtsParamAtCnt(actor->CActorParam_getArtsSetBlock(),
                              idx);
        if (actor->CBattleState_isStatusActive(0xeb) != 0 && p->unk28 == 0x16) {
            return 0;
        }

        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        if (p->unk48 != 0 && actor->unk1528 != 0) {
            s32 battle;
            if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) {
                battle = 1;
            } else {
                u8 mode = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
                s32 inRange = 0;
                if (1 <= mode) {
                    if (mode <= 24) inRange = 1;
                }
                if (inRange) {
                    battle = 1;
                } else {
                    cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
                    cf::CfObjectActor* a2 = static_cast<cf::CfObjectActor*>(pl);
                    if (a2 != NULL &&
                        a2->CActorParam_getHp() <=
                            0.0f) {
                        battle = 1;
                    } else {
                        battle = 0;
                    }
                }
            }
            if (!battle && bm->unk20C8.field_0 == 0 && p->unk28 != 0x53 &&
                p->unk48 == actor->unk1528) {
                return 0;
            }
        }

        f32 max = p->getArtsGaugeMax();
        f32 ratio;
        if (max) {
            max = p->getArtsGaugeMax();
            ratio = p->unk80 / max;
        } else {
            ratio = -1.0f;
        }
        if (ratio > 0.0f) return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// checkTalentUse (us-801093b4) -- use/confirm gate for the talent-art slot.
// Allowed only when both the main FSM (unk324) and the talent page (unk328)
// select slot 4, the player's art-id is 7, and its sub-object state passes.
// ---------------------------------------------------------------------------
int CMenuArtsSelect::checkTalentUse() {
    if (unk324 != 4 || unk328 != 4) return 1;
    cf::CfObjectPc* actor = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        if ((u8)actor->unk8C_3 != 7) return 1;
        cf::CActParamAnimGame* sub = actor->mTarget[0];
        if (sub == NULL) return 0;
        int v = countActiveSlots();
        if (sub->pushYawToLink() != 0) {
            if (v > 1) return 1;
        } else {
            if (v > 0) return 1;
        }
    }
    return 0;
}
// ---------------------------------------------------------------------------
// bindEntryPanes (us-8010947c) -- bind per-slot panes.
// The 9 slot triples (unk200/unk224/unk248) come from printf-formatted pane
// names (formats at +0x2c4/+0x2d1/+0x2de); the 7 visibility-flag group panes
// (unk26C) use the fixed names at +0x2ea..+0x322 and the two text panes.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::bindEntryPanes() {
    char buf[0x28];
    for (s32 i = 0; i < 9; i++) {
        sprintf(buf, "pic_arts%02d", i);
        unk200[i] = unk80->GetRootPane()->FindPaneByName(buf, true);
        sprintf(buf, "pic_icon%02d", i);
        unk224[i] = unk80->GetRootPane()->FindPaneByName(buf, true);
        sprintf(buf, "pic_ref%02d", i);
        unk248[i] = unk80->GetRootPane()->FindPaneByName(buf, true);
    }
    unk26C[0] = unk80->GetRootPane()->FindPaneByName("pic_messwin00", true);
    unk26C[1] = unk80->GetRootPane()->FindPaneByName("pic_messwin01", true);
    unk26C[2] = unk80->GetRootPane()->FindPaneByName("pic_messwin02", true);
    unk26C[3] = unk80->GetRootPane()->FindPaneByName("pic_messwin03", true);
    unk26C[4] = unk80->GetRootPane()->FindPaneByName("pic_messwin04", true);
    unk26C[5] = unk80->GetRootPane()->FindPaneByName("txt_suject", true);
    unk26C[6] = unk80->GetRootPane()->FindPaneByName("txt_helpmess", true);
}

