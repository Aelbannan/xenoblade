#include "monolib/work.hpp"
#include "monolib/util.hpp"
#include "monolib/device/CDeviceClock.hpp"
#include <cstring>

const char* CWorkThreadSystem::scRegionName = "WorkThreadSystem";
mtl::ALLOC_HANDLE CWorkThreadSystem::sAllocHandle = mtl::INVALID_HANDLE;
BOOL CWorkThreadSystem::sMemAvailable;
u32* CWorkThreadSystem::sAllocFlags;
CWorkThread** CWorkThreadSystem::sWorkThreads;

void CWorkThreadSystem::initialize(){
    sAllocHandle = mtl::MemManager::create(mtl::MemManager::getHandleMEM1(), REGION_SIZE, scRegionName);
    sMemAvailable = true;

    sAllocFlags = new (sAllocHandle) u32[ALLOC_FLAGS_COUNT];
    sWorkThreads =
        static_cast<CWorkThread**>(mtl::MemManager::allocate_head(sAllocHandle, sizeof(CWorkThread*) * MAX_WORK_ID, 4));

    for(WORK_ID i = 0; i < ALLOC_FLAGS_COUNT; i++){
        sAllocFlags[i] = 0;
    }
}

WORK_ID CWorkThreadSystem::allocWID(CWorkThread* thread){
    //Find the first set of alloc flags with a free bit
    for(u32 flag = 0; flag < ALLOC_FLAGS_COUNT; flag++){

        //All bits set means all IDs allocated
        if(sAllocFlags[flag] != 0xFFFFFFFF){

            //Find the free bit in the flagset
            u32 mask = 1 << 0;
            u32 flags = sAllocFlags[flag];

            for(u32 i = 0; i < 32; i++, mask <<= 1){
                //ID is already allocated
                if(flags & mask){
                    continue;
                }

                //Convert bitset & bit index to an absolute index
                WORK_ID wid = flag * 32 + i;

                //Save thread information
                sAllocFlags[flag] |= mask;
                sWorkThreads[wid] = thread;

                return wid;
            }

            break;
        }
    }

    return INVALID_WORK_ID;
}

void CWorkThreadSystem::destroy(){
    DELETE_ARRAY(sAllocFlags);
    DELETE_OBJ(sWorkThreads);

    mtl::MemManager::erase(sAllocHandle);
    sAllocHandle = mtl::INVALID_HANDLE;

    sMemAvailable = false;
}

mtl::ALLOC_HANDLE CWorkThreadSystem::getWorkMem(){
    return sAllocHandle;
}

CWorkThread::CWorkThread(const char* pName, CWorkThread* pParent, int capacity) :
mState(THREAD_STATE_NONE),
mWorkID(INVALID_WORK_ID),
mType(THREAD_CWORKTHREAD),
mParent(pParent),
mFlags(0){
    unk1BC = 0;
    unk1B8 = 0;
    mExceptionWorkID = INVALID_WORK_ID;
    mAllocHandle = CWorkThreadSystem::sAllocHandle;
    mName = pName;
    mWorkID = CWorkThreadSystem::allocWID(this);

    if(capacity > 0){
        mChildren.reserve(mAllocHandle, capacity);
    }

    // Inherit the parent's state.
    if(pParent != nullptr && (pParent->checkFlag(THREAD_FLAG_EVT3) ? true : pParent->mMsgQueue.find(EVT_3) >= 0)){
        mFlags |= THREAD_FLAG_EVT3;
    }

    if(pParent != nullptr && pParent->checkFlag(THREAD_FLAG_PAUSABLE)){
        mFlags |= THREAD_FLAG_PAUSABLE;
    }

    if(pParent != nullptr && pParent->checkFlag(THREAD_FLAG_PAUSE)){
        mFlags |= THREAD_FLAG_PAUSE;
    }

    if(pParent != nullptr && pParent->checkFlag(THREAD_FLAG_HALT)){
        mFlags |= THREAD_FLAG_HALT;
    }

    if(pParent != nullptr && pParent->checkFlag(THREAD_FLAG_NO_HALT)){
        mFlags |= THREAD_FLAG_NO_HALT;
    }

    if(pParent != nullptr && pParent->checkFlag(THREAD_FLAG_APPEXCEPTION)){
        mFlags |= THREAD_FLAG_APPEXCEPTION;
    }

    if(pParent != nullptr && pParent->checkFlag(THREAD_FLAG_EXIT)){
        mFlags |= THREAD_FLAG_EXIT;
    }
}

CWorkThread::~CWorkThread(){
    // Walk the child list without acting on the items (children are destroyed
    // through CWorkControl; retail leaves this loop empty).
    if(!mChildren.empty()){
        reslist<CWorkThread*>::iterator it = mChildren.begin();
        reslist<CWorkThread*>::iterator endIt = mChildren.end();
        for(; it != endIt; ++it){
            _reslist_destroy(&*it);
        }
    }

    CWorkThreadSystem::freeWID(mWorkID);

    // Member destructors (~CMsgParam<8> then ~reslist) are emitted here.
}

void CWorkThread::wkReplaceHasChild(int capacity){
    if(capacity > 0){
        mChildren.destroy();
        mChildren.reserve(mAllocHandle, capacity);
    }
}

void CWorkThread::wkEntryChild(CWorkThread* pChild, bool prepend){
    if(prepend){
        mChildren.push_front(pChild);
    }else{
        mChildren.push_back(pChild);
    }

    CWorkThread* pParent = this;
    pChild->mParent = pParent;
}

void CWorkThread::wkRemoveChild(CWorkThread* pChild){
    // Takes out the first entry only; reslist::remove would take out all.
    reslist<CWorkThread*>::iterator it = mChildren.find(pChild);
    if(it != mChildren.end()){
        mChildren.erase(it);
    }
}

// Sends the event to this thread and all of its descendants.
void CWorkThread::wkSetEvent(EVT evt){
    if(evt == EVT_EXIT){
        mFlags |= THREAD_FLAG_EXIT;
    }else{
        mMsgQueue.enqueue(evt);
    }

    for(reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it){
        (*it)->wkSetEvent(evt);
    }
}

// Sends the event to all descendants of this thread.
void CWorkThread::wkSetEventChild(EVT evt){
    for(reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it){
        (*it)->wkSetEvent(evt);
    }
}

bool CWorkThread::wkCheckTimeout(u32 timeout, bool done, const char* pMessage){
    if(CDeviceClock::getInstance() == nullptr ||
       (!CDeviceClock::isInitialized() && !done)){
        return false;
    }

    if(mFlags & THREAD_FLAG_TIMEOUT){
        return true;
    }

    // A thread that has not started or has logged out counts as timed out.
    if(mState != THREAD_STATE_INIT && mState != THREAD_STATE_LOGIN && mState != THREAD_STATE_WAIT_LOGOUT){
        return true;
    }

    if(timeout == 0){
        wkSetEvent(EVT_TIMEOUT);
        CWorkUtil::dispTree(CWorkControl::getInstance(), 0);
        return true;
    }

    return done;
}

bool CWorkThread::wkIsCurrent() const{
    if(mParent != nullptr){
        return this == mParent->wkGetChild();
    }

    return true;
}

CWorkThread* CWorkThread::getWorkThread(WORK_ID wid){
    if(wid == INVALID_WORK_ID){
        return nullptr;
    }

    return CWorkThreadSystem::sWorkThreads[wid];
}

void CWorkThread::setWorkParam(u32){}

void CWorkThread::wkTimeoutInit(){
    (void)CDeviceClock::getInstance();
}

bool CWorkThread::wkStandbyInit(){
    mState = THREAD_STATE_INIT;
    wkTimeoutInit();
    return true;
}

bool CWorkThread::wkStandbyExit(){
    if(isExiting()){
        mState = THREAD_STATE_WAIT_LOGOUT;
        wkTimeoutInit();
    }

    return mState == THREAD_STATE_WAIT_LOGOUT;
}

bool CWorkThread::wkStandbyShutdown(){
    mState = THREAD_STATE_SHUTDOWN;
    wkTimeoutInit();
    return true;
}

void CWorkThread::handleExceptionRetry(unsigned long) {}

void CWorkThread::wkStandby(){
    mFlags &= 0xFFFF;

    while(!mMsgQueue.empty()){
        switch(mMsgQueue.front().command){
            case EVT_TIMEOUT:{
                mFlags |= THREAD_FLAG_TIMEOUT;
                break;
            }

            case EVT_EXCEPTION:{
                mFlags |= THREAD_FLAG_EXCEPTION;
                mExceptionWorkID = mMsgQueue.front().get<u32>();
                break;
            }

            case EVT_3:{
                mFlags |= THREAD_FLAG_EVT3;
                break;
            }

            case EVT_PAUSABLE:{
                mFlags |= THREAD_FLAG_PAUSABLE;
                break;
            }

            case EVT_PAUSE:{
                mFlags |= THREAD_FLAG_PAUSE;
                OnPauseTrigger(true);
                break;
            }

            case EVT_UNPAUSE:{
                mFlags &= ~THREAD_FLAG_PAUSE;
                OnPauseTrigger(false);
                break;
            }

            case EVT_HALT:{
                if(!checkFlag(THREAD_FLAG_NO_HALT)){
                    mFlags |= THREAD_FLAG_HALT;
                }
                break;
            }

            case EVT_UNHALT:{
                if(!checkFlag(THREAD_FLAG_NO_HALT)){
                    mFlags &= ~THREAD_FLAG_HALT;
                }
                break;
            }

            case EVT_APPEXCEPTION_ON:{
                mFlags |= THREAD_FLAG_APPEXCEPTION;
                OnPauseTrigger(true);
                break;
            }

            case EVT_APPEXCEPTION_OFF:{
                mFlags &= ~THREAD_FLAG_APPEXCEPTION;
                OnPauseTrigger(false);
                break;
            }

            case EVT_NO_HALT:{
                mFlags |= THREAD_FLAG_NO_HALT;
                break;
            }
        }

        mMsgQueue.pop();
    }

    if(!isException()){
        switch(mState){
            case THREAD_STATE_NONE:{
                wkStandbyInit();

                //FALLTHROUGH
            }

            case THREAD_STATE_INIT:{
                if(isExiting()){
                    mState = THREAD_STATE_LOGIN;
                    wkTimeoutInit();
                } else if(!wkStandbyLogin()){
                    break;
                }

                //FALLTHROUGH
            }

            case THREAD_STATE_LOGIN:{
                if(!wkStandbyExit()){
                    break;
                }

                //FALLTHROUGH
            }

            case THREAD_STATE_WAIT_LOGOUT:{
                if(!wkStandbyLogout()){
                    break;
                }

                //FALLTHROUGH
            }

            case THREAD_STATE_LOGOUT:{
                wkStandbyShutdown();

                //FALLTHROUGH
            }

            case THREAD_STATE_SHUTDOWN:
            default:{
                break;
            }
        }
    }else{
        if(wkStandbyExceptionRetry(mExceptionWorkID)){
            CWorkThread* pExceptionThread = getWorkThread(mExceptionWorkID);
            if(pExceptionThread != nullptr){
                pExceptionThread->wkSetEvent(EVT_EXIT);
            }

            mExceptionWorkID = INVALID_WORK_ID;
            mFlags &= ~THREAD_FLAG_EXCEPTION;
        }
    }
}

bool CWorkThread::wkStandbyLogin(){
    mState = THREAD_STATE_LOGIN;
    wkTimeoutInit();
    return true;
}

bool CWorkThread::wkStandbyLogout(){
    mState = THREAD_STATE_LOGOUT;
    wkTimeoutInit();
    return true;
}

void CWorkThread::wkUpdate(){}
