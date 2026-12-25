#include "monolib/util.hpp"

CDoubleListNode::CDoubleListNode() {
    CDoubleListNode::Reset();
}

void CDoubleListNode::Reset() {
    mPrev = nullptr;
    mNext = nullptr;
    unk8 = 0;
    unkC = -1;
}

CDoubleListNode* CDoubleListHeader::InsertTop(CDoubleListNode* node) {
    CDoubleListNode* end;
    CDoubleListNode* first;

    if (node != nullptr) {
        end = End();
        
        //No list, create a new one
        if (end == nullptr) {
            mEnd = node;

            //List is circular
            node->SetPrev(node);
            node->SetNext(node);
        }
        //Insert node at top of existing list
        else {
            first = mEnd->GetNext();

            //Fix link
            node->SetNext(first);
            node->SetPrev(end);
            first->SetPrev(node);
            mEnd->SetNext(node);
        }
    }

    return node;
}

CDoubleListNode* CDoubleListHeader::InsertEnd(CDoubleListNode* node) {
    if (node != nullptr) {
        InsertTop(node);
        //List is circular
        mEnd = node;
    }

    return node;
}

CDoubleListNode* CDoubleListHeader::Remove(CDoubleListNode* child) {
    CDoubleListNode* end;

    //Nothing to remove
    if (child == nullptr) {
        return nullptr;
    }

    end = End();

    //List is not empty
    if (end != nullptr) {
        //Only one element
        if (end == end->GetNext()) {
            //Child is not that one element
            if (end != child) {
                //Therefore it is not in this list
                return nullptr;
            }

            //The child was the only element
            mEnd = nullptr;
        }
        //More than one element
        else {
            //Remove link from prev child
            if (child->GetPrev() != nullptr) {
                child->GetPrev()->SetNext(child->GetNext());
            }
            //Remove link from next child
            if (child->GetNext() != nullptr) {
                child->GetNext()->SetPrev(child->GetPrev());
            }

            //Fix end if child was the end
            if (child == mEnd) {
                mEnd = child->GetPrev();
            }
        }
    
        //Isolate child
        child->SetPrev(nullptr);
        child->SetNext(nullptr);
    }

    return child;
}
