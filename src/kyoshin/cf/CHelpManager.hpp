#pragma once

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

namespace cf {

class CfObjectActor;

class CHelp;

// A list of helps that are polled each frame.
struct CHelpListHolder {
    CHelpListHolder();

    // helps ends with a null pointer. Resets each of them.
    void bindHelps(CHelp** helps, u8 pollAll);
    // Shows the helps that are triggered and were not shown before. Drops the
    // list once all were shown.
    void update();

    CHelp** mHelps; // 0x0
    u8 mPollAll;    // 0x4 - otherwise only the first one that was not shown yet
};

// Tutorial-help manager (size 0x20). The vptr follows the members (+0x1C);
// ~CHelpManager is the key function, so CHelpManager.o emits the vtable.
class CHelpManager {
public:
    CHelpManager() {
        mScenario = -1;
        mGotCollectible = 0;
        mKizunaChanged = 0;
        mLearnedArts = 0;
        mAfterGameOver = 0;
        mEnemiesLeft = 0;
    }

    CHelpListHolder mLists[2]; // 0x0 [0] scenario list, [1] default list
    s32 mScenario;      // 0x10 - scenario number that mLists[0] belongs to
    u8 mGotCollectible; // 0x14 - a collection item was picked up
    u8 mKizunaChanged;  // 0x15 - a notice about an affinity change was shown
    u8 mLearnedArts;    // 0x16
    u8 mAfterGameOver;  // 0x17 - the game continued after a game over
    u8 mEnemiesLeft;    // 0x18 - the enemy list of the battle was not empty
    // 0x1C: vtable

    virtual ~CHelpManager();

    // One-time "arts learned" tutorial popup (called on the game-clear screen).
    void fireArtsLearnedHint();

    // Builds the singleton in MEM2 (called once from CfGameManager's first boot).
    static void create();

    void reset();
    void update();
    // Both are defined in CMenuUpdate.cpp.
    void setKizunaChanged();
    static CHelpManager* getInstance();
    // Scenario-specific battle hints (CBattleManager).
    void dispatchScenarioHelp();
    void updateBattleHelpState(CfObjectActor* obj);
    // The game continued after a game over and takes input again.
    int isAfterGameOver();

private:
    inline void bindScenarioHelp();

public:

    // name-guess: retail .sbss singleton (US/EU lbl_eu_80664A10; JP unnamed),
    // set by the creator and cleared by destroyHelpManager.
    static CHelpManager* sInstance;
};

// The helps of one scenario number.
struct CHelpTableEntry {
    s32 mScenario;  // 0x0
    CHelp** mHelps; // 0x4
};

// updateBattleHelpState takes the real battle actor state (its voice-state
// header declares the flags word at +0x3F08).


} // namespace cf

// Battle-manager hooks (retail-unmangled).
namespace cf { class CfObjectActor; }

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" void destroyHelpManager();
