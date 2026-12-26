#pragma once

#include <types.h>
#include "kyoshin/cf/IFlagEvent.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/work/CTTask.hpp"

class CProcess;
class CScn;
class CScnNw4r;
class IUIWindow;
struct CItemFour;

class CUIWindowManager : public CTTask<CUIWindowManager>, public cf::IFlagEvent{
public:
    // The original has the same code for a second class of this name.
    class CTest : public CTTask<CTest> {
    public:
        virtual void Init();
        virtual void Term();
        virtual void Move();
        virtual void Draw();
    };

    static CUIWindowManager* create(CProcess* pParent, CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle);

    CUIWindowManager(CScn* pScene, mtl::ALLOC_HANDLE mHandle);

    void Term();
    void Move();

    virtual void FlagEvent1(int id, int value, int oldValue);

    // Each returns the new window, or null when there is no manager or the
    // window cannot open. Those with force put a request in the list of the
    // CUICfManager instead of opening over another window, unless force is set.
    static CUIWindowManager* getInstance();
    static IUIWindow* createTalk(u32 objectId, const char* text, u32 animateSpeaker);
    // The talk window closes itself after its last page.
    static void closeTalkWhenDone(u32 objectId);
    // With ask the windows close with their animation, otherwise they go at once.
    static void closeTalks(int ask);
    static IUIWindow* createEveTalk(u32 objectId, const char* text);
    static IUIWindow* createSystemWindow(const char* str, CScn* scene, u32 force);
    static IUIWindow* createSystemWindow(const char* str1, const char* str2, CScn* scene, u32 force);
    static IUIWindow* createSysWinBuff(u32 id);
    static IUIWindow* createSysWinScenarioLog();
    static IUIWindow* createSysWinSelect(const char* question, const char* answer1, const char* answer2);
    static IUIWindow* createQuestWin(u32 questId, u32 state, u32 force);
    // What a notice is about. name-guess
    enum NoticeType {
        NOTICE_NONE = 0,
        NOTICE_QUEST = 1,
        NOTICE_KIZUNAGRAM = 2,
        NOTICE_TUTORIAL = 3,
        NOTICE_TOWN_AFFINITY = 4, // of a member with the people of a town
        NOTICE_PARTY_AFFINITY = 5, // between two members
        NOTICE_BUFF = 6
    };
    static IUIWindow* createMenuUpdate(int type, u32 id, s32 target, s32 delta);
    static IUIWindow* createLandTelop(u32 landmark, u32 mode);
    static IUIWindow* createCol6System();
    static IUIWindow* createCol6Hint();
    static IUIWindow* createCol6Invite(u32 npcId, u32 points, u32 people);
    static IUIWindow* createCol6CheckBat();
    static IUIWindow* createSelectShop(u32 shopId);
    static IUIWindow* createItemExchange(u32 id);
    static IUIWindow* createGetItemMulti(u32 itemId1, u32 itemId2, u32 itemId3, u32 itemId4, u32 itemId5,
                                         bool hasItemData, bool force, bool pauseItemMenu, bool hasSpecialItem);
    static IUIWindow* createGetItemMulti(CItemFour* box, u32 force);
    static IUIWindow* createKizunaTalk(u32 talkId);
    // How many of the enemies or items a quest asks for are done.
    static IUIWindow* createQstCntEnemy(u32 questId, u32 targetId, u32 count, u32 goal);
    static IUIWindow* createQstCntItem(u32 questId, u32 targetId, u32 count, u32 goal);
    static IUIWindow* createBattleEnd(u32 id);
    static IUIWindow* createPTChangeNotice(u32 force);
    static IUIWindow* createSysWinSave();
    static IUIWindow* createBattleChain(u32 id);
    // A window is open that scripts and talks wait for.
    static bool isBlocking(int);
    // Answer of the last selection, counted from 1; 0 while there is none.
    static u32 getSelectNum();
    static void clearSelectNum();
    static void closeAll(bool ask, bool force);

    //0x00-0x54 CTTask
    //0x54-0x58 cf::IFlagEvent
    CScn* mScene;                        //0x58
    reslist<IUIWindow*> mWindowList;     //0x5C
    reslist<IUIWindow*> mTalkWindowList; //0x7C
    CProcess* mWindowParent;             //0x9C - parent task of the windows
    bool mRemoveAll;                     //0xA0 - remove every window
    bool mCloseAll;                      //0xA1 - ask every window to close

    static CUIWindowManager* spInstance;

private:
    virtual ~CUIWindowManager();
    void Init();
}; //size = 0xA4
