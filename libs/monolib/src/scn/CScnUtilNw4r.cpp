// Walks over the node tree of a model.

#include "nw4r_g3d.mch"
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// name-guess: nothing calls it, only its constant is left in the game.
float TexManZeroFloat() { return 0.0f; }

void growNodeBounds(nw4r::g3d::ScnMdl* mdl,
                       nw4r::g3d::ResNode* pNode,
                       ml::CVec3* pMin, ml::CVec3* pMax);
nw4r::g3d::ResNode getNodeSibling(nw4r::g3d::ResNode* node);
nw4r::g3d::ResNode getNodeChild(nw4r::g3d::ResNode* node);

// name-guess
static inline ml::CMat34& NodeWorldMtx(nw4r::g3d::ScnMdl* mdl, const nw4r::g3d::ResNode& node) {
    return ((ml::CMat34*)mdl->GetWldMtxArray())[node.GetMtxID()];
}

// Grows the box to hold the node, its siblings and all their children. The root alone does not count.
void growNodeBounds(nw4r::g3d::ScnMdl* mdl, nw4r::g3d::ResNode* pNode,
                       ml::CVec3* pMin, ml::CVec3* pMax) {
    if (pNode->IsValid() && pNode->GetParentNode().IsValid()) {
        nw4r::g3d::ResNode parent = pNode->GetParentNode();
        ml::CMat34& parentMtx = NodeWorldMtx(mdl, parent);
        ml::CMat34& nodeMtx = NodeWorldMtx(mdl, *pNode);
        if (pMin->x > parentMtx.getTranslation().x) pMin->x = parentMtx.getTranslation().x;
        if (pMin->y > parentMtx.getTranslation().y) pMin->y = parentMtx.getTranslation().y;
        if (pMin->z > parentMtx.getTranslation().z) pMin->z = parentMtx.getTranslation().z;
        if (pMin->x > nodeMtx.getTranslation().x) pMin->x = nodeMtx.getTranslation().x;
        if (pMin->y > nodeMtx.getTranslation().y) pMin->y = nodeMtx.getTranslation().y;
        if (pMin->z > nodeMtx.getTranslation().z) pMin->z = nodeMtx.getTranslation().z;
        if (pMax->x < parentMtx.getTranslation().x) pMax->x = parentMtx.getTranslation().x;
        if (pMax->y < parentMtx.getTranslation().y) pMax->y = parentMtx.getTranslation().y;
        if (pMax->z < parentMtx.getTranslation().z) pMax->z = parentMtx.getTranslation().z;
        if (pMax->x < nodeMtx.getTranslation().x) pMax->x = nodeMtx.getTranslation().x;
        if (pMax->y < nodeMtx.getTranslation().y) pMax->y = nodeMtx.getTranslation().y;
        if (pMax->z < nodeMtx.getTranslation().z) pMax->z = nodeMtx.getTranslation().z;
    }
    if (pNode->IsValid()) {
        nw4r::g3d::ResNode sib = getNodeSibling(pNode);
        growNodeBounds(mdl, &sib, pMin, pMax);
        nw4r::g3d::ResNode child = getNodeChild(pNode);
        growNodeBounds(mdl, &child, pMin, pMax);
    }
}

nw4r::g3d::ResNode getNodeSibling(nw4r::g3d::ResNode* node) {
    return node->GetNextSibling();
}

nw4r::g3d::ResNode getNodeChild(nw4r::g3d::ResNode* node) {
    return node->GetChildNode();
}

int getModelNodeBounds(CScnItemModelNw4r* model, ml::CVec3* pMin, ml::CVec3* pMax) {
    nw4r::g3d::ResMdl mdl = nw4r::g3d::ResMdl(model->mResMdl);
    if (mdl.GetResNode(0).IsValid() == false) {
        return 0;
    }
    pMin->x = 1000000.0f;
    pMin->y = 1000000.0f;
    pMin->z = 1000000.0f;
    pMax->x = -1000000.0f;
    pMax->y = -1000000.0f;
    pMax->z = -1000000.0f;
    nw4r::g3d::ScnMdl* scnMdl = model->mScnMdl;
    nw4r::g3d::ResNode node = mdl.GetResNode(0);
    growNodeBounds(scnMdl, &node, pMin, pMax);
    return 1;
}

nw4r::g3d::ResNode findModelNode(CScnItemModelNw4r* model, const char* name) {
    nw4r::g3d::ResMdl mdl = nw4r::g3d::ResMdl(model->mResMdl);
    return mdl.GetResNode(name);
}

void countBoundedNodes(nw4r::g3d::ResNode node, int* pCounter) {
    if (node.IsValid()) {
        const nw4r::g3d::ResNode& c = node;
        if (0.0f != c.ref().volume_min.x || 0.0f != c.ref().volume_min.y ||
            0.0f != c.ref().volume_min.z || 0.0f != c.ref().volume_max.x ||
            0.0f != c.ref().volume_max.y || 0.0f != c.ref().volume_max.z) {
            (*pCounter)++;
        }
        countBoundedNodes(getNodeSibling(&node), pCounter);
        countBoundedNodes(getNodeChild(&node), pCounter);
    }
}

int countModelNodes(nw4r::g3d::ResNode node) {
    int counter = 0;
    countBoundedNodes(node, &counter);
    return counter;
}

void collectModelNodes(nw4r::g3d::ResNode node, resvector<u32>* pList) {
    if (node.IsValid()) {
        const nw4r::g3d::ResNode& c = node;
        if (0.0f != c.ref().volume_min.x || 0.0f != c.ref().volume_min.y ||
            0.0f != c.ref().volume_min.z || 0.0f != c.ref().volume_max.x ||
            0.0f != c.ref().volume_max.y || 0.0f != c.ref().volume_max.z) {
            pList->push_back(c.GetID());
        }
        collectModelNodes(getNodeSibling(&node), pList);
        collectModelNodes(getNodeChild(&node), pList);
    }
}
