#pragma once

#include <types.h>
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/lyt.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/IUICf.hpp"
#include "kyoshin/menu/PcCursorState.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"

namespace cf { class CfObject; class CfObjectActor; }

// Which of a panel's HP bars is shown.
enum MenuEnemyBar {
    BAR_NONE,
    BAR_PC,      // "nul_pc"
    BAR_ENEMY,   // "nul_enemmy"
    BAR_TARGET,  // the wider one of the selected target, "nul_tg"
};

// What is shown over one object: a marker, and for characters and enemies the HP bar.
struct MenuEnemyPanel {
    u32 actorId; // +0x00 id of the object
    nw4r::lyt::Layout* gaugeLayout; // +0x04
    u32 unk08; // +0x08
    nw4r::lyt::Layout* targetLayout; // +0x0C
    u32 unk10; // +0x10
    bool hideGauge; // +0x14 no battle, or no actor (name-guess)
    u8 visible; // +0x15
    f32 depth; // +0x18 sort key (name-guess)
    u8 isPc; // +0x1C
    u8 isEnemy; // +0x1D
    u8 isNpc; // +0x1E
    u8 isPoint; // +0x1F
    u8 isTbox; // +0x20
    u8 isTargetPoint; // +0x21
    u8 isSymbolMark; // +0x22
    u32 level; // +0x24
    u8 isSelected; // +0x28 the target of the player (name-guess)
    u8 inView; // +0x29 (name-guess)
    nw4r::lyt::Pane* bsPic; // +0x2C
    nw4r::lyt::Pane* sensesPic; // +0x30
    nw4r::lyt::Pane* marksPane; // +0x34
    nw4r::lyt::Pane* cursorPic; // +0x38
    nw4r::lyt::Pane* cursorPane; // +0x3C
    nw4r::lyt::Pane* samePartyPic; // +0x40 the enemy is in the party of the target (name-guess)
    nw4r::lyt::Pane* targetPane; // +0x44
    nw4r::lyt::Pane* debuffMarkPic; // +0x48 one of four debuffs (name-guess)

    MenuEnemyPanel()
        : actorId(0), gaugeLayout(nullptr), unk08(0), targetLayout(nullptr), unk10(0),
          hideGauge(false), visible(0), depth(0.0f), isPc(0),
          isEnemy(0), isNpc(0), isPoint(0), isTbox(0), isTargetPoint(0), isSymbolMark(0), level(0),
          isSelected(0), inView(1), bsPic(nullptr), sensesPic(nullptr), marksPane(nullptr), cursorPic(nullptr),
          cursorPane(nullptr), samePartyPic(nullptr), targetPane(nullptr), debuffMarkPic(nullptr) {}
    void setKind(const cf::CfObject* object);

    // name-guess: assign. Gives the panel to an object.
    void assign(u32 id, u8 selected) {
        actorId = id;
        visible = 1;
        depth = 0.0f;
        hideGauge = true;
        level = 0;
        isSelected = selected;
    }

    // name-guess: hideMarks. Until it is known which of them the object has.
    void hideMarks() {
        sensesPic->SetVisible(false);
        marksPane->SetVisible(false);
        cursorPane->SetVisible(false);
        samePartyPic->SetVisible(false);
        bsPic->SetVisible(false);
    }
};

// Cursor over the party member that an art is aimed at.
class CPcSelectCursor {
public:
    CPcSelectCursor();
    virtual ~CPcSelectCursor();

    CScn* mScene; // +0x04
    CLayoutRegion mMemRegion; // +0x08
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x18 the common UI archive
    nw4r::lyt::Layout* mpLayout; // +0x1C
    nw4r::lyt::AnimTransform* mAnimIn; // +0x20 "_in"
    nw4r::lyt::AnimTransform* mAnimOn; // +0x24 "_on"
    nw4r::lyt::Pane* mCursorPane; // +0x28
    nw4r::lyt::Pane* mCursorPic02; // +0x2C
    nw4r::lyt::Pane* mCursorPic03; // +0x30
    nw4r::lyt::Pane* mCursorFPane; // +0x34
    nw4r::lyt::Pane* mCursorFPic02; // +0x38
    nw4r::lyt::Pane* mCursorFPic03; // +0x3C
    bool mIdle; // +0x40 no animation runs
    u8 mTarget; // +0x41 row of the party member
    int mState; // +0x44 a PcCursorState

    // name-guesses
    void stepShow();
    void stepHide();
    void stepDecide();
    void update();
    void build();
    void updatePosition();
    void activate();
    void close();
    void decide();
    bool isIdle();
    void setTarget(u8 value);
    void reset();
};

// The markers and HP bars over the objects, and the name and level of the target.
class CMenuEnemyState : public IUICf, public IWorkEvent, public IScnRender {
public:
    void setSelectTarget(u8 target) { mSelectCursor.setTarget(target); }

    // 0x060
    CScn* mScene;
    // 0x064-0x073  CLayoutRegion (16 B)
    CLayoutRegion mMemRegion;
    // 0x074
    nw4r::lyt::Layout* mInfoLayout;
    // 0x078
    nw4r::lyt::AnimTransform* mInfoAnimLoop;
    // 0x07C
    nw4r::lyt::Pane* mNpcPane;
    // 0x080
    nw4r::lyt::Pane* mEnemyPane;
    // 0x084
    nw4r::lyt::Pane* mEnemySPane;
    // 0x088
    nw4r::lyt::Pane* mEnemyGPane;
    // 0x08C
    nw4r::lyt::Pane* mGaugePic0;
    // 0x090
    nw4r::lyt::Pane* mGaugePic1;
    // 0x094
    nw4r::lyt::Pane* mDebuffPic;
    // 0x098
    nw4r::lyt::Pane* mBuffPic;
    // 0x09C
    nw4r::lyt::Pane* mSensesPic;
    // 0x0A0
    nw4r::lyt::Pane* mMarksPane;
    // 0x0A4-0x7C3  24 mPanels x 0x4C each
    MenuEnemyPanel mPanels[24];
    // 0x7C4
    u8 mReady;
    // 0x7C5-0x7C7
    u8 pad_7C5[3];
    // 0x7C8
    f32 mPcBarWidth;
    // 0x7CC
    f32 mEnemyBarWidth;
    // 0x7D0
    f32 mTargetBarWidth;
    // 0x7D4
    u32 mLastTargetId; // name-guess
    // 0x7D8
    f32 mStatusTimer; // name-guess
    // 0x7DC
    u32 mDebuffIndex;
    // 0x7E0
    u32 mBuffIndex;
    // 0x7E4-0x82B  CPcSelectCursor (0x48 B)
    CPcSelectCursor mSelectCursor;
    // 0x82C
    u32 mTargetId;
    // 0x830
    u32 mPulseId; // name-guess
    // 0x834
    u8 mPulseFalling; // name-guess
    // 0x835-0x837
    u8 pad_835[3];
    // 0x838
    f32 mPulseValue; // name-guess

    static CMenuEnemyState* sInstance;
    static CMenuEnemyState* create(CProcess* parent, CScn* scene, u32 objectId);

    CMenuEnemyState(CScn* scn);
    virtual ~CMenuEnemyState();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void positionPanel(MenuEnemyPanel* panel, ml::CVec3& pos, ml::CVec3& basePos);
    void updateTargetInfo(MenuEnemyPanel* panel);
    void showBar(MenuEnemyPanel* panel, int which);
    void updateMarkerColor(MenuEnemyPanel* panel);
    void updateTargetPanel();
    void updateStatusIcons(cf::CfObjectActor* actor2);
    void pulseTarget(cf::CfObject* obj, u32 targetId);
    void registerPanel(u32 actorId);
    void requestRemove();
    void updateBars(MenuEnemyPanel* panel, f32 hp, f32 maxHp);
    void updateVisionDamage(MenuEnemyPanel* panel, f32 hp, f32 maxHp);
    void updateDebuffMark(MenuEnemyPanel* panel, cf::CfObjectActor* actor2);

    // The live enemy-state menu (CMenuEnemyState::sInstance), or NULL.
    static CMenuEnemyState* getInstance();
};

