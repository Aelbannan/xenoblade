#pragma once

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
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

// Shows the helps of the tutorial.
class CHelpManager {
public:
    CHelpManager() {
        mScenario = -1;
        mGotCollectible = false;
        mKizunaChanged = false;
        mLearnedArts = 0;
        mAfterGameOver = 0;
        mEnemiesLeft = 0;
    }

    CHelpListHolder mLists[2]; // 0x0 [0] scenario list, [1] default list
    s32 mScenario;      // 0x10 - scenario number that mLists[0] belongs to
    bool mGotCollectible; // 0x14 - a collection item was picked up
    bool mKizunaChanged;  // 0x15 - a notice about an affinity change was shown
    u8 mLearnedArts;    // 0x16
    u8 mAfterGameOver;  // 0x17 - the game continued after a game over
    u8 mEnemiesLeft;    // 0x18 - the enemy list of the battle was not empty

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
    bool isAfterGameOver();

    static void destroy();

private:
    inline void bindScenarioHelp();

public:

    // name-guess: the only instance, set by the creator and cleared by CHelpManager::destroy.
    static CHelpManager* sInstance;
};

// The helps of one scenario number.
struct CHelpTableEntry {
    s32 mScenario;  // 0x0
    CHelp** mHelps; // 0x4
};

} // namespace cf

namespace cf { class CfObjectActor; }

