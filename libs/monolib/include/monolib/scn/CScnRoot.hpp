#pragma once

#include <types.h>

class CScn;
class IScnRender;
class IScnRenderPair;
class CScnBloomView;
class CScnItemCamera;
class CScnItemModel;
struct ScnInitParam;

// Scene-root base (size 0xC). Polymorphic: __vt__8CScnRoot (CScnRoot.cpp
// .data) = [rtti, 0, dtor, 7 pure slots, getGroupHandle, getBaseHandle,
// getAllocHandle, pure getBloom]; the three handle getters default to an
// invalid handle. (getBloom must live here: CScnRootNw4r's table has it at
// +0x34 ahead of the IScnObjCallback secondary table, where MWCC would
// append a newly introduced virtual instead.)
// CScnRootNw4r (CScnRootNw4r.hpp) is the only concrete implementation.
class CScnRoot {
public:
    CScnRoot(CScn* scn);
    virtual ~CScnRoot();
    virtual void unqueueModel(CScnItemModel* model) = 0;     // +0x0C
    virtual void ApplyCamera(CScnItemCamera* cam) = 0;  // +0x10
    virtual void UpdateFrame() = 0;                     // +0x14
    virtual void DrawFrame() = 0;                       // +0x18
    virtual void AttachQueued() = 0;                    // +0x1C
    virtual void AddPair(IScnRenderPair* cb, u32 frame) = 0;    // +0x20
    virtual void RemovePair(IScnRenderPair* cb, s32 frame) = 0; // +0x24
    virtual u32 getGroupHandle();                       // +0x28
    virtual u32 getBaseHandle();                        // +0x2C
    virtual u32 getAllocHandle();                       // +0x30
    virtual CScnBloomView* getBloom() = 0;                  // +0x34

    CScn* mpScn;        // 0x04 owning scene
    u32 mAttachCount;   // 0x08 camera children attached to the scn groups
};

// Creates the scene root of a scene, a CScnRootNw4r (CScnRoot.cpp).
CScnRoot* createScnRootNw4r(CScn* scn, u32 allocHandle, const ScnInitParam* param);
