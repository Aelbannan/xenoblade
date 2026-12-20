#pragma once

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

namespace cf {

class CfObjectActor;

// 8-byte list holder embedded at CHelpManager +0x0 and +0x8. Holds a
// NULL-terminated array of pointers to CHelp-derived objects; each element's
// interface-table pointer sits at +0x8 (see CHelp).
struct CHelpListHolder {
    CHelpListHolder();

    void** mItems; // 0x0
    u8 mFlag;      // 0x4
    u8 pad_5[3];   // 0x5..0x7
};

} // namespace cf

// List helpers (defined in CHelpListHolder.cpp; retail calls them with real
// `bl`s from CHelpManager.o).
void bindHelpListItems(cf::CHelpListHolder* self, void** items, u8 flag);
void clearHelpList(cf::CHelpListHolder* self);

namespace cf {

// Tutorial-help manager (size 0x20). The vptr follows the members (+0x1C);
// ~CHelpManager is the key function, so CHelpManager.o emits the vtable.
class CHelpManager {
public:
    CHelpManager() {
        mField10 = -1;
        mField14 = 0;
        mField15 = 0;
        mLearnArtsFlag = 0;
        mField17 = 0;
        mField18 = 0;
    }

    CHelpListHolder mLists[2]; // 0x0 [0] scenario list, [1] default list
    s32 mField10;           // 0x10 scenario sequence (signed: retail compares with cmpw)
    u8 mField14;            // 0x14
    u8 mField15;            // 0x15
    u8 mLearnArtsFlag;      // 0x16
    u8 mField17;            // 0x17
    u8 mField18;            // 0x18
    // 0x1C: vtable

    virtual ~CHelpManager();

    // One-time "arts learned" tutorial popup (called on the game-clear screen).
    void fireArtsLearnedHint();

    // Builds the singleton in MEM2 (called once from CfGameManager's first boot).
    static void create();

    // name-guess: retail .sbss singleton (US/EU lbl_eu_80664A10; JP unnamed),
    // set by the creator and cleared by destroyHelpManager.
    static CHelpManager* sInstance;
};

// 8-byte entry of the scenario-help table (sScenarioHelpTable): mKey is compared
// against CHelpManager::mField10; mItems is a NULL-terminated CHelp array.
struct CHelpTableEntry {
    s32 mKey;      // 0x0 (signed: retail compares with cmpw)
    void** mItems; // 0x4
};

// updateBattleHelpState takes the real battle actor state (its voice-state
// header declares the flags word at +0x3F08).


} // namespace cf

// Help-popup gate (CHelpManager.cpp; also called by CHelp_GameOver).
extern "C" int isHelpPopupReady(cf::CHelpManager* self);

// Battle-manager hooks (retail-unmangled).
namespace cf { class CfObjectActor; }

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern u32 gmPauseFlags; // menu-open flag (bit 24)
u32 CHelp_ForwardPartyNotice(); // help-active check (trampoline to MenuTutorialIsCreated)
void dispatchScenarioHelp(cf::CHelpManager* manager);
void updateBattleHelpState(cf::CHelpManager* manager, cf::CfObjectActor* obj);
extern "C" void destroyHelpManager();
