#pragma once

#include <types.h>
#include "monolib/work/CWorkThread.hpp"
#include "monolib/util/reslist.hpp"

class CPackItem;
class CArcItem;

// The work system owns the two resource lists; use the real template types so
// MWCC emits their vtables, RTTI locators and RTTI name strings.
typedef _reslist_node<CPackItem*> PackItemListNode;
typedef _reslist_base<CPackItem*> PackItemListBase;
typedef reslist<CPackItem*> PackItemList;

typedef _reslist_node<CArcItem*> ArcItemListNode;
typedef _reslist_base<CArcItem*> ArcItemListBase;
typedef reslist<CArcItem*> ArcItemList;

class CWorkSystemPack : public CWorkThread {
public:
    CWorkSystemPack(const char* pName, CWorkThread* pParent);
    virtual ~CWorkSystemPack();

    DECL_WORKTHREAD_CREATE(CWorkSystemPack);

    static bool isPackLoadIdle(CPackItem* pExcept);
    // name-guess: size in bytes of a file in an arc or a pack, -1 if there is none.
    static s32 getPackFileSize(const char* pName, const char* pPath);
    // name-guess: forwards to lookupFile() of the pack with that name.
    static bool findPackFile(const char* pName, const char* pPath, const char** outPkbPath,
                             u32* outEntryId, u32* outIndex, u32* outFileId);
    static bool findPackResource(const char* pPath, void** pOutData, u32* pOutSize);
    static void registerPackFile(const char* pName, int langOverride);
    static void registerArcFile(const char* pPath);
    static void removePackFile(const char* pName);
    static int hasPackFile(const char* pName);
    static bool arePacksLoaded();
    static bool areArcsReady();
    static void SavePkhFilenamesArrayPtr(const char* const[]);
    static void SaveStaticArcFilenameStringPtr(const char* const*);
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    virtual void wkUpdate();

    //0x0: vtable

    PackItemList mPackList; // 0x1C4
    ArcItemList mArcList;   // 0x1E4
    u32 unk204;             // 0x204 - name-guess: retail sizeof(CWorkSystemPack) == 0x208
};
