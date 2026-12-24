#include "monolib/work.hpp"
#include "monolib/util.hpp"

CWorkThread* CWorkThread::getWorkThread(const char* name){
    // Retail tolerates a null `this` (checks r3 before any member access).
    if(this == NULL){
        return NULL;
    }

    if(mName == name){
        return this;
    }

    // Head pointer is re-read from the member every iteration (retail reloads
    // it at 0x60(this) since the recursive call may invalidate caches).
    for(_reslist_node<CWorkThread*>* node = mChildren.mStartNodePtr->mNext;
        node != mChildren.mStartNodePtr; node = node->mNext){
        CWorkThread* result = node->mItem->getWorkThread(name);

        if(result != NULL && result->mState != THREAD_STATE_SHUTDOWN){
            return result;
        }
    }

    return NULL;
}

UnkStruct_80438AF0_3* CWorkUtil::getData(UnkStruct_80438AF0* pData){
    return pData->unk4->unk0;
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

        if(pParent != nullptr && pParent->isNoEvent()){
            pChild->wkSetEvent(CWorkThread::EVT_NONE);
        }
    }
}
