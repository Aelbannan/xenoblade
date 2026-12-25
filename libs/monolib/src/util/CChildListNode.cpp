#include "monolib/util/CChildListNode.hpp"

CChildListNode::CChildListNode()
    : mParent(nullptr) {
    mChildren.Reset();
}

void CChildListNode::Reset() {
    CDoubleListNode::Reset();
    mParent = nullptr;
    mChildren.Reset();
}
