#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/CSaveLoad.hpp"
#include "kyoshin/cf/CfAward.hpp"

#include "kyoshin/Award.hpp"

cf::CfAward::~CfAward() {
    removeFlagEvent(this);
}

// Counts the named enemies the player has beaten and raises the awards for 1, 10 and 100 of them. Does nothing
// when `val` is not the id of one.
void awardNamedCount(int val) {
    int i;

    if (!isNamedId(val)) return;

    int count = 0;
    i = 0;
    while (i < 300) {
        if (isNamedId(i)) {
            if (getGameFlag(i + FLAG_NAMED) != 0) {
                count++;
            }
        }
        i++;
    }

    if ((u32)count >= 1) {
        raiseAward(AWARD_NAMED_1);
    }
    if ((u32)count >= 10) {
        raiseAward(AWARD_NAMED_10);
    }
    if ((u32)count >= 100) {
        raiseAward(AWARD_NAMED_100);
    }
}

void awardCountTalk() {
    u32 result = addAwardProgress(AWARD_TALKS_100, 1);
    if (result >= 100) {
        raiseAward(AWARD_TALKS_100);
    }
    if (result >= 1000) {
        raiseAward(AWARD_TALKS_1000);
    }
}

void awardCountReply() {
    u32 result = addAwardProgress(AWARD_REPLIES_1, 1);
    if (result >= 1) {
        raiseAward(AWARD_REPLIES_1);
    }
    if (result >= 50) {
        raiseAward(AWARD_REPLIES_50);
    }
    if (result >= 300) {
        raiseAward(AWARD_REPLIES_300);
    }
}

// Counts the NPCs the player has met and raises the awards for 1, 10, 50 and 120 of them, and those for having met
// everyone of a group.
void awardNpcsMet() {
    int i;
    u32 count = 0;
    for (i = 0; i < 300; i++) {
        bool b = getGameFlag(i + FLAG_NPC_MEET);
        if (b) count++;
    }
    
    if (count >= 1) raiseAward(AWARD_NPCS_1);
    if (count >= 10) raiseAward(AWARD_NPCS_10);
    if (count >= 50) raiseAward(AWARD_NPCS_50);
    if (count >= 120) raiseAward(AWARD_NPCS_120);
    
    if (chkAwardFlags98()) raiseAward(AWARD_NPC_GROUP_1);
    if (chkAwardFlags99()) raiseAward(AWARD_NPC_GROUP_2);
    if (chkAwardFlags9A()) raiseAward(AWARD_NPC_GROUP_3);
    if (chkAwardFlags9B()) raiseAward(AWARD_NPC_GROUP_4);
    if (chkAwardFlags9C()) raiseAward(AWARD_NPC_GROUP_5);
    if (chkAwardFlags9D()) raiseAward(AWARD_NPC_GROUP_6);
}

// IFlagEvent handler: a change of the affinity between two party members checks the affinity awards again.
void cf::CfAward::FlagEvent1(int id, int, int) {
    if (id < FLAG_PC_RELATE) return;
    if (id >= FLAG_PC_RELATE + 22) return;
    awardAffinity();
}


// Awards for the affinity between party members: every pair of the seven must reach
// 2000 for the first and 5000 for the second.
void awardAffinity() {
    int allAt2000 = 1;
    int allAt5000 = 1;
    int i = 1;

    for (; i <= 7; i++) {
        for (int j = i + 1; j <= 7; j++) {
            int result = cf::CfGameManager::getAffinity(i, j);

            if (result >= 1000) {
                raiseAward(AWARD_AFFINITY_1000);
            }
            if (result >= 3000) {
                raiseAward(AWARD_AFFINITY_3000);
            }
            if (result >= 5000) {
                raiseAward(AWARD_AFFINITY_5000);
            }
            if (result < 2000) {
                allAt2000 = 0;
            }
            if (result < 5000) {
                allAt5000 = 0;
            }
        }
    }

    if (allAt2000 != 0) {
        raiseAward(AWARD_ALL_AFFINITY_2000);
    }
    if (allAt5000 != 0) {
        raiseAward(AWARD_ALL_AFFINITY_5000);
    }
}


// How many of the named enemies the player has beaten.
s32 countNamedDefeated() {
    int count = 0;
    int i = 0;
    while (i < 300) {
        if (isNamedId(i)) {
            if (getGameFlag(i + FLAG_NAMED) != 0) {
                count++;
            }
        }
        i++;
    }
    return count;
}

// Ids of named enemies are 0 to 299 minus sixteen unused slots.
bool isNamedId(int v) {
    switch (v) {
    default:
        return false;
    case 0xF: return false;
    case 0x10: return false;
    case 0x11: return false;
    case 0x12: return false;
    case 0x13: return false;
    case 0x6D: return false;
    case 0x6E: return false;
    case 0x6F: return false;
    case 0x8B: return false;
    case 0x8C: return false;
    case 0x8D: return false;
    case 0xE3: return false;
    case 0xE4: return false;
    case 0xE5: return false;
    case 0xE6: return false;
    case 0xE7: return false;
    case 0x0 ... 0xE:
    case 0x14 ... 0x6C:
    case 0x70 ... 0x8A:
    case 0x8E ... 0xE2:
    case 0xE8 ... 0x12B:
        break;
    }
    return true;
}

// chkAwardFlags98 to chkAwardFlags9D: whether the player has met everyone of a group, one group for each of the
// awards 0x98 to 0x9D. Some NPCs have one or two others that count in their place.
u32 chkAwardFlags98() {
    bool b = getGameFlag(FLAG_NPC_MEET + 6);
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
    addFlagEvent(this);
}

cf::CfAward award;
