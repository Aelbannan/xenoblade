#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CQstLogInfo.hpp"
#include "kyoshin/CQuestData.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "nw4r/lyt/lyt_textBox.h"

#include <stdio.h>
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

// The quests' texts are split into one file and one table for each map, as getQuestMapId
// counts them.
const char* sQuestTextFiles[] = {
    "/common/jp/bdat_qs0000.bin",
    "/common/jp/bdat_qs0101.bin",
    "/common/jp/bdat_qs0201.bin",
    "/common/jp/bdat_qs0301.bin",
    "/common/jp/bdat_qs0401.bin",
    "/common/jp/bdat_qs0402.bin",
    "/common/jp/bdat_qs0501.bin",
    "/common/jp/bdat_qs0601.bin",
    "/common/jp/bdat_qs0701.bin",
    "/common/jp/bdat_qs0801.bin",
    "/common/jp/bdat_qs0901.bin",
    "/common/jp/bdat_qs1001.bin",
    "/common/jp/bdat_qs1101.bin",
    "/common/jp/bdat_qs1201.bin",
    "/common/jp/bdat_qs1202.bin",
    "/common/jp/bdat_qs1301.bin",
    "/common/jp/bdat_qs1401.bin",
    "/common/jp/bdat_qs1501.bin",
    "/common/jp/bdat_qs1601.bin",
    "/common/jp/bdat_qs1601.bin",
    "/common/jp/bdat_qs1701.bin",
    "/common/jp/bdat_qs1801.bin",
    "/common/jp/bdat_qs1901.bin",
    "/common/jp/bdat_qs2001.bin",
    "/common/jp/bdat_qs2101.bin",
    "/common/jp/bdat_qs2201.bin",
    "/common/jp/bdat_qs2301.bin",
    "/common/jp/bdat_qs2401.bin",
    nullptr,
    nullptr,
};

const char* sQuestTextTables[] = {
    "MNU_qt0000",
    "MNU_qt0101",
    "MNU_qt0201",
    "MNU_qt0301",
    "MNU_qt0401",
    "MNU_qt0402",
    "MNU_qt0501",
    "MNU_qt0601",
    "MNU_qt0701",
    "MNU_qt0801",
    "MNU_qt0901",
    "MNU_qt1001",
    "MNU_qt1101",
    "MNU_qt1201",
    "MNU_qt1202",
    "MNU_qt1301",
    "MNU_qt1401",
    "MNU_qt1501",
    "MNU_qt1601",
    "MNU_qt1601",
    "MNU_qt1701",
    "MNU_qt1801",
    "MNU_qt1901",
    "MNU_qt2001",
    "MNU_qt2101",
    "MNU_qt2201",
    "MNU_qt2301",
    "MNU_qt2401",
};

CQstLogInfo::CQstLogInfo() : mMemRegion() {
    mFileHandle = nullptr;
    mTextFileHandle = nullptr;
    mAccessor = nullptr;
    mLayout = nullptr;
    mFrameAnim = nullptr;
    mInfoAnim = nullptr;
    mTagProcessor = nullptr;
    mIsBuilt = 0;
    mState = STATE_CLOSED;
    mIsLoaded = false;
    mIsIdle = true;
    mQuestId = 0;
    mTextTable = nullptr;
}

CQstLogInfo::~CQstLogInfo() {}

void CQstLogInfo::loadLayout() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                        "menu/jp/QstLogInfo.arc", this, 0, 0);
    mIsLoaded = false;
}

// The texts of the quest, which come with the file of its map.
void CQstLogInfo::loadQuestTexts() {
    mTextFileHandle = CDeviceFile::readFileToBuffer(
        KyoshinHeap::getMenuBdatBuffer(),
        sQuestTextFiles[getQuestMapId(mQuestId)], this, 0, 0);
    mIsLoaded = false;
}

void CQstLogInfo::update() {
    if (!mIsBuilt) return;
    switch (mState) {
    case STATE_OPENING_FRAME: stepOpen(); break;
    case STATE_OPENING_INFO: stepOpenInfo(); break;
    case STATE_CLOSING_INFO: stepCloseInfo(); break;
    case STATE_CLOSING_FRAME: stepClose(); break;
    }
    mLayout->Animate(0);
}

void CQstLogInfo::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mIsBuilt) return;
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CQstLogInfo::release() {
    CBdat::clearEntry(2);
    closeFileHandle(&mFileHandle);
    closeFileHandle(&mTextFileHandle);
    mIsBuilt = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    if (mTagProcessor != nullptr) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mMemRegion.deleteRegion();
}

bool CQstLogInfo::isLoaded() { return mIsLoaded; }

bool CQstLogInfo::isIdle() { return mIsIdle; }

void CQstLogInfo::open() {
    if (mState == STATE_CLOSED) {
        mState = STATE_OPENING_FRAME;
        mIsIdle = false;
        enableFrameAnim();
        playUISound(0x6d);
    }
}

void CQstLogInfo::close() {
    if (mState == STATE_OPEN) {
        mState = STATE_CLOSING_INFO;
        mIsIdle = false;
        enableInfoAnim();
        playUISound(6);
    }
}

void CQstLogInfo::setQuestId(u16 questId) { mQuestId = questId; }

void CQstLogInfo::stepOpen() {
    if (advanceAnimTransform(mFrameAnim, 1.0f) != 0) {
        mState = STATE_OPENING_INFO;
        enableInfoAnim();
    }
}

void CQstLogInfo::stepOpenInfo() {
    if (advanceAnimTransform(mInfoAnim, 1.0f) != 0) {
        mState = STATE_OPEN;
        mIsIdle = true;
    }
}

void CQstLogInfo::stepCloseInfo() {
    if (AnimRewindFrame(mInfoAnim, 1.0f) != 0) {
        mState = STATE_CLOSING_FRAME;
        enableFrameAnim();
    }
}

void CQstLogInfo::stepClose() {
    if (AnimRewindFrame(mFrameAnim, 1.0f) != 0) {
        mState = STATE_CLOSED;
        mIsIdle = true;
    }
}

// The panel has two animations, for the frame and for the texts in it. Only one is
// enabled at a time.
void CQstLogInfo::enableFrameAnim() {
    mLayout->SetAnimationEnable(mInfoAnim, false);
    mLayout->SetAnimationEnable(mFrameAnim, true);
}

void CQstLogInfo::enableInfoAnim() {
    mLayout->SetAnimationEnable(mFrameAnim, false);
    mLayout->SetAnimationEnable(mInfoAnim, true);
}

void CQstLogInfo::showQuest() {
    clearPanes();
    u8 state = getGameFlag(mQuestId + FLAG_QUEST);
    u32 idx = getQuestMapId(mQuestId);
    showTitle(gQuestBdatTables[idx], mQuestId, state);
    showClient(gQuestBdatTables[idx], mQuestId);
    showPurpose(mTextTable, mQuestId);
    showObjectives(gQuestBdatTables[idx], mQuestId, state);
    showRewards(gQuestBdatTables[idx], mQuestId, state);
}

// Title of the quest and the icon of its kind.
void CQstLogInfo::showTitle(BdatHeader* table, u32 questId, u8 state) {
    char* str = BdatGetStrDirect(table, "title", questId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_tit", str, nullptr);
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("pic_icon_tit", true);
    u8 genre = BdatGetU8Direct(table, "qst_genre", questId);
    TPLPalette* res = nullptr;
    switch (genre) {
    case QUEST_GENRE_NORMAL:
        res = static_cast<TPLPalette*>(mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt01.tpl", nullptr));
        break;
    case QUEST_GENRE_STORY:
        res = static_cast<TPLPalette*>(mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt02.tpl", nullptr));
        break;
    case 3:
        res = static_cast<TPLPalette*>(mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_qt03.tpl", nullptr));
        break;
    }
    if (res != nullptr) {
        PaneSetTexPalette(pane, res);
        pane->SetVisible(true);
    }
}

// Name of the person who gave the quest and the place where the player finds them.
void CQstLogInfo::showClient(BdatHeader* table, u32 questId) {
    u16 npcId = BdatGetU16Direct(table, "npc_id", questId);
    const char* name = GetBdatNameByNumId(
        BdatGetStrDirect(cf::CfBdat::spFldNpcListFileData, "name", npcId));
    LayoutSetTextBoxFmtValue(mLayout, "txt_man", name, nullptr);
    int isUnknown = 0;
    if (npcId >= 0x36C && npcId <= 0x36E || npcId == 0x38C || npcId == 0x391 || npcId == 0x393) {
        isUnknown = 1;
    }
    char* str;
    if (isUnknown != 0) {
        str = BdatGetStrByTableKey("MNU_quest", "name", 0x35);
    } else {
        if (BdatGetU8Direct(table, "qst_genre", questId) != QUEST_GENRE_STORY) {
            u16 landmark = BdatGetU16Direct(cf::CfBdat::spFldNpcListFileData, "rlt_lnd", npcId);
            str = BdatGetStrByTableKey("landmarklist", "name", landmark);
        } else {
            str = BdatGetStrByTableKey("MNU_quest", "name", 0x35);
        }
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_map", str, nullptr);
}

void CQstLogInfo::showPurpose(BdatHeader* table, u32 questId) {
    char* str = BdatGetStrDirect(table, "purpose", questId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_exp", str, mTagProcessor);
}

// The conditions of a quest, one line each: text, check box and the check mark for a
// condition that is met. If the conditions must be met in order (order_succ_A), the quest
// state tells how many are met. If not, the flags of each condition do. A quest that has to
// be reported gets a line for it, a finished quest one for its end. A quest has two routes, A
// and B: the states of route A are odd up to A4_DONE, and even from FULFILLED_A on.
void CQstLogInfo::showObjectives(BdatHeader* table, u32 questId, u8 state) {
    if (BdatGetU8Direct(table, "order_succ_A", questId) == 1) {
        char* text = BdatGetStrDirect(mTextTable, "info_prog", questId);
        LayoutSetTextBoxFmtValue(mLayout, "txt_subtit01", text, mTagProcessor);
        setPaneVisible("txt_subtit01", true);
        setPaneVisible("pic_chbx01", true);
        if (state > QUEST_STATE_ACCEPTED) {
            setPaneVisible("pic_ch01", true);
        }
        u32 lines = 1;
        if (state >= QUEST_STATE_A1_DONE) {
            int kind = state;
            if (kind >= QUEST_STATE_FULFILLED_A) kind--;
            bool isRouteA = kind & 1;
            char name[0x20];
            if (isRouteA) {
                sprintf(name, "type_succ_A2");
            } else {
                sprintf(name, "type_succ_B2");
            }
            if (BdatGetU16Direct(table, name, questId) != 0) {
                if (isRouteA) {
                    sprintf(name, "info_succ_A1");
                } else {
                    sprintf(name, "info_succ_B1");
                }
                char* text = BdatGetStrDirect(mTextTable, name, questId);
                sprintf(name, "txt_subtit%02d", 2);
                LayoutSetTextBoxFmtValue(mLayout, name, text, mTagProcessor);
                setPaneVisible(name, true);
                sprintf(name, "pic_chbx%02d", 2);
                setPaneVisible(name, true);
                if (state >= QUEST_STATE_A2_DONE) {
                    sprintf(name, "pic_ch%02d", 2);
                    setPaneVisible(name, true);
                }
                lines = 2;
            }
        }
        if (state >= QUEST_STATE_A2_DONE) {
            int kind = state;
            if (kind >= QUEST_STATE_FULFILLED_A) kind--;
            bool isRouteA = kind & 1;
            char name[0x20];
            if (isRouteA) {
                sprintf(name, "type_succ_A3");
            } else {
                sprintf(name, "type_succ_B3");
            }
            if (BdatGetU16Direct(table, name, questId) != 0) {
                if (isRouteA) {
                    sprintf(name, "info_succ_A2");
                } else {
                    sprintf(name, "info_succ_B2");
                }
                char* text = BdatGetStrDirect(mTextTable, name, questId);
                sprintf(name, "txt_subtit%02d", lines + 1);
                LayoutSetTextBoxFmtValue(mLayout, name, text, mTagProcessor);
                setPaneVisible(name, true);
                sprintf(name, "pic_chbx%02d", lines + 1);
                setPaneVisible(name, true);
                if (state >= QUEST_STATE_A3_DONE) {
                    sprintf(name, "pic_ch%02d", lines + 1);
                    setPaneVisible(name, true);
                }
                lines++;
            }
        }
        if (state >= QUEST_STATE_A3_DONE) {
            int kind = state;
            if (kind >= QUEST_STATE_FULFILLED_A) kind--;
            bool isRouteA = kind & 1;
            char name[0x20];
            if (isRouteA) {
                sprintf(name, "type_succ_A4");
            } else {
                sprintf(name, "type_succ_B4");
            }
            if (BdatGetU16Direct(table, name, questId) != 0) {
                if (isRouteA) {
                    sprintf(name, "info_succ_A3");
                } else {
                    sprintf(name, "info_succ_B3");
                }
                char* text = BdatGetStrDirect(mTextTable, name, questId);
                sprintf(name, "txt_subtit%02d", lines + 1);
                LayoutSetTextBoxFmtValue(mLayout, name, text, mTagProcessor);
                setPaneVisible(name, true);
                sprintf(name, "pic_chbx%02d", lines + 1);
                setPaneVisible(name, true);
                if (state >= QUEST_STATE_FULFILLED_A) {
                    sprintf(name, "pic_ch%02d", lines + 1);
                    setPaneVisible(name, true);
                }
                lines++;
            }
        }
        if (state >= QUEST_STATE_FULFILLED_A) {
            if (BdatGetU8Direct(table, "no_report", questId) == 0) {
                char* text = BdatGetStrDirect(mTextTable, "info_report", questId);
                char name[0x20];
                sprintf(name, "txt_subtit%02d", lines + 1);
                LayoutSetTextBoxFmtValue(mLayout, name, text, mTagProcessor);
                setPaneVisible(name, true);
                sprintf(name, "pic_chbx%02d", lines + 1);
                setPaneVisible(name, true);
                if (state >= QUEST_STATE_FINISHED_A) {
                    sprintf(name, "pic_ch%02d", lines + 1);
                    setPaneVisible(name, true);
                }
                lines++;
            }
        }
        if (state >= QUEST_STATE_FINISHED_A) {
            char* text = (state & 1) != 0
                ? BdatGetStrDirect(mTextTable, "info_end_B", questId)
                : BdatGetStrDirect(mTextTable, "info_end_A", questId);
            char name[0x20];
            sprintf(name, "txt_subtit%02d", lines + 1);
            LayoutSetTextBoxFmtValue(mLayout, name, text, mTagProcessor);
            setPaneVisible(name, true);
        }
    } else {
        u32 lines;
        char* text;
        char* progress = BdatGetStrDirect(mTextTable, "info_prog", questId);
        LayoutSetTextBoxFmtValue(mLayout, "txt_subtit01", progress, mTagProcessor);
        setPaneVisible("txt_subtit01", true);
        setPaneVisible("pic_chbx01", true);
        int kind = state;
        if (kind >= QUEST_STATE_FULFILLED_A) kind--;
        CQuestData* quest = CQuestData::loadById(questId);
        bool isRouteA = kind & 1;
        u32 route = !isRouteA;
        if (quest->isGoalMet(route, 0) != 0) {
            setPaneVisible("pic_ch01", true);
        }
        char name[0x20];
        u8 i;
        for (i = 0, lines = 1; i < 3; i++) {
            if (isRouteA) {
                sprintf(name, "type_succ_A%d", i + 2);
            } else {
                sprintf(name, "type_succ_B%d", i + 2);
            }
            if (BdatGetU16Direct(table, name, questId) != 0) {
                if (isRouteA) {
                    sprintf(name, "info_succ_A%d", i + 1);
                } else {
                    sprintf(name, "info_succ_B%d", i + 1);
                }
                text = BdatGetStrDirect(mTextTable, name, questId);
                sprintf(name, "txt_subtit%02d", lines + 1);
                LayoutSetTextBoxFmtValue(mLayout, name, text, mTagProcessor);
                setPaneVisible(name, true);
                sprintf(name, "pic_chbx%02d", lines + 1);
                setPaneVisible(name, true);
                if (i == 3) {
                    if (state >= QUEST_STATE_FULFILLED_A) {
                        sprintf(name, "pic_ch%02d", lines + 1);
                        setPaneVisible(name, true);
                        lines++;
                    }
                } else {
                    if (quest->isGoalMet(route, i + 1) != 0) {
                        sprintf(name, "pic_ch%02d", lines + 1);
                        setPaneVisible(name, true);
                    }
                    lines++;
                }
            }
        }
        if (state >= QUEST_STATE_FULFILLED_A) {
            if (BdatGetU8Direct(table, "no_report", questId) == 0) {
                text = BdatGetStrDirect(mTextTable, "info_report", questId);
                char name[0x20];
                sprintf(name, "txt_subtit%02d", lines + 1);
                LayoutSetTextBoxFmtValue(mLayout, name, text, mTagProcessor);
                setPaneVisible(name, true);
                sprintf(name, "pic_chbx%02d", lines + 1);
                setPaneVisible(name, true);
                if (state >= QUEST_STATE_FINISHED_A) {
                    sprintf(name, "pic_ch%02d", lines + 1);
                    setPaneVisible(name, true);
                }
                lines++;
            }
        }
        if (state >= QUEST_STATE_FINISHED_A) {
            text = (state & 1) != 0
                ? BdatGetStrDirect(mTextTable, "info_end_B", questId)
                : BdatGetStrDirect(mTextTable, "info_end_A", questId);
            char name[0x20];
            sprintf(name, "txt_subtit%02d", lines + 1);
            LayoutSetTextBoxFmtValue(mLayout, name, text, mTagProcessor);
            setPaneVisible(name, true);
        }
    }
}

// Experience, money and up to three items that the quest gives. With reward_mes 1 the quest
// shows no rewards, with 3 it hides the items until it is finished.
void CQstLogInfo::showRewards(BdatHeader* table, u32 questId, u8 state) {
    char* str = nullptr;
    if (state >= QUEST_STATE_FINISHED_A) {
        char text[0x20];
        if (BdatGetU8Direct(table, "reward_mes", questId) == 1) {
            LayoutSetTextBoxFmtValue(mLayout, "txt_item01", BdatGetStrByTableKey("MNU_quest", "name", 0x33), nullptr);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", 0);
            setLayoutTextBoxNumber(mLayout, "txt_exp01", 0);
            return;
        }
        int exp = BdatGetU16Direct(table, "reward_exp", questId);
        int money = BdatGetU16Direct(table, "reward_money", questId);
        setLayoutTextBoxNumber(mLayout, "txt_gold00", money * 10);
        setLayoutTextBoxNumber(mLayout, "txt_exp01", exp * 10);
        for (u8 i = 0; i < 3; i++) {
            char name[0x20];
            if (state & 1) {
                sprintf(name, "reward_B%d", i + 1);
            } else {
                sprintf(name, "reward_A%d", i + 1);
            }
            u16 item = BdatGetU16Direct(table, name, questId);
            if (item != 0) {
                u16 type = BdatGetItemType(item);
                u16 id = BdatGetItemId(item);
                switch (type) {
                case ITEM_KIND_WEAPON:
                    str = BdatGetStrDirect(cf::CfBdat::spItmWpnListFileData, "name", id);
                    break;
                case ITEM_KIND_GEM:
                    str = BdatGetStrDirect(cf::CfBdat::spBtlSkillListFileData, "name", id);
                    break;
                case ITEM_KIND_HEAD:
                case ITEM_KIND_BODY:
                case ITEM_KIND_ARM:
                case ITEM_KIND_WAIST:
                case ITEM_KIND_LEGG:
                    str = BdatGetStrDirect(cf::CfBdat::spItmEquipListFileData, "name", id);
                    break;
                case ITEM_KIND_CRYSTAL:
                    str = BdatGetStrDirect(cf::CfBdat::spItmCrystalListFileData, "name", id);
                    break;
                case ITEM_KIND_COLLECT:
                    str = BdatGetStrDirect(cf::CfBdat::spItmCollectListFileData, "name", id);
                    break;
                case ITEM_KIND_MATERIAL:
                    str = BdatGetStrDirect(cf::CfBdat::spItmMaterialListFileData, "name", id);
                    break;
                case ITEM_KIND_VALUABLE:
                    str = BdatGetStrDirect(cf::CfBdat::spItmValuableListFileData, "name", id);
                    break;
                case ITEM_KIND_ARTS:
                    str = BdatGetStrDirect(cf::CfBdat::spItmArtsListFileData, "name", id);
                    break;
                default:
                    break;
                }
                sprintf(name, "txt_item%02d", i + 1);
                if (type == ITEM_KIND_GEM) {
                    u8 rank = BdatGetU8Direct(cf::CfBdat::spItmItemListFileData, "rankType", item);
                    const char* itemTable = "MNU_item";
                    sprintf(text, "%s%s", str,
                            BdatGetStrByTableKey(itemTable, "name", 0x1e - (rank - 1)));
                } else {
                    sprintf(text, "%s", str);
                }
                LayoutSetTextBoxText(mLayout, name, text, nullptr);
            } else if (i == 0) {
                str = BdatGetStrByTableKey("MNU_quest", "name", 0x33);
                LayoutSetTextBoxFmtValue(mLayout, "txt_item01", str, nullptr);
            }
        }
    } else {
        char text[0x20];
        u8 kind = BdatGetU8Direct(table, "reward_mes", questId);
        if (kind == 3) {
            LayoutSetTextBoxFmtValue(mLayout, "txt_item01", BdatGetStrByTableKey("MNU_quest", "name", 0x32), nullptr);
            int exp = BdatGetU16Direct(table, "reward_exp", questId);
            int money = BdatGetU16Direct(table, "reward_money", questId);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", money * 10);
            setLayoutTextBoxNumber(mLayout, "txt_exp01", exp * 10);
            return;
        }
        if (kind == 1) {
            LayoutSetTextBoxFmtValue(mLayout, "txt_item01", BdatGetStrByTableKey("MNU_quest", "name", 0x33), nullptr);
            setLayoutTextBoxNumber(mLayout, "txt_gold00", 0);
            setLayoutTextBoxNumber(mLayout, "txt_exp01", 0);
            return;
        }
        int exp = BdatGetU16Direct(table, "reward_exp", questId);
        int money = BdatGetU16Direct(table, "reward_money", questId);
        setLayoutTextBoxNumber(mLayout, "txt_gold00", money * 10);
        setLayoutTextBoxNumber(mLayout, "txt_exp01", exp * 10);
        for (u8 i = 0; i < 3; i++) {
            char name[0x20];
            if (state == QUEST_STATE_ACCEPTED) {
                sprintf(name, "reward_A%d", i + 1);
            } else if (state >= QUEST_STATE_FULFILLED_A) {
                if (state & 1) {
                    sprintf(name, "reward_B%d", i + 1);
                } else {
                    sprintf(name, "reward_A%d", i + 1);
                }
            } else {
                if (state & 1) {
                    sprintf(name, "reward_A%d", i + 1);
                } else {
                    sprintf(name, "reward_B%d", i + 1);
                }
            }
            u16 item = BdatGetU16Direct(table, name, questId);
            if (item != 0) {
                u16 type = BdatGetItemType(item);
                u16 id = BdatGetItemId(item);
                switch (type) {
                case ITEM_KIND_WEAPON:
                    str = BdatGetStrDirect(cf::CfBdat::spItmWpnListFileData, "name", id);
                    break;
                case ITEM_KIND_GEM:
                    str = BdatGetStrDirect(cf::CfBdat::spBtlSkillListFileData, "name", id);
                    break;
                case ITEM_KIND_HEAD:
                case ITEM_KIND_BODY:
                case ITEM_KIND_ARM:
                case ITEM_KIND_WAIST:
                case ITEM_KIND_LEGG:
                    str = BdatGetStrDirect(cf::CfBdat::spItmEquipListFileData, "name", id);
                    break;
                case ITEM_KIND_CRYSTAL:
                    str = BdatGetStrDirect(cf::CfBdat::spItmCrystalListFileData, "name", id);
                    break;
                case ITEM_KIND_COLLECT:
                    str = BdatGetStrDirect(cf::CfBdat::spItmCollectListFileData, "name", id);
                    break;
                case ITEM_KIND_MATERIAL:
                    str = BdatGetStrDirect(cf::CfBdat::spItmMaterialListFileData, "name", id);
                    break;
                case ITEM_KIND_VALUABLE:
                    str = BdatGetStrDirect(cf::CfBdat::spItmValuableListFileData, "name", id);
                    break;
                case ITEM_KIND_ARTS:
                    str = BdatGetStrDirect(cf::CfBdat::spItmArtsListFileData, "name", id);
                    break;
                default:
                    break;
                }
                sprintf(name, "txt_item%02d", i + 1);
                if (type == ITEM_KIND_GEM) {
                    u8 rank = BdatGetU8Direct(cf::CfBdat::spItmItemListFileData, "rankType", item);
                    const char* itemTable = "MNU_item";
                    sprintf(text, "%s%s", str,
                            BdatGetStrByTableKey(itemTable, "name", 0x1e - (rank - 1)));
                } else {
                    sprintf(text, "%s", str);
                }
                LayoutSetTextBoxText(mLayout, name, text, nullptr);
            } else if (i == 0) {
                str = BdatGetStrByTableKey("MNU_quest", "name", 0x33);
                LayoutSetTextBoxFmtValue(mLayout, "txt_item01", str, nullptr);
            }
        }
    }
}

void CQstLogInfo::clearPanes() {
    LayoutSetTextBoxFmtValue(mLayout, "txt_tit", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_man", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_map", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_exp", "", nullptr);
    setPaneVisible("pic_icon_tit", false);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit01", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit02", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit03", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit04", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit05", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_subtit06", "", nullptr);
    setPaneVisible("pic_chbx01", false);
    setPaneVisible("pic_chbx02", false);
    setPaneVisible("pic_chbx03", false);
    setPaneVisible("pic_chbx04", false);
    setPaneVisible("pic_chbx05", false);
    setPaneVisible("pic_chbx06", false);
    setPaneVisible("pic_ch01", false);
    setPaneVisible("pic_ch02", false);
    setPaneVisible("pic_ch03", false);
    setPaneVisible("pic_ch04", false);
    setPaneVisible("pic_ch05", false);
    setPaneVisible("pic_ch06", false);
    LayoutSetTextBoxFmtValue(mLayout, "txt_item01", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_item02", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_item03", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold00", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_exp01", "", nullptr);
}

bool CQstLogInfo::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "CQstLogInfo", 0);
        CLayoutRegionScope guard(&mMemRegion);
        u8* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(fileData, "arc");
        buildLayout(&mLayout, mAccessor, "mf30_qst_dtl.brlyt");
        bindLayoutAnimTransform(mLayout, &mFrameAnim, mAccessor, "mf30_qst_dtl_in.brlan");
        bindLayoutAnimTransform(mLayout, &mInfoAnim, mAccessor, "mf30_qst_dtl_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != nullptr) {
            setLayoutTextBoxFont(mLayout, "txt_gold00", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_gold01", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_exp01", battleFont02);
        }
        LayoutSetTextBoxFmtValue(mLayout, "txt_gold01", BdatGetStrByTableKey("MNU_item", "name", 3), nullptr);
        enableFrameAnim();
        mLayout->Animate(0);
        for (u8 i = 1; i <= 6; i++) {
            char buf[0x18];
            sprintf(buf, "txt_subtit%02d", i);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
            static_cast<nw4r::lyt::TextBox*>(pane)->SetTagProcessor(mTagProcessor);
        }
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("txt_exp", true);
        static_cast<nw4r::lyt::TextBox*>(pane)->SetTagProcessor(mTagProcessor);
        mIsLoaded = true;
        mIsBuilt = 1;
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    } else if (mTextFileHandle == event->mFileHandle) {
        CBdat::setBdatEntry(2, mTextFileHandle->getData());
        mTextTable = CBdat::getInstance()->getFP(sQuestTextTables[getQuestMapId(mQuestId)]);
        showQuest();
        mIsLoaded = true;
        mTextFileHandle = nullptr;
        return true;
    }
    return false;
}
