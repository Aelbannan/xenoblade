#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/CSaveLoad.hpp"

extern "C" u8 lbl_eu_80538858[];

extern "C" void awardCollectCount(int val);
extern "C" void awardQuestFlags(void);
extern "C" u32 chkAwardFlags99(void);
extern "C" u32 chkAwardFlags9B(void);
extern "C" u8 bdatLookupRes(u16, u8);
extern "C" int isCollepediaId(int v);
extern "C" void SysWinLog_QueueEvent(u32);
extern "C" u32 SysWinLog_BumpEventValue(u32, u32);

u32 chkAwardFlags98();
u32 chkAwardFlags9A();
u32 chkAwardFlags9C();
u32 chkAwardFlags9D();
void awardAffinity();
s32 countCollepedia();


cf::CfAward::~CfAward() {
    // Restore vtable to the complete object vtable before destruction
    void* base = (void*)&lbl_eu_80538858;
    mSecondBase = base;
    *(void**)this = (char*)base + 8;

    // Call the cleanup function (subobject destructor)
    CtrlRemote_ResetSlotArrayByIndex((u32)this);
}

// Count valid entries (0-299) and award achievements based on thresholds.
// Returns immediately if the initial parameter check fails.
void awardCollectCount(int val) {
    int i;
    int count;

    // Check if the input parameter is valid first
    if (((int (*)(int))isCollepediaId)(val) == 0) return;

    count = 0;
    i = 0;
    while (i < 300) {
        if (((int (*)(int))isCollepediaId)(i) != 0) {
            if (((u32 (*)(u32))CtrlRemote_TouchBitByArg)(i + 0x1d44) != 0) {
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

extern "C" void awardCollectCount(int val);
extern "C" void awardQuestFlags(void);
extern "C" u32 chkAwardFlags99(void);
extern "C" u32 chkAwardFlags9B(void);
extern "C" u8 bdatLookupRes(u16, u8);

extern "C" void awardCount8F() {
    u32 result = SysWinLog_BumpEventValue(0x8f, 1);
    if (result >= 0x64) {
        SysWinLog_QueueEvent(0x8f);
    }
    if (result >= 0x3e8) {
        SysWinLog_QueueEvent(0x90);
    }
}

extern "C" void awardCount91() {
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
        bool b = CtrlRemote_TouchBitByArg(i + 0xa20);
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

// The value is checked against the [0x28, 0x3e) window.
void cf::CfAward::processAward(int val) {
    if (val < 0x28) return;
    if (val >= 0x3e) return;
    awardAffinity();
}



// Despite Fv mangling, receives (self, val) with val in r4 -
// the value is checked against the [0x28, 0x3e) window.
// Check all pairs of values (1-7) and award achievements based on results.
// allFlag is set if all pairs have result >= 2000.
// allFlag2 is set if all pairs have result >= 5000.
void awardAffinity() {
    int allFlag = 1;
    int allFlag2 = 1;
    int i = 1;
    int j;

    for (; i <= 7; i++) {
        for (j = i + 1; j <= 7; j++) {
            int result = cf::CfGameManager::getTableValueByPair(i, j);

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


// Count valid items/quests: iterates IDs 0-299, checks validity via
// isCollepediaId and CtrlRemote_TouchBitByArg, returns the count of valid entries
// Retail symbol is unmangled; declared extern "C" in CfGameManager.hpp
s32 countCollepedia() {
    int count;
    int i;
    count = 0;
    i = 0;
    while (i < 300) {
        if (((int (*)(int))isCollepediaId)(i) != 0) {
            if (((u32 (*)(u32))CtrlRemote_TouchBitByArg)(i + 0x1d44) != 0) {
                count++;
            }
        }
        i++;
    }
    return count;
}

// Check if a value is within the valid range.
// Returns 0 for specific values that are excluded, 1 otherwise.
// Binary-search dispatch tree; transcribed 1:1 from retail.
extern "C" int isCollepediaId(int v) {
    if (v == 0x8B)
        goto L_8029434C;
    if (v >= 0x8B)
        goto L_802942C4;
    if (v == 0x13)
        goto L_8029432C;
    if (v >= 0x13)
        goto L_802942A0;
    if (v == 0x10)
        goto L_80294314;
    if (v >= 0x10)
        goto L_80294294;
    if (v >= 0xF)
        goto L_8029430C;
    if (v >= 0x0)
        goto L_8029438C;
    goto L_80294304;

L_80294294:
    if (v >= 0x12)
        goto L_80294324;
    goto L_8029431C;

L_802942A0:
    if (v == 0x6E)
        goto L_8029433C;
    if (v >= 0x6E)
        goto L_802942B8;
    if (v >= 0x6D)
        goto L_80294334;
    goto L_8029438C;

L_802942B8:
    if (v >= 0x70)
        goto L_8029438C;
    goto L_80294344;

L_802942C4:
    if (v == 0xE5)
        goto L_80294374;
    if (v >= 0xE5)
        goto L_802942EC;
    if (v == 0xE3)
        goto L_80294364;
    if (v >= 0xE3)
        goto L_8029436C;
    if (v == 0x8D)
        goto L_8029435C;
    if (v >= 0x8D)
        goto L_8029438C;
    goto L_80294354;

L_802942EC:
    if (v == 0xE7)
        goto L_80294384;
    if (v < 0xE7)
        goto L_8029437C;
    if (v >= 0x12C)
        goto L_80294304;
    goto L_8029438C;

L_80294304:
    return 0;
L_8029430C:
    return 0;
L_80294314:
    return 0;
L_8029431C:
    return 0;
L_80294324:
    return 0;
L_8029432C:
    return 0;
L_80294334:
    return 0;
L_8029433C:
    return 0;
L_80294344:
    return 0;
L_8029434C:
    return 0;
L_80294354:
    return 0;
L_8029435C:
    return 0;
L_80294364:
    return 0;
L_8029436C:
    return 0;
L_80294374:
    return 0;
L_8029437C:
    return 0;
L_80294384:
    return 0;
L_8029438C:
    return 1;
}

// Check if all save/load related resources are available
u32 chkAwardFlags99() {
    bool b = CtrlRemote_TouchBitByArg(0xa61);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa7a);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa60);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa62);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa63);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa64);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa65);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaee);
    return b;
}
extern "C" int isCollepediaId(int v);
extern "C" void SysWinLog_QueueEvent(u32);
extern "C" u32 SysWinLog_BumpEventValue(u32, u32);

// Forward declarations for retail functions not yet decompiled in this TU
// Check if a set of specific flags are all set.
// Returns 1 if all flags are valid (non-zero), 0 otherwise.
// Uses bool conversion to match MWCC's neg+or+srwi. pattern.
u32 chkAwardFlags98() {
    bool b;
    b = CtrlRemote_TouchBitByArg(0xa26);
    if (!b) return 0;
    b = CtrlRemote_TouchBitByArg(0xa2c);
    if (!b) return 0;
    b = CtrlRemote_TouchBitByArg(0xa2d);
    if (!b) return 0;
    b = CtrlRemote_TouchBitByArg(0xa2e);
    if (!b) return 0;
    b = CtrlRemote_TouchBitByArg(0xa2f);
    if (!b) return 0;
    b = CtrlRemote_TouchBitByArg(0xa30);
    if (!b) return 0;
    b = CtrlRemote_TouchBitByArg(0xa32);
    if (!b) return 0;
    b = CtrlRemote_TouchBitByArg(0xa34);
    if (!b) return 0;
    b = CtrlRemote_TouchBitByArg(0xa4b);
    if (!b) {
        b = CtrlRemote_TouchBitByArg(0xac5);
        if (!b) return 0;
    }
    return 1;
}

u32 chkAwardFlags99();

// Check if flags 0xa71-0xa79, 0xa70, 0xac1-0xac5, 0xac6/0xac7, 0xac8-0xacc,
// 0xacd/0xace, 0xacf-0xad3, 0xad4/0xad5, 0xad6, 0xad7 are all set.
// Returns 1 if all pass, 0 otherwise.
u32 chkAwardFlags9A() {
    bool b = CtrlRemote_TouchBitByArg(0xa71);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa72);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa73);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa74);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa75);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa76);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa77);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa78);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa79);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa70);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xac1);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xac2);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xac3);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xac4);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xac5);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xac6);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xac7);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xac8);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xac9);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaca);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xacb);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xacc);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xacd);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xace);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xacf);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xad0);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xad1);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xad2);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xad3);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xad4);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xad5);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xad6);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xad7);
    return b;
}

// Check if a comprehensive set of flags (0xa85-0xab1) are all set.
// Some checks have fallback flags if the primary is not set.
// Returns 1 if all pass, 0 otherwise.
u32 chkAwardFlags9B() {
    bool b = CtrlRemote_TouchBitByArg(0xa85);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa86);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa87);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa88);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xad8);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xa89);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xac9);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xa8a);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa8b);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa8c);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa8d);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa8e);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa8f);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xa7e);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xa90);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa91);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa92);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa93);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xacc);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xa94);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa95);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa96);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa97);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa98);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa99);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa9a);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xace);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xa9b);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa9c);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa9d);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa9e);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa9f);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaa0);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaa1);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xacd);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xaa2);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaa3);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaa4);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xa80);
        if (b) {} else {
            b = CtrlRemote_TouchBitByArg(0xa81);
            if (b) {} else return 0;
        }
    }
    b = CtrlRemote_TouchBitByArg(0xaa5);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaa6);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaa7);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xaca);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xaa8);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xac8);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xab1);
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
    bool b = CtrlRemote_TouchBitByArg(0xa66);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xa67);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xaa9);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb05);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xaaa);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb07);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xaab);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xad0);
        if (b) {} else {
            b = CtrlRemote_TouchBitByArg(0xb1f);
            if (b) {} else return 0;
        }
    }
    b = CtrlRemote_TouchBitByArg(0xacf);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xae7);
        if (b) {} else {
            b = CtrlRemote_TouchBitByArg(0xb1b);
            if (b) {} else return 0;
        }
    }
    b = CtrlRemote_TouchBitByArg(0xad1);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xae8);
        if (b) {} else {
            b = CtrlRemote_TouchBitByArg(0xb1c);
            if (b) {} else return 0;
        }
    }
    b = CtrlRemote_TouchBitByArg(0xad2);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xaea);
        if (b) {} else {
            b = CtrlRemote_TouchBitByArg(0xb1e);
            if (b) {} else return 0;
        }
    }
    b = CtrlRemote_TouchBitByArg(0xad3);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xae9);
        if (b) {} else {
            b = CtrlRemote_TouchBitByArg(0xb1d);
            if (b) {} else return 0;
        }
    }
    b = CtrlRemote_TouchBitByArg(0xad4);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xaeb);
        if (b) {} else {
            b = CtrlRemote_TouchBitByArg(0xb20);
            if (b) {} else return 0;
        }
    }
    b = CtrlRemote_TouchBitByArg(0xad5);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xaec);
        if (b) {} else {
            b = CtrlRemote_TouchBitByArg(0xb21);
            if (b) {} else return 0;
        }
    }
    b = CtrlRemote_TouchBitByArg(0xaed);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb23);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xadf);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xafe);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xae0);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb00);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xae1);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb04);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xae2);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb0d);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xae3);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb11);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xae4);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb13);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xae5);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb14);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xae6);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb18);
        if (b) {} else return 0;
    }
    return 1;
}

// Check if flags 0xad6/0xb48, 0xad7/0xb47, 0xb38-0xb41, 0xb44-0xb46 are all set.
// Returns 1 if all pass, 0 otherwise.
u32 chkAwardFlags9D() {
    bool b = CtrlRemote_TouchBitByArg(0xad6);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb48);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xad7);
    if (b) {} else {
        b = CtrlRemote_TouchBitByArg(0xb47);
        if (b) {} else return 0;
    }
    b = CtrlRemote_TouchBitByArg(0xb38);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb39);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb3a);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb3b);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb3c);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb3d);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb3e);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb3f);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb40);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb41);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb44);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb45);
    if (b) {} else return 0;
    b = CtrlRemote_TouchBitByArg(0xb46);
    return b;
}



// Compiler-generated __sinit_\CfAward_cpp constructs the global CfAward
// instance and registers its atexit destructor.
inline cf::CfAward::CfAward() {
    mSecondBase = (void*)&lbl_eu_80538858;
    *(void**)this = (char*)&lbl_eu_80538858 + 8;
    CtrlRemote_ResetSlotArrayObj(this);
}

cf::CfAward award;
