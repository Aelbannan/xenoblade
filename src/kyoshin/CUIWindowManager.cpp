#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/menu/CMenuUpdate.hpp"
#include "kyoshin/menu/CMenuSelectShop.hpp"
#include "kyoshin/CSimpleEveTalkWin.hpp"
#include "kyoshin/CSysWinSave.hpp"
#include "kyoshin/menu/CMenuItemExchange.hpp"
#include "kyoshin/menu/CMenuBattleChain.hpp"
#include "kyoshin/menu/CMenuKizunaTalk.hpp"
#include "kyoshin/menu/CMenuLandTelop.hpp"
#include "kyoshin/menu/CMenuBattleEnd.hpp"
#include "kyoshin/menu/CMenuPTChangeNotice.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/menu/CMenuQstCnt.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/CSystemWindow.hpp"
#include "kyoshin/CSysWinSelect.hpp"
#include "kyoshin/CSysWinScenarioLog.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/CTalkWindow.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/CQuestWindow.hpp"
#include "kyoshin/CCol6System.hpp"
#include "kyoshin/CCol6Invite.hpp"
#include "kyoshin/CCol6CheckBat.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include <types.h>
#include <string.h>
#include "kyoshin/cf/CtrlObjectParam.hpp"

CUIWindowManager* CUIWindowManager::spInstance;
u16 sSelectNum;

typedef reslist<IUIWindow*>::iterator WindowIter;

CUIWindowManager::CUIWindowManager(CScn* pScene, mtl::ALLOC_HANDLE mHandle)
    : mScene(pScene) {
    mWindowParent = nullptr;
    mRemoveAll = false;
    mCloseAll = false;

    mWindowList.reserve(pScene->getAllocHandle(), 8);
    mTalkWindowList.reserve(pScene->getAllocHandle(), 8);

    CCol6System::clearInstances();
    resetQuestWindow();
    CMenuGetItemMulti::clearSkillBdat();
    CTalkWindow::clearLiveCount();
    sSelectNum = 0;
}

CUIWindowManager::~CUIWindowManager() {}

CUIWindowManager* CUIWindowManager::getInstance() {
    return CUIWindowManager::spInstance;
}

void CUIWindowManager::Init() {
    CTest* inst = new (CWorkThreadSystem::getWorkMem()) CTest();
    mWindowParent = inst;
    inst->Regist(CUIWindowManager::spInstance, false);
    cf::IFlagEvent* flagEvent = this;
    fetchGameFlagData();
    addFlagEvent(flagEvent);
}

void CUIWindowManager::Term() {
    cf::IFlagEvent* flagEvent = this;
    fetchGameFlagData();
    removeFlagEvent(flagEvent);

    mWindowParent->SetRemove();
    CUIWindowManager::spInstance = nullptr;
}

inline s32 IUIWindow::getSelectNum() {
    if (mTagProc == nullptr) {
        return mSelectNum;
    }
    return mTagProc->mSelectResult;
}

void CUIWindowManager::Move() {
    if (spInstance == nullptr) {
        return;
    }

    for (WindowIter it = spInstance->mWindowList.begin(); it != spInstance->mWindowList.end(); ++it) {
        s32 selectNum = (*it)->getSelectNum();
        if (selectNum > 0) {
            sSelectNum = (u16)selectNum;
            break;
        }
    }
    for (WindowIter it = spInstance->mTalkWindowList.begin(); it != spInstance->mTalkWindowList.end(); ++it) {
        s32 selectNum = (*it)->getSelectNum();
        if (selectNum > 0) {
            sSelectNum = (u16)selectNum;
            break;
        }
    }

    for (WindowIter it = mWindowList.begin(); it != mWindowList.end(); ++it) {
        if ((*it)->mCloseRequest != 0 || mCloseAll) {
            for (WindowIter walk = mWindowList.begin(); walk != mWindowList.end(); ++walk) {
                (*walk)->mCloseRequest = 1;
            }
            break;
        }
    }

    for (WindowIter it = mTalkWindowList.begin(); it != mTalkWindowList.end(); ++it) {
        if ((*it)->mCloseRequest != 0 || mCloseAll) {
            for (WindowIter walk = mTalkWindowList.begin(); walk != mTalkWindowList.end(); ++walk) {
                (*walk)->mCloseRequest = 1;
            }
            break;
        }
    }

    int count = 0;
    WindowIter pending[16];
    for (WindowIter it = mWindowList.begin(); it != mWindowList.end(); ++it) {
        if ((*it)->mRemoveRequest || mRemoveAll) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        mWindowList.erase(pending[i]);
    }

    count = 0;
    for (WindowIter it = mTalkWindowList.begin(); it != mTalkWindowList.end(); ++it) {
        if ((*it)->mRemoveRequest || mRemoveAll) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        mTalkWindowList.erase(pending[i]);
    }

    mRemoveAll = false;
    mCloseAll = false;
}

// Opens the notice for a flag of the game that has changed.
void CUIWindowManager::FlagEvent1(int id, int value, int oldValue) {
    if (value == oldValue) {
        return;
    }

    switch (id) {
    case FLAG_QUEST + 1 ... FLAG_QUEST + 999: {
        // A quest was accepted or went on. Hidden quests get no notice.
        if (value != QUEST_STATE_NONE && value != QUEST_STATE_CLOSED &&
            value != QUEST_STATE_FINISHED_A && value != QUEST_STATE_FINISHED_B) {
            bool locked = getGameFlag(FLAG_TUTORIAL_MENU) == 0;
            if (locked) {
                return;
            }
            locked = getGameFlag(FLAG_TUTORIAL_QUEST_LOG) == 0;
            if (locked) {
                return;
            }
            if (CUIWindowManager::spInstance == nullptr) {
                return;
            }
            if (BdatGetU8Direct(
                    gQuestBdatTables[getQuestMapId(id - FLAG_QUEST)],
                    "qst_genre", id - FLAG_QUEST) == QUEST_GENRE_HIDDEN) {
                return;
            }
            CMenuUpdate* win = CMenuUpdate::create(CUIWindowManager::spInstance->mWindowParent,
                                            CUIWindowManager::spInstance->mScene, NOTICE_QUEST, id - FLAG_QUEST, 0, 0);
            if (win == nullptr) {
                return;
            }
            reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
            list.insert(list.end(), win);
        }
        break;
    }
    case FLAG_NPC_MEET + 1 ... FLAG_NPC_MEET + 299: {
        // A person was met: the affinity chart has changed.
        CUIWindowManager* inst = CUIWindowManager::spInstance;
        if (inst == nullptr) {
            return;
        }
        CMenuUpdate* win = CMenuUpdate::create(inst->mWindowParent,
                                        inst->mScene, NOTICE_KIZUNAGRAM, 0, 0, 0);
        if (win == nullptr) {
            return;
        }
        reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
        list.insert(list.end(), win);
        break;
    }
    case FLAG_RELATE + 1 ... FLAG_RELATE + 399: {
        // Only during a talk; the person is remembered.
        if ((gmGameFlags & GAME_FLAG_TALK_EVENT) != 0) {
            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
            if (player != nullptr) {
                int sel = player->getTargetId();
                if (sel != 0) {
                    cf::CfObject* target = findObjectById(sel);
                    if (target != nullptr && (target->mKindFlags & cf::CfObject::KIND_NPC) != 0) {
                        cf::CtrlObjectParamWork::setLastTalkNpc(target->mDataIndex);
                    }
                }
            }
        }
        CUIWindowManager* inst = CUIWindowManager::spInstance;
        if (inst == nullptr) {
            return;
        }
        CMenuUpdate* win = CMenuUpdate::create(inst->mWindowParent,
                                        inst->mScene, NOTICE_KIZUNAGRAM, 0, 0, 0);
        if (win == nullptr) {
            return;
        }
        reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
        list.insert(list.end(), win);
        break;
    }
    case FLAG_LANDMARK + 1 ... FLAG_LANDMARK + 999: {
        if (value == oldValue) {
            return;
        }
        if (value != 1) {
            return;
        }
        // The map area is revealed even when the telop cannot be shown.
        int landmark = id - FLAG_LANDMARK;
        CUIWindowManager* inst = CUIWindowManager::spInstance;
        if (inst != nullptr) {
            CMenuLandTelop* win = CMenuLandTelop::create(inst->mWindowParent,
                                            inst->mScene,
                                            landmark, 0);
            if (win != nullptr) {
                reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
                list.insert(list.end(), win);
            }
        }
        RevealMapIfComplete(BdatGetU8ByTableKey("landmarklist", "mapID", landmark));
        break;
    }
    }
}

// Returns the existing manager, or creates it under pParent.
CUIWindowManager* CUIWindowManager::create(CProcess* pParent, CScnNw4r* pScene,
                                           mtl::ALLOC_HANDLE mHandle) {
    if (spInstance != nullptr) {
        return spInstance;
    }
    if ((u32)mHandle == 0xFFFFFFFF) {
        mHandle = mtl::MemManager::getHandleMEM2();
    }
    CUIWindowManager* inst = new (CWorkThreadSystem::getWorkMem()) CUIWindowManager(pScene, mHandle);
    spInstance = inst;
    inst->Regist(pParent, false);
    return spInstance;
}

// Talk window. An open one of the same speaker is removed first, and the new one
// is told that it replaced it.
IUIWindow* CUIWindowManager::createTalk(u32 objectId, const char* text, u32 animateSpeaker) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    if (CUICfManager::getArcResourceAccessor() == nullptr) {
        return nullptr;
    }

    bool found = false;
    WindowIter end = CUIWindowManager::spInstance->mTalkWindowList.end();
    for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != end; ++it) {
        IUIWindow* open = *it;
        if (open->mObjectId == objectId) {
            open->SetRemove();
            found = true;
            CUIWindowManager::spInstance->mTalkWindowList.erase(it);
            break;
        }
    }

    CTalkWindow* win = CTalkWindow::create(CUIWindowManager::spInstance->mWindowParent,
                                           CUIWindowManager::spInstance->mScene, objectId, text,
                                           found, 0, animateSpeaker);
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mTalkWindowList;
    list.insert(list.end(), win);
    return win;
}

// The talk window of this speaker closes itself after its last page.
void CUIWindowManager::closeTalkWhenDone(u32 objectId) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return;
    }
    if (objectId == 0) {
        return;
    }

    for (WindowIter it = inst->mTalkWindowList.begin(); it != inst->mTalkWindowList.end(); ++it) {
        u32 winId = (*it)->mObjectId;
        if (winId == objectId) {
            CTalkWindow* talk = dynamic_cast<CTalkWindow*>(*it);
            if (talk != nullptr) {
                talk->mCloseWhenDone = 1;
            }
            return;
        }
    }
}

// Asks the talk windows to close, or removes them at once.
void CUIWindowManager::closeTalks(int ask) {
    if (CUIWindowManager::spInstance == nullptr) {
        return;
    }

    int count = 0;
    WindowIter pending[16];
    for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != CUIWindowManager::spInstance->mTalkWindowList.end(); ++it) {
        if (ask != 0) {
            (*it)->mCloseRequest = 1;
        } else {
            (*it)->mForceClose = 1;
            (*it)->SetRemove();
            pending[count++] = it;
        }
    }
    for (int i = 0; i < count; i++) {
        CUIWindowManager::spInstance->mTalkWindowList.erase(pending[i]);
    }
}

// Talk window without a name plate. Null when an open one took the text.
IUIWindow* CUIWindowManager::createEveTalk(u32 objectId, const char* text) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    if (CUICfManager::getArcResourceAccessor() == nullptr) {
        return nullptr;
    }
    CSimpleEveTalkWin* win =
        CSimpleEveTalkWin::create(CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene, objectId, text, 0);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mTalkWindowList;
    list.insert(list.end(), win);
    return win;
}

// System window with one text. An empty text opens nothing.
IUIWindow* CUIWindowManager::createSystemWindow(const char* str, CScn* scene, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    if (str[0] == 0) {
        return nullptr;
    }
    if (force == 0 && CUICfManager::requestMessage(str) != 0) {
        return nullptr;
    }
    CSystemWindow* win = CSystemWindow::create(
        CUIWindowManager::spInstance->mWindowParent,
        scene != nullptr ? scene : CUIWindowManager::spInstance->mScene, 0, str, nullptr);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// System window with two texts.
IUIWindow* CUIWindowManager::createSystemWindow(const char* str1, const char* str2, CScn* scene, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    if (force == 0 && CUICfManager::requestMessage(str1, str2) != 0) {
        return nullptr;
    }
    CSystemWindow* win = CSystemWindow::create(
        CUIWindowManager::spInstance->mWindowParent,
        scene != nullptr ? scene : CUIWindowManager::spInstance->mScene, 1, str1, str2);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Window about a buff.
IUIWindow* CUIWindowManager::createSysWinBuff(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CSysWinBuff* win = CSysWinBuff::create(inst->mWindowParent, inst->mScene, (u16)id);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Scenario log window.
IUIWindow* CUIWindowManager::createSysWinScenarioLog() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CSysWinScenarioLog* win = CSysWinScenarioLog::create(inst->mWindowParent, inst->mScene);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// System window with a question and two answers (script command winSysSelect).
IUIWindow* CUIWindowManager::createSysWinSelect(const char* question, const char* answer1, const char* answer2) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CSysWinSelect* win = CSysWinSelect::create(inst->mWindowParent, inst->mScene, question, answer1, answer2);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Quest window.
IUIWindow* CUIWindowManager::createQuestWin(u32 questId, u32 state, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    if (force == 0 && CUICfManager::requestQuest(questId, state) != 0) {
        return nullptr;
    }
    CQuestWindow* win = CQuestWindow::create(CUIWindowManager::spInstance->mWindowParent,
                                          CUIWindowManager::spInstance->mScene, questId, state);
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Update notice. Hidden quests get none.
IUIWindow* CUIWindowManager::createMenuUpdate(int type, u32 id, s32 target,
                                    s32 delta) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    if (type == NOTICE_QUEST) {
        int idx = (int)getQuestMapId(id);
        if (BdatGetU8Direct(gQuestBdatTables[idx], "qst_genre",
                              id) == QUEST_GENRE_HIDDEN) {
            return nullptr;
        }
    }
    CMenuUpdate* win = CMenuUpdate::create(
        CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene,
        type, (int)id, (int)target, (int)delta);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Name of a landmark.
IUIWindow* CUIWindowManager::createLandTelop(u32 landmark, u32 mode) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CMenuLandTelop* win = CMenuLandTelop::create(inst->mWindowParent, inst->mScene, (u16)landmark, (u8)mode);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Reconstruction of Colony 6 (script command createCol6Sys).
IUIWindow* CUIWindowManager::createCol6System() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CCol6System* win = CCol6System::Create(inst->mWindowParent, inst->mScene);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Colony 6 hint window.
IUIWindow* CUIWindowManager::createCol6Hint() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CCol6Hint* win = CCol6Hint::Create(inst->mWindowParent, inst->mScene);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Colony 6 invitation.
IUIWindow* CUIWindowManager::createCol6Invite(u32 npcId, u32 points, u32 people) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CCol6Invite* win = CCol6Invite::Create(inst->mWindowParent, npcId, points, people);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Messages after a Colony 6 battle.
IUIWindow* CUIWindowManager::createCol6CheckBat() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CCol6CheckBat* win = CCol6CheckBat::Create(inst->mWindowParent);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Choice between buying and selling. Not while a quest count is shown.
IUIWindow* CUIWindowManager::createSelectShop(u32 shopId) {
    if (CUIWindowManager::spInstance == nullptr) {
        return nullptr;
    }
    if (CMenuQstCnt::isCreated()) {
        return nullptr;
    }
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    CMenuSelectShop* win = CMenuSelectShop::create(inst->mWindowParent, inst->mScene, shopId);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Item exchange window.
IUIWindow* CUIWindowManager::createItemExchange(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CMenuItemExchange* win = CMenuItemExchange::create(inst->mWindowParent, inst->mScene, id);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Window for up to four items by id.
IUIWindow* CUIWindowManager::createGetItemMulti(u32 itemId1, u32 itemId2, u32 itemId3, u32 itemId4, u32 itemId5,
                                    bool hasItemData, bool force, bool pauseItemMenu, bool hasSpecialItem) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    if (!force && CUICfManager::requestItemIds(itemId1, itemId2, itemId3, itemId4, itemId5)) {
        return nullptr;
    }
    CMenuGetItemMulti* win = CMenuGetItemMulti::create(
        CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene,
        itemId1, itemId2, itemId3, itemId4, hasItemData, pauseItemMenu, hasSpecialItem);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// The same window for item records.
IUIWindow* CUIWindowManager::createGetItemMulti(CItemFour* box, u32 force) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    if (force == 0 && CUICfManager::requestItems(box) != 0) {
        return nullptr;
    }
    CMenuGetItemMulti* win = CMenuGetItemMulti::createSimple(CUIWindowManager::spInstance->mWindowParent,
                                               CUIWindowManager::spInstance->mScene, box);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Heart-to-heart window. talkId: row of JNL_kizunalist.
IUIWindow* CUIWindowManager::createKizunaTalk(u32 talkId) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CMenuKizunaTalk* win = CMenuKizunaTalk::create(CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene, talkId);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Notice how many enemies of a quest are beaten.
IUIWindow* CUIWindowManager::createQstCntEnemy(u32 questId, u32 targetId, u32 count, u32 goal) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CMenuQstCnt* win = CMenuQstCnt::create(
        inst->mWindowParent, inst->mScene,
        (u16)questId, (u16)targetId, (u8)count, (u8)goal, 0);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Notice how many items of a quest are there.
IUIWindow* CUIWindowManager::createQstCntItem(u32 questId, u32 targetId, u32 count, u32 goal) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CMenuQstCnt* win = CMenuQstCnt::create(
        inst->mWindowParent, inst->mScene,
        (u16)questId, (u16)targetId, (u8)count, (u8)goal, 1);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Battle end window.
IUIWindow* CUIWindowManager::createBattleEnd(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CMenuBattleEnd* win = CMenuBattleEnd::create(inst->mWindowParent, inst->mScene, 2, id);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Notice that the party changed.
IUIWindow* CUIWindowManager::createPTChangeNotice(u32 force) {
    if (CUIWindowManager::spInstance == nullptr) {
        return nullptr;
    }
    if (force == 0 && CUICfManager::requestPTChangeNotice()) {
        return nullptr;
    }
    CMenuPTChangeNotice* win =
        CMenuPTChangeNotice::create(CUIWindowManager::spInstance->mWindowParent, CUIWindowManager::spInstance->mScene);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Question whether to save.
IUIWindow* CUIWindowManager::createSysWinSave() {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CSysWinSave* win = CSysWinSave::create(inst->mWindowParent, inst->mScene);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// Chain attack window.
IUIWindow* CUIWindowManager::createBattleChain(u32 id) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return nullptr;
    }
    CMenuBattleChain* win = CMenuBattleChain::create(inst->mWindowParent, inst->mScene, (u8)id);
    if (win == nullptr) {
        return nullptr;
    }
    reslist<IUIWindow*>& list = CUIWindowManager::spInstance->mWindowList;
    list.insert(list.end(), win);
    return win;
}

// A window is open that scripts and talks wait for (script command winTalkWait).
bool CUIWindowManager::isBlocking(int) {
    CUIWindowManager* inst = CUIWindowManager::spInstance;
    if (inst == nullptr) {
        return false;
    }
    for (WindowIter it = inst->mWindowList.begin(); it != inst->mWindowList.end(); ++it) {
        if ((*it)->mIsBlocking) {
            return true;
        }
    }
    for (WindowIter it = inst->mTalkWindowList.begin(); it != inst->mTalkWindowList.end(); ++it) {
        if ((*it)->mIsBlocking) {
            return true;
        }
    }
    CMenuFade* fade = CMenuFade::getInstance();
    if (fade != nullptr) {
        if (fade->isActive()) {
            return true;
        }
    }
    if (CMenuItemExchange::isCreated()) {
        return true;
    }
    return false;
}

// The answer of the last choice (script command getSelectNum).
u32 CUIWindowManager::getSelectNum()
{
    return sSelectNum;
}

void CUIWindowManager::clearSelectNum() {
    sSelectNum = 0;
}

// With ask the windows get a close request (or the forced one), otherwise they
// are removed at once.
void CUIWindowManager::closeAll(bool ask, bool force) {
    if (CUIWindowManager::spInstance == nullptr) {
        return;
    }

    if (ask) {
        if (force) {
            for (WindowIter it = CUIWindowManager::spInstance->mWindowList.begin(); it != CUIWindowManager::spInstance->mWindowList.end(); ++it) {
                (*it)->mForceClose = 1;
            }
            for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != CUIWindowManager::spInstance->mTalkWindowList.end(); ++it) {
                (*it)->mForceClose = 1;
            }
        } else {
            for (WindowIter it = CUIWindowManager::spInstance->mWindowList.begin(); it != CUIWindowManager::spInstance->mWindowList.end(); ++it) {
                (*it)->mCloseRequest = 1;
            }
            for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != CUIWindowManager::spInstance->mTalkWindowList.end(); ++it) {
                (*it)->mCloseRequest = 1;
            }
        }
    } else {
        int count = 0;
        WindowIter pending[16];
        for (WindowIter it = CUIWindowManager::spInstance->mWindowList.begin(); it != CUIWindowManager::spInstance->mWindowList.end(); ++it) {
            (*it)->SetRemove();
            pending[count++] = it;
        }
        for (int i = 0; i < count; i++) {
            CUIWindowManager::spInstance->mWindowList.erase(pending[i]);
        }

        count = 0;
        for (WindowIter it = CUIWindowManager::spInstance->mTalkWindowList.begin(); it != CUIWindowManager::spInstance->mTalkWindowList.end(); ++it) {
            (*it)->mForceClose = 1;
            (*it)->SetRemove();
            pending[count++] = it;
        }
        for (int i = 0; i < count; i++) {
            CUIWindowManager::spInstance->mTalkWindowList.erase(pending[i]);
        }
    }
}

void CUIWindowManager::CTest::Draw() {}

void CUIWindowManager::CTest::Move() {}

void CUIWindowManager::CTest::Term() {}

void CUIWindowManager::CTest::Init() {}
