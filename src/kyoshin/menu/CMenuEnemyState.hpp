#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/IUICf.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"

// Forward decl: full view is TU-local in CMenuEnemyState.cpp (only the
// pointer is needed for the memberized EneSt_ScanSlotHighlight declaration).
namespace cf { class CfObject; class CfObjectActor; }

// Which of a panel's name panes is shown (EneSt_HighlightPane).
enum MenuEnemyHighlight {
    HIGHLIGHT_NONE,
    HIGHLIGHT_PC,      // "nul_pc"
    HIGHLIGHT_ENEMY,   // "nul_enemmy"
    HIGHLIGHT_TARGET,
};

// Panel entry in the 24-slot panel array at offset 0xA4, each 0x4C bytes.
// Initialised in the ctor do-while loop.  The entry-pointer trick
// (entry = this + idx*0x4C) means entry+0xA4 == &panels[idx]; named
// member access is used throughout.
struct MenuEnemyPanel {
    u32 actorId;                   // +0x00  (panelData+0x00, entry+0xA4)
    nw4r::lyt::Layout* layout1;    // +0x04  (entry+0xA8)
    u32 unk08;                     // +0x08
    nw4r::lyt::Layout* layout2;    // +0x0C  (entry+0xB0)
    u32 unk10;                     // +0x10
    u8 drawLayout0Flag;            // +0x14  (entry[0xB8], panelData[0x14])
    u8 visible;                    // +0x15  (entry[0xB9], panelData[0x15])
    f32 animMarker;                // +0x18  (entry+0xBC)
    u8 unk1C;                      // +0x1C  (entry[0xC0], panelData[0x1c])
    u8 unk1D;                      // +0x1D  (entry[0xC1], panelData[0x1d])
    u8 unk1E;                      // +0x1E  (entry[0xC2])
    u8 unk1F;                      // +0x1F  (entry[0xC3], panelData[0x1f])
    u8 unk20;                      // +0x20
    u8 unk21;                      // +0x21
    u8 unk22;                      // +0x22
    u32 unk24;                     // +0x24
    u8 panelType;                  // +0x28  (entry[0xCC], panelData[0x28])
    u8 unk29;                      // +0x29  (entry[0xCD])
    nw4r::lyt::Pane* obj1;                 // +0x2C  (panelData+0x2C)
    nw4r::lyt::Pane* obj2;                 // +0x30  (panelData+0x30)
    nw4r::lyt::Pane* obj3;                 // +0x34  (panelData+0x34)
    nw4r::lyt::Pane* unk38;       // +0x38
    nw4r::lyt::Pane* unk3C;       // +0x3C
    nw4r::lyt::Pane* unk40;       // +0x40
    nw4r::lyt::Pane* unk44;       // +0x44
    nw4r::lyt::Pane* unk48;       // +0x48

    MenuEnemyPanel()
        : actorId(0), layout1(NULL), unk08(0), layout2(NULL), unk10(0),
          drawLayout0Flag(0), visible(0), animMarker(0.0f), unk1C(0),
          unk1D(0), unk1E(0), unk1F(0), unk20(0), unk21(0), unk22(0), unk24(0),
          panelType(0), unk29(1), obj1(NULL), obj2(NULL), obj3(NULL), unk38(0),
          unk3C(0), unk40(0), unk44(0), unk48(0) {}
};


// Embedded target-select cursor (0x48 bytes at +0x7E4 of CMenuEnemyState).
// Virtual destructor only; the ctor is defined in CMenuEnemyState.cpp.
class CPcSelectCursor {
public:
    // Declared first so the compiler puts the vptr at +0x00.
    CPcSelectCursor();
    virtual ~CPcSelectCursor();

    CScn* field04;                   // +0x04 owning scene
    UnkClass_8045F564 mem08;         // +0x08 (16 B: field08..field14)
    nw4r::lyt::ArcResourceAccessor* field18; // +0x18 shared UI arc
    nw4r::lyt::Layout* layout1C;     // +0x1C
    nw4r::lyt::AnimTransform* anim20; // +0x20
    nw4r::lyt::AnimTransform* anim24; // +0x24
    nw4r::lyt::Pane* field28;        // +0x28
    nw4r::lyt::Pane* field2C;        // +0x2C
    nw4r::lyt::Pane* field30;        // +0x30
    nw4r::lyt::Pane* field34;        // +0x34
    nw4r::lyt::Pane* field38;        // +0x38
    nw4r::lyt::Pane* field3C;        // +0x3C
    u8 byte40;                       // +0x40
    u8 byte41;                       // +0x41
    int field44;                     // +0x44 show/hide state

    // name-guesses: inlined into CMenuEnemyState::Move, their own copies are
    // stripped by the linker (their constants still lead the .sdata2 pool).
    void stepShow();
    void stepHide();
    void stepDecide();
    void update();
    void EneSt_CursorBuild();
    void EneSt_CursorUpdate();
    void activate();
    void toState3();
    void toState4();
    int getFlag();
    void setByte41(u8 value);
    void reset();
};

// IUICf task base (0x00-0x57), the IWorkEvent subobject at +0x58, the
// IScnRender subobject at +0x5C, then the menu fields.
class CMenuEnemyState : public IUICf, public IWorkEvent, public IScnRender {
public:
    void setSelectTarget(u8 target) { selectCursor.setByte41(target); }

    // ---- fields ----
    // 0x060
    CScn* unk60;
    // 0x064-0x073  UnkClass_8045F564 (16 B)
    UnkClass_8045F564 mem64;
    // 0x074
    nw4r::lyt::Layout* unk74;
    // 0x078
    nw4r::lyt::AnimTransform* unk78;
    // 0x07C
    nw4r::lyt::Pane* field7C;
    // 0x080
    nw4r::lyt::Pane* field80;
    // 0x084
    nw4r::lyt::Pane* field84;
    // 0x088
    nw4r::lyt::Pane* field88;
    // 0x08C
    nw4r::lyt::Pane* field8C;
    // 0x090
    nw4r::lyt::Pane* field90;
    // 0x094
    nw4r::lyt::Pane* field94;
    // 0x098
    nw4r::lyt::Pane* field98;
    // 0x09C
    nw4r::lyt::Pane* field9C;
    // 0x0A0
    nw4r::lyt::Pane* fieldA0;
    // 0x0A4-0x7C3  24 panels x 0x4C each
    MenuEnemyPanel panels[24];
    // 0x7C4
    u8 field7C4;
    // 0x7C5-0x7C7
    u8 gap7C5[3];
    // 0x7C8
    f32 field7C8;
    // 0x7CC
    f32 field7CC;
    // 0x7D0
    f32 field7D0;
    // 0x7D4
    u32 field7D4;
    // 0x7D8
    f32 field7D8;
    // 0x7DC
    u32 field7DC;
    // 0x7E0
    u32 field7E0;
    // 0x7E4-0x82B  CPcSelectCursor (0x48 B)
    CPcSelectCursor selectCursor;
    // 0x82C
    u32 field82C;
    // 0x830
    u32 unk830;
    // 0x834
    u8 unk834;
    // 0x835-0x837
    u8 unk835[3];
    // 0x838
    f32 unk838;

    static CMenuEnemyState* sInstance;
    static CMenuEnemyState* create(CProcess* parent, CScn* scene, u32 objectId);

    CMenuEnemyState(CScn* scn);
    virtual ~CMenuEnemyState();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void EneSt_PositionPanel(MenuEnemyPanel* panel, ml::CVec3& pos, ml::CVec3& basePos);
    void EneSt_UpdatePanelHighlight(MenuEnemyPanel* panel);
    void EneSt_HighlightPane(MenuEnemyPanel* panel, int which);
    void EneSt_RefreshNameColor(MenuEnemyPanel* panel);
    void EneSt_RefreshMenu();
    void EneSt_ScanSlotHighlight(cf::CfObjectActor* actor2);
    void pulseTarget(cf::CfObject* obj, u32 targetId);
    void registerPanel(u32 actorId);
    void markUnk54();
    void scalePaneWidths(MenuEnemyPanel* panel, f32 v128, f32 v12c);
    void updateIndicator(MenuEnemyPanel* panel, f32 v128, f32 v12c);
    void searchHighlightTexture(MenuEnemyPanel* panel, cf::CfObjectActor* actor2);
};

// The live enemy-state menu (CMenuEnemyState::sInstance), or NULL.
CMenuEnemyState* EneSt_GetSingleton();
