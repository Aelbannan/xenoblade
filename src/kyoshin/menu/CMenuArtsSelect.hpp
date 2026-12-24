#pragma once

#include <types.h>

struct CTagProcessor;
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn.hpp"
#include <nw4r/lyt/lyt_layout.h>
#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"


namespace cf { class CfObjectModel; class CfObjectEff; }

// Arts-select battle menu. Retail vtable lbl_eu_8052C084 / RTTI base list
// lbl_eu_8052C158: CTTask<IUIBattle> primary, IWorkEvent@0x58,
// IScnRender@0x5C, cf::IObjectInfo@0x60.
class CMenuArtsSelect : public IUIBattle,
                        public IWorkEvent,
                        public IScnRender,
                        public cf::IObjectInfo {
public:
    CMenuArtsSelect(CScn* scn);
    virtual ~CMenuArtsSelect();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    // The spawned arts-select ref object (spGaugeEffect) reports its own
    // teardown through its owner-interface link (+0xB0).
    virtual void releaseEffect(cf::CfObjectEff* eff);

    void func_80104454();
    void updatePageMode();
    void placeCursor(nw4r::lyt::Pane* pane);
    bool isTalentGaugeReady();
    void cancelSelect();
    void showModeText();
    void showArtText();
    void handleConfirm();
    void advanceConfirmState();
    void driveArtsGauge();
    void updateSlotRecast(s32 i);
    void driveTalentGauge();
    void updateSlotGauge(s32 index);
    void updateSlotHighlight(s32 index);
    void advanceSlotToggle(s32 index);
    void refreshHelpText();
    void refreshPaneTextures();
    int isSlotAvailable(s32 index);
    int checkSlotUsable(s32 index);
    void updateSlotStates();
    void bindEntryPanes();
    int shouldStayOpen();
    int checkArtUsable();
    int checkTalentUse();

    CScn* mScn; // 0x64
    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x68 UI archive accessor
    UnkClass_8045F564 unk6C; // 0x6C
    CArtsSelectState mSelState; // 0x7C confirmed selection
    u8 unk7F;
    nw4r::lyt::Layout* unk80; // 0x80
    nw4r::lyt::AnimTransform* unk84; // 0x84
    nw4r::lyt::AnimTransform* unk88; // 0x88
    nw4r::lyt::Layout* unk8C; // 0x8C
    nw4r::lyt::AnimTransform* unk90; // 0x90
    nw4r::lyt::AnimTransform* unk94; // 0x94
    nw4r::lyt::Layout* unk98; // 0x98
    nw4r::lyt::AnimTransform* unk9C; // 0x9C
    nw4r::lyt::AnimTransform* unkA0; // 0xA0
    nw4r::lyt::Layout* unkA4[8]; // 0xA4
    nw4r::lyt::AnimTransform* unkC4[8]; // 0xC4
    nw4r::lyt::AnimTransform* unkE4[8]; // 0xE4
    nw4r::lyt::Layout* unk104[9]; // 0x104
    nw4r::lyt::AnimTransform* unk128[9]; // 0x128
    nw4r::lyt::AnimTransform* unk14C[9]; // 0x14C
    nw4r::lyt::Layout* unk170[9]; // 0x170
    nw4r::lyt::AnimTransform* unk194[9]; // 0x194
    nw4r::lyt::Layout* unk1B8[9]; // 0x1B8 - cbRenderBefore loop keyed by unk30C bits
    nw4r::lyt::AnimTransform* unk1DC[9]; // 0x1DC
    nw4r::lyt::Pane* unk200[9]; // 0x200 - indexed (i+1)%9 in cbRenderBefore
    nw4r::lyt::Pane* unk224[9]; // 0x224
    nw4r::lyt::Pane* unk248[9]; // 0x248
    nw4r::lyt::Pane* unk26C[7]; // 0x26C..0x284 - visibility flag group
    u8 unk288; // 0x288
    u8 unk289[8]; // 0x289..0x290 - ctor clears per-slot bytes
    u8 unk291; // 0x291
    u8 unk292[0x294 - 0x292];
    CTagProcessor* unk294; // 0x294 message tag processor
    s32 unk298; // 0x298 - main FSM / cbRenderBefore loop-1 gate (drawn when > 1)
    s32 unk29C; // 0x29C - secondary FSM when unk328 == 4
    s32 unk2A0[8]; // 0x2A0 - per-art slot substate (9/10/11)
    s32 unk2C0[9]; // 0x2C0 - per-slot mode, compared against 0xC
    s32 unk2E4[9]; // 0x2E4 - per-slot alt mode (0x10..0x13)
    u32 unk308; // 0x308 - render flag bits (cbRenderBefore)
    u16 unk30C; // 0x30C - per-slot (unk1B8) visibility bits
    u8 unk30E[0x310 - 0x30E];
    u32 unk310; // 0x310 - per-slot (unk104) latch bits 0..8
    u32 unk314; // 0x314 - per-slot (unk170) latch bits 0..8
    u32 unk318; // 0x318 - per-slot (unkA4) latch bits 0..7
    s32 unk31C; // 0x31C
    u8 unk320; // 0x320
    u8 unk321[0x324 - 0x321];
    s32 unk324; // 0x324 - compared to 4 after refreshPaneTextures
    s32 unk328; // 0x328 - render mode (unk98 draw gate == 4)
    u32 unk32C; // 0x32C
    s32 unk330; // 0x330
    u8 unk334; // 0x334
    u8 unk335; // 0x335
    u8 unk336; // 0x336
    u8 unk337[0x340 - 0x337];
    u16 unk340; // 0x340 - gate for per-slot (unkA4) draw call
    u8 unk342[0x344 - 0x342];
    f32 unk344; // 0x344
    u8 unk348; // 0x348 - party-target latch

    static CMenuArtsSelect* spInstance;
    // The spawned arts-select ref effect (npc actor 0xB5); Term unlinks it.
    static cf::CfObjectEff* spGaugeEffect;
};

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
extern "C" void CUICfManager_queueMoveBaseMenu();

