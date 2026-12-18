// Decompiled for monolib/src/scn/CScnUtilNw4r
//
// NW4R g3d ResNode/ResMdl tree-walking helpers: world-space bounding-box
// accumulation, node lookup, subtree counting, and node-id collection.

#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"

// Retail TU-local .sdata2 pool starts with 0.0f: an earlier TU helper
// (dead-stripped at link) registered it before the clamp literals.
float TexManZeroFloat() { return 0.0f; }

// Node-id collection list used by the node-tree walk (array at 0x0, count
// at 0x4).
struct CScnTexWorkManNodeIdList {
    u32* array;  // 0x0
    u32 count;   // 0x4
};

// Model/node-matrix view passed to the node-tree helpers (mangled name in
// symbols.txt uses CScnTexWorkMan).
struct CScnTexWorkMan {
    u8 field_0x0[0xec];
    /* 0xec */ ml::CMat34* mEntries; // per-node world matrices (indexed by mtxID)
    u8 field_0xf0[0x146c - 0xf0];
    /* 0x146c */ nw4r::g3d::ResMdlData* mResMdl1;
    u8 field_0x1470[0x147c - 0x1470];
    /* 0x147c */ CScnTexWorkMan* field_0x147c;
};

void TexMan_ClampBoxes(CScnTexWorkMan* work,
                       nw4r::g3d::ResNode* pNode,
                       ml::CVec3* pMin, ml::CVec3* pMax);
nw4r::g3d::ResNode TexMan_NodeFromNode_090C(nw4r::g3d::ResNode* node);
nw4r::g3d::ResNode TexMan_NodeFromMdl_09A8(nw4r::g3d::ResNode* node);

// name-guess: the node's world matrix (entry table indexed by the node's mtxID).
static inline ml::CMat34& NodeWorldMtx(CScnTexWorkMan* work, const nw4r::g3d::ResNode& node) {
    return work->mEntries[node.GetMtxID()];
}

// Walk the node tree from pNode, growing the [pMin, pMax] box by the world
// translation of every node that has a parent (and of that parent).
void TexMan_ClampBoxes(CScnTexWorkMan* work, nw4r::g3d::ResNode* pNode,
                       ml::CVec3* pMin, ml::CVec3* pMax) {
    if (pNode->IsValid() && pNode->GetParentNode().IsValid()) {
        nw4r::g3d::ResNode parent = pNode->GetParentNode();
        ml::CMat34& parentMtx = NodeWorldMtx(work, parent);
        ml::CMat34& nodeMtx = NodeWorldMtx(work, *pNode);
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
        TexMan_ClampBoxes(work, &sib, pMin, pMax);
        nw4r::g3d::ResNode child = TexMan_NodeFromMdl_09A8(pNode);
        TexMan_ClampBoxes(work, &child, pMin, pMax);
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
extern "C" int TexMan_GetDefaultXf_0A44(CScnTexWorkMan* texWork, ml::CVec3* pos,
                                        ml::CVec3* scale) {
    nw4r::g3d::ResMdl mdl = nw4r::g3d::ResMdl(texWork->mResMdl1);
    if (mdl.GetResNode(0).IsValid() == false) {
        return 0;
    }
    pos->x = 1000000.0f;
    pos->y = 1000000.0f;
    pos->z = 1000000.0f;
    scale->x = (-1000000.0f);
    scale->y = (-1000000.0f);
    scale->z = (-1000000.0f);
    CScnTexWorkMan* work = texWork->field_0x147c;
    nw4r::g3d::ResNode node = mdl.GetResNode(0);
    TexMan_ClampBoxes(work, &node, pos, scale);
    return 1;
}

extern "C" nw4r::g3d::ResNode TexMan_FindNode_0AF4(CScnTexWorkMan* work, const char* name) {
    nw4r::g3d::ResMdl mdl = nw4r::g3d::ResMdl(work->mResMdl1);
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

extern "C" void TexMan_CollectNodeIds(nw4r::g3d::ResNode node, CScnTexWorkManNodeIdList* pList) {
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
