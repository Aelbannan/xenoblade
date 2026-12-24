#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/CSaveLoad.hpp"
#include "kyoshin/cf/CfAward.hpp"

#include "kyoshin/code_8028130C.hpp"

cf::CfAward::~CfAward() {
    CtrlRemote_RemoveFlagEvent(this);
}

// Count valid entries (0-299) and award achievements based on thresholds.
// Returns immediately if the initial parameter check fails.
void awardNamedCount(int val) {
    int i;
    int count;

    // Check if the input parameter is valid first
    if (isNamedId(val) == 0) return;

    count = 0;
    i = 0;
    while (i < 300) {
        if (isNamedId(i) != 0) {
            if (getGameFlag(i + FLAG_NAMED) != 0) {
                count++;
            }
        }
        i++;
    }

    // Award achievements based on number of completed entries
    if ((u32)count >= 1) {
        SysWinLog_QueueEvent(8);
    }
    if ((u32)count >= 10) {
        SysWinLog_QueueEvent(9);
    }
    if ((u32)count >= 100) {
        SysWinLog_QueueEvent(10);
    }
}

void awardCount8F() {
    u32 result = SysWinLog_BumpEventValue(0x8f, 1);
    if (result >= 0x64) {
        SysWinLog_QueueEvent(0x8f);
    }
    if (result >= 0x3e8) {
        SysWinLog_QueueEvent(0x90);
    }
}

void awardCount91() {
    u32 result = SysWinLog_BumpEventValue(0x91, 1);
    if (result >= 1) {
        SysWinLog_QueueEvent(0x91);
    }
    if (result >= 0x32) {
        SysWinLog_QueueEvent(0x92);
    }
    if (result >= 0x12c) {
        SysWinLog_QueueEvent(0x93);
    }
}

// Count valid save entries (0-299) and award achievements based on thresholds.
// Also checks other game completion milestones.
void awardQuestFlags() {
    int i;
    u32 count = 0;
    for (i = 0; i < 300; i++) {
        bool b = getGameFlag(i + FLAG_NPC_MEET);
        if (b) count++;
    }
    
    if (count >= 1) SysWinLog_QueueEvent(0x94);
    if (count >= 10) SysWinLog_QueueEvent(0x95);
    if (count >= 50) SysWinLog_QueueEvent(0x96);
    if (count >= 120) SysWinLog_QueueEvent(0x97);
    
    if (chkAwardFlags98()) SysWinLog_QueueEvent(0x98);
    if (chkAwardFlags99()) SysWinLog_QueueEvent(0x99);
    if (chkAwardFlags9A()) SysWinLog_QueueEvent(0x9a);
    if (chkAwardFlags9B()) SysWinLog_QueueEvent(0x9b);
    if (chkAwardFlags9C()) SysWinLog_QueueEvent(0x9c);
    if (chkAwardFlags9D()) SysWinLog_QueueEvent(0x9d);
}

// IFlagEvent handler: flag events 0x28..0x3d re-check the affinity awards.
void cf::CfAward::FlagEvent1(int val, int, int) {
    if (val < FLAG_PC_RELATE) return;
    if (val >= FLAG_PC_RELATE + 22) return;
    awardAffinity();
}


// Awards for the affinity between party members: every pair of the seven must reach
// 2000 for the first and 5000 for the second.
void awardAffinity() {
    int allFlag = 1;
    int allFlag2 = 1;
    int i = 1;
    int j;

    for (; i <= 7; i++) {
        for (j = i + 1; j <= 7; j++) {
            int result = cf::CfGameManager::getAffinity(i, j);

            if (result >= 1000) {
                SysWinLog_QueueEvent(0xaf);
            }
            if (result >= 3000) {
                SysWinLog_QueueEvent(0xb0);
            }
            if (result >= 5000) {
                SysWinLog_QueueEvent(0xb1);
            }
            if (result < 2000) {
                allFlag = 0;
            }
            if (result < 5000) {
                allFlag2 = 0;
            }
        }
    }

    if (allFlag != 0) {
        SysWinLog_QueueEvent(0xb2);
    }
    if (allFlag2 != 0) {
        SysWinLog_QueueEvent(0xb3);
    }
}


// Write the voice id (0..9999) as four digits into the file name, around the separator
// at index 2.
s32 countNamedDefeated() {
    int count;
    int i;
    count = 0;
    i = 0;
    while (i < 300) {
        if (isNamedId(i) != 0) {
            if (getGameFlag(i + FLAG_NAMED) != 0) {
                count++;
            }
        }
        i++;
    }
    return count;
}

// Collepedia ids are 0 to 299 minus sixteen unused slots.
int isNamedId(int v) {
    switch (v) {
    default:
        return 0;
    case 0xF: return 0;
    case 0x10: return 0;
    case 0x11: return 0;
    case 0x12: return 0;
    case 0x13: return 0;
    case 0x6D: return 0;
    case 0x6E: return 0;
    case 0x6F: return 0;
    case 0x8B: return 0;
    case 0x8C: return 0;
    case 0x8D: return 0;
    case 0xE3: return 0;
    case 0xE4: return 0;
    case 0xE5: return 0;
    case 0xE6: return 0;
    case 0xE7: return 0;
    case 0x0 ... 0xE:
    case 0x14 ... 0x6C:
    case 0x70 ... 0x8A:
    case 0x8E ... 0xE2:
    case 0xE8 ... 0x12B:
        break;
    }
    return 1;
}

// Returns 1 when all flags of the award are set.
u32 chkAwardFlags98() {
    bool b;
    b = getGameFlag(FLAG_NPC_MEET + 6);
    if (!b) return 0;
    b = getGameFlag(FLAG_NPC_MEET + 12);
    if (!b) return 0;
    b = getGameFlag(FLAG_NPC_MEET + 13);
    if (!b) return 0;
    b = getGameFlag(FLAG_NPC_MEET + 14);
    if (!b) return 0;
    b = getGameFlag(FLAG_NPC_MEET + 15);
    if (!b) return 0;
    b = getGameFlag(FLAG_NPC_MEET + 16);
    if (!b) return 0;
    b = getGameFlag(FLAG_NPC_MEET + 18);
    if (!b) return 0;
    b = getGameFlag(FLAG_NPC_MEET + 20);
    if (!b) return 0;
    b = getGameFlag(FLAG_NPC_MEET + 43);
    if (!b) {
        b = getGameFlag(FLAG_NPC_MEET + 165);
        if (!b) return 0;
    }
    return 1;
}

// Check if all save/load related resources are available
u32 chkAwardFlags99() {
    bool b = getGameFlag(FLAG_NPC_MEET + 65);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 90);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 64);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 66);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 67);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 68);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 69);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 206);
    return b;
}

// Check if flags 0xa71-0xa79, 0xa70, 0xac1-0xac5, 0xac6/0xac7, 0xac8-0xacc,
// 0xacd/0xace, 0xacf-0xad3, 0xad4/0xad5, 0xad6, 0xad7 are all set.
// Returns 1 if all pass, 0 otherwise.
u32 chkAwardFlags9A() {
    bool b = getGameFlag(FLAG_NPC_MEET + 81);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 82);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 83);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 84);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 85);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 86);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 87);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 88);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 89);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 80);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 161);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 162);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 163);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 164);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 165);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 166);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 167);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 168);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 169);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 170);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 171);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 172);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 173);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 174);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 175);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 176);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 177);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 178);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 179);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 180);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 181);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 182);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 183);
    return b;
}

// Check if a comprehensive set of flags (0xa85-0xab1) are all set.
// Some checks have fallback flags if the primary is not set.
// Returns 1 if all pass, 0 otherwise.
u32 chkAwardFlags9B() {
    bool b = getGameFlag(FLAG_NPC_MEET + 101);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 102);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 103);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 104);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 184);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 105);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 169);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 106);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 107);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 108);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 109);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 110);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 111);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 94);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 112);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 113);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 114);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 115);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 172);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 116);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 117);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 118);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 119);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 120);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 121);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 122);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 174);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 123);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 124);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 125);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 126);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 127);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 128);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 129);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 173);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 130);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 131);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 132);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 96);
        if (b) {} else {
            b = getGameFlag(FLAG_NPC_MEET + 97);
            if (b) {} else return 0;
        }
    }
    b = getGameFlag(FLAG_NPC_MEET + 133);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 134);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 135);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 170);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 136);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 168);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 145);
    if (b) {} else return 0;
    return 1;
}

// Check if various flag groups (0xa66, 0xa67, 0xaa9/0xb05, 0xaaa/0xb07,
// 0xaab/0xad0/0xb1f, 0xacf/0xae7/0xb1b, 0xad1/0xae8/0xb1c, 0xad2/0xaea/0xb1e,
// 0xad3/0xae9/0xb1d, 0xad4/0xaeb/0xb20, 0xad5/0xaec/0xb21, 0xaed/0xb23,
// 0xadf/0xafe, 0xae0/0xb00, 0xae1/0xb04, 0xae2/0xb0d, 0xae3/0xb11,
// 0xae4/0xb13, 0xae5/0xb14, 0xae6/0xb18) are set.
// Returns 1 if all pass, 0 otherwise.
u32 chkAwardFlags9C() {
    bool b = getGameFlag(FLAG_NPC_MEET + 70);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 71);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 137);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 229);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 138);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 231);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 139);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 176);
        if (b) {} else {
            b = getGameFlag(FLAG_NPC_MEET + 255);
            if (b) {} else return 0;
        }
    }
    b = getGameFlag(FLAG_NPC_MEET + 175);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 199);
        if (b) {} else {
            b = getGameFlag(FLAG_NPC_MEET + 251);
            if (b) {} else return 0;
        }
    }
    b = getGameFlag(FLAG_NPC_MEET + 177);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 200);
        if (b) {} else {
            b = getGameFlag(FLAG_NPC_MEET + 252);
            if (b) {} else return 0;
        }
    }
    b = getGameFlag(FLAG_NPC_MEET + 178);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 202);
        if (b) {} else {
            b = getGameFlag(FLAG_NPC_MEET + 254);
            if (b) {} else return 0;
        }
    }
    b = getGameFlag(FLAG_NPC_MEET + 179);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 201);
        if (b) {} else {
            b = getGameFlag(FLAG_NPC_MEET + 253);
            if (b) {} else return 0;
        }
    }
    b = getGameFlag(FLAG_NPC_MEET + 180);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 203);
        if (b) {} else {
            b = getGameFlag(FLAG_NPC_MEET + 256);
            if (b) {} else return 0;
        }
    }
    b = getGameFlag(FLAG_NPC_MEET + 181);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 204);
        if (b) {} else {
            b = getGameFlag(FLAG_NPC_MEET + 257);
            if (b) {} else return 0;
        }
    }
    b = getGameFlag(FLAG_NPC_MEET + 205);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 259);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 191);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 222);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 192);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 224);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 193);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 228);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 194);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 237);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 195);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 241);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 196);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 243);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 197);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 244);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 198);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 248);
        if (b) {} else return 0;
    }
    return 1;
}

// Check if flags 0xad6/0xb48, 0xad7/0xb47, 0xb38-0xb41, 0xb44-0xb46 are all set.
// Returns 1 if all pass, 0 otherwise.
u32 chkAwardFlags9D() {
    bool b = getGameFlag(FLAG_NPC_MEET + 182);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 296);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 183);
    if (b) {} else {
        b = getGameFlag(FLAG_NPC_MEET + 295);
        if (b) {} else return 0;
    }
    b = getGameFlag(FLAG_NPC_MEET + 280);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 281);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 282);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 283);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 284);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 285);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 286);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 287);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 288);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 289);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 292);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 293);
    if (b) {} else return 0;
    b = getGameFlag(FLAG_NPC_MEET + 294);
    return b;
}

cf::CfAward::CfAward() {
    CtrlRemote_AddFlagEvent(this);
}

cf::CfAward award;
