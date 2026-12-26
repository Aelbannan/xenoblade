#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"

#include "kyoshin/makecrystal/CMCCrystalBox.hpp"

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"

#include <string.h>
#include <nw4r/lyt.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// Skill table of the menu messages (names and help texts), found once its file has
// loaded.
BdatHeader* gpCrystalBoxSkillBdat;

#include <math.h>
#include "kyoshin/makecrystal/CMCCrystalData.hpp"
#include "kyoshin/CUICfManager.hpp"
struct CItemData;

CMCCrystalData::CMCCrystalData() {
    count = 0;
    category = ITEM_KIND_CRYSTAL;
    pageCount = 0;
    page = 0;
    for (u16 i = 0; i < 0x400; ++i) {
        entries[i] = CMCCrystalDataEntry();
    }
}

CMCCrystalData::~CMCCrystalData() {}

// Lists the crystals of one rank and sorts them by the chosen order.
void CMCCrystalData::collectByRank(u8 rank) {
    count = 0;
    for (u16 i = 0; i < 0x400; ++i) {
        entries[i] = CMCCrystalDataEntry();
    }
    int total = CItemBlock::countPlaces(category);
    u16 i = 0;
    while (i < total) {
        CItemData* item =
            CItemBlock::getKindItem(category, i);
        if (item != nullptr && item->mBits != 0) {
                CItemImpl* impl =
                    item->getImpl();
            u32 itemRank = impl->getRank(item);
            if (rank == (u16)itemRank) {
                u16 n = count;
                count = n + 1;
                entries[n].id = i;
            }
        }
        i++;
    }
    // Pages of 30, rounded up.
    f32 pages = count;
    pages = pages / 30.0f;
    int pageNum = pages;
    f32 frac = pages - pageNum;
    if (0.0f != frac)
        pageNum++;
    pageCount = pageNum;
    page = 0;
    sortByKind();
    if ((CItemBlock::getSortType(ITEM_KIND_CRYSTAL) & 0xffffU) == ITEM_SORT_AGE) {
        sortByAge();
    }
}

void CMCCrystalData::setPlaced(int idx, bool isPlaced) {
    u16 index = (idx + page * 30);
    if (index >= count) return;
    entries[index].placed = isPlaced;
}

bool CMCCrystalData::isPlaced(u8 idx) {
    u16 index = (idx + page * 30);
    if (index < count)
        return entries[index].placed;
    return false;
}

int CMCCrystalData::areAllPlaced() {
    for (u16 i = 0; i < count; ++i) {
        if (!entries[i].placed) {
            return 0;
        }
    }
    return 1;
}

void CMCCrystalData::nextPage() {
    page++;
    if (page < pageCount) return;
    page = 0;
}

void CMCCrystalData::prevPage() {
    page--;
    if (page < 0) page = pageCount - 1;
}

// Row of the item in ITM_itemlist.
u16 CMCCrystalData::getItemNo(u8 idx) {
    u16 index = (idx + page * 30);
    if (index < count) {
        CItemData* obj =
            CItemBlock::getKindItem(category, entries[index].id);
        if (obj != nullptr) {
            u32 bits = obj->mBits;
            if (bits != 0) return bits >> 20;
        }
    }
    return 0;
}

CItemData* CMCCrystalData::getItem(u8 idx) {
    u16 index = (idx + page * 30);
    if (index < count) {
        CItemData* obj =
            CItemBlock::getKindItem(category, entries[index].id);
        if (obj != nullptr && obj->mBits != 0) return obj;
    }
    return nullptr;
}

char* CMCCrystalData::getItemName(int idx) {
    u16 index = (idx + page * 30);
    if (index < count) {
        CItemData* obj = CItemBlock::getKindItem(category, entries[index].id);
        if (obj != nullptr && obj->mBits != 0) {
            CItemImpl* inst = obj->getImpl();
            const char* itemName = inst->getName(obj);
            sprintf(name, "%s", itemName);
            return name;
        }
    }
    return nullptr;
}

void CMCCrystalData::swapEntry(CMCCrystalDataEntry* a, CMCCrystalDataEntry* b) {
    bool placedB;
    bool placedA;
    short idA = a->id;
    placedA = a->placed;
    placedB = b->placed;
    a->id = b->id;
    a->placed = placedB;
    b->id = idA;
    b->placed = placedA;
}

// Cylinders first by element, then crystals; bubble sort, ends early once nothing
// moved.
void CMCCrystalData::sortByKind() {
    u16 i;
    int swapped;

    for (i = 0; i < count - 1; i++) {
        swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CMCCrystalDataEntry* pa = &entries[j];
            CMCCrystalDataEntry* pb = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_CRYSTAL, pa->id);
            CItemData* nextItem = CItemBlock::getKindItem(ITEM_KIND_CRYSTAL, pb->id);
            u32 a = nextItem->mWord.mId;
            BdatGetItemId(item->mWord.mId);
            BdatGetItemId(a);
            a = item->isDropCrystal();
            u32 b = nextItem->isDropCrystal();
            // Cylinders come first.
            if ((u16)item->getImpl()->isCylinder(item) != 0) {
                a = 0;
            }
            if ((u16)nextItem->getImpl()->isCylinder(nextItem) != 0) {
                b = 0;
            }
            if (a != 0 || b != 0) {
                if (a > b) {
                    swapEntry(pa, pb);
                    swapped = 1;
                }
            } else {
                // Cylinders are ordered by element.
                if (item->mAttr.mAtr > nextItem->mAttr.mAtr) {
                    swapEntry(pa, pb);
                    swapped = 1;
                }
            }
        }
        if (swapped == 0) break;
    }
}

// Sorts by the age of the items, the newest first.
void CMCCrystalData::sortByAge() {
    u16 pass = 0;
    while (pass < count - 1) {
        int swapped = 0;
        u16 i = 0;
        while (i < (count - 1) - pass) {
            CMCCrystalDataEntry* pa = &entries[i];
            CMCCrystalDataEntry* pb = &entries[i + 1];
            CItemData* obj1 = CItemBlock::getKindItem(ITEM_KIND_CRYSTAL, pa->id);
            CItemData* obj2 = CItemBlock::getKindItem(ITEM_KIND_CRYSTAL, pb->id);
            if (obj1->mAge > obj2->mAge) {
                swapEntry(pa, pb);
                swapped = 1;
            }
            i++;
        }
        if (swapped == 0) break;
        pass++;
    }
}

// name-guess: nothing calls it, only its column name is left in the strings of the
// game.
void CMCCrystalData::sortBySkillCategory(int skillCategory) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CMCCrystalDataEntry* pa = &entries[j];
            CMCCrystalDataEntry* pb = &entries[j + 1];
            CItemData* obj1 = CItemBlock::getKindItem(ITEM_KIND_CRYSTAL, pa->id);
            CItemData* obj2 = CItemBlock::getKindItem(ITEM_KIND_CRYSTAL, pb->id);
            u16 skill1 = obj1->getImpl()->getSkillId(obj1);
            u16 skill2 = obj2->getImpl()->getSkillId(obj2);
            u8 category = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", skill1);
            u8 nextCategory = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", skill2);
            if ((category == skillCategory) < (nextCategory == skillCategory)) {
                swapEntry(pa, pb);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

CMCCrystalBox::CMCCrystalBox(u8 parentType)
    : mArcFile(nullptr), mIconFile(nullptr), mBdatFile(nullptr), mArcResAcc(nullptr), mIconArcResAcc(nullptr),
      mLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr), mAnimRecommend(nullptr), mAnimBox(nullptr), mAnimBoxInfo(nullptr), mAnimPartnerIn(nullptr),
      mAnimPartnerChange(nullptr), mAnimPartnerOut(nullptr), mAnimOut(nullptr), loaded(0), state(0), ready(false), active(1),
      mScrollBar(0), sysWin(0), cursorCol(0), cursorRow(0), sortMenuOpen(false), unk2CF(0),
      parentType(parentType), pairSelectOpen(0), unk2D2(1), pairStep(0), mainMember(0), partner(0) {
    rankTabCount = 0;
    rankTab = 0;
    skillListActive = 0;
    skillCursorRow = 0;
    skillTopRow = 0;
    skillCount = 0;
    cursorSkillId = 0;
    sortCursor = 0;
    sortTop = 0;
    memset(&tabRanks[0], 0, 5);
}

CMCCrystalBox::~CMCCrystalBox() {}

void CMCCrystalBox::loadFiles() {
    mArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM1(), "menu/jp/McCrystalBox.arc", this, 0, 0);
    mIconFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/ItemIcon.arc", this, 0, 0);
    mBdatFile = CDeviceFile::readFileToBuffer(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_mes.bin", this, 0, 0);

    sortMenu = CSortMenu();

    crystalInfo = CMCCrystalInfo();
    mScrollBar = CScrollBar(0);
    sysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);

    sortMenu.Init();
    crystalInfo.LoadLayouts();
    mScrollBar.loadLayoutArc();
    sysWin.loadSystemArc();
    gpCrystalBoxSkillBdat = nullptr;
    CItemBlock::setSortType(ITEM_KIND_CRYSTAL, ITEM_SORT_AGE);
}

void CMCCrystalBox::update() {
    if (loaded == 0) return;
    if (state == STATE_CLOSED) return;
    switch (state) {
    case STATE_CLOSED: break;
    case STATE_OPEN: stepOpen(); break;
    case STATE_OPEN_INFO: stepOpenInfo(); break;
    case STATE_READY: advanceAnimTransform(mAnimRecommend, 1.0f); break;
    case STATE_CLOSE_INFO: stepCloseInfo(); break;
    case STATE_CLOSE: stepClose(); break;
    case STATE_LEAVE_START: playOutAnim(); state = STATE_LEAVE; break;
    case STATE_LEAVE: stepLeave(); break;
    case STATE_PAIR_OPEN: stepPairOpen(); break;
    case STATE_PAIR_OPEN_INFO: stepPairOpenInfo(); break;
    case STATE_PARTNER_IN: stepPartnerIn(); break;
    case STATE_PARTNER_CHANGE: stepPartnerChange(); break;
    case STATE_PARTNER_OUT: stepPartnerOut(); break;
    case STATE_PAIR_CLOSE_INFO: stepPairCloseInfo(); break;
    case STATE_PAIR_CLOSE: stepPairClose(); break;
    }
    mLayout->Animate(0);
    sortMenu.Move();
    crystalInfo.StepState();
    mCur07.Update();
    mCur09.Update();
    mSortCursor.Update();
    mCur11.Update();
    mCur16.Update();
    mSkillCursor.Update();
    mScrollBar.UpdateDispatch();
    sysWin.dispatchPhase();
}

void CMCCrystalBox::draw(nw4r::lyt::DrawInfo* di) {
    if (loaded == 0) return;
    if (state == STATE_CLOSED) return;
    drawLayout(mLayout, di, 0, 1);
    crystalInfo.DrawLayout(di);
    sortMenu.Draw(di);
    u8 count = data.pageCount;
    u8 pages = count != 0 ? count : 1;
    if (pages > 1) {
        mCur09.DrawLayout(di);
    }
    mCur07.DrawLayout(di);
    mSortCursor.DrawLayout(di);
    mCur11.DrawLayout(di);
    mCur16.DrawLayout(di);
    mSkillCursor.DrawLayout(di);
    mScrollBar.draw(di);
    sysWin.drawLayout(di);
}

void CMCCrystalBox::term() {
    CBdat::clearEntry(2);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mBdatFile);

    if (loaded != 0) {
        loaded = 0;
        if (mLayout != nullptr) {
            delete mLayout;
            mLayout = nullptr;
        }
        releaseArcResourceAccessor(mArcResAcc);
        releaseArcResourceAccessor(mIconArcResAcc);
        mMemRegion.deleteRegion();
        mIconMemRegion.deleteRegion();
        sortMenu.Term();
        crystalInfo.Teardown();
        mCur07.cleanup();
        mCur09.cleanup();
        mSortCursor.cleanup();
        mCur11.cleanup();
        mCur16.cleanup();
        mSkillCursor.cleanup();
        mScrollBar.Teardown();
        sysWin.termLayout();
    }
}

bool CMCCrystalBox::isReady() {
    if (!sortMenu.IsReady()) return false;
    if (!crystalInfo.isReady()) return false;
    if (!mScrollBar.isReady()) return false;
    if (sysWin.isReady()) return ready;
    return false;
}

int CMCCrystalBox::isActive() { return active; }

// Whether the pair select, the skill list or the sort menu is open. name-guess
bool CMCCrystalBox::isSubMenuOpen() {
    if (pairSelectOpen != 0) return true;
    if (skillListActive != 0) return true;
    return sortMenuOpen;
}

int CMCCrystalBox::isSysWinOpen() { return sysWin.isOpened(); }

void CMCCrystalBox::open() {
    if (state != STATE_CLOSED) return;
    state = STATE_OPEN;
    active = 0;
    refreshSortMenu();
    crystalInfo.Open();
    u8 idx = cursorCol + cursorRow * 10;
    CMCCrystalData* crystals = &data;
    crystalInfo.ShowItem(crystals->getItemNo(idx), crystals->getItem(idx));
    refreshSkillList();
    mScrollBar.setRootPaneTranslate(&nw4r::math::VEC3(-71.0f, 44.0f, 0.0f));
    mScrollBar.UpdateThumb(8, 0);
    mScrollBar.PlaceThumb(0);
    mScrollBar.requestScrollIn();
    playInAnim();
}

void CMCCrystalBox::close() {
    if (state != STATE_READY) return;
    if (sortMenuOpen) return;
    state = STATE_CLOSE_INFO;
    active = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur16.SetVisible(0);
    mCur11.SetVisible(0);
    crystalInfo.Close();
    mScrollBar.requestScrollOut();
    playInfoInAnim();
}

void CMCCrystalBox::leave() {
    if (state != STATE_READY) return;
    if (sortMenuOpen) return;
    state = STATE_LEAVE_START;
    active = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur16.SetVisible(0);
    mCur11.SetVisible(0);
    mScrollBar.requestScrollOut();
    crystalInfo.PlayOut();
    playBoxInfoAnim();
    playUISound(0x6d);
}

void CMCCrystalBox::openPairSelect() {
    if (state != STATE_READY) return;
    if (sortMenuOpen) return;
    state = STATE_PAIR_OPEN;
    active = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur16.SetVisible(0);
    mCur11.SetVisible(0);
    crystalInfo.PlayBox();
    playBoxAnim();
    playUISound(0x6d);
}

void CMCCrystalBox::closePairSelect() {
    if (state != STATE_READY) return;
    if (sortMenuOpen) return;
    state = STATE_PAIR_CLOSE_INFO;
    active = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur16.SetVisible(0);
    mCur11.SetVisible(0);
    crystalInfo.PlayBoxBack();
    playBoxInfoAnim();
}

void CMCCrystalBox::cursorUp() {
    if (sysWin.isOpened()) return;
    if (skillListActive != 0) {
        skillCursorRow--;
        if (skillCursorRow >= 0) {
            // The cursor stays in the skill list.
        } else {
            skillCursorRow = 0;
            skillTopRow--;
            if (skillTopRow < 0) {
                if (skillCount >= 8) {
                    skillCursorRow = 7;
                    skillTopRow = skillCount - 8;
                } else {
                    skillCursorRow = skillCount - 1;
                    skillTopRow = 0;
                    if (skillCursorRow < 0) {
                        skillCursorRow = 0;
                    }
                }
            }
        }
        refreshSkillList();
        refreshCursors();
        mScrollBar.PlaceThumb(skillTopRow);
        playUISound(1);
    } else if (sortMenuOpen) {
        sortMenu.CursorUp();
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mSortCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (pairSelectOpen != 0) return;
        if (data.count != 0 &&
            (mSelTable.mCount == 8 || hasFullSkill() ||
             (mSelTable.mCount >= 2 && data.areAllPlaced()))) {
            return;
        }
        cursorRow--;
        if (cursorRow < ROW_CRAFT_BUTTON) {
            cursorRow = 2;
        }
        if (mSelTable.mCount >= 2) {
            if (cursorRow == ROW_RANK_TABS) cursorRow = ROW_CRAFT_BUTTON;
        } else if (mSelTable.mCount >= 1) {
            if (cursorRow < 0) cursorRow = 2;
        } else {
            if (cursorRow == ROW_CRAFT_BUTTON) cursorRow = 2;
        }
        refreshCursors();
        refreshCursorItem();
        refreshSkillList();
        playUISound(1);
    }
}

void CMCCrystalBox::cursorDown() {
    if (sysWin.isOpened()) return;
    if (skillListActive != 0) {
        if (skillCount >= 8) {
            skillCursorRow++;
            if (skillCursorRow >= 8) {
                skillCursorRow = 7;
                skillTopRow = skillTopRow + 1;
                if (skillTopRow > skillCount - 8) {
                    skillCursorRow = 0;
                    skillTopRow = 0;
                }
            }
        } else {
            skillCursorRow++;
            if (skillCursorRow >= skillCount) {
                skillCursorRow = 0;
                skillTopRow = 0;
            }
        }
        refreshSkillList();
        refreshCursors();
        mScrollBar.PlaceThumb(skillTopRow);
        playUISound(1);
    } else if (sortMenuOpen) {
        sortMenu.CursorDown();
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mSortCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (pairSelectOpen != 0) return;
        if (data.count != 0 &&
            (mSelTable.mCount == 8 || hasFullSkill() ||
             (mSelTable.mCount >= 2 && data.areAllPlaced()))) {
            return;
        }
        cursorRow++;
        if (cursorRow > 2) {
            cursorRow = ROW_CRAFT_BUTTON;
        }
        if (mSelTable.mCount >= 2) {
            if (cursorRow == ROW_RANK_TABS) cursorRow = 0;
        } else if (mSelTable.mCount >= 1) {
            if (cursorRow == ROW_CRAFT_BUTTON) cursorRow = 0;
        } else {
            if (cursorRow == ROW_CRAFT_BUTTON) cursorRow = ROW_RANK_TABS;
        }
        refreshCursors();
        refreshCursorItem();
        refreshSkillList();
        playUISound(1);
    }
}

void CMCCrystalBox::cursorLeft() {
    if (sysWin.isOpened()) return;
    if (skillListActive != 0) {
        if (skillCount >= 8) {
            skillTopRow = skillTopRow - 8;
            if (skillTopRow < 0) {
                skillCursorRow = skillTopRow + 7;
                skillTopRow = 0;
                if (skillCursorRow < 0) {
                    skillCursorRow = 0;
                }
            }
        } else {
            skillCursorRow = 0;
            skillTopRow = 0;
        }
        refreshSkillList();
        refreshCursors();
        mScrollBar.PlaceThumb(skillTopRow);
        playUISound(1);
    } else if (sortMenuOpen) {
        sortMenu.PageUp();
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mSortCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (pairSelectOpen != 0) {
            // Choosing the two characters; the partner is never the main member.
            if (pairStep == PAIR_CONFIRM) return;
            u8 partyCount = getPartyCount();
            if (pairStep == PAIR_MAIN_MEMBER) {
                mainMember--;
                if (mainMember < 0) {
                    mainMember = partyCount - 1;
                }
                showPairInfo();
                playUISound(1);
            } else if (pairStep == PAIR_PARTNER) {
                if (partyCount <= 2) return;
                partner--;
                if (partner < 0) {
                    partner = partyCount - 1;
                }
                if (partner == mainMember) {
                    partner--;
                    if (partner < 0) {
                        partner = partyCount - 1;
                    }
                }
                showPairInfo();
                state = STATE_PARTNER_CHANGE;
                playPartnerChangeAnim();
                playUISound(1);
            }
        } else {
            // On the rank tabs the rank changes, on a crystal the column.
            if (cursorRow == ROW_CRAFT_BUTTON) return;
            if (cursorRow == ROW_RANK_TABS) {
                prevRankTab();
                refreshCursors();
            } else {
                if (cursorCol == 0) {
                    cursorCol = 9;
                    prevPage();
                    refreshCursors();
                } else {
                    cursorCol--;
                    if (cursorCol < 0) {
                        cursorCol = 9;
                    }
                    refreshCursors();
                    refreshCursorItem();
                    refreshSkillList();
                }
                playUISound(1);
            }
        }
    }
}

void CMCCrystalBox::cursorRight() {
    if (sysWin.isOpened()) return;
    if (skillListActive != 0) {
        if (skillCount >= 8) {
            skillTopRow = skillTopRow + 8;
            if (skillTopRow > skillCount - 8) {
                skillCursorRow = skillTopRow - (skillCount - 8);
                skillTopRow = skillCount - 8;
                if (skillCursorRow >= 8) {
                    skillCursorRow = 7;
                }
            }
        } else {
            skillCursorRow = skillCount - 1;
            skillTopRow = 0;
            if (skillCursorRow < 0) {
                skillCursorRow = 0;
            }
        }
        refreshSkillList();
        refreshCursors();
        mScrollBar.PlaceThumb(skillTopRow);
        playUISound(1);
    } else if (sortMenuOpen) {
        sortMenu.PageDown();
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mSortCursor.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (pairSelectOpen != 0) {
            // Choosing the two characters; the partner is never the main member.
            if (pairStep == PAIR_CONFIRM) return;
            u8 partyCount = getPartyCount();
            if (pairStep == PAIR_MAIN_MEMBER) {
                mainMember++;
                if (mainMember >= partyCount) {
                    mainMember = 0;
                }
                showPairInfo();
                playUISound(1);
            } else if (pairStep == PAIR_PARTNER) {
                if (partyCount <= 2) return;
                partner++;
                if (partner >= partyCount) {
                    partner = 0;
                }
                if (partner == mainMember) {
                    partner++;
                    if (partner >= partyCount) {
                        partner = 0;
                    }
                }
                showPairInfo();
                state = STATE_PARTNER_CHANGE;
                playPartnerChangeAnim();
                playUISound(1);
            }
        } else {
            if (cursorRow == ROW_CRAFT_BUTTON) return;
            if (cursorRow == ROW_RANK_TABS) {
                nextRankTab();
                refreshCursors();
            } else {
                if (cursorCol == 9) {
                    cursorCol = 0;
                    nextPage();
                    refreshCursors();
                } else {
                    cursorCol++;
                    if (cursorCol >= 10) {
                        cursorCol = 0;
                    }
                    refreshCursors();
                    refreshCursorItem();
                    refreshSkillList();
                }
                playUISound(1);
            }
        }
    }
}

void CMCCrystalBox::nextPage() {
    if (sysWin.isOpened()) return;
    if (sortMenuOpen) return;
    if (pairSelectOpen != 0) return;
    if (cursorRow == ROW_CRAFT_BUTTON) return;

    data.nextPage();
    updateBoxSlots();
    refreshCursorItem();
    refreshSkillList();
    playUISound(0xa);
}

void CMCCrystalBox::prevPage() {
    if (sysWin.isOpened()) return;
    if (sortMenuOpen) return;
    if (pairSelectOpen != 0) return;
    if (cursorRow == ROW_CRAFT_BUTTON) return;

    data.prevPage();
    updateBoxSlots();
    refreshCursorItem();
    refreshSkillList();
    playUISound(0xa);
}
void CMCCrystalBox::toggleSortMenu() {
    if (sysWin.isOpened()) return;
    if (skillListActive != 0) return;
    if (pairSelectOpen != 0) return;
    if (cursorRow == ROW_CRAFT_BUTTON) return;
    if (sortMenuOpen) {
        if (!sortMenu.IsIdle()) return;
        refreshCursors();
        mCur07.SetVisible(1);
        mSortCursor.SetVisible(0);
        sortMenu.Close();
        sortMenuOpen = false;
        playUISound(6);
    } else {
        if (!sortMenu.IsIdle()) return;
        nw4r::lyt::Pane* sub = mLayout->GetRootPane();
        nw4r::math::VEC3 local = ScalePaneWorldPos(sub->FindPaneByName("nul_sort", 1),
                      sub->FindPaneByName("nul_proportion", 1), sub);
        sortMenu.SetPos(&local);
        sortMenu.SetSelect((sortCursor + sortTop));
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mSortCursor.setRootPaneTranslate(&pos);
        mSortCursor.SetVisible(1);
        mCur07.SetVisible(0);
        sortMenu.Open();
        sortMenuOpen = true;
        unk2CF = 0;
        playUISound(3);
    }
}

// Leaves what is open. With nothing open it takes the crystal placed last out again, or ends the choice.
void CMCCrystalBox::cancel(int playSound) {
    if (!sortMenu.IsIdle()) return;
    if (sysWin.isOpened()) {
        if (!sysWin.isIdle()) {
            return;
        }
        sysWin.close();
        if (skillListActive != 0) {
            mSkillCursor.SetVisible(1);
        }
    } else if (skillListActive != 0) {
        skillListActive = 0;
        skillCursorRow = 0;
        skillTopRow = 0;
        refreshCursors();
        refreshSkillList();
    } else if (sortMenuOpen) {
        refreshCursors();
        mCur07.SetVisible(1);
        mSortCursor.SetVisible(0);
        sortMenu.Close();
        sortMenuOpen = false;
    } else if (pairSelectOpen != 0) {
        if (state != STATE_READY) return;
        if (pairStep == PAIR_MAIN_MEMBER) {
            pairSelectOpen = 0;
            active = 0;
        } else {
            pairStep = (pairStep - 1);
            showPairInfo();
            refreshCursors();
            if (pairStep == PAIR_MAIN_MEMBER) {
                state = STATE_PARTNER_OUT;
                playPartnerOutAnim();
            }
            mLayout->GetRootPane()->FindPaneByName("pic_msk01", 1)->SetVisible(true);
        }
    } else {
        u8 placed = mSelTable.mCount;
        CMCCrystalSelTable* selTable = &mSelTable;
        // Take the crystal placed last out again and move the cursor back to it.
        if (data.count != 0 && (placed == 8 || hasFullSkill() || data.areAllPlaced())) {
            CItemData* item = selTable->getLastItem();
            CMCCrystalData* crystals = &data;
            u8 last = ((u8)(crystals->page + 1) - 1);
            bool found = false;
            for (u8 page = 0; page < 10; page++) {
                crystals->page = page;
                for (u8 slot = 0; slot < 30; slot++) {
                    if (crystals->getItem(slot) == item) {
                        crystals->setPlaced(slot, false);
                        cursorRow = slot != 0 ? slot / 10 : 0;
                        cursorCol = slot != 0 ? slot - cursorRow * 10 : 0;
                        refreshCursors();
                        crystals->page = page;
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            selTable->removeLastItem();
            if (!found) crystals->page = last;
            updateBoxSlots();
            refreshCursorItem();
            updatePlacedSlots();
            refreshSkillList();
        } else if (placed == 0) {
            active = 0;
        } else {
            CItemData* item = selTable->getLastItem();
            CMCCrystalData* crystals = &data;
            u8 last = ((u8)(crystals->page + 1) - 1);
            bool found = false;
            for (u8 page = 0; page < 10; page++) {
                crystals->page = page;
                for (u8 slot = 0; slot < 30; slot++) {
                    if (crystals->getItem(slot) == item) {
                        crystals->setPlaced(slot, false);
                        cursorRow = slot != 0 ? slot / 10 : 0;
                        cursorCol = slot != 0 ? slot - cursorRow * 10 : 0;
                        refreshCursors();
                        crystals->page = page;
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            selTable->removeLastItem();
            if (!found) crystals->page = last;
            updateBoxSlots();
            refreshCursorItem();
            updatePlacedSlots();
            refreshSkillList();
        }
        mLayout->GetRootPane()->FindPaneByName("pic_msk00", 1)->SetVisible(selTable->mCount < 2);
    }
    if (playSound != 0) playUISound(6);
}

CItemData* CMCCrystalSelTable::getLastItem() {
    if (mCount == 0) return nullptr;
    return mItems[mOrder[mOrderCount - 1]];
}

void CMCCrystalSelTable::removeLastItem() {
    // Take the crystal that was placed last out of its slot.
    if (mCount == 0) return;

    if (mItems[mOrder[mOrderCount - 1]] == nullptr) return;

    mItems[mOrder[mOrderCount - 1]] = nullptr;
    mCount = mCount - 1;
    mOrder[mOrderCount--] = -1;
    buildSkillIds();
}

// Adds up the skill values of the placed crystals and lists the skill ids, highest
// value first.
void CMCCrystalSelTable::buildSkillIds() {
    CMCCrystalIdCount pairs[32];
    u8 pairCount = 0;

    // Add up the skill values of the placed crystals per skill id.
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = mItems[i];
        if (item == nullptr) continue;
        for (u8 j = 0; j < 4; j++) {
            u32 id = item->getImpl()->getSlotSkillId(item, j);
            if ((u16)id == 0) continue;
            int value = item->getImpl()->getSlotSkillValue(item, j);
            bool found = false;
            for (u8 k = 0; k < pairCount; k++) {
                CMCCrystalIdCount& pair = pairs[k];
                if (pair.id == (u16)id) {
                    pair.value = pair.value + value;
                    found = true;
                    break;
                }
            }
            if (!found) {
                pairs[pairCount].id = id;
                pairs[pairCount].value = value;
                pairCount++;
            }
        }
    }

    // Largest total first.
    for (u8 i = 0; i < pairCount - 1; i++) {
        for (u8 j = 0; j < pairCount - 1 - i; j++) {
            CMCCrystalIdCount* a = &pairs[j];
            CMCCrystalIdCount* b = &pairs[j + 1];
            if (a->value < b->value) {
                CMCCrystalIdCount t(*a);
                *a = CMCCrystalIdCount(*b);
                *b = CMCCrystalIdCount(t);
            }
        }
    }

    mSkillCount = 0;
    if (pairCount != 0) {
        mSkillIds[mSkillCount++] = pairs[0].id;
        for (u8 k = 1; k < pairCount; k++) {
            mSkillIds[mSkillCount++] = pairs[k].id;
        }
    }
}

void CMCCrystalBox::confirm()
{
    if (sysWin.isOpened()) {
        if (!sysWin.isIdle()) return;
        sysWin.close();
        if (skillListActive != 0) {
            mSkillCursor.SetVisible(1);
        }
    } else if (skillListActive != 0) {
        return;
    } else if (sortMenuOpen) {
        if (!sortMenu.IsIdle()) return;
        u8 sel = sortMenu.GetSelect();
        CItemBlock::setSortType(ITEM_KIND_CRYSTAL, sel);
        sortCursor = sortMenu.GetCursor();
        sortTop = sortMenu.GetTop();
        cancel(0);
        CMCCrystalData* data = &this->data;
        data->sortByKind();
        if ((CItemBlock::getSortType(ITEM_KIND_CRYSTAL) & 0xffffU) == ITEM_SORT_AGE) {
            data->sortByAge();
        }
        cursorCol = 0;
        if (cursorRow > 0) {
            cursorRow = 0;
        }
        refreshCursors();
        data->page = 0;
        updateBoxSlots();
        refreshCursorItem();
        refreshSortMenu();
        refreshSkillList();
        playUISound(3);
    } else if (pairSelectOpen != 0) {
        if (state != STATE_READY) return;
        if (pairStep == PAIR_CONFIRM) {
            pairSelectOpen = 0;
            active = 0;
        } else {
            pairStep = pairStep + 1;
            if (pairStep == PAIR_PARTNER) {
                partner = mainMember + 1;
                if (partner >= getPartyCount()) {
                    partner = 0;
                }
            }
            showPairInfo();
            refreshCursors();
            if (pairStep == PAIR_PARTNER) {
                state = STATE_PARTNER_IN;
                playPartnerInAnim();
            }
            if (pairStep >= PAIR_CONFIRM) {
                mLayout->GetRootPane()->FindPaneByName("pic_msk01", 1)->SetVisible(false);
            }
        }
        playUISound(3);
    } else {
        if (cursorRow == ROW_RANK_TABS) return;
        if (cursorRow != ROW_CRAFT_BUTTON) {
            u8 idx = cursorCol + cursorRow * 10;
            CMCCrystalData* data = &this->data;
            CItemData* item = data->getItem(idx);
            if (item == nullptr) return;
            CMCCrystalSelTable* table = &mSelTable;
            if (data->isPlaced(idx)) {
                table->removeItem(item);
                data->setPlaced(idx, false);
            } else {
                table->addItem(item);
                data->setPlaced(idx, true);
            }

            refreshBox();
            updatePlacedSlots();
            if (table->mCount >= 8 || hasFullSkill() || data->areAllPlaced()) {
                if (table->mCount >= 2) {
                    cursorRow = ROW_CRAFT_BUTTON;
                    refreshCursors();
                }
            }
            mLayout->GetRootPane()->FindPaneByName("pic_msk00", 1)->SetVisible(table->mCount < 2);
            refreshCursorItem();
            refreshSkillList();
        } else {
            pairSelectOpen = 1;
            active = 0;
        }
        playUISound(3);
    }
}

u8 CMCCrystalBox::getMainMember() { return mainMember; }

u8 CMCCrystalBox::getPartner() { return partner; }

// Adds up the skill values of the placed crystals for the furnace and takes the
// crystals out of the inventory.
CMCCrystalParamTable* CMCCrystalBox::takePlacedCrystals() {
    mParamTable = CMCCrystalParamTable();

    u8 paramCount = 0;
    CMCCrystalBoxParam params[32];
    for (u8 i = 0; i < 32; i++) {
        params[i] = CMCCrystalBoxParam();
    }

    // Add up the skill values of the placed crystals per skill id.
    CMCCrystalSelTable* table = &mSelTable;
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == nullptr || item->mBits == 0) continue;
        for (u8 j = 0; j < 4; j++) {
            u16 id = item->getImpl()->getSlotSkillId(item, j);
            if ((int)id <= 0) continue;
            int value = item->getImpl()->getSlotSkillValue(item, j);
            bool found = false;
            for (u8 k = 0; k < paramCount; k++) {
                CMCCrystalBoxParam& param = params[k];
                if (param.mSkillId == (int)id) {
                    param.mValue = param.mValue + value;
                    found = true;
                    break;
                }
            }
            if (!found) {
                params[paramCount++] = CMCCrystalBoxParam(id, value);
            }
        }
    }

    // Largest total first.
    for (u8 i = 0; i < paramCount - 1; i++) {
        for (u8 j = 0; j < paramCount - 1 - i; j++) {
            CMCCrystalBoxParam* a = &params[j];
            CMCCrystalBoxParam* b = &params[j + 1];
            if (a->mValue < b->mValue) {
                CMCCrystalBoxParam t(*a);
                *a = CMCCrystalBoxParam(*b);
                *b = CMCCrystalBoxParam(t);
            }
        }
    }

    for (u8 i = 0; i < paramCount; i++) {
        mParamTable.mSlots[mParamTable.mCount++] = CMCCrystalBoxParam(params[i].mSkillId, params[i].mValue);
    }

    // The new crystal takes the rank of the first placed one.
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == nullptr || item->mBits == 0) continue;
        mParamTable.mRank = item->getImpl()->getRank(item);
        break;
    }
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == nullptr || item->mBits == 0) continue;
        item->getImpl()->clear(item);
    }

    return &mParamTable;
}

void CMCCrystalBox::nextRankTab() {
    if (sortMenuOpen) return;
    if (pairSelectOpen != 0) return;

    rankTab++;
    if (rankTab >= rankTabCount) {
        rankTab = 0;
    }

    updateRankTabs(0);
    refreshBox();
    playUISound(0x70);
}

void CMCCrystalBox::prevRankTab() {
    if (sortMenuOpen) return;
    if (pairSelectOpen != 0) return;

    rankTab--;
    if (rankTab < 0) {
        rankTab = rankTabCount - 1;
    }

    updateRankTabs(1);
    refreshBox();
    playUISound(0x70);
}

void CMCCrystalBox::initRankTabs() {
    int tabNum;
    tabRanks[0] = 1;
    tabRanks[1] = 2;
    tabRanks[2] = 3;
    tabRanks[3] = 4;
    tabRanks[4] = 5;
    rankTabCount = 5;
    for (u8 i = 0; i < 5; i++) {
        tabNum = i + 1;
        char currentName[0x20];
        sprintf(currentName, "pic_tbbcon%02d", tabNum);
        char otherName[0x20];
        sprintf(otherName, "pic_tbbcof%02d", tabNum);
        bool isCurTab = false;
        bool isOtherTab = false;
        if (tabRanks[i] != 0) {
            if (i == rankTab) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
        }
        mLayout->GetRootPane()->FindPaneByName(currentName, 1)->SetVisible(isCurTab);
        mLayout->GetRootPane()->FindPaneByName(otherName, 1)->SetVisible(isOtherTab);
    }
    updateRankTabs(0);
}

// Puts the cursor into the skill list, or shows the help of the skill it is on.
void CMCCrystalBox::inspectSkills() {
    if (sortMenu.IsOpen()) return;
    if (cursorRow == ROW_RANK_TABS) return;

    if (mSelTable.mCount == 0) {
        if (sysWin.isOpened()) {
            // Close the open message first.
            if (skillListActive == 0) return;
            if (!sysWin.isIdle()) return;
            sysWin.close();
            if (skillListActive == 0) return;
            mSkillCursor.SetVisible(1);
            return;
        }
        // Nothing under the cursor.
        if (data.getItem(
                          (cursorCol + cursorRow * 10)) == nullptr) {
            playUISound(5);
            return;
        }
    }

    if (skillListActive != 0) {
        if (sysWin.isOpened()) {
            if (!sysWin.isIdle()) return;
            sysWin.close();
            if (skillListActive == 0) return;
            mSkillCursor.SetVisible(1);
            return;
        }
        if (cursorSkillId != 0) {
            char* text = BdatGetStrDirect(gpCrystalBoxSkillBdat,
                                      "help", cursorSkillId);
            sysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            sysWin.setTexts(text, nullptr);
            sysWin.setButtonHelp(1);
            sysWin.open();
            mSkillCursor.SetVisible(0);
            return;
        }
        playUISound(5);
        return;
    }

    // Into the skill list.
    if (sysWin.isOpened()) return;
    skillListActive = 1;
    skillCursorRow = 0;
    skillTopRow = 0;
    refreshCursors();
    refreshSkillList();
    playUISound(2);
}

// Row of the key help for what the cursor is on.
int CMCCrystalBox::getKeyHelpId() {
    if (sysWin.isOpened()) return 0x0;
    if (sortMenu.IsOpen()) return 0x32;
    if (skillListActive != 0) return 0x36;
    if (cursorRow == ROW_RANK_TABS) return 0x35;
    if (cursorRow == ROW_CRAFT_BUTTON) return 0x34;
    u8 idx = cursorCol + cursorRow * 10;
    if (data.isPlaced(idx)) return 0x33;
    return 0x30 + (mSelTable.mCount != 0);
}

// Puts the cursor on the rank tabs, unless a crystal is placed.
void CMCCrystalBox::goToRankTabs() {
    if (sysWin.isOpened()) return;
    if (skillListActive != 0) return;
    if (sortMenuOpen) return;
    if (pairSelectOpen != 0) return;
    if (mSelTable.mCount != 0) return;
    cursorRow = ROW_RANK_TABS;
    refreshCursors();
    refreshCursorItem();
    refreshSkillList();
    playUISound(0x2);
}

void CMCCrystalBox::stepOpen() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        state = STATE_OPEN_INFO;
        playInfoInAnim();
    }
}

void CMCCrystalBox::stepOpenInfo() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0) return;
    state = STATE_READY;
    playRecommendAnim();
    active = 1;
    mCur07.SetVisible(1);
    mCur09.SetVisible(1);
    refreshCursors();
}

void CMCCrystalBox::stepCloseInfo() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        playInAnim();
        state = STATE_CLOSE;
    }
}

void CMCCrystalBox::stepClose() {
    if (AnimRewindFrame(mAnimIn, 1.0f) == 0) return;
    active = 1;
    state = STATE_CLOSED;
    mCur07.SetVisible(0);
}

void CMCCrystalBox::stepLeave() {
    if (advanceAnimTransform(mAnimOut, 1.0f) == 0) return;
    active = 1;
    state = STATE_CLOSED;
    mCur07.SetVisible(0);
}

void CMCCrystalBox::stepPairOpen() {
    if (advanceAnimTransform(mAnimBox, 1.0f) != 0) {
        state = STATE_PAIR_OPEN_INFO;
        playBoxInfoAnim();
    }
}

void CMCCrystalBox::stepPairOpenInfo() {
    if (advanceAnimTransform(mAnimBoxInfo, 1.0f) == 0) return;
    active = 1;
    refreshCursors();
    state = STATE_READY;
}

void CMCCrystalBox::stepPartnerIn() {
    if (advanceAnimTransform(mAnimPartnerIn, 1.0f) != 0) {
        state = STATE_READY;
    }
}

void CMCCrystalBox::stepPartnerChange() {
    if (advanceAnimTransform(mAnimPartnerChange, 1.0f) == 0) return;
    state = STATE_READY;
    mAnimPartnerChange->SetFrame(0.0f);
}

void CMCCrystalBox::stepPartnerOut() {
    if (advanceAnimTransform(mAnimPartnerOut, 1.0f) != 0) {
        state = STATE_READY;
    }
}

void CMCCrystalBox::stepPairCloseInfo() {
    if (AnimRewindFrame(mAnimBoxInfo, 1.0f) == 0) return;
    state = STATE_PAIR_CLOSE;
    playBoxAnim();
}

void CMCCrystalBox::stepPairClose() {
    if (AnimRewindFrame(mAnimBox, 1.0f) == 0) return;
    active = 1;
    data.page = 0;
    refreshBox();
    mLayout->Animate(0);
    playRecommendAnim();
    refreshCursors();
    mCur09.SetVisible(1);
    state = STATE_READY;
}

// Runs after every file; does its work once the last of the three has arrived.
void CMCCrystalBox::onFileLoaded() {
    if (mLayout == nullptr || mIconArcResAcc == nullptr || gpCrystalBoxSkillBdat == nullptr) {
        return;
    }
    updatePartyList(1);
    initRankTabs();
    data.collectByRank(tabRanks[rankTab]);
    mSelTable = CMCCrystalSelTable();

    refreshBox();
    updatePlacedSlots();
    ready = true;
    loaded = 1;
}

void CMCCrystalBox::setBoxSlotBase(u16 itemNo, CItemData* item, u8 i) {
    CItemData* crystal = item != nullptr ? item : nullptr;
    TPLPalette* tex = nullptr;
    if (crystal != nullptr) {
        CItemImpl* impl = crystal->getImpl();
        if ((u16)impl->isCylinder(crystal) == 0) {
            if (crystal->isDropCrystal()) {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(0x155), nullptr));
            } else {
                const char* texName = nullptr;
                switch (crystal->mAttr.mAtr) {
                case cf::ELEMENT_FIRE: texName = MakeTplNameSysFile(0x144); break;
                case cf::ELEMENT_WATER: texName = MakeTplNameSysFile(0x145); break;
                case cf::ELEMENT_ELECTRIC: texName = MakeTplNameSysFile(0x146); break;
                case cf::ELEMENT_ICE: texName = MakeTplNameSysFile(0x147); break;
                case cf::ELEMENT_WIND: texName = MakeTplNameSysFile(0x148); break;
                case cf::ELEMENT_EARTH: texName = MakeTplNameSysFile(0x149); break;
                }
                if (texName != nullptr) {
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                }
            }
        } else {
            const char* texName = nullptr;
            switch (crystal->mAttr.mAtr) {
            case cf::ELEMENT_FIRE: texName = MakeTplNameSysFile(0x144); break;
            case cf::ELEMENT_WATER: texName = MakeTplNameSysFile(0x145); break;
            case cf::ELEMENT_ELECTRIC: texName = MakeTplNameSysFile(0x146); break;
            case cf::ELEMENT_ICE: texName = MakeTplNameSysFile(0x147); break;
            case cf::ELEMENT_WIND: texName = MakeTplNameSysFile(0x148); break;
            case cf::ELEMENT_EARTH: texName = MakeTplNameSysFile(0x149); break;
            }
            if (texName != nullptr) {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
            } else {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        }
    }
    if (tex == nullptr) {
        if (itemNo != 0) {
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon_base",
                                                       itemNo)),
                          nullptr));
            if (tex == nullptr) {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    }
    if (tex != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_btnbs%02d", i + 1);
        PaneSetTexPaletteByName(mLayout, paneName, tex);
    }
}

void CMCCrystalBox::setPlacedSlotBase(u16 itemNo, CItemData* item, u8 i) {
    CItemData* crystal = item != nullptr ? item : nullptr;
    TPLPalette* tex = nullptr;
    if (crystal != nullptr) {
        CItemImpl* impl = crystal->getImpl();
        if ((u16)impl->isCylinder(crystal) == 0) {
            if (crystal->isDropCrystal()) {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(0x155), nullptr));
            } else {
                const char* texName = nullptr;
                switch (crystal->mAttr.mAtr) {
                case cf::ELEMENT_FIRE: texName = MakeTplNameSysFile(0x144); break;
                case cf::ELEMENT_WATER: texName = MakeTplNameSysFile(0x145); break;
                case cf::ELEMENT_ELECTRIC: texName = MakeTplNameSysFile(0x146); break;
                case cf::ELEMENT_ICE: texName = MakeTplNameSysFile(0x147); break;
                case cf::ELEMENT_WIND: texName = MakeTplNameSysFile(0x148); break;
                case cf::ELEMENT_EARTH: texName = MakeTplNameSysFile(0x149); break;
                }
                if (texName != nullptr) {
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                }
            }
        } else {
            const char* texName = nullptr;
            switch (crystal->mAttr.mAtr) {
            case cf::ELEMENT_FIRE: texName = MakeTplNameSysFile(0x144); break;
            case cf::ELEMENT_WATER: texName = MakeTplNameSysFile(0x145); break;
            case cf::ELEMENT_ELECTRIC: texName = MakeTplNameSysFile(0x146); break;
            case cf::ELEMENT_ICE: texName = MakeTplNameSysFile(0x147); break;
            case cf::ELEMENT_WIND: texName = MakeTplNameSysFile(0x148); break;
            case cf::ELEMENT_EARTH: texName = MakeTplNameSysFile(0x149); break;
            }
            if (texName != nullptr) {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
            } else {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        }
    }
    if (tex == nullptr) {
        if (itemNo != 0) {
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon_base",
                                                       itemNo)),
                          nullptr));
            if (tex == nullptr) {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    }
    if (tex != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_setbs%02d", i + 1);
        PaneSetTexPaletteByName(mLayout, paneName, tex);
    }
}

void CMCCrystalBox::setBoxSlotIcon(u16 itemNo, CItemData* item, u8 i) {
    CItemData* crystal = item != nullptr ? item : nullptr;
    TPLPalette* tex = nullptr;
    if (crystal != nullptr) {
        CItemImpl* impl = crystal->getImpl();
        if ((u16)impl->isCylinder(crystal) == 0) {
            if (crystal->isDropCrystal() || crystal->isListCrystal() ||
                crystal->mWord.mKind == ITEM_KIND_CRYSTAL) {
                const char* texName = nullptr;
                switch ((u16)crystal->getImpl()
                            ->getRank(crystal)) {
                case 1: texName = MakeTplNameSysFile(0x191); break;
                case 2: texName = MakeTplNameSysFile(0x190); break;
                case 3: texName = MakeTplNameSysFile(0x18f); break;
                case 4: texName = MakeTplNameSysFile(0x18e); break;
                case 5: texName = MakeTplNameSysFile(0x18d); break;
                }
                if (texName != nullptr) {
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                }
            }
        } else {
            const char* texName = nullptr;
            switch ((u16)crystal->getImpl()
                        ->getRank(crystal)) {
            case 1: texName = MakeTplNameSysFile(0x19c); break;
            case 2: texName = MakeTplNameSysFile(0x19b); break;
            case 3: texName = MakeTplNameSysFile(0x19a); break;
            case 4: texName = MakeTplNameSysFile(0x199); break;
            case 5: texName = MakeTplNameSysFile(0x198); break;
            }
            if (texName != nullptr) {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
            } else {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        }
    }
    if (tex == nullptr) {
        if (itemNo != 0) {
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon",
                                                       itemNo)),
                          nullptr));
            if (tex == nullptr) {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    }
    if (tex != nullptr) {
        int number = i + 1;
        char paneName[0x20];
        sprintf(paneName, "pic_icon%02d", number);
        PaneSetTexPaletteByName(mLayout, paneName, tex);
        const char* rankName = nullptr;
        if (crystal != nullptr) {
            u32 rank = crystal->getImpl()
                          ->getRank(crystal);
            rankName = BdatGetStrByTableKey("MNU_item", "name",
                                30 - ((u8)rank - 1));
        }
        sprintf(paneName, "txt_num%02d", number);
        LayoutSetTextBoxFmtValue(mLayout, paneName, rankName, nullptr);
    }
}

void CMCCrystalBox::setPlacedSlotIcon(u16 itemNo, CItemData* item, u8 i) {
    CItemData* crystal = item != nullptr ? item : nullptr;
    TPLPalette* tex = nullptr;
    if (crystal != nullptr) {
        CItemImpl* impl = crystal->getImpl();
        if ((u16)impl->isCylinder(crystal) == 0) {
            if (crystal->isDropCrystal() || crystal->isListCrystal() ||
                crystal->mWord.mKind == ITEM_KIND_CRYSTAL) {
                const char* texName = nullptr;
                switch ((u16)crystal->getImpl()
                            ->getRank(crystal)) {
                case 1: texName = MakeTplNameSysFile(0x191); break;
                case 2: texName = MakeTplNameSysFile(0x190); break;
                case 3: texName = MakeTplNameSysFile(0x18f); break;
                case 4: texName = MakeTplNameSysFile(0x18e); break;
                case 5: texName = MakeTplNameSysFile(0x18d); break;
                }
                if (texName != nullptr) {
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                }
            }
        } else {
            const char* texName = nullptr;
            switch ((u16)crystal->getImpl()
                        ->getRank(crystal)) {
            case 1: texName = MakeTplNameSysFile(0x19c); break;
            case 2: texName = MakeTplNameSysFile(0x19b); break;
            case 3: texName = MakeTplNameSysFile(0x19a); break;
            case 4: texName = MakeTplNameSysFile(0x199); break;
            case 5: texName = MakeTplNameSysFile(0x198); break;
            }
            if (texName != nullptr) {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
            } else {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        }
    }
    if (tex == nullptr) {
        if (itemNo != 0) {
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon",
                                                       itemNo)),
                          nullptr));
            if (tex == nullptr) {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    }
    if (tex != nullptr) {
        int number = i + 1;
        char paneName[0x20];
        sprintf(paneName, "pic_seticon%02d", number);
        PaneSetTexPaletteByName(mLayout, paneName, tex);
        const char* rankName = nullptr;
        if (crystal != nullptr) {
            u32 rank = crystal->getImpl()
                          ->getRank(crystal);
            rankName = BdatGetStrByTableKey("MNU_item", "name",
                                30 - ((u8)rank - 1));
        }
        sprintf(paneName, "txt_num_set%02d", number);
        LayoutSetTextBoxFmtValue(mLayout, paneName, rankName, nullptr);
    }
}

// Lists the crystals of the rank anew, unless some are placed, and shows everything.
void CMCCrystalBox::refreshBox() {
    CMCCrystalData* crystals = &data;
    if (mSelTable.mCount == 0) {
        crystals->collectByRank(tabRanks[rankTab]);
    }
    u8 pages = crystals->getPageCount();
    setLayoutTextBoxNumber(mLayout, "txt_pg01", pages);
    updateBoxSlots();
    refreshCursorItem();
    refreshSortMenu();
    crystalInfo.isReady();
}

void CMCCrystalBox::updateBoxSlots() {
    CMCCrystalData* crystals = &data;
    u8 pages = crystals->getPageCount();
    if (pages > 1) {
        mLayout->GetRootPane()->FindPaneByName(
                          "nul_pg", 1)->SetVisible(true);
        for (u8 n = 0; n < 10; n++) {
            char holeName[0x20];
            sprintf(holeName, "pic_pghole%02d", n + 1);
            mLayout->GetRootPane()->FindPaneByName(
                              holeName, 1)->SetVisible(n < pages);
        }
        setLayoutTextBoxNumber(mLayout,
                      "txt_pg00", (u8)(crystals->page + 1));
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName(
                "pic_pghole_on", 1);
        nw4r::math::VEC3 pos = lastPageMarkPos;
        // The page dots are centred; the marker moves one dot width per page.
        pos.x = pos.x + (16.0f * (u8)(10 - pages) + 16.0f * ((u8)(crystals->page + 1) - 1));
        pane->SetTranslate(pos);
    } else {
        mLayout->GetRootPane()->FindPaneByName(
                          "nul_pg", 1)->SetVisible(false);
    }
    for (u8 i = 0; i < 0x1E; i++) {
        u16 itemNo = crystals->getItemNo(i);
        CItemData* item = crystals->getItem(i);
        setBoxSlotBase(itemNo, item, i);
        setBoxSlotIcon(itemNo, item, i);
        char markName[0x20];
        sprintf(markName, "pic_off%02d", i + 1);
        mLayout->GetRootPane()->FindPaneByName(
                          markName, 1)->SetVisible(crystals->isPlaced(i));
        // Mark the crystals that share a skill with a placed one.
        bool found = false;
        if (!crystals->isPlaced(i)) {
            for (u8 k = 0; k < mSelTable.mSkillCount; k++) {
                u16 skillId = mSelTable.getSkillId(k);
                if (item != nullptr) {
                    for (u8 j = 0; j < 4; j++) {
                        if (skillId == (u16)item->getImpl()->getSlotSkillId(item, j)) {
                            found = true;
                            break;
                        }
                    }
                    if (found) break;
                }
            }
        }
        sprintf(markName, "pic_rcm%02d_00", i + 1);
        mLayout->GetRootPane()->FindPaneByName(
                          markName, 1)->SetVisible(found);
        sprintf(markName, "pic_rcm%02d_01", i + 1);
        mLayout->GetRootPane()->FindPaneByName(
                          markName, 1)->SetVisible(found);
    }
}

// Name and details of the crystal under the cursor.
void CMCCrystalBox::refreshCursorItem() {
    CItemData* item;
    u8 idx = cursorCol + cursorRow * 10;
    CMCCrystalData* crystals = &data;
    char* name = crystals->getItemName(idx);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_name", name, nullptr);
    if (crystalInfo.isReady()) {
        if (cursorRow < 3) {
            item = crystals->getItem(idx);
            u16 itemNo = crystals->getItemNo(idx);
            crystalInfo.ShowItem(itemNo, item);
        } else {
            crystalInfo.ShowItem(0, nullptr);
        }
    }
}

void CMCCrystalBox::refreshCursors() {
    char craftName[0x20];
    char tabName[0x20];
    char slotName[0x20];
    bool selectable;
    if (skillListActive != 0) {
        mSkillCursor.setRootPaneTranslate(&crystalInfo.GetListPos((u8)skillCursorRow));
        mSkillCursor.SetVisible(1);
        mCur07.SetVisible(0);
        mCur16.SetVisible(0);
        mCur11.SetVisible(0);
    } else {
        mSkillCursor.SetVisible(0);
        if (pairSelectOpen == 0) {
            if (cursorRow == ROW_CRAFT_BUTTON) {
                // On the craft button.
                sprintf(craftName, "nul_button");
                nw4r::lyt::Pane* targetPane = mLayout->GetRootPane()->FindPaneByName(craftName, 1);
                nw4r::lyt::Pane* proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                mCur16.setRootPaneTranslate(&ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane()));
                mCur16.SetVisible(1);
                mCur07.SetVisible(0);
            } else if (cursorRow == ROW_RANK_TABS) {
                // On a rank tab.
                sprintf(tabName, "pic_cat%02d", rankTab + 1);
                nw4r::lyt::Pane* targetPane = mLayout->GetRootPane()->FindPaneByName(tabName, 1);
                nw4r::lyt::Pane* proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                mCur07.setRootPaneTranslate(&ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane()));
                mCur07.SetVisible(1);
                mCur16.SetVisible(0);
            } else {
                // On a crystal.
                sprintf(slotName, "pic_icon%02d",
                        cursorCol + cursorRow * 10 + 1);
                nw4r::lyt::Pane* targetPane = mLayout->GetRootPane()->FindPaneByName(slotName, 1);
                nw4r::lyt::Pane* proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                mCur07.setRootPaneTranslate(&ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane()));
                mCur07.SetVisible(1);
                mCur16.SetVisible(0);
            }
        } else {
            if (pairStep < PAIR_CONFIRM) {
                char faceName[0x20];
                // On one of the two characters.
                sprintf(faceName, "nul_pcface%02d", pairStep + 1);
                nw4r::lyt::Pane* targetPane = mLayout->GetRootPane()->FindPaneByName(faceName, 1);
                nw4r::math::VEC3 cursorPos = AccumPaneWorldPos(targetPane);
                nw4r::lyt::Pane* proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                cursorPos.x *= proportionPane->GetScale().x;
                mCur11.setRootPaneTranslate(&cursorPos);
                mCur11.SetVisible(1);
                mCur16.SetVisible(0);
                selectable = false;
                if (getPartyCount() > 2 || pairStep != PAIR_PARTNER) {
                    selectable = true;
                }
                mCur11.ShowTwoPanes(selectable);
            } else {
                char startName[0x20];
                // On the start button.
                sprintf(startName, "txt_button01");
                nw4r::lyt::Pane* targetPane = mLayout->GetRootPane()->FindPaneByName(startName, 1);
                nw4r::math::VEC3 cursorPos = AccumPaneWorldPos(targetPane);
                nw4r::lyt::Pane* proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                cursorPos.x *= proportionPane->GetScale().x;
                mCur16.setRootPaneTranslate(&cursorPos);
                mCur16.SetVisible(1);
                mCur11.SetVisible(0);
            }
        }
    }
}

void CMCCrystalBox::refreshSortMenu() {
    int sortNames[3] = { 0x44, 0x58, 0 };
    unsigned long savedType = CItemBlock::getSortType(ITEM_KIND_CRYSTAL);
    int sortType = savedType & 0xFFFF;
    char* sortName = BdatGetStrByTableKey("MNU_item", "name", sortNames[sortType]);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_soat01", sortName, nullptr);
    if (sortMenu.IsReady()) {
        sortMenu.Clear();
        u8 i = 0;
        while (1) {
            if (sortNames[i] <= 0) break;
            sortMenu.Add(
                          BdatGetStrByTableKey("MNU_item",
                                        "name", sortNames[i]));
            i++;
        }
        sortMenu.SetSelect(sortCursor + sortTop);
    }
}

void CMCCrystalBox::updatePlacedSlots() {
    CMCCrystalSelTable* selTable = &mSelTable;
    for (unsigned int i = 0; i < 8; i++) {
        CItemData* item = selTable->getItem((unsigned char)i);
        unsigned int number;
        if (item != nullptr) {
            number = item->mWord.mId;
        } else {
            number = 0;
        }
        unsigned short itemNo = number;
        setPlacedSlotBase(itemNo, item, i);
        setPlacedSlotIcon(itemNo, item, i);
    }
}

// Lists the skills of the placed crystals together with the one under the cursor.
void CMCCrystalBox::refreshSkillList() {
    u8 rowCount = 0;
    CMCCrystalSkillRow recs[32];
    for (u8 i = 0; i < 32; i++) {
        recs[i] = CMCCrystalSkillRow(0, 0, 0);
    }

    // Add up the skill values of the placed crystals per skill id.
    CMCCrystalSelTable* table = &mSelTable;
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == nullptr || item->mBits == 0) continue;
        for (u8 j = 0; j < 4; j++) {
            u16 skillId = item->getImpl()->getSlotSkillId(item, j);
            if ((int)skillId <= 0) continue;
            int value = item->getImpl()->getSlotSkillValue(item, j);
            bool found = false;
            for (u8 k = 0; k < rowCount; k++) {
                CMCCrystalSkillRow& rec = recs[k];
                if (rec.mSkillId == (int)skillId) {
                    rec.mValue = rec.mValue + value;
                    found = true;
                    break;
                }
            }
            if (!found) {
                recs[rowCount++] = CMCCrystalSkillRow(skillId, value, 0);
            }
        }
    }

    // Add the crystal under the cursor when it is not placed yet; the rows it
    // changes are flagged.
    if (cursorRow >= 0) {
        u8 idx = cursorCol + cursorRow * 10;
        CMCCrystalData* crystals = &data;
        if (!crystals->isPlaced(idx)) {
            CItemData* item = crystals->getItem(idx);
            if (item != nullptr && item->mBits != 0) {
                for (u8 j = 0; j < 4; j++) {
                    u16 skillId = item->getImpl()->getSlotSkillId(item, j);
                    if ((int)skillId <= 0) continue;
                    int value = item->getImpl()->getSlotSkillValue(item, j);
                    bool found = false;
                    for (u8 k = 0; k < rowCount; k++) {
                        CMCCrystalSkillRow& rec = recs[k];
                        if (rec.mSkillId == (int)skillId) {
                            rec.mValue = rec.mValue + value;
                            rec.mFromCursor = 1;
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        recs[rowCount++] = CMCCrystalSkillRow(skillId, value, 1);
                    }
                }
            }
        }
    }

    // Largest total first, then the flagged rows first.
    for (u8 i = 0; i < rowCount - 1; i++) {
        for (u8 j = 0; j < rowCount - 1 - i; j++) {
            CMCCrystalSkillRow* a = &recs[j];
            CMCCrystalSkillRow* b = &recs[j + 1];
            if (a->mValue < b->mValue) {
                CMCCrystalSkillRow t(*a);
                *a = CMCCrystalSkillRow(*b);
                *b = CMCCrystalSkillRow(t);
            }
        }
    }
    for (u8 i = 0; i < rowCount - 1; i++) {
        for (u8 j = 0; j < rowCount - 1 - i; j++) {
            CMCCrystalSkillRow* a = &recs[j];
            CMCCrystalSkillRow* b = &recs[j + 1];
            if (a->mFromCursor < b->mFromCursor) {
                CMCCrystalSkillRow t(*a);
                *a = CMCCrystalSkillRow(*b);
                *b = CMCCrystalSkillRow(t);
            }
        }
    }

    crystalInfo.ClearSkills();
    cursorSkillId = 0;
    for (u8 i = 0; i < 8; i++) {
        int row = i + skillTopRow;
        if (row >= rowCount) break;
        CMCCrystalSkillRow& rec = recs[row];
        if (i == skillCursorRow) {
            cursorSkillId = rec.mSkillId;
        }
        crystalInfo.SetSkill(i, rec.mSkillId, rec.mValue, rec.mFromCursor);
    }
    mScrollBar.UpdateThumb(8, rowCount);
    mScrollBar.PlaceThumb(skillTopRow);
    skillCount = rowCount;
}

void CMCCrystalBox::playInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playInfoInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimInfoIn);
    mLayout->SetAnimationEnable(mAnimInfoIn, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playRecommendAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimRecommend);
    mLayout->SetAnimationEnable(mAnimRecommend, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playBoxAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimBox);
    mLayout->SetAnimationEnable(mAnimBox, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playBoxInfoAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimBoxInfo);
    mLayout->SetAnimationEnable(mAnimBoxInfo, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playPartnerInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimPartnerIn);
    mLayout->SetAnimationEnable(mAnimPartnerIn, true);
    mAnimPartnerIn->SetFrame(0.0f);
    mLayout->Animate(0);
}

void CMCCrystalBox::playPartnerChangeAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimPartnerChange);
    mLayout->SetAnimationEnable(mAnimPartnerChange, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playPartnerOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimPartnerOut);
    mLayout->SetAnimationEnable(mAnimPartnerOut, true);
    mAnimPartnerOut->SetFrame(0.0f);
    mLayout->Animate(0);
}

void CMCCrystalBox::playOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimOut);
    mLayout->SetAnimationEnable(mAnimOut, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::showPairInfo() {
    if (pairStep == PAIR_MAIN_MEMBER) {
        u8 pcId = getPartyPcId(mainMember);
        char* text = BdatGetStrByTableKey("MNU_crystal", "info", pcId + 10);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_00", text, nullptr);
        text = BdatGetStrByTableKey("MNU_crystal", "info", pcId + 18);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_01", text, nullptr);
        text = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", pcId));
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, text, nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_pcface01", res);
        }
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_00",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_01",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_02",
                      "", nullptr);
        TPLPalette* res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        if (res2 != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_pcface02", res2);
        }
        LayoutSetTextBoxFmtValue(mLayout, "txt_kizuna01",
                      "", nullptr);
    } else if (pairStep == PAIR_PARTNER) {
        u8 pcId = getPartyPcId(partner);
        int row = (pcId - 1) * 3;
        char* text = BdatGetStrByTableKey("MNU_crystal", "info", row + 0x40);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_00", text, nullptr);
        text = BdatGetStrByTableKey("MNU_crystal", "info", row + 0x41);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_01", text, nullptr);
        text = BdatGetStrByTableKey("MNU_crystal", "info", row + 0x42);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_02", text, nullptr);
        text = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", pcId));
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, text, nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_pcface02", res);
        }
        int charA = getPartyPcId(mainMember);
        int charB = getPartyPcId(partner);
        u16 affinity = LookupRelateValue(charA, charB);
        setLayoutTextBoxNumber(mLayout,
                                                "txt_kizuna01", affinity);
        // Line and icon for the affinity of the two characters. 10001 and more has none.
        const char* s = nullptr;
        if (affinity < 3000) {
            if (affinity < 2000) {
                if (affinity < 1000) {
                    s = "mf40_kiz_pclin_e.tpl";
                } else {
                    s = "mf40_kiz_pclin_d.tpl";
                }
            } else {
                s = "mf40_kiz_pclin_c.tpl";
            }
        } else if (affinity < 10001) {
            if (affinity < 5000) {
                s = "mf40_kiz_pclin_b.tpl";
            } else {
                s = "mf40_kiz_pclin_a.tpl";
            }
        }
        TPLPalette* res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, s, nullptr));
        if (res2 != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_kizline", res2);
        }
        const char* iconTexture = nullptr;
        if (affinity < 3000) {
            if (affinity < 2000) {
                if (affinity < 1000) {
                    iconTexture = "mf40_kiz_pcicon_e00.tpl";
                } else {
                    iconTexture = "mf40_kiz_pcicon_d00.tpl";
                }
            } else {
                iconTexture = "mf40_kiz_pcicon_c00.tpl";
            }
        } else if (affinity < 10001) {
            if (affinity < 5000) {
                iconTexture = "mf40_kiz_pcicon_b00.tpl";
            } else {
                iconTexture = "mf40_kiz_pcicon_a00.tpl";
            }
        }
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, iconTexture, nullptr));
        if (res3 != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_kizuna01", res3);
        }
        struct { char b[0x20]; } buf;
        u16 power = 0.04f * affinity + 100.0f;
        char* separator = BdatGetStrByTableKey("MNU_crystal", "info",
                                  0x30);
        sprintf(buf.b, "%d%s%d", (u8)(power / 30), separator,
                (u8)(power / 20));
        LayoutSetTextBoxText(mLayout, "txt_crnum00",
                      buf.b, nullptr);
    }
}

void CMCCrystalBox::updateRankTabs(int dir) {
    s8 tabs[2];
    tabs[0] = rankTab;
    tabs[1] = dir != 0 ? rankTab + 1 : rankTab - 1;
    if (tabs[1] < 0) tabs[1] = rankTabCount - 1;
    else if (tabs[1] >= rankTabCount) tabs[1] = 0;
    for (u32 i = 0; i < 2; i++) {
        char currentName[0x20];
        sprintf(currentName, "pic_tbbcon%02d", tabs[(u8)i] + 1);
        char otherName[0x20];
        sprintf(otherName, "pic_tbbcof%02d", tabs[(u8)i] + 1);
        bool isCurTab = false;
        s32 tab = tabs[(u8)i];
        bool isOtherTab = false;
        if (tabRanks[tab] != 0) {
            if (tab == rankTab) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
        }
        mLayout->GetRootPane()->FindPaneByName(currentName, 1)->SetVisible(isCurTab);
        mLayout->GetRootPane()->FindPaneByName(otherName, 1)->SetVisible(isOtherTab);
    }
}

// True once the best skill of the placed crystals has reached 100 percent.
bool CMCCrystalBox::hasFullSkill() {
    u8 pairCount = 0;
    CMCCrystalAggPair pairs[32];
    for (u8 i = 0; i < 32; i++) {
        pairs[i] = CMCCrystalAggPair(0, 0);
    }

    CMCCrystalSelTable* table = &mSelTable;
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == nullptr || item->mBits == 0) continue;
        for (u8 j = 0; j < 4; j++) {
            u16 id = item->getImpl()->getSlotSkillId(item, j);
            if ((int)id <= 0) continue;
            int value = item->getImpl()->getSlotSkillValue(item, j);
            bool found = false;
            for (u8 k = 0; k < pairCount; k++) {
                CMCCrystalAggPair& pair = pairs[k];
                if (pair.id == (int)id) {
                    pair.value = pair.value + value;
                    found = true;
                    break;
                }
            }
            if (!found) {
                pairs[pairCount++] = CMCCrystalAggPair(id, value);
            }
        }
    }

    // Largest total first.
    for (u8 i = 0; i < pairCount - 1; i++) {
        for (u8 j = 0; j < pairCount - 1 - i; j++) {
            CMCCrystalAggPair* a = &pairs[j];
            CMCCrystalAggPair* b = &pairs[j + 1];
            if (a->value < b->value) {
                CMCCrystalAggPair t(*a);
                *a = CMCCrystalAggPair(*b);
                *b = CMCCrystalAggPair(t);
            }
        }
    }

    return pairs[0].value >= 100;
}

bool CMCCrystalBox::OnFileEvent(CEventFile* event) {
    CFileHandle* handle = event->mFileHandle;
    if (mArcFile == handle) {
        mMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x40000,
            "CMCCrystalBox", 0);
        CLayoutRegionScope host(&mMemRegion);
        u8* data = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(0);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");
        buildLayout(&mLayout, mArcResAcc, "mf10_cry01_box00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResAcc, "mf10_cry01_box00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcResAcc, "mf10_cry01_box00_info_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimRecommend, mArcResAcc, "mf10_cry01_box00_rmc_roop.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimBox, mArcResAcc, "mf10_cry01_box00_box.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimBoxInfo, mArcResAcc, "mf10_cry01_box00_boxinfo.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimPartnerIn, mArcResAcc, "mf10_cry01_box00_frnd_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimPartnerChange, mArcResAcc, "mf10_cry01_box00_frnd_chn.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimPartnerOut, mArcResAcc, "mf10_cry01_box00_frd_out.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimOut, mArcResAcc, "mf10_cry01_box00_out.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        nw4r::ut::Font* font = fontObj->getFont();
        ApplyFontToTxtPanes(rootPane, font);
        nw4r::ut::PackedFont* battleFont01 = CUICfManager::getBattleFont01();
        if (battleFont01 != nullptr) {
            setLayoutTextBoxFont(
                mLayout, "txt_pg00", battleFont01);
            setLayoutTextBoxFont(
                mLayout, "txt_pg01", battleFont01);
            setLayoutTextBoxFont(
                mLayout, "txt_crnum00", battleFont01);
        }
        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != nullptr) {
            char paneName[0x20];
            for (u8 i = 1; i <= 30; i++) {
                sprintf(paneName, "txt_num%02d", i);
                setLayoutTextBoxFont(
                    mLayout, paneName, battleFont02);
            }
            for (u8 i = 1; i <= 8; i++) {
                sprintf(paneName, "txt_num_set%02d", i);
                setLayoutTextBoxFont(
                    mLayout, paneName, battleFont02);
            }
            setLayoutTextBoxFont(
                mLayout, "txt_kizuna01", battleFont02);
        }

        playInAnim();
        mLayout->Animate(0);

        LayoutSetTextBoxFmtValue(mLayout, "txt_button00",
                      BdatGetStrByTableKey("MNU_crystal", "info", 2), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_button01",
                      BdatGetStrByTableKey("MNU_crystal", "info", 4), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_setbc01",
                      BdatGetStrByTableKey("MNU_crystal", "info", 3), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_fr00",
                      BdatGetStrByTableKey("MNU_crystal", "info", 0x2e), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_fr01",
                      BdatGetStrByTableKey("MNU_crystal", "info", 0x2f), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_soattit",
                      BdatGetStrByTableKey("MNU_item", "name", 4), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_soat01",
                      "", nullptr);

        // Button picture of the controller in use.
        const char* column = cf::CfGameManager::isClassicController(-1)
                                  ? "fileID_2"
                                  : "fileID_1";
        u16 picture = BdatGetU16ByTableKey("MNU_kyeassign", column, 0x49);
        char* tplName = MakeTplNameSysFile(picture);
        TPLPalette* buttonTex = static_cast<TPLPalette*>((CUICfManager::getArcResourceAccessor())
                        ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, nullptr));
        if (buttonTex != nullptr) {
            PaneSetTexPaletteByName(mLayout,
                          "pic_soatbtn", buttonTex);
            TPLHeader* texHeader = buttonTex->descriptorArray->textureHeader;
            u16 width = texHeader->width;
            u16 height = texHeader->height;
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName("pic_soatbtn", 1);
            if (pane != nullptr) {
                pane->SetSize(nw4r::lyt::Size(width, height));
            }
        }

        updatePartyList(1);
        LayoutSetTextBoxFmtValue(mLayout, "txt_kizuna01",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_00",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_01",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_00",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_01",
                      "", nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_02",
                      "", nullptr);

        u8 pcId = getPartyPcId(0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pcname01",
                      BdatGetStrByTableKey("MNU_crystal", "info", 9), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pcname02",
                      BdatGetStrByTableKey("MNU_crystal", "info", 0xa), nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_00",
                      BdatGetStrByTableKey("MNU_crystal", "info",
                                    pcId + 10),
                      nullptr);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_01",
                      BdatGetStrByTableKey("MNU_crystal", "info",
                                    pcId + 0x12),
                      nullptr);

        char* faceTplName = MakeTplNameSysFile(
            BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", pcId));
        TPLPalette* faceTex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, faceTplName, nullptr));
        if (faceTex != nullptr) {
            PaneSetTexPaletteByName(mLayout,
                          "pic_pcface01", faceTex);
        }

        nw4r::lyt::Pane* sizePane =
            mLayout->GetRootPane()->FindPaneByName("pic_pghole10", 1);
        lastPageMarkPos = sizePane->GetTranslate();

        mCur07 = CCur07(mArcResAcc);
        mCur07.initLayout();

        mCur09 = CCur09(mArcResAcc);
        mCur09.initLayout();

        mCur09.SetTwoPanes(
            nw4r::math::VEC3(370.0f, -57.0f, 0.0f),
            nw4r::math::VEC3(-58.0f, -57.0f, 0.0f));

        mSortCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mSortCursor.initLayout();

        mCur11 = CCur11(mArcResAcc);
        mCur11.initLayout();

        mCur16 = CCur16(mArcResAcc);
        mCur16.initLayout();

        mSkillCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mSkillCursor.initLayout();

        onFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mIconFile == handle) {
        mIconMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100,
            "CMCCrystalBoxTex", 0);
        CLayoutRegionScope host2(&mIconMemRegion);
        u8* arcData = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(0);
        mIconArcResAcc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc->Attach(arcData, "arc");
        onFileLoaded();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }
    if (mBdatFile == handle) {
        u8* bdatData = mBdatFile->getData();
        if (CBdat::getInstance()->getFP("MNU_item_mes_a") == nullptr) {
            CBdat::setBdatEntry(2, bdatData);
        }
        gpCrystalBoxSkillBdat = CBdat::getInstance()->getFP("MNU_skill");
        onFileLoaded();
        mBdatFile = nullptr;
        return true;
    }
    return false;
}
