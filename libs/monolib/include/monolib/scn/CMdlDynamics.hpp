#pragma once

// Owner header for monolib/src/scn/CMdlDynamics.cpp. CScnItemModelNw4r
// embeds a CMdlDynamics at +0x17A0.
#include <types.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/util/resvector.hpp"

class CScnItemModelNw4r;
// Element, chain and shape records walked by the solver (defined in CMdlDynamics.cpp).
struct CMdlDynElem;
class CMdlDynList;
struct CMdlDynShape;

class CMdlDynamics {
public:
    CMdlDynamics();
    virtual ~CMdlDynamics();

    // Setup: collect the model's shapes, then build the chains.
    void buildLists(CScnItemModelNw4r* model);
    void scanShapes();
    void buildElem(CMdlDynList* chain, u32 nodeId);
    CMdlDynElem* findElem(u32 nodeId);
    void freeAll();

    void markAllDynamic();
    void addVecAll(const ml::CVec3& offset);
    void updateAnimSpeed();

    // Per-frame simulation over the model's world matrices.
    void update(ml::CMat34* matrices);
    void clampToBounds(ml::CVec3& angles, CMdlDynElem* elem);
    void solveElem(CMdlDynElem* elem, ml::CMat34* matrices);
    void solveBall(CMdlDynElem* elem, CMdlDynShape* shape, ml::CMat34* matrices);
    void solvePlane(CMdlDynElem* elem, CMdlDynShape* shape, ml::CMat34* matrices);
    void solveCylinder(CMdlDynElem* elem, CMdlDynShape* shape, ml::CMat34* matrices);
    bool pushSphere(ml::CVec3& pos, ml::CVec3& push, const CMdlDynShape* shape, ml::CMat34* matrices);
    bool pushPlane(ml::CVec3& pos, ml::CVec3& push, const CMdlDynShape* shape, ml::CMat34* matrices);
    bool pushPole(ml::CVec3& pos, ml::CVec3& push, const CMdlDynShape* shape, ml::CMat34* matrices);
    void solvePair(CMdlDynElem* elem, CMdlDynElem* other, ml::CMat34* matrices);
    void solveBall(CMdlDynElem* elem, CMdlDynElem* other, CMdlDynShape* shape, ml::CMat34* matrices);
    void solvePlane(CMdlDynElem* elem, CMdlDynElem* other, CMdlDynShape* shape, ml::CMat34* matrices);
    void solveCylinder(CMdlDynElem* elem, CMdlDynElem* other, CMdlDynShape* shape, ml::CMat34* matrices);
    void Dyn_SolveContacts(ml::CMat34* matrices);

    // 0x0: vtable
    CScnItemModelNw4r* mModel;        // 0x4 owning model
    resvector<CMdlDynList*> mChains;  // 0x8
    resvector<CMdlDynShape> mShapes;  // 0x18
};
