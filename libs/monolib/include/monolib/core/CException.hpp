#pragma once 

#include <types.h>
#include "monolib/work.hpp"
#include "monolib/core/CProc.hpp"

class CWorkThread;

// Registered exception objects are referenced through this interface by
// CException::AddToGlobalArray/RemoveFromGlobalArray and logExceptionMessage.
// novtable with an inline dtor: retail never emits IException's own vtable or
// typeinfo; implementers inherit it privately, so their RTTI base lists skip it.
// The +0xC slot is called on every registered object before the fatal-error
// screen (its name is a guess).
class __declspec(novtable) IException {
public:
    virtual ~IException() {}
    virtual void onException() = 0;
};

class IGameException {
public:
    virtual ~IGameException() {}
    virtual bool gameExceptionCB(u32 exceptionCode) = 0;
};

class CException : public CProc {
public:
    CException(const char* pName, CWorkThread* pParent);
    virtual ~CException();

    DECL_WORKTHREAD_CREATE(CException);

    // An exception thread that stands in for the view viewID.
    static CException* create(const char* pName, CWorkThread* pParent, WORK_ID viewID){
        CException* exception = create(pName, pParent);
        exception->mParentViewID = viewID;
        return exception;
    }

    bool isFadedIn();
    static CException* createException(CWorkThread* pThread, const char* message, s32 priority);
    virtual void wkRender();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    static void AddToGlobalArray(IException* pException);
    static void RemoveFromGlobalArray(IException* pException);
    static void setGlobalMessage(const char* message);
    // Tells every registered IException, then shows `message` forever
    // (halts outright when there is no message or no display).
    static void logExceptionMessage(const char* message);

    static CException* convertToException(CWorkThread* pThread){
         CException* exception;
    
        //Check that the thread is valid, and has the right type id. If not, set the pointer to null.
        if(pThread == nullptr){
            exception = nullptr;
        }else if(pThread->mType != THREAD_CEXCEPTION){
            exception = nullptr;
        }else{
            //The type matches, so casting should be safe
            exception = static_cast<CException*>(pThread);
        }

        return exception;
    }

    //0x0-0x1EC: CProc
    s32 mRaisedByID;             //0x1EC mWorkID of the thread that reported it (name-guess)
    const char* mMessage;        //0x1F0
    float mAlphaStep;            //0x1F4
    float mAlpha;                //0x1F8
    s32 mAnimState;              //0x1FC
    IGameException* mException; //0x200
    u32 mCallbackParam; // 0x204 passed to gameExceptionCB
    u32 mStartState; // 0x208 name-guess: sExceptionState on login, always 0
    u32 mFrameCounter;           //0x20C
    u8 mIsReplaced;              //0x210 a newer exception takes its place
    u8 pad211[3];                //0x211
    s32 mPriority;               //0x214 low ones are more important (name-guess)
    static void drawExceptionText(const char* message);
};

// Global exception bookkeeping, defined in CException.cpp.
extern CException* spExceptionInstance;
extern u32 sExceptionCount;
extern s32 sExceptionState;
extern IException* sRegisteredExceptions[16];
