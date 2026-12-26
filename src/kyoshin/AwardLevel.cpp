// Awards of visions, arts and skills. The counter helpers of AwardBattle.cpp are inlined everywhere in that
// file and called here, so this is another file.

#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// Counts a changed vision by its degree (VisionChange), and the changes of the highest degree once more.
void countVisionChange(s32 change) {
    u32 total = addAwardProgress(0x1D, change);
    if (total >= 1) {
        raiseAward(0x1D);
    }
    if (total >= 100) {
        raiseAward(0x1E);
    }
    if (total >= 1000) {
        raiseAward(0x1F);
    }
    if (change >= 5) {
        u32 count = addAwardProgress(0x20, 1);
        if (count >= 1) {
            raiseAward(0x20);
        }
        if (count >= 20) {
            raiseAward(0x21);
        }
        if (count >= 50) {
            raiseAward(0x22);
        }
    }
}

// Awards for the levels of the 32 arts.
void cf::CtrlObjectParamArtsTable::checkLevelAwards() {
    u8 val;
    cf::CtrlObjectParamArtsRow* row = rows;
    cf::CtrlObjectParamArtsState* page;
    cf::CtrlObjectParamArtsState* art;
    int count = 0;
    for (int o = 0; o < 2; o++) {
        page = row->arts;
        for (int m = 0; m < 2; m++) {
            art = page;
            for (int i = 0; i < 8; i++) {
                val = art->mLevel;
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
                art++;
            }
            page += 8;
        }
        row++;
    }
    if (count >= 5) {
        raiseAward(0x4B);
    }
    if (count >= 10) {
        raiseAward(0x4C);
    }
    if (count >= 16) {
        raiseAward(0x4D);
    }
}

// The award for a skill linked from each of the six others (linkedSlots).
void awardLinkedSkillFromAll(cf::CActorParamSkillTable* table) {
    CActorSkillSlot* p;
    CActorSkillEntry* s;
    p = table->linkedSlots;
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

// Awards for the skill trees (treeSlots) that a character has learned in full. Characters 3 and 8 are the same person,
// and the better one counts.
void awardFullSkillTrees() {
    int fioraCount;
    int count;
    int total = 0;
    for (int i = 1; i <= 7; i++) {
        if (i != cf::CHARA_FIORA) {
            CActorSkillSlot* p = cf::CtrlObjectParamWork::getCharEntry((u16)i)->mSkillTable.treeSlots;
            count = 0;
            for (int k = 0; k < 5; k++) {
                if (p->FindFreeEntry() == -1) {
                    count++;
                }
                p++;
            }
        } else {
            CActorSkillSlot* links3 = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA)->mSkillTable.treeSlots;
            fioraCount = 0;
            for (int k = 0; k < 5; k++) {
                if (links3->FindFreeEntry() == -1) {
                    fioraCount++;
                }
                links3++;
            }
            CActorSkillSlot* links8 =
                cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_FIORA_MECHON)->mSkillTable.treeSlots;
            count = 0;
            for (int k = 0; k < 5; k++) {
                if (links8->FindFreeEntry() == -1) {
                    count++;
                }
                links8++;
            }
            if (count < fioraCount) {
                count = fioraCount;
            }
        }
        if (count >= 1) {
            raiseAward(0x4f);
        }
        if (count >= 3) {
            if (i == cf::CHARA_SHULK) {
                raiseAward(0x50);
            }
            if (i == cf::CHARA_REYN) {
                raiseAward(0x51);
            }
            if (i == cf::CHARA_FIORA) {
                raiseAward(0x52);
            }
            if (i == cf::CHARA_DUNBAN) {
                raiseAward(0x53);
            }
            if (i == cf::CHARA_SHARLA) {
                raiseAward(0x54);
            }
            if (i == cf::CHARA_RIKI) {
                raiseAward(0x55);
            }
            if (i == cf::CHARA_MELIA) {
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
