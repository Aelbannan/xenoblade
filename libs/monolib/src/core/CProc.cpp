#include "monolib/work.hpp"
#include "monolib/core.hpp"
#include "monolib/util.hpp"

// pssCreateView's FixStr name is a plain string literal; MWCC pools it as
// the TU's 7-byte rodata string entry. Retail has the same pooled entry,
// and a named const definition would land in .sdata2 instead of .rodata,
// so the natural literal is the faithful source shape.

CProc::CProc(const char* pName, CWorkThread* pParent, s16 capacity) :
CWorkThread(pName, pParent, capacity),
mParentViewID(mtl::INVALID_HANDLE),
mViewOrder(2){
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

//Returns the first attached view, or null if there is none
inline CView* CProc::pssGetView() {
    if (mViewIDList.size() == 0) {
        return nullptr;
    }
    return CView::convertToView(CWorkUtil::getWorkThread(*mViewIDList.begin()));
}

inline CView* CProc::pssGetView() const {
    if (mViewIDList.size() == 0) {
        return nullptr;
    }
    return CView::convertToView(CWorkUtil::getWorkThread(*mViewIDList.begin()));
}

void CProc::pssSetFocus(){
    CView* view = pssGetView();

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


//Rect for a new child of this proc's view: the view's rect scaled around its centre,
//moved by 20 pixels for each child the view already has
inline ml::CRect16 CProc::pssMakeClientRect(float scale) const {
    if (mViewIDList.size() == 0) {
        return ml::CRect16(0, 0, 0, 0);
    }

    CView* view = pssGetView();
    u32 numChildren = view->mChildren.size();
    ml::CRect16 rect(view->mFrame.getViewPos(), view->mRectData.mViewSize);

    s16 growX = ((s16)(rect.mSize.x * scale) - rect.mSize.x) / 2;
    s16 growY = ((s16)(rect.mSize.y * scale) - rect.mSize.y) / 2;
    rect.mPos.x -= growX;
    rect.mPos.y -= growY;
    rect.mSize.x += (s16)(growX * 2);
    rect.mSize.y += (s16)(growY * 2);

    rect.mPos.x += numChildren * 20;
    rect.mPos.y += numChildren * 20;
    return ml::CRect16(rect.mPos.x, rect.mPos.y, rect.mSize.x, rect.mSize.y);
}

inline void CProc::pssAttachView(CView* view) {
    view->attachRenderWork(this);
    WORK_ID id = view->mWorkID;
    mViewIDList.push_back(id);
}

CView* CProc::pssCreateView(const char* pName, CWorkThread* pThread, int childCapacity){
    ml::FixStr<64> viewName = "(View)";
    viewName += pName;
    CView* view = CView::create(viewName.c_str(), pThread);
    view->wkReplaceHasChild((s16)childCapacity);
    pssAttachView(view);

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

