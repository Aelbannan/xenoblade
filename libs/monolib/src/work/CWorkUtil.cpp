#include "monolib/work.hpp"
#include "monolib/util.hpp"

CWorkThread* CWorkThread::getWorkThread(const char* name){
    // May be called on a missing child.
    if(this == nullptr){
        return nullptr;
    }

    if(mName == name){
        return this;
    }

    for(reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it){
        CWorkThread* result = (*it)->getWorkThread(name);

        if(result != nullptr && result->mState != THREAD_STATE_SHUTDOWN){
            return result;
        }
    }

    return nullptr;
}

reslist<CWorkThread*>::const_iterator CWorkUtil::getFirstNode(reslist<CWorkThread*>* pList){
    const reslist<CWorkThread*>* list = pList;
    return list->begin();
}

CWorkThread* CWorkUtil::getWorkThread(WORK_ID wid){
    return CWorkThread::getWorkThread(wid);
}

void CWorkUtil::dispTree(const CWorkThread* pThread, int indent){
    if(pThread == nullptr){
        return;
    }

    ml::FixStr<64> text;

    const char* pPad;
    int i;

    i = 0;

    if(indent > 0){
        pPad = " ";

        for(; i < indent; i++){
            text += pPad;
        }
    }

    text += pThread->mName.c_str();

    for(reslist<CWorkThread*>::const_iterator it = pThread->mChildren.begin(); it != pThread->mChildren.end(); it++){
        dispTree(*it, indent + 1);
    }
}

void CWorkUtil::entryWork(CWorkThread* pChild, CWorkThread* pParent, bool prepend){
    if(pChild != nullptr){
        CWorkRoot::entryWork(pChild, pParent, prepend);

        if(pParent != nullptr && pParent->isExiting()){
            pChild->wkSetEvent(CWorkThread::EVT_EXIT);
        }
    }
}
