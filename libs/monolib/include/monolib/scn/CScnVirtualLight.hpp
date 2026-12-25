#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/util/reslist.hpp"

class CLight;
class CVirtualLightObj;
class CVirtualLightAmb;
class CVirtualLightDir;
class CLightEnv;
class CScn;
class CScnEnvLgtData;
namespace ml {
struct CVec3;
}
namespace nw4r {
namespace g3d {
class LightObj;
}
}

// The lights the game places in a scene: a list for each slot of CLightEnv, and a pool of point
// lights for effects. The names of the lists are guesses from what the slots light.
class CScnVirtualLight {
public:
    enum { LIGHT_MAX = 128 };

    CScnVirtualLight(CScn* scene);
    virtual ~CScnVirtualLight();

    // Deletes one light, or all of them (NULL).
    void reset(CVirtualLightObj* light);
    void initLights();
    void initLights2();

    void addModelAmbient(const ml::CCol4& color, f32 intensity);
    void addModelLight(const ml::CCol4& color, const ml::CVec3& dir, f32 intensity);
    void addMapAmbientLight(const ml::CCol4& color, f32 intensity);
    void addMapAmbient(const ml::CCol4& color, f32 intensity);
    void addMapLight(const ml::CCol4& color, const ml::CVec3& dir, f32 intensity);
    void addIndoorAmbient(const ml::CCol4& color, f32 intensity);

    CVirtualLightAmb* createAmbient(reslist<CVirtualLightObj*>* list, const ml::CCol4& color, f32 intensity);
    CVirtualLightDir* createDir(reslist<CVirtualLightObj*>* list, const ml::CCol4& color, f32 intensity, f32 angleX,
                                f32 angleY);
    CVirtualLightDir* createDir(reslist<CVirtualLightObj*>* list, const ml::CCol4& color, const ml::CVec3* dir,
                                f32 intensity);

    void setMapAmbient(const ml::CCol4* color, f32 intensity);
    void setIndoorAmbient(const ml::CCol4* color, f32 intensity);
    // Moves mAmbient one step towards the one for indoors or outdoors.
    void blendIndoor(int indoor);

    // Fills the slots of `env`.
    void pushFrame(CLightEnv* env);
    void dispatchNode(CLightEnv* env, reslist<CVirtualLightObj*>::iterator it);
    // Fills the lights of a model at `pos`.
    void update(CScnEnvLgtData* data, const ml::CVec3* pos, int visible, f32 radius);
    f32 getGroundRange() { return mGroundRange; }
    u32 getEnabled() { return mEnabled; }

    // Light of the pool, NULL when there is none left.
    CLight* allocSlot();
    void freeSlot(CLight* light);

    CScn* mScene;                                 // +0x04
    mtl::ALLOC_HANDLE mRegion;                    // +0x08
    reslist<CVirtualLightObj*> mModelLights;      // +0x0C
    reslist<CVirtualLightObj*> mMapLights;        // +0x2C
    reslist<CVirtualLightObj*> mMapAmbientLights; // +0x4C
    reslist<CVirtualLightObj*> mIndoorLights;     // +0x6C
    ml::CCol4 mMapAmbient;                        // +0x8C
    ml::CCol4 mIndoorAmbient;                     // +0x9C
    ml::CCol4 mAmbient;                           // +0xAC blend of the two
    f32 mIndoorRate;                              // +0xBC share of mIndoorAmbient
    CLight* mCLights;                             // +0xC0 the pool
    CLight** mLightSlots;                         // +0xC4 those in use
    nw4r::g3d::LightObj* mLightObjs;              // +0xC8
    u32 mSlotCount;                               // +0xCC
    u8 mEnabled;                                  // +0xD0
    u8 pad_0xD1[3];                               // +0xD1
    f32 mGroundRange;                             // +0xD4 how far below its radius a model looks for the ground
}; // sizeof 0xD8
