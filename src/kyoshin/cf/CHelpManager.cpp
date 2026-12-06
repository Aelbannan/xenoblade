// High-level C++ reconstruction for kyoshin/cf/CHelpManager

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CHelpManager.hpp"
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


// The help objects: one static instance per tutorial help, polled through
// the per-scenario lists below. The TU's static initializer constructs them.
static cf::CHelp_Target sHelp02(0x3341, 0x02, 1);
static cf::CHelp_ToAttack sHelp03(0x3342, 0x03);
static cf::CHelp_Sp sHelp04(0x3343, 0x04, 1.0f);
static cf::CHelp_ToAttack sHelp05(0x3344, 0x05);
static cf::CHelp_Always sHelp06(0x3345, 0x06);
static cf::CHelp_ArtsAttack sHelp07(0x3346, 0x07);
static cf::CHelp_Sp sHelp08(0x3347, 0x08, 1.0f);
static cf::CHelp_EnemyCount sHelp09(0x3348, 0x09);
static cf::CHelp_EnemyEnable sHelp0A(0x3349, 0x0A);
static cf::CHelp_ToAttack sHelp0B(0x334A, 0x0B);
static cf::CHelp_EndEvent sHelp0C(0x334B, 0x0C, NULL);
static cf::CHelp_Always sHelp12(0x3351, 0x12);
static cf::CHelp_Always sHelp0D(0x334C, 0x0D);
static cf::CHelp_Always sHelp0E(0x334D, 0x0E);
static cf::CHelp_AlwaysTIPS sHelp26(0x3365, 0x26);
static cf::CHelp_AlwaysTIPS sHelp57(0x3396, 0x57);
static cf::CHelp_AlwaysTIPS sHelp22(0x3361, 0x22);
static cf::CHelp_AlwaysTIPS sHelp23(0x3362, 0x23);
static cf::CHelp_ClosePartyMenu sHelp0F(0x334E, 0x0F);
static cf::CHelp_Always sHelp10(0x334F, 0x10);
static cf::CHelp_AlwaysTIPS sHelp24(0x3363, 0x24);
static cf::CHelp_CloseQuestMenu sHelp13(0x3352, 0x13);
static cf::CHelp_EndEvent sHelp14(0x3353, 0x14, NULL);
static cf::CHelp_AlwaysTIPS sHelp27(0x3366, 0x27);
static cf::CHelp_CloseQuestMenu sHelp20(0x335F, 0x20);
static cf::CHelp_Always sHelp15(0x3354, 0x15);
static cf::CHelp_Always sHelp19(0x3358, 0x19);
static cf::CHelp_AlwaysTIPS sHelp2E(0x336D, 0x2E);
static cf::CHelp_AlwaysTIPS sHelp29(0x3368, 0x29);
static cf::CHelp_ClosePartyMenu sHelp16(0x3355, 0x16);
static cf::CHelp_Always sHelp17(0x3356, 0x17);
static cf::CHelp_AlwaysTIPS sHelp2A(0x3369, 0x2A);
static cf::CHelp_AlwaysTIPS sHelp2B(0x336A, 0x2B);
static cf::CHelp_ClosePartyMenu sHelp18(0x3357, 0x18);
static cf::CHelp_Always sHelp44(0x3383, 0x44);
static cf::CHelp_EndEvent sHelp1A(0x3359, 0x1A, "vs01240050");
static cf::CHelp_AlwaysTIPS sHelp1B(0x335A, 0x1B);
static cf::CHelp_AlwaysTIPS sHelp5A(0x3399, 0x5A);
static cf::CHelp_EndEvent sHelp28(0x3367, 0x28, NULL);
static cf::CHelp_EndEvent sHelp11(0x3350, 0x11, NULL);
static cf::CHelp_ClosePartyMenu sHelp1D(0x335C, 0x1D);
static cf::CHelp_ClosePartyMenu sHelp1E(0x335D, 0x1E);
static cf::CHelp_EndEvent sHelp2D(0x336C, 0x2D, NULL);
static cf::CHelp_AlwaysTIPS sHelp59(0x3398, 0x59);
static cf::CHelp_EndEvent sHelp54(0x3393, 0x54, NULL);
static cf::CHelp_ClosePartyMenu sHelp21(0x3360, 0x21);
static cf::CHelp_ClosePartyMenu sHelp31(0x3370, 0x31);
static cf::CHelp_EndEvent sHelp32(0x3371, 0x32, NULL);
static cf::CHelp_CloseSysMenu sHelp1F(0x335E, 0x1F);
static cf::CHelp_AlwaysTIPS sHelp30(0x336F, 0x30);
static cf::CHelp_CloseItemMenu sHelp5D(0x339C, 0x5D);
static cf::CHelp_Always sHelp33(0x3372, 0x33);
static cf::CHelp_AlwaysTIPS sHelp48(0x3387, 0x48);
static cf::CHelp_EndEvent sHelp34(0x3373, 0x34, NULL);
static cf::CHelp_EndEvent sHelp1C(0x335B, 0x1C, NULL);
static cf::CHelp_AlwaysTIPS sHelp35(0x3374, 0x35);
static cf::CHelp_AlwaysTIPS sHelp5B(0x339A, 0x5B);
static cf::CHelp_EndEvent sHelp36(0x3375, 0x36, NULL);
static cf::CHelp_OpenPartyMenu sHelp25(0x3364, 0x25);
static cf::CHelp_EndEventTIPS sHelp37(0x3376, 0x37, NULL);
static cf::CHelp_ClosePartyMenu sHelp49(0x3388, 0x49);
static cf::CHelp_CloseSysMenu sHelp5E(0x339D, 0x5E);
static cf::CHelp_EndEvent sHelp5C(0x339B, 0x5C, NULL);
static cf::CHelp_AlwaysTIPS sHelp38(0x3377, 0x38);
static cf::CHelp_EndEventTIPS sHelp39(0x3378, 0x39, NULL);
static cf::CHelp_EndEvent sHelp4A(0x3389, 0x4A, NULL);
static cf::CHelp_ClosePartyMenu sHelp4D(0x338C, 0x4D);
static cf::CHelp_EndEventTIPS sHelp3A(0x3379, 0x3A, NULL);
static cf::CHelp_Kizuna sHelp3B(0x337A, 0x3B);
static cf::CHelp_KizunaTIPS sHelp3C(0x337B, 0x3C);
static cf::CHelp_ItemCole sHelp3D(0x337C, 0x3D);
static cf::CHelp_ShopSel sHelp3F(0x337E, 0x3F);
static cf::CHelp_ShopBuy sHelp55(0x3394, 0x55);
static cf::CHelp_TalkTIPS sHelp2F(0x336E, 0x2F, 0, 0, 1);
static cf::CHelp_CloseQuestMenu sHelp40(0x337F, 0x40);
static cf::CHelp_CkKizuna sHelp41(0x3380, 0x41);
static cf::CHelp_Target sHelp42(0x3381, 0x42, 2);
static cf::CHelp_LandMark sHelp43(0x3382, 0x43, 6);
static cf::CHelp_Exchange sHelp45(0x3384, 0x45);
static cf::CHelp_LearnArts sHelp46(0x3385, 0x46, 9);
static cf::CHelp_Talk sHelp4B(0x338A, 0x4B, 0x9C, 0, 0);
static cf::CHelp_GameOver sHelp58(0x3397, 0x58, 0, 0);
static cf::CHelp_GameOver sHelp4C(0x338B, 0x4C, 0x11, 1);
static cf::CHelp_Target sHelp4E(0x338D, 0x4E, 3);
static cf::CHelp_ArtsSet sHelp4F(0x338E, 0x4F, 0x2C);
static cf::CHelp_Talk sHelp50(0x338F, 0x50, 0x19, 1, 0);
static cf::CHelp_TalkTIPS sHelp51(0x3390, 0x51, 0x19, 1, 0);
static cf::CHelp_TalkTIPS sHelp52(0x3391, 0x52, 0x19, 1, 0);
static cf::CHelp_EtherMake sHelp47(0x3386, 0x47);
static cf::CHelp_EtherMakeTIPS sHelp53(0x3392, 0x53);
static cf::CHelp_Pg sHelp2C(0x336B, 0x2C, 300.0f);

static void* sScenarioHelpList03[] = {&sHelp02, &sHelp03, &sHelp04, NULL};
static void* sScenarioHelpList05[] = {&sHelp05, &sHelp06, &sHelp07, &sHelp08, &sHelp09, &sHelp0A, &sHelp0B, NULL};
static void* sScenarioHelpList06[] = {&sHelp0C, &sHelp12, &sHelp0D, &sHelp0E, &sHelp26, &sHelp57, &sHelp22, &sHelp23, NULL};
static void* sScenarioHelpList08[] = {&sHelp0F, &sHelp10, &sHelp24, NULL};
static void* sScenarioHelpList0C[] = {&sHelp13, NULL};
static void* sScenarioHelpList0D[] = {&sHelp14, &sHelp27, NULL};
static void* sScenarioHelpList0E[] = {&sHelp20, &sHelp15, &sHelp19, &sHelp2E, &sHelp29, NULL};
static void* sScenarioHelpList10[] = {&sHelp16, &sHelp17, &sHelp2A, &sHelp2B, NULL};
static void* sScenarioHelpList11[] = {&sHelp18, &sHelp44, &sHelp1A, &sHelp1B, &sHelp5A, NULL};
static void* sScenarioHelpList12[] = {&sHelp28, NULL};
static void* sScenarioHelpList14[] = {&sHelp11, NULL};
static void* sScenarioHelpList19[] = {&sHelp1D, NULL};
static void* sScenarioHelpList1A[] = {&sHelp1E, NULL};
static void* sScenarioHelpList21[] = {&sHelp2D, &sHelp59, NULL};
static void* sScenarioHelpList23[] = {&sHelp54, NULL};
static void* sScenarioHelpList2C[] = {&sHelp21, NULL};
static void* sScenarioHelpList35[] = {&sHelp31, NULL};
static void* sScenarioHelpList36[] = {&sHelp32, NULL};
static void* sScenarioHelpList37[] = {&sHelp1F, &sHelp30, NULL};
static void* sScenarioHelpList38[] = {&sHelp5D, &sHelp33, &sHelp48, NULL};
static void* sScenarioHelpList3C[] = {&sHelp34, NULL};
static void* sScenarioHelpList46[] = {&sHelp1C, &sHelp35, &sHelp5B, NULL};
static void* sScenarioHelpList60[] = {&sHelp36, NULL};
static void* sScenarioHelpList65[] = {&sHelp25, NULL};
static void* sScenarioHelpList67[] = {&sHelp37, NULL};
static void* sScenarioHelpList6F[] = {&sHelp49, NULL};
static void* sScenarioHelpList7C[] = {&sHelp5E, NULL};
static void* sScenarioHelpList81[] = {&sHelp5C, &sHelp38, NULL};
static void* sScenarioHelpList8A[] = {&sHelp39, NULL};
static void* sScenarioHelpListAF[] = {&sHelp4A, NULL};
static void* sScenarioHelpListD5[] = {&sHelp4D, NULL};
static void* sScenarioHelpList114[] = {&sHelp3A, NULL};

// Help objects polled in every scenario (CHelpManager::mLists[1]).
void* sDefaultHelpItemList[] = {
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

// Scenario sequence (CHelpManager::mField10) -> help objects polled in it.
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

// Free-function form (not the member ctor): the retail ignores the incoming
// `this` and carves the real instance from MEM2.
extern "C" void __ct__Q22cf12CHelpManagerFv(void* ignored) {
    cf::CHelpManager::sInstance = new (mtl::MemManager::getHandleMEM2()) cf::CHelpManager();
}

cf::CHelpManager* cf::CHelpManager::sInstance;

void destroyHelpManager() {
    // Reset the help-manager singleton: destroy it and clear the global.
    if (cf::CHelpManager::sInstance != NULL) {
        delete cf::CHelpManager::sInstance;
        cf::CHelpManager::sInstance = NULL;
    }
}

cf::CHelpManager::~CHelpManager() {}

void resetHelpManager(cf::CHelpManager* self) {
    self->mField10 = -1;
    self->mLearnArtsFlag = 0;
    self->mField17 = 0;
    self->mField18 = 0;
    bindHelpListItems(&self->mLists[0], NULL, 0);
    bindHelpListItems(&self->mLists[1], NULL, 0);
    self->mField10 = cf::CfGameManager::getQueuedFileEventCount();
    bindHelpListItems(&self->mLists[1], sDefaultHelpItemList, 1);
    // Pick the item array whose key matches the current scenario sequence.
    for (int i = 0; sScenarioHelpTable[i].mKey != 0; i++) {
        if (self->mField10 == sScenarioHelpTable[i].mKey) {
            bindHelpListItems(&self->mLists[0], sScenarioHelpTable[i].mItems, 0);
            return;
        }
    }
    bindHelpListItems(&self->mLists[0], NULL, 0);
}

void updateHelpManager(cf::CHelpManager* self) {
    if (gmPauseFlags & 0x1000000) return;
    // Re-sync the list when the scenario sequence moved on.
    if (self->mField10 != (s32)cf::CfGameManager::getQueuedFileEventCount()) {
        self->mField10 = (s32)cf::CfGameManager::getQueuedFileEventCount();
        bindHelpListItems(&self->mLists[1], sDefaultHelpItemList, 1);
        for (int i = 0; sScenarioHelpTable[i].mKey != 0; i++) {
            if (self->mField10 == sScenarioHelpTable[i].mKey) {
                bindHelpListItems(&self->mLists[0], sScenarioHelpTable[i].mItems, 0);
                goto done;
            }
        }
        bindHelpListItems(&self->mLists[0], NULL, 0);
    }
done:
    clearHelpList(&self->mLists[0]);
    clearHelpList(&self->mLists[1]);
    // Refresh the "learned arts" popup state (mirrors isHelpPopupReady).
    self->mField14 = 0;
    self->mField15 = 0;
    int cond;
    if (self->mField17 == 0) {
        cond = 0;
    } else if (cf::CfGameManager::isSceneReadyForInput() == 0) {
        cond = 0;
    } else {
        cond = (int)(((*(u32*)&gmGameFlags >> 22) & 1) ^ 1);
    }
    if (cond != 0) {
        self->mField17 = 0;
    }
}

void cf::CHelpManager::fireArtsLearnedHint() {
    // One-time "arts learned" hint: fire the popup and mark it seen.
    if (CtrlRemote_TouchBitByArg((u32)0x3395) == 0) {
        CUICfManager_queueTutorialMenu(0x56, 0, 0);
        CtrlRemote_SetSharedBit(0x3395, 1);
    }
}

extern "C" void dispatchScenarioHelp(cf::CHelpManager* self) {
    if (self->mField10 == 3) {
        // bool local: MWCC's -O4,p idiom for the != 0 check (neg/or/srwi).
        bool isActive = CtrlRemote_TouchBitByArg(sHelp04.mOwner) != 0;
        if (!isActive) {
            sHelp04.dispatchHelp();
        }
    }
    if (self->mField10 == 5) {
        bool isActive = CtrlRemote_TouchBitByArg(sHelp07.mOwner) != 0;
        if (!isActive) {
            sHelp07.dispatchHelp();
        }
        bool isActive2 = CtrlRemote_TouchBitByArg(sHelp08.mOwner) != 0;
        if (!isActive2) {
            sHelp08.dispatchHelp();
        }
    }
}

extern "C" void updateBattleHelpState(cf::CHelpManager* self, cf::CVoiceActorState* obj) {
    // During battle: record whether the actor list is non-empty.
    if (obj->field_3F08 & 0x10000) {
        // During battle: record whether the actor list (mActorList3) is
        // non-empty via the inlined reslist size walk.
        self->mField18 = (u8)(cf::CBattleManager::getInstance()->mActorList3.size() != 0);
    }
}

int isHelpPopupReady(cf::CHelpManager* self) {
    // Two separate early-return guards, matching retail's branch-per-guard
    // shape (the pointer read keeps MWCC from if-converting the guards).
    if (self->mField17 == 0)
        return 0;
    if (cf::CfGameManager::isSceneReadyForInput() == 0)
        return 0;
    return (int)(((*(u32*)&gmGameFlags >> 22) & 1) ^ 1);
}
