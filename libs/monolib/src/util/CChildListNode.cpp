#include "monolib/util/CChildListNode.hpp"

CChildListNode::CChildListNode()
    : mParent(NULL) {
    mChildren.Reset();
}

void CChildListNode::Reset() {
    CDoubleListNode::Reset();
    mParent = NULL;
    mChildren.Reset();
}
