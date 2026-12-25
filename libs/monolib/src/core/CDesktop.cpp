#include "monolib/core.hpp"
#include <decomp.h>
#include "monolib/device.hpp"
#include "monolib/lib.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate

// Name of the view the desktop creates.
const char* CDesktop::scViewName = "Desktop";

// Retail sbss singletons, in retail order: CDesktop's three statics here, the
// anonymous-namespace thread singletons (CDesktopBackGround/CDesktopException
// ::spInstance) at the bottom of this TU.
CDesktop::DESKTOP_ICON_DEF* CDesktop::spIcon;
CDesktop* CDesktop::spInstance;
bool CDesktop::sIconInitialized;


// WorkEvent3 payload (event id at +0x00; 0x15 = camera select).
struct CWorkEvent3Param {
    s32 mEvent;   // +0x00 event id
};

CDesktop::CDesktop(const char* pName, CWorkThread* pParent) :
CProc(pName, pParent, MAX_CHILD),
mView(nullptr) {
    spInstance = this;
    mType = THREAD_CDESKTOP;
    mFrameColor.set(0.5f, 0.5f, 0.5f, 1.0f);
    CView::setDefaultFrameColor(mFrameColor);
}

// Retail saves r30+r31 via stmw (-O4,s unit).
CDesktop::~CDesktop(){
    // Retail writes the sbss singleton under its linker name.
    spInstance = nullptr;
}

CDesktop* CDesktop::getInstance(){
    return spInstance;
}

// retail wkStandbyLogin calls getView out-of-line (bl getView__8CDesktopFv).
CView* CDesktop::getView(){
    CDesktop* desktop = spInstance;
    if(desktop == nullptr){
        return nullptr; 
    }

    return desktop->mView;
}

CDesktopException* CDesktop::getException(){
    CDesktop* desktop = getInstance();
    if(desktop == nullptr){
        return nullptr; 
    }

    // Keep the singleton load below the null check (retail order);
    // the instruction emitted is the same plain lwz.
    return reinterpret_cast<CDesktopException*>(*reinterpret_cast<u32*>(&CDesktopException::spInstance));
}

void CDesktop::wkUpdate() {
    // NOTE: retail keeps a full frame (bl, not tail-call b). A bare
    // `isHbmControlInitialized();` statement makes MWCC -O4,p tail-call-fold
    // the whole body to a 4-byte `b`; the conditional form (both paths
    // return/fall through) keeps the 0x20 frame while emitting the same
    // single `bl` (MWCC drops the dead compare). Verified via scratch probe.
    if (CLibHbm::isHbmControlInitialized()) {
        return;
    }
}

void CDesktop::wkRender(){
    CView* view = CViewRoot::getFullScreenView();
    if(view != nullptr){
        CView* current = CView::getCurrentView();
        if(view == current){
            return;
        }
    }
}

void CDesktop::wkRenderAfter(){
    CLibHbm::renderHbmstopIcon();
}

bool CDesktop::wkStandbyLogin(){
    if(CDeviceFile::getInstance() != nullptr && CDeviceFile::isInitialized()){
        CDeviceGX::getCacheInstance()->setClearColor(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f), 1);
        CDeviceFile::setParent(this);

        mView = pssCreateView(mName.c_str(), CViewRoot::getInstance(), 0x80);
        mView->mClearColor = ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f);
        mView->mContextMsg.enqueue(CView::MSG_FIT_PARENT);
        mView->mPriority = CView::PRIORITY_DESKTOP;
        mView->setName(scViewName);

        CDesktopBackGround* backGround = CREATE_WORKTHREAD(CDesktopBackGround, CProcRoot::getInstance());
        backGround->mParentViewID = getView()->mWorkID;

        CDesktopException* exception = CREATE_WORKTHREAD(CDesktopException, CProcRoot::getInstance());
        exception->mParentViewID = getView()->mWorkID;

        //Call the desktop icon's start function if set (CGame::GameMain)
        if(sIconInitialized != 0){
            spIcon->startFunc();
        }

        CDeviceVI::setBlack(false);
        CDeviceVI::setNoRetraceWait(false);
        return CProc::wkStandbyLogin();
    }

    return false;
}

// Logout: once the desktop has no children and the background work thread is
// gone, clear the VI flags, detach the desktop from CDeviceFile, and run the
// base CProc logout.
bool CDesktop::wkStandbyLogout(){
    if(hasChild(this) == false && CProcRoot::getInstance()->getWorkThread("CDesktopBackGround") == nullptr){
        CDeviceVI::setBlack(true);
        (reinterpret_cast<CDeviceFile*>(this))->clearParent();
        return CProc::wkStandbyLogout();
    }

    return false;
}

// Walk the current root view's attached-view list and return the first view
// whose work thread is a CProc with a non-null pssGetRoot.
CProc* CDesktop::getCurrentProc(){
    CView* view = CViewRoot::getCurrent();
    if(view == nullptr){
        return nullptr;
    }

    CView* rootView = CViewRoot::getRootView(view);
    if(rootView == nullptr){
        return nullptr;
    }

    reslist<WORK_ID>& list = rootView->mWorkIDList;
    for(reslist<WORK_ID>::iterator it = list.begin(); it != list.end(); ++it){
        CWorkThread* thread = CWorkUtil::getWorkThread(*it);
        CProc* proc = static_cast<CProc*>(thread);
        if(thread == nullptr){
            proc = nullptr;
        }else{
            int type = thread->mType;
            if(CWorkThread::THREAD_CPROC > type || type >= CWorkThread::THREAD_CPROC_MAX){
                proc = nullptr;
            }
        }
        CProc* root = CProc::pssGetRoot(proc);
        if(root != nullptr){
            return root;
        }
    }

    return nullptr;
}

bool CDesktop::OnFileEvent(CEventFile* pFile){
    if(pFile->mResult == CBM_2){
        CProc* proc = getCurrentProc();
        if(proc != nullptr){
            return proc->OnFileEvent(pFile);
        }
    }
    return false;
}

bool CDesktop::WorkEvent3(void* pThing){
    CWorkEvent3Param* pParam = (CWorkEvent3Param*)pThing;
    if(pParam->mEvent == 0x15){
        CProc* proc = getCurrentProc();
        if(proc != nullptr){
            return proc->WorkEvent3(pThing);
        }
    }
    return false;
}

void CDesktop::entryTable(DesktopIcon* pIcon, bool state){
    spIcon = pIcon;
    sIconInitialized = state;
}

void CDesktop::setAppException(int enable){
    CDesktop* desktop = getInstance();

    if(desktop == nullptr) return;

    desktop->wkSetEvent(enable != 0 ? EVT_APPEXCEPTION_ON : EVT_APPEXCEPTION_OFF);
}

namespace{
    CDesktopBackGround::~CDesktopBackGround(){
        CDesktopBackGround::spInstance = nullptr;
    }
    CDesktopException::~CDesktopException(){
        CDesktopException::spInstance = nullptr;
    }
}

// .sbss 0x806656B4..0x806656BC: the anonymous-namespace thread singletons
// (the object's .sbss ends here; 0x806656BC is inter-object alignment padding).
CDesktopBackGround* CDesktopBackGround::spInstance = nullptr;
CDesktopException* CDesktopException::spInstance = nullptr;
