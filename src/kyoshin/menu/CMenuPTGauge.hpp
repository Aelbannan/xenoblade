#pragma once

#include <types.h>
#include <nw4r/lyt.h>

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"

// PTGauge widget state machine:
//   mPhase 0 = entry/appear, 1 = appearing anim, 2 = active, 3 = disappearing anim
//   mActionIdx indexes into the PTMF dispatch table sPTGaugeActionDispatch

// PT gauge battle widget. Retail vtable lbl_eu_80532450: CTTask<IUIBattle>
// primary, IWorkEvent@0x58, IScnRender@0x5C. Size 0xA4.
class CMenuPTGauge : public IUIBattle, public IWorkEvent, public IScnRender {
public:
    CMenuPTGauge(CScn* scene);
    virtual ~CMenuPTGauge();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuPTGauge* create(CProcess* parent, CScn* scene);
    static CMenuPTGauge* sInstance;

    // PTMF dispatch targets (sPTGaugeActionDispatch / sPTGaugeValueDispatch).
    void PTGaugeDispat(s32 partyVal);
    void PTGaugeTickDn(s32 partyVal);
    void PTGaugeSpecUp(s32 partyVal);
    void PTGaugeClsAct(s32 partyVal);
    void PTGaugeEntAct(s32 partyVal);
    void PTGaugeClsAnm(s32 partyVal);
    void PTGaugeIdlAct(s32 partyVal);

    CScn* mScn; // 0x60 -- owning scene; addRenderCB target in Init
    UnkClass_8045F564 mLayoutMem; // 0x64 -- layout memory region
    nw4r::lyt::Layout* mLayout; // 0x74 -- layout draw target
    nw4r::lyt::AnimTransform* mAnimDefault; // 0x78 -- main animation (PTGauge_00)
    nw4r::lyt::AnimTransform* mAnimOpen; // 0x7C -- open animation (PTGauge_01)
    nw4r::lyt::AnimTransform* mAnimClose; // 0x80 -- close animation (PTGauge_02)
    nw4r::lyt::AnimTransform* mAnimIdle; // 0x84 -- idle animation (PTGauge_03)
    nw4r::lyt::AnimTransform* mAnimSpecial; // 0x88 -- special animation (PTGauge_04)
    s32 mPhase; // 0x8C -- FSM phase (0=entry, 1=appearing, 2=active, 3=disappearing)
    s32 mActionIdx; // 0x90 -- substate / PTMF dispatch index (0, 1, 2)
    s32 mGaugeBase; // 0x94 -- gauge starting value
    s32 mGaugePrev; // 0x98 -- gauge display / previous value
    s32 mSpecialGaugeTimer; // 0x9C -- special gauge countdown (300 on special start, -30 per tick; pane width scales by timer/300)
    s32 mGaugeInit; // 0xA0 -- gauge panel initialised flag (non-zero = needs layout fixup)
};

// Minimal abstract mirror of the font object returned by
// CDeviceFont::getFontInfo. Its slot 9 sits at vtable offset 0x24 and
// returns the u32 bound into the gauge's font pane. Never instantiated (no
// ctor), so no vtable is emitted; declaring the call as a genuine virtual
// member makes MWCC emit retail's native r12 dispatch sequence.
struct CMenuPTGaugeFont {
    virtual void sf2() = 0;
    virtual void sf3() = 0;
    virtual void sf4() = 0;
    virtual void sf5() = 0;
    virtual void sf6() = 0;
    virtual void sf7() = 0;
    virtual void sf8() = 0;
    virtual u32 sf9() = 0; // vtable offset 0x24
};

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// Global pointer to the active CMenuPTGauge instance (sda21-relative in retail).

// PTMF dispatch tables owned by this widget: (s32 partyVal) -> void.
typedef void (CMenuPTGauge::*CMenuPTGaugePtmf)(s32);
extern CMenuPTGaugePtmf sPTGaugeActionDispatch[];
extern CMenuPTGaugePtmf sPTGaugeValueDispatch[];

// Free functions defined in this TU (real C++ linkage, retail-mangled names).
CMenuPTGauge* getPTGaugeWord();
void PTGaugeTickSP();
