#pragma once

#include <types.h>
#include "kyoshin/CFlagBuffer.hpp"

// Thin owner-API header for kyoshin/CUIWindowManager (definition lives in
// CUIWindowManager.cpp, canonical declaration in CUIWindowManager.hpp). TUs
// whose include closure cannot take the full owner header include this
// instead; the declaration here is identical to the owner copy.

class IUIWindow;
class CUIWindowManager;
struct CItemFour;

// Item-multi window factory (CUIWindowManager.cpp); the 9th argument is a byte flag.
IUIWindow* UIWin_CreateItemMulti(u32, u32, u32, u32, u32, bool, bool, bool, bool);

// C++-linkage helpers owned by CUIWindowManager.cpp (canonical copies in
// CUIWindowManager.hpp).
class CScn;
IUIWindow* UIWin_CreateSysWin0(const char* str, CScn* scene, u32 force);
IUIWindow* UIWin_CreateSysWin1(const char* str1, const char* str2, CScn* scene, u32 force);
IUIWindow* UIWin_Create25070Win(const char* str1, const char* str2, const char* str3);
IUIWindow* UIWin_CreateExtraWin();
IUIWindow* UIWin_CreateAA2A0Win(u32 chainType);
IUIWindow* UIWin_CreateCol6Check();
IUIWindow* UIWin_CreateCol6Invite(u32 mode, u32 a, u32 b);
IUIWindow* UIWin_Create602F4Win();
IUIWindow* UIWin_Create5DCD0Win();
IUIWindow* UIWin_CreateQuestWin(u32 id, u32 flag, u32 force);
IUIWindow* UIWin_CreateQuestLog0(u32 a1, u32 a2, u32 a3, u32 a4);
IUIWindow* UIWin_CreateQuestLog1(u32 a1, u32 a2, u32 a3, u32 a4);
IUIWindow* UIWin_CreateMenuUpdate(int mode, u32 id, s32 arg2, s32 arg3);
IUIWindow* UIWin_CreateTalkWin(u32 id, const char* msgSrc, u32 a3);
void UIWin_ShowTalkWindow(u32 id);
void UIWin_SweepQueue(int mode);
IUIWindow* UIWin_CreateEveTalkWin(u32 text, const char* msgSrc);
IUIWindow* UIWin_CreateShopWin(u32 id);
IUIWindow* UIWin_CreateBEDE0Win(u32 id);
IUIWindow* UIWin_CreateB4790Win(CItemFour* box, u32 force);
IUIWindow* UIWin_CreateKizunaTalk(u32 charId);
IUIWindow* UIWin_Create6F8B0Win(u32 id);
int UIWin_HasPendingUpdate(int);
u32 UIWin_GetTimer();
void UIWin_ClearTimer();
void UIWin_ControlWindowLists(bool arg1, bool arg2);
CUIWindowManager* UIWin_GetInstance();
