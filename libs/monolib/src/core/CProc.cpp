#include "monolib/work.hpp"
#include "monolib/core.hpp"
#include "monolib/util.hpp"

// pssCreateView's FixStr name is a plain string literal; MWCC pools it as
// the TU's 7-byte rodata string entry. Retail has the same pooled entry,
// and a named const definition would land in .sdata2 instead of .rodata,
// so the natural literal is the faithful source shape.

CProc::CProc(const char* pName, CWorkThread* pParent, s16 capacity) :
CWorkThread(pName, pParent, capacity),
unk1E4(mtl::INVALID_HANDLE),
unk1E8(2){
    mType = THREAD_CPROC;
    mViewIDList.reserve(mAllocHandle, 16);
}

CProc::~CProc(){
    //Empty loop. Maybe had stubbed code?
    for(reslist<WORK_ID>::iterator it = mViewIDList.begin(); it != mViewIDList.end(); it++){
    }
}

//Finds the root CProc instance for the given instance
CProc* CProc::pssGetRoot(CProc* pProc) {
    if (pProc == nullptr) {
        return nullptr;
    }

    //If the parent is CProcRoot, return null
    if (pProc->pssGetParent() == CProcRoot::getInstance()){
        return nullptr;
    }

    //If the parent is CDesktop, return this instance as the root
    if (pProc->pssGetParent() == CDesktop::getInstance()){
        return pProc;
    }

    CProc* parent = convertToProc(pProc->pssGetParent());
    return pssGetRoot(parent);
}

void CProc::pssSetFocus(){
    _reslist_node<WORK_ID>* curNode;
    u32 length;
    _reslist_node<WORK_ID>* endNode;
    CView* view;

    length = 0;
    endNode = mViewIDList.mStartNodePtr;
    curNode = endNode->mNext;

    while (curNode != endNode) {
        length++;
        curNode = curNode->mNext;
    }

    if (length == 0) {
        view = nullptr;
    } else {
        view = CView::convertToView(CWorkUtil::getWorkThread(*mViewIDList.begin()));
    }

    if (view != nullptr) {
        view->setDisp(true, true);
        view->setCurrent();
    }
}

bool CProc::pssDetachView(WORK_ID id){
    reslist<WORK_ID>::iterator it = mViewIDList.find(id);

    if(it != mViewIDList.end()){
        CView* view = CViewRoot::getView(*it);
        view->detachRenderWork(this);
        mViewIDList.erase(it);
        return true;
    }

    return false;
}

// Returns the proc's first attached view (nullptr when none is attached).
inline CView* CProc::pssGetView() const {
    if (mViewIDList.size() == 0) {
        return nullptr;
    }
    return CView::convertToView(CWorkUtil::getWorkThread(*mViewIDList.begin()));
}

// Client rect for a new child view: the parent view's rect shrunk by `rate`
// around its centre, cascaded by 20px per existing child view. Stripped inline
// (no US symbol); name-guess: pssMakeClientRect. The scale is a parameter:
// retail multiplies size * rate (fmuls conv, rate), the operand order MWCC
// keeps only for a non-literal operand.
inline ml::CRect16 CProc::pssMakeClientRect(f32 rate) const {
    if (mViewIDList.size() == 0) {
        return ml::CRect16(0, 0, 0, 0);
    }

    CView* parentView = pssGetView();
    u32 numChildren = parentView->mChildren.size();
    ml::CPnt16 viewPos = parentView->mFrame.getViewPos();

    int sizeX = parentView->mRectData.mViewSize.x;
    int sizeY = parentView->mRectData.mViewSize.y;
    s16 scaledX = (s16)(sizeX * rate);
    s16 scaledY = (s16)(sizeY * rate);
    s16 anotherX = (scaledX - sizeX) / 2;
    s16 anotherY = (scaledY - sizeY) / 2;
    s16 childOff = (s16)(numChildren * 20);

    s16 growX = anotherX * 2;
    s16 growY = anotherY * 2;
    return ml::CRect16(viewPos.x - anotherX + childOff, viewPos.y - anotherY + childOff,
                       sizeX + growX, sizeY + growY);
}

CView* CProc::pssCreateView(const char* pName, CWorkThread* pThread, int param3){
    ml::FixStr<64> viewName = "(View)";
    viewName += pName;
    CView* view = CView::create(viewName.c_str(), pThread);
    view->wkReplaceHasChild((s16)param3);
    view->attachRenderWork(this);
    mViewIDList.push_back(view->mWorkID);

    CWorkThread* parent = mParent;
    if (parent->mType == THREAD_CPROC) {
        view->setRect(convertToProc(parent)->pssMakeClientRect(0.6f));
    }
    return view;
}

bool CProc::wkStandbyLogin(){
    //Kind of strange that it just calls this function. Maybe there was code here that got stubbed?
    return CWorkThread::wkStandbyLogin();
}

bool CProc::wkStandbyLogout(){
    // Retail inlines detach-all (no separate pssDetachView() symbol in this split).
    for (reslist<WORK_ID>::iterator it = mViewIDList.begin(); it != mViewIDList.end();
         it++) {
        WORK_ID value = *it;
        CView* view = CViewRoot::getView(value);
        view->detachRenderWork(this);
    }
    {
        _reslist_node<WORK_ID>* endNode = mViewIDList.mStartNodePtr;
        _reslist_node<WORK_ID>* curNode = endNode->mNext;

        while (curNode != mViewIDList.mStartNodePtr) {
            _reslist_node<WORK_ID>* oldNode = curNode;
            curNode = curNode->mNext;
            oldNode->mNext = nullptr;
        }

        mViewIDList.mStartNodePtr->mNext = mViewIDList.mStartNodePtr;
        mViewIDList.mStartNodePtr->mPrev = mViewIDList.mStartNodePtr;
    }
    CViewRoot::destroyProc(this);
    return CWorkThread::wkStandbyLogout();
}

