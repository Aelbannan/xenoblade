#include "kyoshin/cf/CPartsChange.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/util/FixStr.hpp"
#include <string.h>

cf::CPartsChange::CPartsChange() {
    mIsMultiple = 0;
    mModel = nullptr;
    mHasParts = 0;
    memset(mNodes, 0xFF, sizeof(mNodes));
}

cf::CPartsChange::~CPartsChange() {}

const char* sSlotNamePrefix = "_ppp";

// Node of the part, -1 when the model has none. name-guess: findPartNode
static int findPartNode(cf::CPartsChange* parts, int part) {
    if (parts->mModel == nullptr) return -1;
    u32 nodeCount = parts->mModel->getNodeCount();
    ml::FixStr<16> name;
    ml::FixStr<16> number;
    ml::CPathUtil::itoa(number, part, 2);
    name.format("%s%s", sSlotNamePrefix, number.c_str());
    for (u32 node = 0; node < nodeCount; node++) {
        if (strstr(parts->mModel->getNodeName(node), name.c_str()) != nullptr) return node;
    }
    return -1;
}

void cf::CPartsChange::setModel(u8 isMultiple, CScnItemModel* model) {
    if (model == nullptr) return;
    mModel = model;
    mIsMultiple = isMultiple;
    for (u32 part = 0; part < PART_COUNT; part++) {
        int node = findPartNode(this, part);
        if (node >= 0) {
            mNodes[part] = node;
            mHasParts = 1;
        }
    }
    showDefaultPart();
}

void cf::CPartsChange::showDefaultPart() {
    if (mHasParts == 0) return;
    if (mModel == nullptr) return;
    if (mIsMultiple != 0) return;
    int isShown = 0;
    for (u32 part = 0; part < PART_COUNT; part++) {
        u8 node = mNodes[part];
        if (node != 0xFF) {
            if (isShown != 0) {
                mModel->setNodeVisibleAt(node, 0);
            } else if (mModel->isNodeVisibleAt(node) != 0) {
                isShown = 1;
            }
        }
    }
    if (isShown != 0) return;
    for (u32 part = 0; part < PART_COUNT; part++) {
        u8 node = mNodes[part];
        if (node != 0xFF) {
            mModel->setNodeVisibleAt(node, 1);
            return;
        }
    }
}

inline void cf::CPartsChange::hideParts() {
    if (mHasParts != 0 && mModel != nullptr) {
        for (u32 i = 0; i < PART_COUNT; i++) {
            u8 node = mNodes[i];
            if (node != 0xFF) {
                mModel->setNodeVisibleAt(node, 0);
            }
        }
    }
}

// Unless several parts may be shown, all others are hidden, and hiding the part shows the first other one instead.
void cf::CPartsChange::setPartVisible(u32 part, int isVisible) {
    if (mHasParts != 0 && mModel != nullptr) {
        if (mIsMultiple == 0) {
            hideParts();
        }
        u8 node = mNodes[part];
        if (node != 0xFF) {
            mModel->setNodeVisibleAt(node, isVisible);
            if (mIsMultiple != 0) return;
            if (isVisible != 0) return;
            for (u32 i = 0; i < PART_COUNT; i++) {
                u8 otherNode = mNodes[i];
                if (otherNode == 0xFF) continue;
                if (i == part) continue;
                mModel->setNodeVisibleAt(otherNode, 1);
                break;
            }
        }
    }
}
