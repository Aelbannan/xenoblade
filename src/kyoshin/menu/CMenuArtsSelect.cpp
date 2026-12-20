#define CTTASK_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR

// CTaskGame.hpp must come first: its line-10 `extern "C"` declaration of
// CTaskGame_setLoadScreen must precede the plain C++ declaration pulled in by
// CMenuArtsSelect.hpp (monolib/scn.hpp -> CScnNw4r.hpp -> functions.hpp);
// MWCC rejects the reverse order (10505 illegal overloading).
//
// CTaskGame.hpp:571 also declares gmGameFlags non-volatile, which
// conflicts with the volatile declaration in CfObjectMove.hpp (reached via
// the CBattleManager.hpp include below). Rename that CTaskGame.hpp copy out
// of the way (same scheme as CMenuKizunaTalk.hpp's BdatGetU8Direct rename).
// (CTaskGame_openVision now has a single unified decl.)
// The battle-manager singleton getter has ONE canonical declaration in
// kyoshin/cf/CBattleManager.hpp; no rename guards are needed anymore.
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

// (UIBattleFindElemTimg/UIBattleFindPartyTimg: single extern "C" decls now live on
// CUIBattleManager.hpp - no guard needed.)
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

// 12-byte rodata id table copied by value into handleConfirm locals.
struct ArtsSelEnumIds {
    u32 id[3];
};


const ArtsSelectTutorialLayout artsSelectTutorialLayout = {
    {-214, -164, -114, -64, 0, 64, 114, 164, 214, 0},
    {-154, -154, -154, -154, -146, -154, -154, -154, -154, 0},
    {0.8f, 0.8f, 0.8f, 0.8f, 0.9f, 0.8f, 0.8f, 0.8f, 0.8f},
};
const s16 artsSelectModeTable[6] = {1, 2, 3, 4, 1, 0};
const u32 artsSelectEnumIds[4] = {0x10, 0x100000, 0x200000, 0};
const ArtsModeIds artsSelectNameIds = {
    {0x8c, 0x8d, 0x8e, 0x8f, 0x8c, 0x8c, 0x8c, 0x8c},
};
const ArtsModeIds artsSelectGaugeIds = {
    {0x88, 0x89, 0x8a, 0x8b, 0x7d, 0x7d, 0x7d, 0x7d},
};


#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
extern char lbl_eu_80661E08[8];  // sdata: empty-name fallback (fixed size keeps @sda21)



// Retail C-linkage import (unmangled; owner monolib CScnCameraMan.cpp).
extern "C" void CamMan_ProjectToScreen(f32* out, void* pose, nw4r::math::VEC3* pos);
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/menu/CMenuPTGauge.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/menu/CMenuSelectShop.hpp"
int UIBattleGetFlagE8();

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
    lbl_eu_80663F24 = NULL;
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

void CMenuArtsSelect::Init() {
    // Table pointers declared once: MWCC pins them in persistent registers
    // (retail r26/r29/r28) for the whole function.
    // Position/scale tables live for the whole function (retail pins them in
    // r26/r29/r28); every helper block derives its lookups from them.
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
        IDeviceFontInfo* fontObj = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, unk80));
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

    // Table pointers stay live from here to the last layout group (retail
    // pins them in r26/r29/r28).
    const s16* posX = artsSelectTutorialLayout.posX;
    const s16* posY = artsSelectTutorialLayout.posY;
    const f32* scale = artsSelectTutorialLayout.scale;

    buildLayout(&unk8C, mAccessor, "mf15_arts22_cursor.brlyt");
    bindLayoutAnimTransform(unk8C, &unk90, mAccessor, "mf15_arts22_cursor_on.brlan");
    bindLayoutAnimTransform(unk8C, &unk94, mAccessor, "mf15_arts22_cursor_roop.brlan");

    {
        nw4r::lyt::Pane* pane = unk8C->GetRootPane()->FindPaneByName("nul_arts00", true);
        nw4r::math::VEC3 trans = pane->GetTranslate();
        trans.x = static_cast<f32>(posX[unk324]);
        trans.y = static_cast<f32>(posY[unk324]);
        pane->SetTranslate(trans);
        f32 s = scale[unk324];
        pane->SetScale(nw4r::math::VEC2(s, s));
    }
    unk8C->GetRootPane()->SetVisible(false);

    unk8C->SetAnimationEnable(unk90, false);
    unk8C->SetAnimationEnable(unk94, true);
    unk8C->Animate(0);

    buildLayout(&unk98, mAccessor, "mf15_arts26_effect_gage.brlyt");
    bindLayoutAnimTransform(unk98, &unk9C, mAccessor, "mf15_arts26_effect_gage_full.brlan");
    bindLayoutAnimTransform(unk98, &unkA0, mAccessor, "mf15_arts26_effect_gage_full_in.brlan");

    {
        nw4r::lyt::Pane* pane = unk98->GetRootPane()->FindPaneByName("nul_gage", true);
        nw4r::math::VEC3 trans = pane->GetTranslate();
        trans.x = static_cast<f32>(posX[4]);
        trans.y = static_cast<f32>(posY[4]);
        pane->SetTranslate(trans);
        f32 s = scale[4];
        pane->SetScale(nw4r::math::VEC2(s, s));
    }

    unk98->SetAnimationEnable(unkA0, false);
    unk98->SetAnimationEnable(unk9C, true);
    unk9C->SetFrame(0.0f);
    unk98->Animate(0);

    // Per-slot layouts: retail re-finds the pane for each of
    // Get/SetTranslate and SetScale (three virtual FindPaneByName calls).
    for (s32 i = 0; i < 8; i++) {
        buildLayout(&unkA4[i], mAccessor, "mf15_arts26_effect_gage.brlyt");
        bindLayoutAnimTransform(unkA4[i], &unkC4[i], mAccessor, "mf15_arts26_effect_gage_full.brlan");
        bindLayoutAnimTransform(unkA4[i], &unkE4[i], mAccessor, "mf15_arts26_effect_gage_full_in.brlan");

        nw4r::math::VEC3 trans =
            unkA4[i]->GetRootPane()->FindPaneByName("nul_gage", true)->GetTranslate();
        s32 lookupIdx = (i < 4) ? i : (i + 1);
        trans.x = static_cast<f32>(posX[lookupIdx]);
        trans.y = static_cast<f32>(posY[lookupIdx]);
        unkA4[i]->GetRootPane()->FindPaneByName("nul_gage", true)->SetTranslate(trans);
        f32 s = scale[lookupIdx];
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
        s32 lookupIdx = (i == 8) ? 4 : ((i < 4) ? i : (i + 1));
        trans.x = static_cast<f32>(posX[lookupIdx]);
        trans.y = static_cast<f32>(posY[lookupIdx]);
        unk104[i]->GetRootPane()->FindPaneByName("nul_lock", true)->SetTranslate(trans);
        f32 s = scale[lookupIdx];
        unk104[i]->GetRootPane()->FindPaneByName("nul_lock", true)->SetScale(nw4r::math::VEC2(s, s));

        unk104[i]->SetAnimationEnable(unk14C[i], false);
        unk104[i]->SetAnimationEnable(unk128[i], true);
        unk128[i]->SetFrame(0.0f);
        unk104[i]->Animate(0);
    }

    unk310 = 0;

    for (s32 i = 0; i < 9; i++) {
        buildLayout(&unk170[i], mAccessor, "mf15_arts29_effect_range.brlyt");
        bindLayoutAnimTransform(unk170[i], &unk194[i], mAccessor, "mf15_arts29_effect_range_in.brlan");

        unk170[i]->SetAnimationEnable(unk194[i], true);
        unk194[i]->SetFrame(0.0f);
        unk170[i]->Animate(0);

        nw4r::math::VEC3 trans =
            unk170[i]->GetRootPane()->FindPaneByName("nul_range", true)->GetTranslate();
        s32 lookupIdx = (i == 8) ? 4 : ((i < 4) ? i : (i + 1));
        trans.x = static_cast<f32>(posX[lookupIdx]);
        trans.y = static_cast<f32>(posY[lookupIdx]);
        unk170[i]->GetRootPane()->FindPaneByName("nul_range", true)->SetTranslate(trans);
        f32 s = scale[lookupIdx];
        unk170[i]->GetRootPane()->FindPaneByName("nul_range", true)->SetScale(nw4r::math::VEC2(s, s));
    }

    unk314 = 0;

    for (s32 i = 0; i < 9; i++) {
        buildLayout(&unk1B8[i], mAccessor, "mf15_arts25_effect_kizuna.brlyt");
        bindLayoutAnimTransform(unk1B8[i], &unk1DC[i], mAccessor, "mf15_arts25_effect_kizuna_in_out.brlan");

        nw4r::math::VEC3 trans =
            unk1B8[i]->GetRootPane()->FindPaneByName("nul_kizuna", true)->GetTranslate();
        s32 lookupIdx = (i == 8) ? 4 : ((i < 4) ? i : (i + 1));
        trans.x = static_cast<f32>(posX[lookupIdx]);
        trans.y = static_cast<f32>(posY[lookupIdx]);
        unk1B8[i]->GetRootPane()->FindPaneByName("nul_kizuna", true)->SetTranslate(trans);
        f32 s = scale[lookupIdx];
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
    // Retail clears lbl_eu_80663F24 (not a mangled spInstance).
    if (lbl_eu_80663F24 != NULL) {
        lbl_eu_80663F24->mFieldB0 = NULL;
        lbl_eu_80663F24->mFlags68 |= 0x40u;
        lbl_eu_80663F24 = NULL;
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

    lbl_eu_80663F20 = NULL;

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
    // NV shift base kept live across the function; occupies the one
    // callee-saved slot below `this` so savegpr starts at r20 like retail.
    u32 one = 1;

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

    if (gmGameFlags & 0xAFA40000u) {
        return;
    }
    if (cf::CfGameManager::isSceneLoading()) {
        return;
    }
    if (ShopSel_GetSingleton()) {
        return;
    }
    if (getQuestWindow()) {
        return;
    }
    if (CSysWinBuff::getInstance() != NULL) {
        return;
    }
    if (EneSt_GetSingleton() == NULL) {
        return;
    }
    if (BpsStateSingletonToInt() == NULL) {
        return;
    }

    updateSlotStates();

    {
        bool visible = GetSysStateFlag21() != 0;
        unk26C[0]->SetVisible(visible);
        unk26C[1]->SetVisible(visible);
        unk26C[2]->SetVisible(visible);
        unk26C[3]->SetVisible(visible);
        unk26C[4]->SetVisible(visible);
        unk26C[5]->SetVisible(visible);
        unk26C[6]->SetVisible(visible);
    }

    if (unk298 >= 2) {
        // Single-register idiom: retail does mr rN,r3 / subi rN,rN,0x3e9c.
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != NULL) {
            cf::CObjectState* sub = actor->CActorState::unk4;
            u32* pVal = sub->getStateData();
            int localVal = pVal[0];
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

    switch (static_cast<s32>(unk298)) {
    case 0:
        unk308 |= 0x10u;
        if (UIBattleGetFlagE8() != 0) {
            refreshPaneTextures();
            playUISound(0x42);
            unk298 = 1;
        }
        break;
    case 1:
        unk308 |= 0x10u;
        if (advanceAnimTransform(unk84, 1.0f) != 0) {
            nw4r::lyt::Pane* rootPane8C = unk8C->GetRootPane();
            rootPane8C->SetVisible(true);
            char* nameStr =
                BdatTouchStringCell("MNU_battle", "name", 1);
            char* helpStr =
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
        unk308 |= 0x90u;
        if (advanceAnimTransform(unk88, 1.0f) != 0) {
            unk54 = 1;
        }
        if (unk308 & 0x2u) {
            // MWCC inlines GetRootPane / GetFrame / SetTranslate here.
            f32 frame = unk88->GetFrame();
            unk98->GetRootPane()->SetTranslate(nw4r::math::VEC3(
                0.0f, -80.0f * frame, 0.0f));
            unk308 |= 0x1u;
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
        this->advanceConfirmState();
        break;
    default:
        break;
    }

    if (unk298 != 0) {
        // Single-register idiom: retail does mr rN,r3 / subi rN,rN,0x3e9c.
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor != NULL) {
            if (unk298 >= 2 && !(unk308 & 0x80u)) {
                if (unk328 == 4) {
                    switch (static_cast<s32>(unk29C)) {
                    case 9:
                        driveArtsGauge();
                        break;
                    case 10:
                        unk308 |= 0x3u;
                        if (advanceAnimTransform(unkA0, 1.0f) != 0) {
                            unk29C = 0xb;
                        }
                        break;
                    case 11:
                        driveTalentGauge();
                        break;
                    default:
                        break;
                    }
                }

                f32 zeroF = 0.0f;
                for (s32 i = 0; i < 8; i++) {
                    switch (static_cast<s32>(unk2A0[i])) {
                    case 9:
                        updateSlotGauge(i);
                        break;
                    case 10: {
                        unk318 |= (one << i) | (one << (i + 9));
                        cf::CfGameManager::getPlayer(0);
                        cf::CfObjectActor* skillSrc = MapFx_ResolveOwner(NULL);
                        int ready = 0;
                        if (skillSrc != NULL) {
                            cf::CArtsSet* set = skillSrc->CActorParam_getArtsSet();
                            if (set->unk0 != 0) {
                                ready = 1;
                            }
                        }
                        cf::CArtsSet* skill = skillSrc->CActorParam_getArtsSetBlock();
                        cf::CArtsParam* infoRaw = getArtsParamAtCnt(skill, i);
                        if (ready == 0) {
                            cf::CArtsParam* info = infoRaw;
                            if (info->unk74 != 0) {
                                f32 denom = infoRaw->getArtsGaugeMax();
                                f32 ratio;
                                if (denom != zeroF) {
                                    denom = infoRaw->getArtsGaugeMax();
                                    ratio = info->unk80 / denom;
                                } else {
                                    ratio = -1.0f;
                                }
                                if (ratio > zeroF) {
                                    ready = 1;
                                }
                            }
                        }
                        if (advanceAnimTransform(unkE4[i], 1.0f) != 0 ||
                            ready != 0) {
                            unk2A0[i] = 0xb;
                            unkA4[i]->SetAnimationEnable(unkE4[i], false);
                            unkA4[i]->SetAnimationEnable(unkC4[i], true);
                        }
                        break;
                    }
                    case 11:
                        updateSlotHighlight(i);
                        break;
                    default:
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

        if (unk298 >= 2 && !(unk308 & 0x80u)) {
            for (s32 i = 0; i < 9; i++) {
                switch (static_cast<s32>(unk2C0[i])) {
                case 0xc: {
                    s32 nextIdx = (i >= 8) ? 0 : (i + 1);
                    u32 mask = (one << i) | (one << (i + 9));
                    unk310 &= ~mask;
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
                    s32 nextIdx = (i >= 8) ? 0 : (i + 1);
                    if (unk200[nextIdx]->IsVisible()) {
                        unk310 |= (one << i) | (one << (i + 9));
                        if (advanceAnimTransform(unk128[i], 1.0f) != 0) {
                            unk2C0[i] = 0xe;
                        }
                    } else {
                        unk310 &= ~((one << i) | (one << (i + 9)));
                        unk2C0[i] = 0xc;
                    }
                    break;
                }
                case 0xe:
                    this->advanceSlotToggle(i);
                    break;
                case 0xf:
                    unk310 |= (one << i) | (one << (i + 9));
                    if (advanceAnimTransform(unk14C[i], 1.0f) != 0) {
                        unk2C0[i] = 0xc;
                    }
                    break;
                default:
                    break;
                }

                switch (static_cast<s32>(unk2E4[i])) {
                case 0x10:
                    unk314 &= ~((one << i) | (one << (i + 9)));
                    if (isSlotAvailable(i) != 0) {
                        unk2E4[i] = 0x11;
                    }
                    break;
                case 0x11:
                    unk314 |= (one << i) | (one << (i + 9));
                    if (advanceAnimTransform(unk194[i], 1.0f) != 0) {
                        unk2E4[i] = 0x12;
                    }
                    break;
                case 0x12:
                    unk314 = (unk314 | (one << i)) & ~(one << (i + 9));
                    if (isSlotAvailable(i) == 0) {
                        unk2E4[i] = 0x13;
                    }
                    break;
                case 0x13:
                    unk314 |= (one << i) | (one << (i + 9));
                    if (AnimRewindFrame(unk194[i],
                                      1.0f) != 0) {
                        unk2E4[i] = 0x10;
                    }
                    break;
                default:
                    break;
                }
            }
        }

        for (s32 i = 0; i < 9; i++) {
            if (advanceAnimTransform(unk1DC[i], 1.0f) != 0) {
                unk30C = static_cast<u16>(unk30C & ~static_cast<u16>(one << i));
            } else {
                unk30C = static_cast<u16>(unk30C | static_cast<u16>(one << i));
            }
        }
    }

    if (unk308 & 0x30u) {
        unk80->Animate(0);
    }
    unk8C->Animate(0);
    if (unk308 & 0x1u) {
        unk98->Animate(0);
    }

    {
        s32 i = 0;
        do {
            if (i < 8) {
                if (unk318 & (one << (i + 9))) {
                    unkA4[i]->Animate(0);
                }
            }
            u32 bit9 = one << (i + 9);
            if (unk310 & bit9) {
                unk104[i]->Animate(0);
            }
            if (unk314 & bit9) {
                unk170[i]->Animate(0);
            }
            if (unk30C & (one << i)) {
                unk1B8[i]->Animate(0);
            }
            i++;
        } while (i < 9);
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

void CMenuArtsSelect_clearArtsRef() { lbl_eu_80663F24 = 0; }
void CMenuArtsSelect::releaseEffect(cf::CfObjectEff* eff) {
    if (lbl_eu_80663F24 == eff) {
        eff->mFieldB0 = NULL;
        lbl_eu_80663F24 = 0;
    }
}
void CMenuArtsSelect_setDisabled() { if (lbl_eu_80663F20 != 0) lbl_eu_80663F20->unk336 = 1; }
bool CMenuArtsSelect_isFinished() { return false; }
CMenuArtsSelect* CMenuArtsSelect_getInstance() { return lbl_eu_80663F20; }
bool CMenuArtsSelect_isCreated() { return lbl_eu_80663F20 != 0; }
// CMenuArtsSelect_IsAvailable (us-80104db0): arts-select availability gate.
// Returns 1 once the menu instance exists and its main FSM (unk298) has
// advanced past the pre-open states (< 5), else 0.
int CMenuArtsSelect_IsAvailable() {
    if (lbl_eu_80663F20 != NULL && lbl_eu_80663F20->unk298 >= 5) {
        return 1;
    }
    return 0;
}
int CMenuArtsSelect_isInteractable() { CMenuArtsSelect* menu = lbl_eu_80663F20; if (menu != 0) { int value = menu->unk298; if (value != 1 && value != 3) return 1; } return 0; }
CArtsSelectState* CMenuArtsSelect_getSelectState() { if (lbl_eu_80663F20 == 0) return 0; return &lbl_eu_80663F20->mSelState; }
int CMenuArtsSelect_isNotReady() { return lbl_eu_80663F20 == 0 ? 1 : lbl_eu_80663F24 == 0; }
// ---------------------------------------------------------------------------
// CMenuArtsSelect_CreateMenu (us-80104cf8) -- lazy factory: create + register the menu.
// Returns NULL if the singleton already exists. Regist(NULL, parent, false)
// is called even when allocation fails (retail has no guard).
// ---------------------------------------------------------------------------
CMenuArtsSelect* CMenuArtsSelect_CreateMenu(CProcess* parent, CScn* scn) {
    if (lbl_eu_80663F20 != NULL) {
        return NULL;
    }
    CMenuArtsSelect* obj = new (CWorkThreadSystem::getWorkMem()) CMenuArtsSelect(scn);
    lbl_eu_80663F20 = obj;
    obj->Regist(parent, false);
    return lbl_eu_80663F20;
}

// ---------------------------------------------------------------------------
// CMenuArtsSelect_CreateArtsRef (us-80104e24) -- create the arts-select ref object.
// Only runs while the menu exists but the ref does not; the ref's +0xb0 is
// bound to the menu's IObjectInfo slot (+0x60), NULL-safe.
// ---------------------------------------------------------------------------
void CMenuArtsSelect_CreateArtsRef() {
    if (lbl_eu_80663F20 != NULL && lbl_eu_80663F24 == NULL) {
        cf::CfObjectEff* ref = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(0xb5));
        lbl_eu_80663F24 = ref;
        if (ref != NULL) {
            // Owner-interface link: the menu's cf::IObjectInfo base (+0x60).
            ref->mFieldB0 = lbl_eu_80663F20;
        }
    }
}

// ---------------------------------------------------------------------------
// CMenuArtsSelect_ResetSlotAnims (us-80104ea4) -- reset all art-slot anim frames to 0.0f.
// Each slot whose availability probe (isSlotAvailable / checkSlotUsable) passes
// gets its unk1DC anim rewound; then a 0x9e SE plays.
// ---------------------------------------------------------------------------
void CMenuArtsSelect_ResetSlotAnims() {
    if (lbl_eu_80663F20 == NULL) return;
    f32 zero = 0.0f;
    for (u32 i = 0; i < 9; i++) {
        if (lbl_eu_80663F20->isSlotAvailable((u8)i) != 0) continue;
        if (lbl_eu_80663F20->checkSlotUsable((u8)i) != 0) continue;
        lbl_eu_80663F20->unk1DC[(u8)i]->SetFrame(zero);
    }
    playUISound(0x9e);
}

// ---------------------------------------------------------------------------
// func_80104454 (us-80104f3c) -- arts-select main per-frame update.
// Called from Move() case 2 (unk298 == 2). Retail symbol is the UNMANGLED
// free function; the header's member declaration is kept for Move's call.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::func_80104454() {
    unk308 &= ~0x10u;

    if (MenuTutorialIsCreated() != 0) return;

    if (shouldStayOpen() != 0) {
        unk80->SetAnimationEnable(unk84, false);
        unk80->SetAnimationEnable(unk88, true);
        unk8C->GetRootPane()->SetVisible(false);
        LayoutSetTextBoxFmtValue(unk80, "txt_suject", NULL, 0);
        LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", NULL,
                      unk294);
        playUISound(67);
        unk298 = 3;
    }

    // battleCheck copy 1: (s16)+0x20C8 != 0, or (u8)+0x1AA in [1,24], or
    // player-0 gauge <= 0.0f. Retail has three full copies (do not factor).
    bool battle = false;
    {
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        if ((s16)bm->unk20C8.field_0 != 0) {
            battle = true;
        } else {
            u32 bmv = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
            bool b2 = false;
            if (1 <= bmv) {
                if (bmv <= 24) b2 = true;
            }
            if (b2) {
                battle = true;
            } else {
                cf::CfObjectActor* adj = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                if (adj != NULL) {
                    f32 g = adj->CActorParam_getHp();
                    if (g <= 0.0f) {
                        battle = true;
                    } else {
                        battle = false;
                    }
                } else {
                    battle = false;
                }
            }
        }
    }
    if (battle) {
        unk328 = 4;
        refreshPaneTextures();
        if (unk324 == 4) refreshHelpText();
    }

    // unk335 latch -- talent art (id 0xEA) presence, duplicated per retail.
    if (unk335 == 0) {
        bool found = false;
        cf::CfObjectActor* adj = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (adj->unk8C_3 == 1) {
            for (s32 i = 0; i < 104; i++) {
                cf::CBattleStateEntry* el = adj->CBattleState_getEntryByIndex(i);
                if (el->unk0C == 0xEA) {
                    found = true;
                    break;
                }
            }
        }
        if (found) unk335 = 1;
    } else {
        bool found = false;
        cf::CfObjectActor* adj = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (adj->unk8C_3 == 1) {
            for (s32 i = 0; i < 104; i++) {
                cf::CBattleStateEntry* el = adj->CBattleState_getEntryByIndex(i);
                if (el->unk0C == 0xEA) {
                    found = true;
                    break;
                }
            }
        }
        if (!found) unk335 = 0;
    }

    cf::CfObjectMove* pl0 = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(pl0);
    if (actor == NULL) return;

    if (unk320 != 0) {
        cf::CObjectState* sub = actor->CActorState::unk4;
        int v = *sub->getStateData();
        if (testActorStatus(actor, &v, 31) == 0) unk320 = 0;
    }

    cf::CfObjectMove* pl1 = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* a2 = static_cast<cf::CfObjectActor*>(pl1);
    if (a2 != NULL && unk320 == 0) {
        cf::CObjectState* sub = a2->CActorState::unk4;
        int v = *sub->getStateData();
        if (testActorStatus(a2, &v, 0x803) != 0) {
            if (unk324 == 4 && unk328 == 0) {
                unk328 = 4;
                refreshPaneTextures();
                refreshHelpText();
            } else if (unk328 == 2) {
                unk328 = 4;
                refreshPaneTextures();
                refreshHelpText();
            }
        }
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    bool b1;
    bool b2;
    bool b31;
    bool b0;
    bool bX;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 held = pad->mHeldButtonFlags;
        if ((held & (1u << 27)) != 0) return;
        if ((held & (1u << 28)) != 0) return;
        if ((held & (1u << 25)) != 0) return;
        if ((held & (1u << 26)) == 0) return;
        // Retail rlwinm SH: page1=bit2 (SH30), page2=bit3 (SH29),
        // prev=bit0 (SH0), next=bit1 (SH31), use=bit21 (SH11).
        b1 = (pad->mTurboPressButtonFlags >> 2) & 1;
        b2 = (pad->mTurboPressButtonFlags >> 3) & 1;
        b31 = pad->mTurboPressButtonFlags & 1;
        b0 = (pad->mTurboPressButtonFlags >> 1) & 1;
        bX = (pad->mPressedButtonFlags >> 21) & 1;
        if ((pad->mHeldButtonFlags & (1u << 22)) == 0) bX = 0;
    } else {
        u32 held = pad->mHeldButtonFlags;
        if ((held & (1u << 11)) != 0) return;
        if ((held & (1u << 12)) == 0) return;
        b1 = (pad->mTurboPressButtonFlags >> 2) & 1;
        b2 = (pad->mTurboPressButtonFlags >> 3) & 1;
        b31 = pad->mTurboPressButtonFlags & 1;
        b0 = (pad->mTurboPressButtonFlags >> 1) & 1;
        bX = (pad->mPressedButtonFlags >> 4) & 1;
        if ((pad->mHeldButtonFlags & (1u << 5)) == 0) bX = 0;
    }

    if (b1) {
        // battleCheck copy 2
        bool battle2 = false;
        {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            if ((s16)bm->unk20C8.field_0 != 0) {
                battle2 = true;
            } else {
                u32 bmv = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
                bool b22 = false;
                if (1 <= bmv) {
                    if (bmv <= 24) b22 = true;
                    }
                if (b22) {
                    battle2 = true;
                } else {
                    cf::CfObjectActor* adj = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                    if (adj != NULL) {
                        f32 g = adj->CActorParam_getHp();
                        if (g <= 0.0f) {
                            battle2 = true;
                        } else {
                            battle2 = false;
                        }
                    } else {
                        battle2 = false;
                    }
                }
            }
        }
        if (!battle2) {
            if (unk324 == 4) {
                cf::CObjectState* sub = actor->CActorState::unk4;
                int v11 = *sub->getStateData();
                int v18;
                // Retail funnels both guard failures into one shared
                // playUISound(5) tail (no early sound calls here).
                if (testActorStatus(actor, &v11, 11) != 0 &&
                    (cf::CBattleManager::getInstance()->listHasValue((unsigned int)actor) != 0 ||
                     ((v18 = *actor->CActorState::unk4->getStateData()), testActorStatus(actor, &v18, 18) != 0))) {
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
                case 4: {
                    unk328 = 2;
                    cf::CObjectState* sub4 = actor->CActorState::unk4;
                    int v29 = *sub4->getStateData();
                    if (cf::CBattleManager::getInstance()->listHasValue((unsigned int)actor) != 0 ||
                        testActorStatus(actor, &v29, 29) != 0) {
                        if (unk320 == 0) unk328 = 3;
                    }
                    break;
                }
                default:
                    break;
                }
                refreshPaneTextures();
                if (unk328 == 4) {
                    refreshHelpText();
                } else {
                    s16 v = artsSelectModeTable[unk328];
                    char* nameStr = BdatTouchStringCell("MNU_battle",
                                                  "name", v);
                    char* helpStr = BdatTouchStringCell("MNU_battle",
                                                  "help", v);
                    LayoutSetTextBoxFmtValue(unk80, "txt_suject", nameStr, 0);
                    LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", helpStr,
                                  unk294);
                }
                playUISound(85);
                } else {
                    playUISound(5);
                }
                goto end_body;
            }
            // adopt slot 4
            unk324 = 4;
            nw4r::lyt::Pane* pane =
                unk8C->GetRootPane()->FindPaneByName("nul_arts00", true);
            {
                const s16* posX = artsSelectTutorialLayout.posX;
                const s16* posY = artsSelectTutorialLayout.posY;
                const f32* scale = artsSelectTutorialLayout.scale;
                nw4r::math::VEC3 trans = pane->GetTranslate();
                trans.x = static_cast<f32>(posX[unk324]);
                trans.y = static_cast<f32>(posY[unk324]);
                pane->SetTranslate(trans);
                f32 s = scale[unk324];
                pane->SetScale(nw4r::math::VEC2(s, s));
            }
            if (unk328 == 4) {
                refreshHelpText();
            } else {
                s16 v = artsSelectModeTable[unk328];
                char* nameStr = BdatTouchStringCell("MNU_battle",
                                              "name", v);
                char* helpStr = BdatTouchStringCell("MNU_battle",
                                              "help", v);
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", nameStr, 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", helpStr,
                              unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)
                ->SetVisible(true);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)
                ->SetVisible(true);
            goto end_body;
        }
    }
    if (b2) {
        // battleCheck copy 3
        bool battle3 = false;
        {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            if ((s16)bm->unk20C8.field_0 != 0) {
                battle3 = true;
            } else {
                u32 bmv = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
                bool b23 = false;
                if (bmv >= 1) {
                    if (bmv <= 24) b23 = true;
                    }
                if (b23) {
                    battle3 = true;
                } else {
                    cf::CfObjectActor* adj = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                    if (adj != NULL) {
                        f32 g = adj->CActorParam_getHp();
                        if (g <= 0.0f) {
                            battle3 = true;
                        } else {
                            battle3 = false;
                        }
                    } else {
                        battle3 = false;
                    }
                }
            }
        }
        if (!battle3) {
            if (unk324 == 4) {
                cf::CObjectState* sub = actor->CActorState::unk4;
                int v11 = *sub->getStateData();
                int v18;
                // Same shared-tail funnel as the b1 block.
                if (testActorStatus(actor, &v11, 11) != 0 &&
                    (cf::CBattleManager::getInstance()->listHasValue((unsigned int)actor) != 0 ||
                     ((v18 = *actor->CActorState::unk4->getStateData()), testActorStatus(actor, &v18, 18) != 0))) {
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
                case 4: {
                    unk328 = 0;
                    cf::CObjectState* sub4 = actor->CActorState::unk4;
                    int v29 = *sub4->getStateData();
                    if (cf::CBattleManager::getInstance()->listHasValue((unsigned int)actor) != 0 ||
                        testActorStatus(actor, &v29, 29) != 0) {
                        if (unk320 == 0) unk328 = 1;
                    }
                    break;
                }
                default:
                    break;
                }
                refreshPaneTextures();
                if (unk328 == 4) {
                    refreshHelpText();
                } else {
                    s16 v = artsSelectModeTable[unk328];
                    char* nameStr = BdatTouchStringCell("MNU_battle",
                                                  "name", v);
                    char* helpStr = BdatTouchStringCell("MNU_battle",
                                                  "help", v);
                    LayoutSetTextBoxFmtValue(unk80, "txt_suject", nameStr, 0);
                    LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", helpStr,
                                  unk294);
                }
                playUISound(85);
                } else {
                    playUISound(5);
                }
                goto end_body;
            }
        }
    }
    if (b31) {
        // prev-art scan
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        s8 idx = (s8)(unk324 - 1);
        while ((s8)idx != unk324) {
            if (idx < 0) idx = 8;
            if (idx == 4) {
                unk324 = 4;
                break;
            }
            s32 q = idx;
            if (q >= 0) q--;
            cf::CArtsParam* p =
                getArtsParamAtCnt(arts, q);
            if (p->unk74 != 0) {
                unk324 = (s8)idx;
                break;
            }
            idx--;
        }
        nw4r::lyt::Pane* pane =
            unk8C->GetRootPane()->FindPaneByName("nul_arts00", true);
        {
            const s16* posX = artsSelectTutorialLayout.posX;
            const s16* posY = artsSelectTutorialLayout.posY;
            const f32* scale = artsSelectTutorialLayout.scale;
            nw4r::math::VEC3 trans = pane->GetTranslate();
            trans.x = static_cast<f32>(posX[unk324]);
            trans.y = static_cast<f32>(posY[unk324]);
            pane->SetTranslate(trans);
            f32 s = scale[unk324];
            pane->SetScale(nw4r::math::VEC2(s, s));
        }
        if (unk324 == 4) {
            if (unk328 == 4) {
                refreshHelpText();
            } else {
                s16 v = artsSelectModeTable[unk328];
                char* nameStr = BdatTouchStringCell("MNU_battle",
                                              "name", v);
                char* helpStr = BdatTouchStringCell("MNU_battle",
                                              "help", v);
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", nameStr, 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", helpStr,
                              unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)
                ->SetVisible(true);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)
                ->SetVisible(true);
        } else {
            cf::CfObjectActor* adj = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            if (adj != NULL) {
                cf::CArtsSet* arts2 = adj->CActorParam_getArtsSetBlock();
                s32 q = unk324;
                if (q > 4) q--;
                cf::CArtsParam* p =
                    getArtsParamAtCnt(arts2, q);
                const char* name = p->mpNameStr;
                if (name == NULL) name = lbl_eu_80661E08;
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", (char*)p, 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", name,
                              unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)
                ->SetVisible(false);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)
                ->SetVisible(false);
        }
        playUISound(84);
    } else if (b0) {
        // next-art scan
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        s8 idx = (s8)(unk324 + 1);
        while ((s8)idx != unk324) {
            if (idx > 8) idx = 0;
            if (idx == 4) {
                unk324 = 4;
                break;
            }
            s32 q = idx;
            if (q >= 0) q--;
            cf::CArtsParam* p =
                getArtsParamAtCnt(arts, q);
            if (p->unk74 != 0) {
                unk324 = (s8)idx;
                break;
            }
            idx++;
        }
        nw4r::lyt::Pane* pane =
            unk8C->GetRootPane()->FindPaneByName("nul_arts00", true);
        {
            const s16* posX = artsSelectTutorialLayout.posX;
            const s16* posY = artsSelectTutorialLayout.posY;
            const f32* scale = artsSelectTutorialLayout.scale;
            nw4r::math::VEC3 trans = pane->GetTranslate();
            trans.x = static_cast<f32>(posX[unk324]);
            trans.y = static_cast<f32>(posY[unk324]);
            pane->SetTranslate(trans);
            f32 s = scale[unk324];
            pane->SetScale(nw4r::math::VEC2(s, s));
        }
        if (unk324 == 4) {
            if (unk328 == 4) {
                refreshHelpText();
            } else {
                s16 v = artsSelectModeTable[unk328];
                char* nameStr = BdatTouchStringCell("MNU_battle",
                                              "name", v);
                char* helpStr = BdatTouchStringCell("MNU_battle",
                                              "help", v);
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", nameStr, 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", helpStr,
                              unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)
                ->SetVisible(true);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)
                ->SetVisible(true);
        } else {
            cf::CfObjectActor* adj = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            if (adj != NULL) {
                cf::CArtsSet* arts2 = adj->CActorParam_getArtsSetBlock();
                s32 q = unk324;
                if (q > 4) q--;
                cf::CArtsParam* p =
                    getArtsParamAtCnt(arts2, q);
                const char* name = p->mpNameStr;
                if (name == NULL) name = lbl_eu_80661E08;
                LayoutSetTextBoxFmtValue(unk80, "txt_suject", (char*)p, 0);
                LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", name,
                              unk294);
            }
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)
                ->SetVisible(false);
            unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)
                ->SetVisible(false);
        }
        playUISound(84);
    } else if (bX) {
        // use/confirm flow
        s32 listIdx = unk324;
        if (listIdx == 4) {
            listIdx = 8;
        } else if (listIdx >= 4) {
            listIdx--;
        }
        // Use-confirm gate: the slot and art must be usable, the talent art
        // needs a full arts gauge (except characters 5 and 7), and the talent
        // use check must pass; any failure plays the reject sound.
        bool usable = isSlotAvailable(listIdx) == 0 && checkSlotUsable(listIdx) == 0 &&
                      checkArtUsable() == 0;
        if (usable && unk324 == 4 && unk328 == 4) {
            cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
            if (pl != NULL) {
                u8 v = (u8)pl->unk8C_3;
                if (v != 5 && v != 7) {
                    cf::CActorParam* sub = &CtrlObjectParam_GetCharEntry(v)->mParam;
                    f32 val = sub->CActorParam_getArtsGauge();
                    if (val != 100.0f) usable = false;
                }
            } else {
                usable = false;
            }
        }
        if (usable && checkTalentUse() != 0) usable = false;

        if (!usable) {
            playUISound(5);
        } else {
            cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
            s32 q3 = unk324;
            if (q3 > 4) q3--;
            cf::CArtsParam* p =
                getArtsParamAtCnt(arts, q3);
            if (unk324 != 4 && isArtsSpecialKind(p) != 0) {
                unk330 = 0;
                if (hasArtsGauge(p) != 0) {
                    cf::CtrlObjectParamSlots* cfg = CtrlObjectParam_GetSlotTableBase();
                    for (s32 i = 0; i < 3; i++) {
                        if (cfg->ids.arr1[i] == (s32)actor->unk8C_3) continue;
                        cf::CfObjectActor* obj = findObjB28ById(cfg->ids.arr1[i]);
                        if (obj->CActorParam_getHp() > 0.0f) {
                            unk330 = i;
                            break;
                        }
                    }
                }
                unk8C->GetRootPane()->SetVisible(false);
                playUISound(95);
                unk298 = 5;
                if (EneSt_GetSingleton() != NULL) {
                    EneSt_GetSingleton()->selectCursor.setByte41((u8)unk330);
                    EneSt_GetSingleton()->selectCursor.activate();
                }
                if (BpsStateSingletonToInt() != NULL) {
                    BpsStateSingletonToInt()->mCursor.setFlag((u8)unk330);
                    BpsStateSingletonToInt()->mCursor.activate();
                }
            } else {
                if (unk324 == 4) {
                    u8 t[5] = {0, 0, 1, 6, 5};
                    s8 sv = (s8)t[unk328];
                    mSelState.mKind = 0;
                    mSelState.mIndex = sv;
                    mSelState.mTarget = -1;
                    unk320 = 0;
                    if (sv == 6) {
                        if (getPTGaugeWord() != 0) PTGaugeTickSP();
                    }
                    if (unk328 == 2) unk348 = 1;
                    if (unk328 == 4) {
                        bool atEnd = true;
                        if (lbl_eu_80663F20 != NULL) {
                            for (s32 i = 0; i < 9; i++) {
                                nw4r::lyt::AnimTransform* a = lbl_eu_80663F20->unk1DC[i];
                                if (a->GetFrame() !=
                                    (f32)(u16)a->GetFrameSize() - 1.0f) {
                                    atEnd = false;
                                    break;
                                }
                            }
                        }
                        if (!atEnd) {
                            for (s32 i = 0; i < 9; i++) {
                                nw4r::lyt::AnimTransform* a = lbl_eu_80663F20->unk1DC[i];
                                a->SetFrame((f32)(u16)a->GetFrameSize() - 1.0f);
                            }
                        }
                    }
                } else {
                    s32 q4 = unk324;
                    if (q4 > 4) q4--;
                    mSelState.mKind = 1;
                    mSelState.mIndex = (s8)q4;
                    mSelState.mTarget = -1;
                }
                playUISound(95);
                unk298 = 4;
                unk8C->SetAnimationEnable(unk94, false);
                unk8C->SetAnimationEnable(unk90, true);
                unk90->SetFrame(0.0f);
                unk8C->Animate(0);
            }
        }
    }
end_body:
    advanceAnimTransform(unk94, 1.0f);
}

void CMenuArtsSelect::updatePageMode() {
    // Case-4 page-mode driver: when the party-target latch fires, adopt the
    // talent page (unk328 = 4) or revert to the main arts page, refreshing
    // the name/help text; the unk90 anim completion rewinds the sub-anims.
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        u32* pVal = actor->CActorState::unk4->getStateData();
        int localVal = pVal[0];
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
                        s16 v = artsSelectModeTable[unk328];
                        char* name = BdatTouchStringCell("MNU_battle",
                                                    "name", v);
                        char* help = BdatTouchStringCell("MNU_battle",
                                                    "help", v);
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
                        cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
                        cf::CfObjectActor* a2 = static_cast<cf::CfObjectActor*>(pl);
                        if (a2 != NULL) {
                            cf::CArtsSet* arts2 = a2->CActorParam_getArtsSetBlock();
                            s32 q = unk324;
                            if (q > 4) q--;
                            cf::CArtsParam* p2 = getArtsParamAtCnt(arts2, q);
                            const char* name = p2->mpNameStr;
                            name = (name != NULL) ? name : lbl_eu_80661E08;
                            LayoutSetTextBoxFmtValue(unk80, "txt_suject",
                                          reinterpret_cast<char*>(p2), 0);
                            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", name,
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
            s16 v = artsSelectModeTable[unk328];
            char* name = BdatTouchStringCell("MNU_battle",
                                        "name", v);
            char* help = BdatTouchStringCell("MNU_battle",
                                        "help", v);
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
// ---------------------------------------------------------------------------
// handleConfirm (us-8010683c) -- arts-select confirm/target handler.
// First hides the current entry (twice, gated by the open-gate probe and the
// slot probe), then reads the pad: turbo page bits drive a candidate scan of
// the three party slots whose results are distance-sorted; direction bits
// rotate unk330 through the sorted list, and the confirm bit switches the
// selection (mSelState: kind/index/target) and moves to state 8.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::handleConfirm() {

    // Stack locals laid out to mirror retail frame slots
    // (0x08 / 0x10 / 0x18 / 0x20 / 0x2c / 0x38).
    u8 order[3];            // candidate slot ids (retail +0x08)
    ArtsSelEnumIds ids;     // enum id table copy (retail +0x20)
    f32 d;                  // distance temp (retail +0x2c)
    f32 dist[3];            // candidate distances (retail +0x38)

    if (shouldStayOpen() != 0) {
        unk8C->GetRootPane()->SetVisible(true);
        playUISound(6);
        unk298 = 7;
        if (EneSt_GetSingleton() != NULL) {
            EneSt_GetSingleton()->selectCursor.toState3();
        }
        if (BpsStateSingletonToInt() != NULL) {
            BpsStateSingletonToInt()->mCursor.toState3();
        }
    }

    s32 probeIdx = unk324;
    if (probeIdx == 4) {
        probeIdx = 8;
    } else if (probeIdx > 4) {
        probeIdx = probeIdx - 1;
    }
    if (checkSlotUsable(probeIdx) != 0) {
        unk8C->GetRootPane()->SetVisible(true);
        playUISound(6);
        unk298 = 7;
        if (EneSt_GetSingleton() != NULL) {
            EneSt_GetSingleton()->selectCursor.toState3();
        }
        if (BpsStateSingletonToInt() != NULL) {
            BpsStateSingletonToInt()->mCursor.toState3();
        }
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    bool bA;
    bool bB;
    bool bC;
    bool bD;
    int selDir;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        if ((pad->mHeldButtonFlags & (1u << 27)) != 0) return;
        if ((pad->mHeldButtonFlags & (1u << 28)) != 0) return;
        if ((pad->mHeldButtonFlags & (1u << 25)) != 0) return;
        if ((pad->mHeldButtonFlags & (1u << 26)) != 0) return;
        bA = (pad->mTurboPressButtonFlags >> 2) & 1;
        bB = (pad->mTurboPressButtonFlags >> 3) & 1;
        bC = pad->mTurboPressButtonFlags & 1;
        bD = (pad->mTurboPressButtonFlags >> 1) & 1;
        selDir = (pad->mPressedButtonFlags >> 21) & 1;
        if ((pad->mHeldButtonFlags & (1u << 22)) != 0) selDir = 0;
    } else {
        if ((pad->mHeldButtonFlags & (1u << 11)) != 0) return;
        if ((pad->mHeldButtonFlags & (1u << 12)) != 0) return;
        bA = (pad->mTurboPressButtonFlags >> 2) & 1;
        bB = (pad->mTurboPressButtonFlags >> 3) & 1;
        bC = pad->mTurboPressButtonFlags & 1;
        bD = (pad->mTurboPressButtonFlags >> 1) & 1;
        selDir = (pad->mPressedButtonFlags >> 4) & 1;
        if ((pad->mHeldButtonFlags & (1u << 5)) != 0) selDir = 0;
    }

    if (!bA && !bB && !bC && !bD) {
        // No page-direction input.
        if (selDir == 0) {
            if (unk324 == 0) return;
            if (GetZealObjPtr() != 0) return;
            playUISound(6);
            unk298 = 7;
            if (EneSt_GetSingleton() != NULL) {
                EneSt_GetSingleton()->selectCursor.toState3();
            }
            if (BpsStateSingletonToInt() != NULL) {
                BpsStateSingletonToInt()->mCursor.toState3();
            }
            return;
        }

        // Confirm: record the selection (kind/index/target) into mSelState.
        if (unk324 == 4) {
            u8 modes[5] = {0, 0, 1, 6, 5};
            mSelState.mKind = 0;
            mSelState.mIndex = modes[unk328];
            mSelState.mTarget = static_cast<u8>(unk330);
        } else {
            mScn->findCamera(-1);
            cf::CtrlObjectParamSlots* cfg = CtrlObjectParam_GetSlotTableBase();
            u32 id = cfg->ids.arr1[unk330];
            cf::CfObjectActor* cand = findObjB28ById(id);
            cf::CfObjectMove* mv = cand;
            s32 matchIdx = 0;
            if (mv != NULL) {
                CfEnumListHolder holder;
                ids.id[0] = artsSelectEnumIds[0];
                ids.id[1] = artsSelectEnumIds[1];
                ids.id[2] = artsSelectEnumIds[2];
                // Find which enum type matches the target's +0x8C object id.
                for (s32 k = 0; k < 3; k++) {
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(ids.id[k], 0);
                    list = holder.get();
                    if (list->mObjList.mCount == 0) continue;
                    list = holder.get();
                    cf::CfObjEnumList::sObjInfo* slot = list->getEntryAt(0);
                    if (slot->object == NULL) continue;
                    if (mv->unk8C_3 == static_cast<cf::CfObjectModel*>(slot->object)->unk8C_3) {
                        matchIdx = k;
                        break;
                    }
                }
            }
            s32 v = unk324;
            if (v > 4) v--;
            mSelState.mKind = 1;
            mSelState.mIndex = v;
            mSelState.mTarget = matchIdx;
        }

        bool skipState = false;
        if (unk324 == 4 && unk328 == 7) {
            if (cf::CBattleManager::getInstance()->mChain.CheckActivateReady(0) == 0) {
                skipState = true;
            }
        }
        if (!skipState) {
            unk298 = 8;
            if (EneSt_GetSingleton() != NULL) {
                EneSt_GetSingleton()->selectCursor.toState4();
            }
            if (BpsStateSingletonToInt() != NULL) {
                BpsStateSingletonToInt()->mCursor.toState4();
            }
            playUISound(0x5f);
        }
        return;
    }

    // Page direction held: scan the three party candidates.
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (unk31C <= 1) return;
    if (actor == NULL) return;

    void* pose = mScn->findCamera(-1);
    cf::CtrlObjectParamSlots* cfg = CtrlObjectParam_GetSlotTableBase();

    s32 listIdx = unk324;
    if (listIdx == 4) {
        listIdx = 8;
    } else if (listIdx > 4) {
        listIdx = listIdx - 1;
    }

    bool hasGauge = false;
    if (listIdx < 8) {
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        cf::CArtsParam* p =
            getArtsParamAtCnt(arts, listIdx);
        if (hasArtsGauge(p) != 0) hasGauge = true;
    }

    f32 zeroF = 0.0f;
    s32 count = 0;
    for (s32 i = 0; i < 3; i++) {
        u32 entryId = cfg->ids.arr1[i];
        cf::CfObjectActor* cand = findObjB28ById(entryId);
        cf::CfObjectMove* mv = cand;
        if (mv == NULL) continue;
        f32 g = cand->CActorParam_getHp();
        if (g <= zeroF) continue;
        if (hasGauge) {
            if (entryId == actor->unk8C_3) continue;
        }
        nw4r::math::VEC3* pos =
            (nw4r::math::VEC3*)mv->CfObject_getPosVector();
        f32 d;
        CamMan_ProjectToScreen(&d, pose, pos);
        dist[count] = d;
        order[count] = static_cast<u8>(i);
        count++;
    }

    u8 changed = 0;
    if (count >= 2) {
        if (bC || bD) {
            // Bubble sort descending by distance (retail pass loop).
            for (s32 pass = 0; pass < count;) {
                bool sorted = true;
                for (s32 j = 0; j < count - 1; j++) {
                    u8 a = order[j];
                    u8 b = order[j + 1];
                    if (dist[a] > dist[b]) {
                        order[j] = b;
                        order[j + 1] = a;
                        sorted = false;
                    }
                }
                if (sorted) break;
                pass++;
            }
        }
        s32 sel = 0;
        for (s32 j = 0; j < count; j++) {
            if (order[j] == unk330) {
                sel = j;
                break;
            }
        }
        if (bC || bA) {
            sel--;
            if (sel < 0) sel = count - 1;
        } else {
            sel++;
            if (sel >= count) sel = 0;
        }
        unk330 = order[sel];
        changed = 1;
    } else {
        if (count != 0) {
            if (unk330 != order[0]) {
                unk330 = order[0];
                changed = 1;
            }
        }
    }
    if (changed) {
        if (EneSt_GetSingleton() != NULL) {
EneSt_GetSingleton()->selectCursor.setByte41((u8)unk330);
        }
        if (BpsStateSingletonToInt() != NULL) {
            BpsStateSingletonToInt()->mCursor.setFlag((u8)unk330);
        }
        playUISound(0x54);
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
        int localVal = pVal[0];
        if (testActorStatus(actor, &localVal, 0x803) != 0) {
            if (unk324 != 4) {
                s32 mode = unk328;
                if (mode == 0 || mode == 2) {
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
                            const char* name = p->mpNameStr;
                            // Retail: cmpwi; beq .fb; b .cont; .fb:
                            // li name, lbl_eu_80661E08@sda21; .cont: -- the
                            // select keeps name in r30; only this ternary
                            // shape emits the branch-over-branch.
                            name = (name != NULL) ? name : lbl_eu_80661E08;
                            LayoutSetTextBoxFmtValue(unk80, "txt_suject",
                                          reinterpret_cast<char*>(p), 0);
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

    // Self-adjust: null test reads the pre-adjust value (retail: mr/beq/subi).
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        // The 2^52 u16->f32 magic is written as a plain double literal here.
        // Naming the compiler-generated pool entry used to pin an anonymous
        // reloc in this schedule; the literal keeps the retail pool shape
        // without a label reference.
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
            if (checkArtsFull(rc, actor, 0) & 0x80) flag = 1;
            if (actor->unk8C_3 == 7 && flag != 0 && checkTalentUse() == 0) {
                flag = 0;
            }
        }

        // Window rect: slot defaults to {0,0,0,fs.c}; when the talent latch
        // survives, use the {0x14,0x58,0xc6} highlight rect and unk291 = 1.
        // MWCC lowers the ArtsGaugeBox initializer to a word-pair copy of the
        // FourShorts plus an lha readback for .w (see header note).
        GXColorS10 fs = PaneMatGetS16QuadByName(unk98, "pic_gage", 1);
        s16 rect[6] = {0, 0, 0, fs.b, fs.r, fs.g};
        unk291 = 0;
        if (unk289[0] != 0) flag = 0;
        if (unk289[1] != 0) flag = 0;
        if (unk289[2] != 0) flag = 0;
        if (unk289[3] != 0) flag = 0;
        if (unk289[4] != 0) flag = 0;
        if (unk289[5] != 0) flag = 0;
        if (unk289[6] != 0) flag = 0;
        if (unk289[7] != 0) flag = 0;
        if (flag != 0) {
            rect[0] = 0x14;
            rect[1] = 0x58;
            rect[2] = 0xc6;
            rect[3] = fs.b;
            unk291 = 1;
        }
        PaneMatSetS16QuadByName(unk98, "pic_gage", (const GXColorS10*)rect, 1);
        PaneMatSetS16QuadByName(unk98, "pic_gage01", (const GXColorS10*)rect, 1);
        unk308 &= ~0x4;
    }
}
void CMenuArtsSelect::driveTalentGauge() {
    // Case-0xb gauge driver (inverse of driveArtsGauge): while the gauge is
    // below the limit, rewind the anims and set the window text; once the
    // talent latch survives, set the highlight rect and replay the anims.
    unk308 &= ~0x3;

    // Self-adjust: null test reads the pre-adjust value (retail: mr/beq/subi).
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        f32 frameLimit = unk9C->GetFrameMax() - 1.0f;
        f32 v;
        v = frameLimit * actor->CActorParam_getArtsGaugeRatio();
        if (v < frameLimit) {
            unk98->SetAnimationEnable(unkA0, false);
            unk98->SetAnimationEnable(unk9C, true);
            unk29C = 0x9;
            GXColorS10 fs = PaneMatGetS16QuadByName(unk98, "pic_gage", 1);
            // Aggregate init lowers to a word-pair quad copy plus an lha
            // readback for .w (see header note on ArtsGaugeBox).
            ArtsGaugeBox box = {{0, 0, 0, fs.a}, fs};
            unk291 = 0;
            PaneMatSetS16QuadByName(unk98, "pic_gage",
                          &box.color, 1);
            PaneMatSetS16QuadByName(unk98, "pic_gage01",
                          &box.color, 1);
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
            if (unk289[0] != 0) flag = 0;
            if (unk289[1] != 0) flag = 0;
            if (unk289[2] != 0) flag = 0;
            if (unk289[3] != 0) flag = 0;
            if (unk289[4] != 0) flag = 0;
            if (unk289[5] != 0) flag = 0;
            if (unk289[6] != 0) flag = 0;
            if (unk289[7] != 0) flag = 0;
            if (flag != 0) {
                unk308 |= 0x3;
                GXColorS10 fs = PaneMatGetS16QuadByName(unk98, "pic_gage", 1);
                ArtsGaugeBox box = {{0x14, 0x58, 0xc6, fs.a}, fs};
                unk291 = 1;
                PaneMatSetS16QuadByName(unk98, "pic_gage",
                              &box.color, 1);
                PaneMatSetS16QuadByName(unk98, "pic_gage01",
                              &box.color, 1);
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
            // getMax is a real virtual at the +0x84 vptr's slot 0x14 (retail
            // getArtsGaugeMax) - a real virtual call reproduces
            // the retail r12 ABI dispatch (lwz r12,0x84(r3); lwz r12,0x14(r12);
            // mtctr; bcctrl) that a manual fn-ptr fetch cannot.
            f32 max = info->getArtsGaugeMax();
            f32 ratio;
            if (max) {
                max = info->getArtsGaugeMax();
                ratio = info->unk80 / max;
            } else {
                ratio = -1.0f;
            }

            f32 f30 = static_cast<f32>(unkC4[index]->GetFrameSize()) -
                      1.0f;
            bool wasRunning = true;
            if (ratio > 0.0f) {
                f32 fs2 = static_cast<f32>(unkC4[index]->GetFrameSize());
                f30 = f30 - ratio * fs2;
                if (f30 < 0.0f) f30 = 0.0f;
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
            if (fs3 - 1.0f > f30) {
                unk318 |= bitA;
            }
            if (f30 != unkC4[index]->GetFrame()) {
                unk318 |= bitB;
            } else if (wasRunning) {
                unk318 &= ~bitB;
            }
            unkC4[index]->SetFrame(f30);
        }
    }
}
void CMenuArtsSelect::updateSlotHighlight(s32 index) {
    // Per-slot arts gauge highlight driver: when the partner art is charged
    // (flag bit8) light the slot up; otherwise fade it back out and latch the
    // gauge ratio into the slot's anim state.
    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(move);
    if (actor == NULL) return;
    cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();

    s32 flag = 0;
    if (index < 8) {
        // Partner readiness: same probe chain against the second player.
        cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
        if (pl != NULL) {
            cf::CfObjectActor* other = MapFx_ResolveOwner(pl);
            cf::CArtsSet* arts2 = other->CActorParam_getArtsSetBlock();
            cf::CArtsParam* p = getArtsParamAtCnt(arts2, index);
            if (p->unk74 != 0) {
                if (checkArtsFull(p, other, 0) & 0x100) flag = 1;
            }
        }
    }

    // Both branches' locals live in one switch-body scope so MWCC gives them
    // disjoint stack slots (retail keeps two fs/box sets).
    switch (flag) {
    case 0:
        if ((unk318 & (1 << index)) != 0) {
            GXColorS10 fs = PaneMatGetS16QuadByName(unkA4[index], "pic_gage", 1);
            ArtsGaugeBox box = {{0, 0, 0, fs.a}, fs};
            unk289[index] = 0;
            PaneMatSetS16QuadByName(unkA4[index], "pic_gage",
                          &box.color, 1);
            PaneMatSetS16QuadByName(unkA4[index], "pic_gage01",
                          &box.color, 1);
        }
        unk318 &= ~((1 << index) | (1 << (index + 9)));

        // Latch the current/max gauge ratio into the slot's anim frame.
        cf::CArtsParam* p = getArtsParamAtCnt(arts, index);
        f32 ratio;
        if (p->getArtsGaugeMax() == 0.0f) {
            ratio = -1.0f;
        } else {
            ratio = p->unk80 / p->getArtsGaugeMax();
        }
        // u16 frame-size -> f32 (MWCC magic), then trim 2 frames.
        f32 frame = static_cast<f32>(static_cast<u16>(unkC4[index]->GetFrameSize())) -
                    1.0f;
        if (ratio > 0.0f) {
            unk318 |= (1 << index) | (1 << (index + 9));
            unk2A0[index] = 9;
        } else {
            unkC4[index]->SetFrame(frame);
        }
        break;

    default:
        unk318 |= (1 << index) | (1 << (index + 9));
        GXColorS10 fs2 = PaneMatGetS16QuadByName(unkA4[index], "pic_gage", 1);
        ArtsGaugeBox box2 = {{0x14, 0x58, 0xc6, fs2.a}, fs2};
        unk289[index] = 1;
        PaneMatSetS16QuadByName(unkA4[index], "pic_gage",
                      &box2.color, 1);
        PaneMatSetS16QuadByName(unkA4[index], "pic_gage01",
                      &box2.color, 1);
        unkC4[index]->SetFrame(0.0f);
        break;
    }
}
// ---------------------------------------------------------------------------
// advanceSlotToggle (us-80107ca0) -- per-slot art-availability update.
// nextIdx wraps (i+1)%9; when the next slot's pane is available the slot's
// anims are rewound (SetAnimationEnable + frame reset) and unk310 bits are
// latched; otherwise the slot is disabled back to mode 0xc.
// ---------------------------------------------------------------------------
void CMenuArtsSelect::advanceSlotToggle(s32 index) {
    s32 nextIdx = (index == 8) ? 0 : (index + 1);
    if (unk200[nextIdx]->IsVisible()) {
        // Compound form makes MWCC reuse r0 for the final andc + store.
        unk310 |= 1u << index;
        unk310 &= ~(1u << (index + 9));
        if (checkSlotUsable(index) == 0) {
            unk104[index]->SetAnimationEnable(unk128[index], false);
            unk104[index]->SetAnimationEnable(unk14C[index], true);
            unk14C[index]->SetFrame(0.0f);
            unk2C0[index] = 0xf;
            unk310 |= (1u << index) | (1u << (index + 9));
        }
    } else {
        unk310 &= ~((1u << index) | (1u << (index + 9)));
        unk2C0[index] = 0xc;
    }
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

    u32 code = 0;
    if (actor != NULL) {
        u16 mode = actor->unk8C_3;
        switch (mode) {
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
            // arg is still the dispatch value here (retail emits no li)
            if (CtrlObjectParam_GetCharEntry(mode)->getCurrentRowKey() == 0) {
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
            CItemExt* rec = CItem_kindPtr(8, id);
            if (rec == NULL || rec->field_00 == 0) {
                code = 0x77;
                break;
            }
            u16 cat = BdatGetItemId(rec->field_00 >> 20);
            switch (BdatGetU8Direct((const void*)::cf::CfBdat::spItmEquipListFileData, "arm_type", cat)) {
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
        default:
            code = 0;
            break;
        }
    }

    if (actor != NULL && code != 0) {
        BdatGetU16ByTableKey("pc_arts", "name", code);
        char* nameStr = BdatTouchStringCell("pc_arts", "name", code);
        char* helpStr = BdatTouchStringCell("pc_arts", "help", code);
        LayoutSetTextBoxFmtValue(unk80, "txt_suject", nameStr, 0);
        LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", helpStr,
                      unk294);
    } else {
        LayoutSetTextBoxFmtValue(unk80, "txt_suject", NULL, 0);
        LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", NULL,
                      unk294);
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

    ArtsModeIds tabA = artsSelectNameIds;
    ArtsModeIds tabB = artsSelectGaugeIds;
    u16 nameId = tabA.id[unk328];
    u16 gaugeId = tabB.id[unk328];

    if (unk328 == 4) {
        u16 mode = move->unk8C_3;
        u32 code = 0;
        switch (mode) {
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
            if (CtrlObjectParam_GetCharEntry(mode)->getCurrentRowKey() == 0) {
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
            CItemExt* rec = CItem_kindPtr(8, id);
            if (rec == NULL || rec->field_00 == 0) {
                code = 0x77;
                break;
            }
            u16 cat = BdatGetItemId(rec->field_00 >> 20);
            switch (BdatGetU8Direct((const void*)::cf::CfBdat::spItmEquipListFileData, "arm_type", cat)) {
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
        default:
            code = 0;
            break;
        }
        nameId = BdatGetU16ByTableKey("pc_arts", "icon_base", code);
        gaugeId = BdatGetU16ByTableKey("pc_arts", "icon", code);
    }

    if (nameId != 0) {
        void* tex = UIBattleFindElemTimg(MakeTplNameSysFile(nameId));
        if (tex != NULL) {
            PaneSetTexPaletteByName(unk80, "pic_arts00", (TPLPalette*)tex);
        }
    }
    if (gaugeId != 0) {
        void* tex;
        if (unk328 == 4) {
            tex = UIBattleFindPartyTimg(MakeTplNameSysFile(gaugeId));
        } else {
            tex = UIBattleFindSysTimg(MakeTplNameSysFile(gaugeId));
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
    // Per-slot arts availability gate shared by cbRenderBefore / Move.
    cf::CfObjectMove* move = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(move);
    if (actor == NULL) return 0;

    // Sub-object ready flag blocks everything.
    if (actor->mTarget[0] != NULL) {
        if (actor->mTarget[0]->field4C0 != 0) {
            return 1;
        }
    }
    // Pending battle-manager action + party-move bit also block.
    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() != 0 &&
        (actor->ring.unk4 & 0x2) != 0) {
        return 1;
    }

    if (index < 8) {
        int mv = actor->CObjectParam_getSelfObjectId();
        if (mv == 0) {
            // Party-status probe through the secondary MI vtable.
            u32* pVal = actor->CActorState::unk4->getStateData();
            int localVal = pVal[0];
            return testActorStatus(actor, &localVal, 0x803);
        }
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        cf::CArtsParam* p = getArtsParamAtCnt(arts, index);
        if (p->unk74 == 0) return 0;
        if ((checkArtsFull(p, actor, 0) & 0x20) == 0) return 0;
        return 1;
    }

    if (unk328 == 2) {
        int mv = actor->CObjectParam_getSelfObjectId();
        if (mv == 0) return 0;
        cf::CfObject* srcRaw = findObjectById(index);
        if (srcRaw == NULL) return 0;
        // Squared distance between the action source position and the player;
        // threshold constant depends on srcFlags bit 3.
        nw4r::math::VEC3* srcPos =
            (nw4r::math::VEC3*)srcRaw->CfObject_getPosVector();
        nw4r::math::VEC3* myPos =
            (nw4r::math::VEC3*)actor->CfObject_getPosVector();
        nw4r::math::VEC3 d;
        d.x = myPos->x - srcPos->x;
        d.y = myPos->y - srcPos->y;
        d.z = myPos->z - srcPos->z;
        nw4r::math::VEC3 e = d;
        f32 dist = e.x * e.x + e.y * e.y + e.z * e.z;
        f32 limit;
        if (srcRaw->unk64 & 0x8) {
            limit = 900.0f;
        } else {
            limit = 625.0f;
        }
        if (dist > limit) return 1;
        return 0;
    }

    if (unk328 == 4) {
        int mv = actor->CObjectParam_getSelfObjectId();
        if (mv == 0) return 0;
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        cf::CArtsParam* rc = arts->getArtsParamRC(2, 0);
        if (rc->unk74 == 0) return 0;
        if ((checkArtsFull(rc, actor, 0) & 0x20) == 0) {
            if (actor->unk8C_3 == 7 && checkTalentUse() == 0) return 1;
            return 0;
        }
        return 1;
    }
    return 0;
}
int CMenuArtsSelect::checkSlotUsable(s32 index) {
    // Per-slot arts usability gate. Bit16 of the global settings flag word
    // blocks everything; each arts mode has its own set of rejection probes
    // (sub-state flags, chain validity, skill availability).
    // Hoisted so MWCC colors it into r31 ahead of `this` (retail prologue).
    cf::CArtsParam* p;
    if (getUnk80664658()->mFlags & 0x10000) return 1;

    if (index < 8) {
        cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (actor == NULL) return 0;
        cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
        p = getArtsParamAtCnt(arts, index);
        if (p->unk74 == 0) return 1;
        if (checkArtsFull(p, actor, 0) & 0xd0) return 1;
        if (actor->mTarget[0] != NULL) {
            u32 f = actor->mTarget[0]->field4EC;
            if ((f & 0x2) != 0 || (f & 0x100000) != 0) return 1;
        }
        if (unk31C == 1 && hasArtsGauge(p) != 0) return 1;
        if (cf::CBattleManager::getInstance()->mChain.isValidChain(actor, 0) != 0) {
            return 1;
        }
        if (cf::CBattleManager::getInstance()->unk20C8.Tmr_GateArts(
                actor, 0, index) != 0) {
            return 1;
        }
        // Talent-skill availability: the move sub-object's status getter, the
        // action source and the skill object's flag bit 23 must all be set.
        int mv = actor->CObjectParam_getSelfObjectId();
        if (mv != 0) {
            cf::CfObject* src = findObjectById(mv);
            if (src != NULL) {
                cf::CfObjectActor* skill = MapFx_ResolveOwner(src);
                if (skill != NULL) {
                    if (skill->unk3374 & 0x800000) {
                        return 1;
                    }
                }
            }
        }
        return 0;
    }

    // Talent page (index >= 8): page-mode dependent probes.
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (actor != NULL) {
        if (unk328 == 4) {
            cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();
            cf::CArtsParam* rc = arts->getArtsParamRC(2, 0);
            if (rc->unk74 == 0) return 1;
            if (checkArtsFull(rc, actor, 0) & 0xc0) return 1;
        }
        if (actor->mTarget[0] != NULL) {
            u32 f = actor->mTarget[0]->field4EC;
            if ((f & 0x2) != 0 || (f & 0x100000) != 0) return 1;
        }
        if (cf::CBattleManager::getInstance()->mChain.isValidChain(actor, 1) != 0) {
            return 1;
        }
        cf::CChainState* chainWin = &cf::CBattleManager::getInstance()->unk20C8;
        if (chainWin->Tmr_GateArts(actor, 1, 0) != 0) return 1;

        if (unk328 == 1) {
            if (chainWin->field_0 != 0) return 1;
            if (actor->CBattleState_isStatusActive(0x9) != 0) return 1;
            if (actor->CBattleState_isStatusActive(0xf) != 0) return 1;
            if (actor->CBattleState_isStatusActive(0x10) != 0) return 1;
            if (actor->CBattleState_isStatusActive(0xb) != 0) return 1;
            if (actor->CBattleState_isStatusActive(0xeb) != 0) return 1;
            if (actor->CBattleState_isStatusActive(0xf8) != 0) return 1;
            if (actor->CBattleState_isStatusActive(0xef) != 0) return 1;
            if (actor->CBattleState_isStatusActive(0xf0) != 0) return 1;
            if (actor->CBattleState_isStatusActive(0xf1) != 0) return 1;
        } else {
            int mv = actor->CObjectParam_getSelfObjectId();
            if (mv != 0) {
                cf::CfObject* src = findObjectById(mv);
                if (src != NULL) {
                    cf::CfObjectActor* skill = MapFx_ResolveOwner(src);
                    if (skill != NULL) {
                        if (skill->unk3374 & 0x800000) {
                            return 1;
                        }
                    }
                }
            }
            if (unk328 == 2) {
                if (CtrlRemote_TouchBitByArg(0x3359) == 0) return 1;
            } else if (unk328 == 3) {
                if (CtrlRemote_TouchBitByArg(0x3357) == 0) return 1;
                u32* pVal = actor->CActorState::unk4->getStateData();
                int localVal = pVal[0];
                if (testActorStatus(actor, &localVal, 0xb) != 0) return 1;
            }
        }
    }

    if (unk328 == 3) {
        // Retail evaluates the chain pointer before re-fetching the manager
        // for the 0x194 counter compare.
        cf::CChain* chain = &cf::CBattleManager::getInstance()->mChain;
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        if (bm->unk194.gaugeValue != 0x12c || chain->CheckActivateReady(0) == 0) {
            return 1;
        }
    }
    return 0;
}
void CMenuArtsSelect::updateSlotStates() {
    // Arts-select per-frame availability sweep. For each of the 8 regular art
    // slots: when the menu is open (unk298 >= 2) and the player's arts list
    // matches (art id in [3,10] for the first adopt, then any slot), adopt the
    // slot (set unk340, refresh name/help, rewind the anims) or the talent
    // page (unk324 = 4). The loop tail syncs the three per-slot panes' flags
    // from the art's stock count (u16 at +0x72) and latches unk308 bit 0x20.
    unk308 &= ~0x20;

    cf::CfObjectActor* actor = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
    cf::CArtsSet* arts = actor->CActorParam_getArtsSetBlock();

    f32 zeroF = 0.0f;
    const s16* posX = artsSelectTutorialLayout.posX;
    const s16* posY = artsSelectTutorialLayout.posY;
    const f32* scale = artsSelectTutorialLayout.scale;
    const s16* selTab = artsSelectModeTable;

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
                            s16 v = selTab[unk328];
                            char* name = BdatTouchStringCell("MNU_battle",
                                                        "name", v);
                            char* help = BdatTouchStringCell("MNU_battle",
                                                        "help", v);
                            LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help,
                                          unk294);
                        }
                    } else {
                        cf::CfObjectMove* pl = cf::CfGameManager::getPlayer(0);
                        cf::CfObjectActor* a2 = static_cast<cf::CfObjectActor*>(pl);
                        if (a2 != NULL) {
                            cf::CArtsSet* arts2 = a2->CActorParam_getArtsSetBlock();
                            s32 q = unk324;
                            if (q > 4) q--;
                            cf::CArtsParam* p2 = getArtsParamAtCnt(arts2, q);
                            const char* name = p2->mpNameStr;
                            name = (name != NULL) ? name : lbl_eu_80661E08;
                            LayoutSetTextBoxFmtValue(unk80, "txt_suject",
                                          reinterpret_cast<char*>(p2), 0);
                            LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", name,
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
                    unk94->SetFrame(zeroF);
                    unk8C->Animate(0);
                }
            } else if (artId < 3 || artId > 10) {
                if (EneSt_GetSingleton() != NULL) {
                    EneSt_GetSingleton()->selectCursor.reset();
                }
                if (BpsStateSingletonToInt() != NULL) {
                    BpsStateSingletonToInt()->mCursor.reset();
                }
                unk8C->GetRootPane()->SetVisible(true);
                unk8C->SetAnimationEnable(unk90, false);
                unk8C->SetAnimationEnable(unk94, true);
                unk94->SetFrame(zeroF);
                unk8C->Animate(0);
                unk340 = 0;
                unk324 = 4;
                nw4r::lyt::Pane* pane =
                    unk8C->GetRootPane()->FindPaneByName("nul_arts00", true);
                {
                    nw4r::math::VEC3 trans = pane->GetTranslate();
                    trans.x = static_cast<f32>(posX[4]);
                    trans.y = static_cast<f32>(posY[4]);
                    pane->SetTranslate(trans);
                }
                {
                    f32 s = scale[4];
                    pane->SetScale(nw4r::math::VEC2(s, s));
                }
                if (unk328 == 4) {
                    refreshHelpText();
                } else {
                    s16 v = selTab[unk328];
                    char* name = BdatTouchStringCell("MNU_battle",
                                                "name", v);
                    char* help = BdatTouchStringCell("MNU_battle",
                                                "help", v);
                    LayoutSetTextBoxFmtValue(unk80, "txt_suject", name, 0);
                    LayoutSetTextBoxFmtValue(unk80, "txt_helpmess", help,
                                  unk294);
                }
                unk8C->GetRootPane()->FindPaneByName("pic_arrow_o00", true)->SetVisible(true);
                unk8C->GetRootPane()->FindPaneByName("pic_arrow_u00", true)->SetVisible(true);
            }
        }

        // Loop tail: sync the three slot panes' flag bytes with the stock
        // count; then latch/clear unk308 bit (i+8) and swap in the per-slot
        // textures from the arts-elem / arts-pc arcs.
        u32 t = (u32)-(s32)param->unk72 | param->unk72;
        u32 b = t >> 31;
        unk200[i]->SetVisible((t >> 30) & 1);
        unk224[i]->SetVisible(b != 0);
        unk248[i]->SetVisible(b != 0);
        u32 mask = 1u << (i + 8);
        if (b != 0) {
            if (!(unk308 & mask)) {
                unk308 = (unk308 | mask) | 0x20;
            }
            char* tex = MakeTplNameSysFile(param->unk74);
            TPLPalette* res = static_cast<TPLPalette*>(UIBattleFindElemTimg(tex));
            if (res != NULL) {
                PaneSetTexPalette(unk200[i], res);
            }
            tex = MakeTplNameSysFile(param->unk72);
            res = static_cast<TPLPalette*>(UIBattleFindPartyTimg(tex));
            if (res != NULL) {
                PaneSetTexPalette(unk224[i], res);
            }
        } else {
            if (unk308 & mask) {
                unk308 = (unk308 & ~mask) | 0x20;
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
    if (idx >= 4) idx--;  // retail: cmpwi; blt skip; subi (== 4 unreachable)

    // Self-adjust: the null test reads the pre-adjust value (retail:
    // mr r30, r3; beq; subi r30, r3, 0x3e9c) - no separate `move` local.
    cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    // Retail: actor==NULL branches to the shared return-0 block at the end
    // (.L_80109394), so the whole body is wrapped in `if (actor != NULL)`.
    if (actor != NULL) {
        cf::CArtsParam* p = getArtsParamAtCnt(actor->CActorParam_getArtsSetBlock(),
                              idx);
        if (actor->CBattleState_isStatusActive(0xeb) != 0 && p->unk28 == 0x16) {
            return 0;
        }

        // First instance is kept (r31) for the final commit check; the retail
        // re-fetches getInstance() for the mode/flag probes.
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
                    // Flat: one shared battle=0 else (retail .L_80109300).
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

        // Gauge ratio: getMax is virtual on the table; retail calls it twice
        // and divides current (mRatioNum) by max when non-zero, else -1.0f.
        // `if (max)` (float truthiness) keeps retail's value-first fcmpu.
        // The division arm is the fall-through; the -1.0f fallback is the
        // branch target placed after it (retail .L_8010937C layout).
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






