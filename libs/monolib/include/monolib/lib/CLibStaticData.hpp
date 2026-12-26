#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"
#include "monolib/work/CWorkThread.hpp"
#include "monolib/util.hpp"

typedef void (*StaticDataCallback)(void* pData, u32 length);

enum MemHandleType {
    HANDLE_MEM1,
    HANDLE_MEM2,
    HANDLE_STATIC
};

struct StaticDataHandle {
    void* data; //0x0 (opaque static file data blob; written from CItem::mData void*)
    u32 pad_04;
};

struct StaticArcFileData {
    const char* mName; //0x0
    const char* mPath; //0x4
    MemHandleType mHandleType; //0x8
    StaticDataCallback mFileLoadedCallback; //0xC
    StaticDataCallback mFileUnloadedCallback; //0x10
};

class CLibStaticData : public CWorkThread {
public:
    class CItem : IWorkEvent {
    public:
        CItem(StaticArcFileData* arcFileData); //Calls the static data callbacks
        virtual ~CItem();
        virtual bool OnFileEvent(CEventFile* pEventFile);

        inline mtl::ALLOC_HANDLE getMemHandle(){
            mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
            MemHandleType type = mFileData->mHandleType;
            if(type == HANDLE_MEM1){
                handle = mtl::MemManager::getHandleMEM1();
            }else if(type == HANDLE_STATIC){
                handle = mtl::MemManager::getHandleStatic();
            }
            return handle;
        }

        //0x0: vtable
        StaticArcFileData* mFileData; //0x4
        CFileHandle* mFileHandle; //0x8
        void* mData; //0xC (from CFileHandle::getData() or a pack file)
        u32 mLength; //0x10
        bool mIsPackData; // 0x14 mData belongs to a pack file
    };

    CLibStaticData(const char* pName, CWorkThread* pParent);
    virtual ~CLibStaticData();

    DECL_WORKTHREAD_CREATE(CLibStaticData);

    static CLibStaticData* getInstance();
    static bool isInitialized();
    static void setStaticFiles(StaticArcFileData*);
    static bool getStaticFileData(const char* pName, StaticDataHandle* pHandle, u32* pLength);

    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    //0x0: vtable
    //0x0-1C4: CWorkThread
    int mState; //0x1C4
    resvector<CItem*> mItems; //0x1C8

private:
    enum State{
        STATE_CREATE_ITEMS,
        STATE_WAIT_FILES,
        STATE_DONE
    };

    static const int MAX_ITEMS = 16;
    static const int MAX_CHILD = 0;

    static CLibStaticData* spInstance;
    static StaticArcFileData* sStaticArcFileListPtr;
};
