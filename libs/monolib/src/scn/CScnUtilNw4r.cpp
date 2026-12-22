// Decompiled for monolib/src/scn/CScnUtilNw4r
//
// NW4R g3d ResNode/ResMdl tree-walking helpers: world-space bounding-box
// accumulation, node lookup, subtree counting, and node-id collection.

#include "nw4r_g3d.mch"
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// Retail TU-local .sdata2 pool starts with 0.0f: an earlier TU helper
// (dead-stripped at link) registered it before the clamp literals.
float TexManZeroFloat() { return 0.0f; }

void TexMan_ClampBoxes(nw4r::g3d::ScnMdl* mdl,
                       nw4r::g3d::ResNode* pNode,
                       ml::CVec3* pMin, ml::CVec3* pMax);
nw4r::g3d::ResNode TexMan_NodeFromNode_090C(nw4r::g3d::ResNode* node);
nw4r::g3d::ResNode TexMan_NodeFromMdl_09A8(nw4r::g3d::ResNode* node);

// name-guess: the node's world matrix (the model's world-matrix array indexed
// by the node's mtxID), read through monolib's matrix type.
static inline ml::CMat34& NodeWorldMtx(nw4r::g3d::ScnMdl* mdl, const nw4r::g3d::ResNode& node) {
    return ((ml::CMat34*)mdl->GetWldMtxArray())[node.GetMtxID()];
}

// Walk the node tree from pNode, growing the [pMin, pMax] box by the world
// translation of every node that has a parent (and of that parent).
void TexMan_ClampBoxes(nw4r::g3d::ScnMdl* mdl, nw4r::g3d::ResNode* pNode,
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
        nw4r::g3d::ResNode sib = TexMan_NodeFromNode_090C(pNode);
        TexMan_ClampBoxes(mdl, &sib, pMin, pMax);
        nw4r::g3d::ResNode child = TexMan_NodeFromMdl_09A8(pNode);
        TexMan_ClampBoxes(mdl, &child, pMin, pMax);
    }
}

// Resolve a ResNode's next sibling (offset field at 0x64) with the nw4r
// null/alignment asserts.
nw4r::g3d::ResNode TexMan_NodeFromNode_090C(nw4r::g3d::ResNode* node) {
    return node->GetNextSibling();
}

// Resolve a ResMdl's node dictionary (offset field at 0x60) to a ResNode,
// with the nw4r null/alignment asserts.
nw4r::g3d::ResNode TexMan_NodeFromMdl_09A8(nw4r::g3d::ResNode* node) {
    return node->GetChildNode();
}

// Initialize the position/scale defaults and clamp them against the model's
// node boxes.
extern "C" int TexMan_GetDefaultXf_0A44(CScnItemModelNw4r* model, ml::CVec3* pos,
                                        ml::CVec3* scale) {
    nw4r::g3d::ResMdl mdl = nw4r::g3d::ResMdl(model->field_0x146C);
    if (mdl.GetResNode(0).IsValid() == false) {
        return 0;
    }
    pos->x = 1000000.0f;
    pos->y = 1000000.0f;
    pos->z = 1000000.0f;
    scale->x = (-1000000.0f);
    scale->y = (-1000000.0f);
    scale->z = (-1000000.0f);
    nw4r::g3d::ScnMdl* scnMdl = model->field_0x147C;
    nw4r::g3d::ResNode node = mdl.GetResNode(0);
    TexMan_ClampBoxes(scnMdl, &node, pos, scale);
    return 1;
}

extern "C" nw4r::g3d::ResNode TexMan_FindNode_0AF4(CScnItemModelNw4r* model, const char* name) {
    nw4r::g3d::ResMdl mdl = nw4r::g3d::ResMdl(model->field_0x146C);
    return mdl.GetResNode(name);
}

// Count every node with a non-degenerate bounding volume in the subtree.
void TexMan_CountSubtreeNodes(nw4r::g3d::ResNode node, int* pCounter) {
    if (node.IsValid()) {
        const nw4r::g3d::ResNode& c = node;
        if (0.0f != c.ref().volume_min.x || 0.0f != c.ref().volume_min.y ||
            0.0f != c.ref().volume_min.z || 0.0f != c.ref().volume_max.x ||
            0.0f != c.ref().volume_max.y || 0.0f != c.ref().volume_max.z) {
            (*pCounter)++;
        }
        TexMan_CountSubtreeNodes(TexMan_NodeFromNode_090C(&node), pCounter);
        TexMan_CountSubtreeNodes(TexMan_NodeFromMdl_09A8(&node), pCounter);
    }
}

int TexMan_CountRootNodes(nw4r::g3d::ResNode* pNode) {
    int counter = 0;
    TexMan_CountSubtreeNodes(*pNode, &counter);
    return counter;
}

extern "C" void TexMan_CollectNodeIds(nw4r::g3d::ResNode node, CScnItemModelNw4rNodeIdList* pList) {
    if (node.IsValid()) {
        const nw4r::g3d::ResNode& c = node;
        if (0.0f != c.ref().volume_min.x || 0.0f != c.ref().volume_min.y ||
            0.0f != c.ref().volume_min.z || 0.0f != c.ref().volume_max.x ||
            0.0f != c.ref().volume_max.y || 0.0f != c.ref().volume_max.z) {
            pList->array[pList->count++] = c.GetID();
        }
        TexMan_CollectNodeIds(TexMan_NodeFromNode_090C(&node), pList);
        TexMan_CollectNodeIds(TexMan_NodeFromMdl_09A8(&node), pList);
    }
}
