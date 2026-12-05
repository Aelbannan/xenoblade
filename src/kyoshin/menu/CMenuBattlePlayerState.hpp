#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/menu/CMenuBattleDamageQueue.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

namespace cf { class CfObjectActor; }

// Layout for actor fields accessed via byte-offset arithmetic
// (actor is cf::CfObjectPc*, accessed via MenuBpsActorFields offsets)
struct MenuBpsActorFields {
    u8 pad_00[0x3f28];
    u16 unk3f28;  // +0x3f28: low byte snapshotted into CMenuBattlePlayerStateSlot::unk204
};

// C++-mangled retail helper findObjectById__Fi (actor id -> action source).
// Declared here (not in CfObjectPc.hpp) so this TU avoids that header's
// `extern void* ::cf::CfBdat::spItmWpnListFileData` clashing with code_80135FDC.hpp's u32 form.
void* findObjectById(int id);

// Layout for handle returned by findObjectById
struct Func800B708C_Ret {
    u8 pad_00[0x64];
    u32 unk64;    // +0x64: bit flags read by Move()/BpsStateQueueDamage
    u8 pad_68[0x8C - 0x68];
    u16 unk8C;    // +0x8C: low byte = party id matched against the party table
};

// Target of CMenuBattlePlayerStateSlot::unk208 (actor vf290 result): party
// state table with 0xC4-strided per-index rows.
struct MenuBpsPartyEntry {
    u32 unk00;            // +0x00: nonzero = occupied
    u8 pad_04[0x20 - 0x04];
};
struct MenuBpsPartyRow {
    MenuBpsPartyEntry entries[6]; // stride 0x20; BpsStateUpdateHpGauge scans [1..5]
    u8 pad_C0[0xC4 - 0xC0];       // row stride 0xC4
};
struct MenuBpsActorState {
    MenuBpsPartyRow rows[4]; // +0x00: rows[idx], stride 0xC4
    u8 pad_310[0x888 - 0x310];
    s32 unk888[4];        // +0x888: per-index values (read as s32 in BpsStateUpdateHpGauge)
    u8 pad_898[0x89C - 0x898];
    u32 unk89C;           // +0x89C: low byte is the row index / party count
};

// Per-party slot (stride 0x270). Exception table: member array at 0x74, count 3.
struct CMenuBattlePlayerStateSlot {
    // Default ctor (0x8010BE00, emitted weak after the BPS ctor): only the
    // queue member is constructed.
    CMenuBattlePlayerStateSlot() {}
    // Per-index ctor: the BPS ctor assigns one of these temporaries into
    // each mSlots[i] (retail stages it on the stack, then the implicit
    // operator= copies it over). The pane pointers +0x44..+0x70 are left
    // uninitialised, as in retail.
    CMenuBattlePlayerStateSlot(u8 index) {
        unk00 = NULL;
        unk04 = NULL;
        unk08 = NULL;
        unk0C = NULL;
        unk10 = NULL;
        unk14 = NULL;
        unk18 = NULL;
        unk1C = NULL;
        unk20 = NULL;
        unk24 = NULL;
        unk28 = NULL;
        unk2C = NULL;
        unk30 = NULL;
        unk34 = NULL;
        unk38 = NULL;
        unk3C = NULL;
        unk40 = NULL;
        unk204 = 0;
        unk208 = 0;
        unk20C = 0;
        unk210 = 0;
        unk214 = 0;
        unk218 = 0;
        unk21C = 0;
        unk220 = 0.0f;
        unk224 = 0.0f;
        unk228 = 0.0f;
        unk22C = -1.0f;
        unk230 = 0;
        unk234 = 0;
        unk238 = 0;
        unk23C = 0;
        unk25C = 0;
        unk240 = 0;
        unk244 = 0;
        unk248 = 4;
        unk24C = 0;
        unk250 = 6;
        unk254 = 0xb;
        unk258 = index;
        unk260 = 0;
        unk264 = 0.0f;
        unk268 = 0;
        unk26C = 0;
    }
    // Empty user dtor: retail __construct_array gets a real element dtor
    // (0x8010BF20, emitted weak after the default ctor).
    ~CMenuBattlePlayerStateSlot() {}

    nw4r::lyt::Layout* unk00; // +0x00 → this+0x74
    nw4r::lyt::AnimTransform* unk04; // +0x04 → this+0x78
    nw4r::lyt::Layout* unk08; // +0x08 → this+0x7c
    nw4r::lyt::AnimTransform* unk0C; // +0x0C → this+0x80
    nw4r::lyt::AnimTransform* unk10; // +0x10 → this+0x84
    nw4r::lyt::AnimTransform* unk14; // +0x14 → this+0x88
    nw4r::lyt::Layout* unk18; // +0x18 → this+0x8c
    nw4r::lyt::AnimTransform* unk1C; // +0x1C → this+0x90
    nw4r::lyt::Layout* unk20; // +0x20 → this+0x94
    nw4r::lyt::AnimTransform* unk24; // +0x24 → this+0x98
    nw4r::lyt::Layout* unk28; // +0x28 → this+0x9c
    nw4r::lyt::AnimTransform* unk2C; // +0x2C → this+0xA0
    nw4r::lyt::AnimTransform* unk30; // +0x30 → this+0xA4
    nw4r::lyt::AnimTransform* unk34; // +0x34 → this+0xA8
    nw4r::lyt::AnimTransform* unk38; // +0x38 → this+0xAC
    nw4r::lyt::AnimTransform* unk3C; // +0x3C → this+0xB0
    nw4r::lyt::AnimTransform* unk40; // +0x40 → this+0xB4
    nw4r::lyt::Pane* unk44; // +0x44: "Txt_Dr_Lv"
    nw4r::lyt::Pane* unk48; // +0x48: "Txt_Dr"
    nw4r::lyt::Pane* unk4C; // +0x4C: "Txt_LvNum"
    nw4r::lyt::Pane* unk50; // +0x50: "N_HpGauge"
    nw4r::lyt::Pane* mField54; // +0x54: "N_HpGauge_Max"
    nw4r::lyt::Pane* unk58; // +0x58: "N_Tension"
    nw4r::lyt::Pane* unk5C; // +0x5C: "N_Tension_Gauge"
    nw4r::lyt::Pane* unk60; // +0x60: "N_PartyOn"
    nw4r::lyt::Pane* unk64; // +0x64: "N_ArtsEn"
    nw4r::lyt::Pane* unk68; // +0x68: "N_Tension_Star"
    nw4r::lyt::Pane* unk6C; // +0x6C: "N_Level_Star"
    nw4r::lyt::Pane* unk70; // +0x70: "N_AutoHeal"
    // +0x74..+0x204: damage-number queue (sub-layout + digit slots); its
    // inline ctor is the whole body of the implicit slot ctor (0x8010BE00).
    CMenuBattleDamageQueue mQueue;
    u8 unk204; // +0x204: snapshot of actor+0x3f28 (low byte)
    u32 unk208; // +0x208
    u32 unk20C; // +0x20C: previous vt+0x108 value
    u32 unk210; // +0x210: current HP
    u32 unk214; // +0x214: current max HP
    u32 unk218; // +0x218
    u32 unk21C; // +0x21C: previous unk218
    f32 unk220; // +0x220: HP ratio (0..100)
    f32 unk224; // +0x224: tension-like A
    f32 unk228; // +0x228: tension-like B
    f32 unk22C; // +0x22C: displayed tension A
    u32 unk230; // +0x230
    u32 unk234; // +0x234: previous unk230 (mode snapshot)
    u32 unk238; // +0x238
    u32 unk23C; // +0x23C: previous unk238
    u8 unk240; // +0x240: dirty / in-combat gate
    u32 unk244; // +0x244 → this+0x2b8: per-slot anim state / active gate
    u32 unk248; // +0x248: ctor default 4
    u32 unk24C; // +0x24C: quantized gauge width / anim scratch
    u32 unk250; // +0x250: ctor default 6
    u32 unk254; // +0x254: ctor default 0xb
    u32 unk258; // +0x258: slot index
    u32 unk25C; // +0x25C → this+0x2d0: per-layout draw flag bits
    u8 unk260; // +0x260: mode-change jingle gate (from gmGameFlags bit 26)
    f32 unk264; // +0x264
    u32 unk268; // +0x268: last matched arts-icon slot cursor
    u32 unk26C; // +0x26C: last matched level-icon cursor
};

// Selection cursor embedded at CMenuBattlePlayerState+0x7CC (vtable
// 0x8052C42C / RTTI 0x80661E20 are this TU's data). The ctor is inline in the
// BPS ctor (vptr, mMemRegion, then the field stores); the virtual dtor is the
// first function of the retail TU (0x8010B170).
class CPcSelectCursor01 {
public:
    CPcSelectCursor01()
        : field_0x14(NULL), mLayout(NULL), mAnim1(NULL), field_0x20(NULL),
          field_0x24(NULL), field_0x28(1), field_0x2C(0) {}
    virtual ~CPcSelectCursor01();

    UnkClass_8045F564 mMemRegion;         // 0x04 scratch region (0x10 bytes)
    void* field_0x14;                     // 0x14
    nw4r::lyt::Layout* mLayout;           // 0x18
    nw4r::lyt::AnimTransform* mAnim1;     // 0x1C first anim transform
    nw4r::lyt::AnimTransform* field_0x20; // 0x20
    nw4r::lyt::AnimTransform* field_0x24; // 0x24
    u8 field_0x28;                        // 0x28 anim-done flag
    u8 field_0x29;                        // 0x29 selected row
    s32 field_0x2C;                       // 0x2C state word
}; // size 0x30

class CMenuBattlePlayerState : public IUIBattle,
                               public IWorkEvent,
                               public IScnRender {
public:
    CMenuBattlePlayerState(CScn* scn);
    virtual ~CMenuBattlePlayerState();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    // IWorkEvent @0x58; IScnRender @0x5c (extab)
    CScn* mScn; // 0x60
    UnkClass_8045F564 unk64; // 0x64
    CMenuBattlePlayerStateSlot mSlots[3]; // 0x74
    f32 unk7C4; // 0x7c4: full-HP hold timer
    u8 unk7C8; // 0x7c8: once-guard for playUISound(0x9a)
    u8 unk7C9; // 0x7c9: cbRenderBefore early-out gate (skip render when nonzero)
    CPcSelectCursor01 mCursor; // 0x7cc
    void BpsStateUpdateSlotArts(cf::CfObjectActor* actor, CMenuBattlePlayerStateSlot* slot);
    void BpsStateActivateSlot(CMenuBattlePlayerStateSlot* slot, u32 index);
    void BpsStateRefreshSlot(CMenuBattlePlayerStateSlot* slot);
};

// cbRenderBefore is a real virtual member declared above; the render thunk
// declares the retail C-linkage entry locally where its ABI is required.

// BDAT message-table pointer: declared by cf/object/CBattleState.hpp as
// `extern u8* ::cf::CfBdat::spBtlBuffListFileData;`.
// Per-level HP-gauge width table indexed by the quantized gauge value.
extern f32 sBpsHpGaugeWidths[5];

struct CMenuBattleDamageQueue;
// Draws one queued damage number; the caller embeds the queue object at
// slot+0x74 (sub-layout resource region).
void BtlDmg_QueueDraw(CMenuBattleDamageQueue* queue);

// Pane/material helpers from code_80135FDC.cpp not yet declared elsewhere.
// SetLayoutSelfText / BdatTouchStringCell / MakeTplNameSysFile come from code_80135FDC.hpp.
// Unmangled retail symbol (the CUICfManager static emits the mangled name).
