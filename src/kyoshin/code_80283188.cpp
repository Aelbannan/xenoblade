// Awards of affinity, arts and skill links. The counter helpers of code_8028130C.cpp are inlined everywhere in that
// file and called here, so this is another file.

#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// Adds to the counter for the awards from 0x1D on, and counts the values of 5 and more.
void advanceAwardTiers(s32 value) {
    u32 v = addAwardProgress(0x1D, value);
    if (v >= 1) {
        raiseAward(0x1D);
    }
    if (v >= 0x64) {
        raiseAward(0x1E);
    }
    if (v >= 0x3E8) {
        raiseAward(0x1F);
    }
    if (value >= 5) {
        u32 w = addAwardProgress(0x20, 1);
        if (w >= 1) {
            raiseAward(0x20);
        }
        if (w >= 0x14) {
            raiseAward(0x21);
        }
        if (w >= 0x32) {
            raiseAward(0x22);
        }
    }
}

// Awards for the levels of the 32 arts.
void cf::CtrlObjectParamArtsTable::checkLevelAwards() {
    u8 val;
    cf::CtrlObjectParamArtsRow* p = rows;
    cf::CtrlObjectParamArtsState* p1;
    cf::CtrlObjectParamArtsState* p2;
    int count = 0;
    for (int o = 0; o < 2; o++) {
        p1 = p->arts;
        for (int m = 0; m < 2; m++) {
            p2 = p1;
            for (int i = 0; i < 8; i++) {
                val = p2->mLevel;
                if (val >= 2) {
                    raiseAward(0x48);
                }
                if (val >= 5) {
                    raiseAward(0x49);
                }
                if (val >= 10) {
                    raiseAward(0x4A);
                }
                if (val >= 10) {
                    count++;
                }
                p2++;
            }
            p1 += 8;
        }
        p++;
    }
    if (count >= 5) {
        raiseAward(0x4B);
    }
    if (count >= 10) {
        raiseAward(0x4C);
    }
    if (count >= 0x10) {
        raiseAward(0x4D);
    }
}

// The award for a skill in each of the six character slots.
void scanAwardSegmentSlots(cf::CActorParamStatusTable* table) {
    CPcKizunaSlot* p;
    CPcKizunaSlotEntry* s;
    p = table->charSlots;
    for (int k = 0; k < 6; k++) {
        s = p->entries;
        for (int i = 0;; i++) {
            if (i >= 5)
                return;
            if (s[1].mSkill != 0)
                break;
            s++;
        }
        p++;
    }
    raiseAward(0x4E);
}

// Awards for the full slots of each character. Characters 3 and 8 share a slot in the party, and the better one
// counts.
void sweepAwardSlotPressure() {
    int n8 = 5;
    int n3 = 5;
    int nN = 5;
    int c3;
    int count;
    int total = 0;
    for (int i = 1; i <= 7; i++) {
        if (i != 3) {
            CPcKizunaSlot* p = cf::CtrlObjectParamWork::getCharEntry((u16)i)->mStatusTable.linkSlots;
            count = 0;
            for (int k = nN; k > 0; k--) {
                if (p->FindFreeEntry() == -1) {
                    count++;
                }
                p++;
            }
        } else {
            CPcKizunaSlot* p3 = cf::CtrlObjectParamWork::getCharEntry(3)->mStatusTable.linkSlots;
            c3 = 0;
            for (int k = n3; k > 0; k--) {
                if (p3->FindFreeEntry() == -1) {
                    c3++;
                }
                p3++;
            }
            CPcKizunaSlot* p8 = cf::CtrlObjectParamWork::getCharEntry(8)->mStatusTable.linkSlots;
            count = 0;
            for (int k = n8; k > 0; k--) {
                if (p8->FindFreeEntry() == -1) {
                    count++;
                }
                p8++;
            }
            if (count < c3) {
                count = c3;
            }
        }
        if (count >= 1) {
            raiseAward(0x4f);
        }
        if (count >= 3) {
            if (i == 1) {
                raiseAward(0x50);
            }
            if (i == 2) {
                raiseAward(0x51);
            }
            if (i == 3) {
                raiseAward(0x52);
            }
            if (i == 4) {
                raiseAward(0x53);
            }
            if (i == 5) {
                raiseAward(0x54);
            }
            if (i == 6) {
                raiseAward(0x55);
            }
            if (i == 7) {
                raiseAward(0x56);
            }
        }
        if (count >= 5) {
            raiseAward(0x58);
            total++;
        }
    }
    if (total >= 7) {
        raiseAward(0x59);
    }
}
