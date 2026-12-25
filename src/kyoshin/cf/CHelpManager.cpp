// High-level C++ reconstruction for kyoshin/cf/CHelpManager

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include <new>
#include "kyoshin/CTitle.hpp"
// cf::CBattleManager comes from CHelpManager.hpp's owning-header include.
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/help/CHelp_Target.hpp"
#include "kyoshin/help/CHelp_ToAttack.hpp"
#include "kyoshin/help/CHelp_Sp.hpp"
#include "kyoshin/help/CHelp_ArtsAttack.hpp"
#include "kyoshin/help/CHelp_EnemyCount.hpp"
#include "kyoshin/help/CHelp_EnemyEnable.hpp"
#include "kyoshin/help/CHelp_Always.hpp"
#include "kyoshin/help/CHelp_EndEvent.hpp"
#include "kyoshin/help/CHelp_ClosePartyMenu.hpp"
#include "kyoshin/help/CHelp_CloseQuestMenu.hpp"
#include "kyoshin/help/CHelp_CloseSysMenu.hpp"
#include "kyoshin/help/CHelp_CloseItemMenu.hpp"
#include "kyoshin/help/CHelp_OpenPartyMenu.hpp"
#include "kyoshin/help/CHelp_Kizuna.hpp"
#include "kyoshin/help/CHelp_ItemCole.hpp"
#include "kyoshin/help/CHelp_ShopSel.hpp"
#include "kyoshin/help/CHelp_ShopBuy.hpp"
#include "kyoshin/help/CHelp_CkKizuna.hpp"
#include "kyoshin/help/CHelp_Exchange.hpp"
#include "kyoshin/help/CHelp_LearnArts.hpp"
#include "kyoshin/help/CHelp_Talk.hpp"
#include "kyoshin/help/CHelp_GameOver.hpp"
#include "kyoshin/help/CHelp_ArtsSet.hpp"
#include "kyoshin/help/CHelp_EtherMake.hpp"
#include "kyoshin/help/CHelp_Pg.hpp"
#include "kyoshin/help/CHelp_LandMark.hpp"
#include "kyoshin/CUICfManager.hpp"


// The help objects: one static instance per tutorial help, polled through
// the per-scenario lists below. The TU's static initializer constructs them.
static cf::CHelp_Target sHelp02(FLAG_TUTORIAL + 0x02, 0x02, 1);
static cf::CHelp_ToAttack sHelp03(FLAG_TUTORIAL + 0x03, 0x03);
static cf::CHelp_Sp sHelp04(FLAG_TUTORIAL + 0x04, 0x04, 1.0f);
static cf::CHelp_ToAttack sHelp05(FLAG_TUTORIAL + 0x05, 0x05);
static cf::CHelp_Always sHelp06(FLAG_TUTORIAL + 0x06, 0x06);
static cf::CHelp_ArtsAttack sHelp07(FLAG_TUTORIAL + 0x07, 0x07);
static cf::CHelp_Sp sHelp08(FLAG_TUTORIAL + 0x08, 0x08, 1.0f);
static cf::CHelp_EnemyCount sHelp09(FLAG_TUTORIAL + 0x09, 0x09);
static cf::CHelp_EnemyEnable sHelp0A(FLAG_TUTORIAL + 0x0A, 0x0A);
static cf::CHelp_ToAttack sHelp0B(FLAG_TUTORIAL + 0x0B, 0x0B);
static cf::CHelp_EndEvent sHelp0C(FLAG_TUTORIAL + 0x0C, 0x0C, NULL);
static cf::CHelp_Always sHelp12(FLAG_TUTORIAL + 0x12, 0x12);
static cf::CHelp_Always sHelp0D(FLAG_TUTORIAL + 0x0D, 0x0D);
static cf::CHelp_Always sHelp0E(FLAG_TUTORIAL + 0x0E, 0x0E);
static cf::CHelp_AlwaysTIPS sHelp26(FLAG_TUTORIAL + 0x26, 0x26);
static cf::CHelp_AlwaysTIPS sHelp57(FLAG_TUTORIAL + 0x57, 0x57);
static cf::CHelp_AlwaysTIPS sHelp22(FLAG_TUTORIAL + 0x22, 0x22);
static cf::CHelp_AlwaysTIPS sHelp23(FLAG_TUTORIAL + 0x23, 0x23);
static cf::CHelp_ClosePartyMenu sHelp0F(FLAG_TUTORIAL + 0x0F, 0x0F);
static cf::CHelp_Always sHelp10(FLAG_TUTORIAL + 0x10, 0x10);
static cf::CHelp_AlwaysTIPS sHelp24(FLAG_TUTORIAL + 0x24, 0x24);
static cf::CHelp_CloseQuestMenu sHelp13(FLAG_TUTORIAL + 0x13, 0x13);
static cf::CHelp_EndEvent sHelp14(FLAG_TUTORIAL + 0x14, 0x14, NULL);
static cf::CHelp_AlwaysTIPS sHelp27(FLAG_TUTORIAL + 0x27, 0x27);
static cf::CHelp_CloseQuestMenu sHelp20(FLAG_TUTORIAL + 0x20, 0x20);
static cf::CHelp_Always sHelp15(FLAG_TUTORIAL + 0x15, 0x15);
static cf::CHelp_Always sHelp19(FLAG_TUTORIAL + 0x19, 0x19);
static cf::CHelp_AlwaysTIPS sHelp2E(FLAG_TUTORIAL + 0x2E, 0x2E);
static cf::CHelp_AlwaysTIPS sHelp29(FLAG_TUTORIAL + 0x29, 0x29);
static cf::CHelp_ClosePartyMenu sHelp16(FLAG_TUTORIAL + 0x16, 0x16);
static cf::CHelp_Always sHelp17(FLAG_TUTORIAL + 0x17, 0x17);
static cf::CHelp_AlwaysTIPS sHelp2A(FLAG_TUTORIAL + 0x2A, 0x2A);
static cf::CHelp_AlwaysTIPS sHelp2B(FLAG_TUTORIAL + 0x2B, 0x2B);
static cf::CHelp_ClosePartyMenu sHelp18(FLAG_TUTORIAL + 0x18, 0x18);
static cf::CHelp_Always sHelp44(FLAG_TUTORIAL + 0x44, 0x44);
static cf::CHelp_EndEvent sHelp1A(FLAG_TUTORIAL + 0x1A, 0x1A, "vs01240050");
static cf::CHelp_AlwaysTIPS sHelp1B(FLAG_TUTORIAL + 0x1B, 0x1B);
static cf::CHelp_AlwaysTIPS sHelp5A(FLAG_TUTORIAL + 0x5A, 0x5A);
static cf::CHelp_EndEvent sHelp28(FLAG_TUTORIAL + 0x28, 0x28, NULL);
static cf::CHelp_EndEvent sHelp11(FLAG_TUTORIAL + 0x11, 0x11, NULL);
static cf::CHelp_ClosePartyMenu sHelp1D(FLAG_TUTORIAL + 0x1D, 0x1D);
static cf::CHelp_ClosePartyMenu sHelp1E(FLAG_TUTORIAL + 0x1E, 0x1E);
static cf::CHelp_EndEvent sHelp2D(FLAG_TUTORIAL + 0x2D, 0x2D, NULL);
static cf::CHelp_AlwaysTIPS sHelp59(FLAG_TUTORIAL + 0x59, 0x59);
static cf::CHelp_EndEvent sHelp54(FLAG_TUTORIAL + 0x54, 0x54, NULL);
static cf::CHelp_ClosePartyMenu sHelp21(FLAG_TUTORIAL + 0x21, 0x21);
static cf::CHelp_ClosePartyMenu sHelp31(FLAG_TUTORIAL + 0x31, 0x31);
static cf::CHelp_EndEvent sHelp32(FLAG_TUTORIAL + 0x32, 0x32, NULL);
static cf::CHelp_CloseSysMenu sHelp1F(FLAG_TUTORIAL + 0x1F, 0x1F);
static cf::CHelp_AlwaysTIPS sHelp30(FLAG_TUTORIAL + 0x30, 0x30);
static cf::CHelp_CloseItemMenu sHelp5D(FLAG_TUTORIAL + 0x5D, 0x5D);
static cf::CHelp_Always sHelp33(FLAG_TUTORIAL + 0x33, 0x33);
static cf::CHelp_AlwaysTIPS sHelp48(FLAG_TUTORIAL + 0x48, 0x48);
static cf::CHelp_EndEvent sHelp34(FLAG_TUTORIAL + 0x34, 0x34, NULL);
static cf::CHelp_EndEvent sHelp1C(FLAG_TUTORIAL + 0x1C, 0x1C, NULL);
static cf::CHelp_AlwaysTIPS sHelp35(FLAG_TUTORIAL + 0x35, 0x35);
static cf::CHelp_AlwaysTIPS sHelp5B(FLAG_TUTORIAL + 0x5B, 0x5B);
static cf::CHelp_EndEvent sHelp36(FLAG_TUTORIAL + 0x36, 0x36, NULL);
static cf::CHelp_OpenPartyMenu sHelp25(FLAG_TUTORIAL + 0x25, 0x25);
static cf::CHelp_EndEventTIPS sHelp37(FLAG_TUTORIAL + 0x37, 0x37, NULL);
static cf::CHelp_ClosePartyMenu sHelp49(FLAG_TUTORIAL + 0x49, 0x49);
static cf::CHelp_CloseSysMenu sHelp5E(FLAG_TUTORIAL + 0x5E, 0x5E);
static cf::CHelp_EndEvent sHelp5C(FLAG_TUTORIAL + 0x5C, 0x5C, NULL);
static cf::CHelp_AlwaysTIPS sHelp38(FLAG_TUTORIAL + 0x38, 0x38);
static cf::CHelp_EndEventTIPS sHelp39(FLAG_TUTORIAL + 0x39, 0x39, NULL);
static cf::CHelp_EndEvent sHelp4A(FLAG_TUTORIAL + 0x4A, 0x4A, NULL);
static cf::CHelp_ClosePartyMenu sHelp4D(FLAG_TUTORIAL + 0x4D, 0x4D);
static cf::CHelp_EndEventTIPS sHelp3A(FLAG_TUTORIAL + 0x3A, 0x3A, NULL);
static cf::CHelp_Kizuna sHelp3B(FLAG_TUTORIAL + 0x3B, 0x3B);
static cf::CHelp_KizunaTIPS sHelp3C(FLAG_TUTORIAL + 0x3C, 0x3C);
static cf::CHelp_ItemCole sHelp3D(FLAG_TUTORIAL + 0x3D, 0x3D);
static cf::CHelp_ShopSel sHelp3F(FLAG_TUTORIAL + 0x3F, 0x3F);
static cf::CHelp_ShopBuy sHelp55(FLAG_TUTORIAL + 0x55, 0x55);
static cf::CHelp_TalkTIPS sHelp2F(FLAG_TUTORIAL + 0x2F, 0x2F, 0, 0, 1);
static cf::CHelp_CloseQuestMenu sHelp40(FLAG_TUTORIAL + 0x40, 0x40);
static cf::CHelp_CkKizuna sHelp41(FLAG_TUTORIAL + 0x41, 0x41);
static cf::CHelp_Target sHelp42(FLAG_TUTORIAL + 0x42, 0x42, 2);
static cf::CHelp_LandMark sHelp43(FLAG_TUTORIAL + 0x43, 0x43, 6);
static cf::CHelp_Exchange sHelp45(FLAG_TUTORIAL + 0x45, 0x45);
static cf::CHelp_LearnArts sHelp46(FLAG_TUTORIAL + 0x46, 0x46, 9);
static cf::CHelp_Talk sHelp4B(FLAG_TUTORIAL + 0x4B, 0x4B, 0x9C, 0, 0);
static cf::CHelp_GameOver sHelp58(FLAG_TUTORIAL + 0x58, 0x58, 0, 0);
static cf::CHelp_GameOver sHelp4C(FLAG_TUTORIAL + 0x4C, 0x4C, 0x11, 1);
static cf::CHelp_Target sHelp4E(FLAG_TUTORIAL + 0x4E, 0x4E, 3);
static cf::CHelp_ArtsSet sHelp4F(FLAG_TUTORIAL + 0x4F, 0x4F, 0x2C);
static cf::CHelp_Talk sHelp50(FLAG_TUTORIAL + 0x50, 0x50, 0x19, 1, 0);
static cf::CHelp_TalkTIPS sHelp51(FLAG_TUTORIAL + 0x51, 0x51, 0x19, 1, 0);
static cf::CHelp_TalkTIPS sHelp52(FLAG_TUTORIAL + 0x52, 0x52, 0x19, 1, 0);
static cf::CHelp_EtherMake sHelp47(FLAG_TUTORIAL + 0x47, 0x47);
static cf::CHelp_EtherMakeTIPS sHelp53(FLAG_TUTORIAL + 0x53, 0x53);
static cf::CHelp_Pg sHelp2C(FLAG_TUTORIAL + 0x2C, 0x2C, 300.0f);

static cf::CHelp* sScenarioHelpList03[] = {&sHelp02, &sHelp03, &sHelp04, NULL};
static cf::CHelp* sScenarioHelpList05[] = {&sHelp05, &sHelp06, &sHelp07, &sHelp08, &sHelp09, &sHelp0A, &sHelp0B, NULL};
static cf::CHelp* sScenarioHelpList06[] = {&sHelp0C, &sHelp12, &sHelp0D, &sHelp0E, &sHelp26, &sHelp57, &sHelp22, &sHelp23, NULL};
static cf::CHelp* sScenarioHelpList08[] = {&sHelp0F, &sHelp10, &sHelp24, NULL};
static cf::CHelp* sScenarioHelpList0C[] = {&sHelp13, NULL};
static cf::CHelp* sScenarioHelpList0D[] = {&sHelp14, &sHelp27, NULL};
static cf::CHelp* sScenarioHelpList0E[] = {&sHelp20, &sHelp15, &sHelp19, &sHelp2E, &sHelp29, NULL};
static cf::CHelp* sScenarioHelpList10[] = {&sHelp16, &sHelp17, &sHelp2A, &sHelp2B, NULL};
static cf::CHelp* sScenarioHelpList11[] = {&sHelp18, &sHelp44, &sHelp1A, &sHelp1B, &sHelp5A, NULL};
static cf::CHelp* sScenarioHelpList12[] = {&sHelp28, NULL};
static cf::CHelp* sScenarioHelpList14[] = {&sHelp11, NULL};
static cf::CHelp* sScenarioHelpList19[] = {&sHelp1D, NULL};
static cf::CHelp* sScenarioHelpList1A[] = {&sHelp1E, NULL};
static cf::CHelp* sScenarioHelpList21[] = {&sHelp2D, &sHelp59, NULL};
static cf::CHelp* sScenarioHelpList23[] = {&sHelp54, NULL};
static cf::CHelp* sScenarioHelpList2C[] = {&sHelp21, NULL};
static cf::CHelp* sScenarioHelpList35[] = {&sHelp31, NULL};
static cf::CHelp* sScenarioHelpList36[] = {&sHelp32, NULL};
static cf::CHelp* sScenarioHelpList37[] = {&sHelp1F, &sHelp30, NULL};
static cf::CHelp* sScenarioHelpList38[] = {&sHelp5D, &sHelp33, &sHelp48, NULL};
static cf::CHelp* sScenarioHelpList3C[] = {&sHelp34, NULL};
static cf::CHelp* sScenarioHelpList46[] = {&sHelp1C, &sHelp35, &sHelp5B, NULL};
static cf::CHelp* sScenarioHelpList60[] = {&sHelp36, NULL};
static cf::CHelp* sScenarioHelpList65[] = {&sHelp25, NULL};
static cf::CHelp* sScenarioHelpList67[] = {&sHelp37, NULL};
static cf::CHelp* sScenarioHelpList6F[] = {&sHelp49, NULL};
static cf::CHelp* sScenarioHelpList7C[] = {&sHelp5E, NULL};
static cf::CHelp* sScenarioHelpList81[] = {&sHelp5C, &sHelp38, NULL};
static cf::CHelp* sScenarioHelpList8A[] = {&sHelp39, NULL};
static cf::CHelp* sScenarioHelpListAF[] = {&sHelp4A, NULL};
static cf::CHelp* sScenarioHelpListD5[] = {&sHelp4D, NULL};
static cf::CHelp* sScenarioHelpList114[] = {&sHelp3A, NULL};

// Help objects polled in every scenario (CHelpManager::mLists[1]).
cf::CHelp* sDefaultHelpList[] = {
    &sHelp3B,
    &sHelp3C,
    &sHelp3D,
    &sHelp3F,
    &sHelp55,
    &sHelp2F,
    &sHelp40,
    &sHelp41,
    &sHelp42,
    &sHelp43,
    &sHelp45,
    &sHelp46,
    &sHelp4B,
    &sHelp58,
    &sHelp4C,
    &sHelp4E,
    &sHelp4F,
    &sHelp50,
    &sHelp51,
    &sHelp52,
    &sHelp47,
    &sHelp53,
    &sHelp2C,
    NULL,
};

// Scenario sequence (CHelpManager::mScenario) -> help objects polled in it.
cf::CHelpTableEntry sScenarioHelpTable[] = {
    {0x03, sScenarioHelpList03},
    {0x05, sScenarioHelpList05},
    {0x06, sScenarioHelpList06},
    {0x08, sScenarioHelpList08},
    {0x0C, sScenarioHelpList0C},
    {0x0D, sScenarioHelpList0D},
    {0x0E, sScenarioHelpList0E},
    {0x10, sScenarioHelpList10},
    {0x11, sScenarioHelpList11},
    {0x12, sScenarioHelpList12},
    {0x14, sScenarioHelpList14},
    {0x19, sScenarioHelpList19},
    {0x1A, sScenarioHelpList1A},
    {0x21, sScenarioHelpList21},
    {0x23, sScenarioHelpList23},
    {0x2C, sScenarioHelpList2C},
    {0x35, sScenarioHelpList35},
    {0x36, sScenarioHelpList36},
    {0x37, sScenarioHelpList37},
    {0x38, sScenarioHelpList38},
    {0x3C, sScenarioHelpList3C},
    {0x46, sScenarioHelpList46},
    {0x60, sScenarioHelpList60},
    {0x65, sScenarioHelpList65},
    {0x67, sScenarioHelpList67},
    {0x6F, sScenarioHelpList6F},
    {0x7C, sScenarioHelpList7C},
    {0x81, sScenarioHelpList81},
    {0x8A, sScenarioHelpList8A},
    {0xAF, sScenarioHelpListAF},
    {0xD5, sScenarioHelpListD5},
    {0x114, sScenarioHelpList114},
    {0, NULL},
};

void cf::CHelpManager::create() {
    cf::CHelpManager::sInstance = new (mtl::MemManager::getHandleMEM2()) cf::CHelpManager();
}

cf::CHelpManager* cf::CHelpManager::sInstance;

void cf::CHelpManager::destroy() {
    // Reset the help-manager singleton: destroy it and clear the global.
    if (cf::CHelpManager::sInstance != NULL) {
        delete cf::CHelpManager::sInstance;
        cf::CHelpManager::sInstance = NULL;
    }
}

cf::CHelpManager::~CHelpManager() {}

// Bind the item array whose key matches the current scenario sequence.
inline void cf::CHelpManager::bindScenarioHelp() {
    for (int i = 0; sScenarioHelpTable[i].mScenario != 0; i++) {
        if (mScenario == sScenarioHelpTable[i].mScenario) {
            mLists[0].bindHelps(sScenarioHelpTable[i].mHelps, 0);
            return;
        }
    }
    mLists[0].bindHelps(NULL, 0);
}

void cf::CHelpManager::reset() {
    mScenario = -1;
    mLearnedArts = 0;
    mAfterGameOver = 0;
    mEnemiesLeft = 0;
    mLists[0].bindHelps(NULL, 0);
    mLists[1].bindHelps(NULL, 0);
    mScenario = cf::CfGameManager::getStoryProgress();
    mLists[1].bindHelps(sDefaultHelpList, 1);
    bindScenarioHelp();
}

void cf::CHelpManager::update() {
    if (gmPauseFlags & 0x1000000) return;
    // Re-sync the list when the scenario sequence moved on.
    if (mScenario != (s32)cf::CfGameManager::getStoryProgress()) {
        mScenario = (s32)cf::CfGameManager::getStoryProgress();
        mLists[1].bindHelps(sDefaultHelpList, 1);
        bindScenarioHelp();
    }
    mLists[0].update();
    mLists[1].update();
    // Refresh the "learned arts" popup state (mirrors isAfterGameOver).
    mGotCollectible = 0;
    mKizunaChanged = 0;
    int cond;
    if (mAfterGameOver == 0) {
        cond = 0;
    } else if (cf::CfGameManager::isSceneReadyForInput() == 0) {
        cond = 0;
    } else if (gmGameFlags.test(0x400000)) {
        cond = 0;
    } else {
        cond = 1;
    }
    if (cond != 0) {
        mAfterGameOver = 0;
    }
}

void cf::CHelpManager::fireArtsLearnedHint() {
    // One-time "arts learned" hint: fire the popup and mark it seen.
    if (getGameFlag(FLAG_TUTORIAL + 0x56) == 0) {
        CUICfManager::queueTutorialMenu(0x56, 0, 0);
        setGameFlag(FLAG_TUTORIAL + 0x56, 1);
    }
}

void cf::CHelpManager::dispatchScenarioHelp() {
    if (mScenario == 3) {
        // bool local: MWCC's -O4,p idiom for the != 0 check (neg/or/srwi).
        bool isActive = getGameFlag(sHelp04.mSeenFlag) != 0;
        if (!isActive) {
            sHelp04.dispatchHelp();
        }
    }
    if (mScenario == 5) {
        bool isActive = getGameFlag(sHelp07.mSeenFlag) != 0;
        if (!isActive) {
            sHelp07.dispatchHelp();
        }
        bool isActive2 = getGameFlag(sHelp08.mSeenFlag) != 0;
        if (!isActive2) {
            sHelp08.dispatchHelp();
        }
    }
}

void cf::CHelpManager::updateBattleHelpState(cf::CfObjectActor* obj) {
    // During battle: record whether the actor list is non-empty.
    if (obj->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) {
        // During battle: record whether the actor list (mActorList3) is
        // non-empty via the inlined reslist size walk.
        mEnemiesLeft = (u8)(cf::CBattleManager::getInstance()->mActorList3.size() != 0);
    }
}

int cf::CHelpManager::isAfterGameOver() {
    if (mAfterGameOver == 0) {
        return 0;
    }
    if (cf::CfGameManager::isSceneReadyForInput() == 0) {
        return 0;
    }
    if (gmGameFlags.test(0x400000)) {
        return 0;
    }
    return 1;
}
