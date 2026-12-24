// Like CScnFilterMan, this file was built with inlining off.

#include <harness_catalog.h>
#include "libs/monolib/src/scn/CScnVirtualLight.hpp"
#include "monolib/util/MemManager.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "libs/monolib/src/scn/CScnFilterMan.hpp"
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include "monolib/math/CVec4.hpp"
#include <new>

CScnVirtualLight::CScnVirtualLight(CScn* scene)
    : mScene(scene), value08(mtl::INVALID_HANDLE), enabled(1), valueD4(5.0f) {
    this->value08 = mtl::MemManager::create(scene->getRoot()->getBaseHandle(), 0x10000, "VLGT Mem");
    res_0C.reserve(this->value08, 8);
    res_2C.reserve(this->value08, 8);
    res_4C.reserve(this->value08, 8);
    res_6C.reserve(this->value08, 2);
    this->mCLights = new (this->value08) CLight[0x80];
    this->mLightObjs = new (this->value08) nw4r::g3d::LightObj[0x80];
    int i = 0;
    do {
        this->mCLights[i].setObj(&this->mLightObjs[i]);
        i++;
    } while (i < 0x80);
    this->mLightSlots = (CLight**)mtl::MemManager::allocate_head(this->value08, 0x200, 4);
    initLights();
}

// Destroy the scene light manager: reset, destroy the four reslists, free the
// CLight/LightObj arrays and the slot allocation and erase the region; the
// reslist members are then destroyed in reverse order. The virtual dtor
// supplies the deleting epilogue (flag > 0 -> __dl__FPv).
CScnVirtualLight::~CScnVirtualLight() {
    reset(NULL);
    res_0C.destroy();
    res_4C.destroy();
    res_2C.destroy();
    res_6C.destroy();
    if (mCLights != nullptr) {
        delete[] mCLights;
        mCLights = nullptr;
    }
    if (mLightObjs != nullptr) {
        delete[] mLightObjs;
        mLightObjs = nullptr;
    }
    mtl::MemManager::deallocate(mLightSlots);
    mtl::MemManager::erase(value08);
}

// Scene-light reset. A null light destroys every light object held by the
// four reslists, clears each ring, zeroes the pool bound count and the
// 128-slot handle array. A non-null light is looked up in the four reslists
// in order; the first list holding it deletes and erases it.
void CScnVirtualLight::reset(CVirtualLightObj* light) {
    if (light == NULL) {
        for (reslist<CVirtualLightObj*>::iterator it = res_0C.begin(); it != res_0C.end(); ++it) {
            if (*it != NULL) {
                delete *it;
                *it = NULL;
            }
        }
        res_0C.clear();
        for (reslist<CVirtualLightObj*>::iterator it = res_2C.begin(); it != res_2C.end(); ++it) {
            if (*it != NULL) {
                delete *it;
                *it = NULL;
            }
        }
        res_2C.clear();
        for (reslist<CVirtualLightObj*>::iterator it = res_4C.begin(); it != res_4C.end(); ++it) {
            if (*it != NULL) {
                delete *it;
                *it = NULL;
            }
        }
        res_4C.clear();
        for (reslist<CVirtualLightObj*>::iterator it = res_6C.begin(); it != res_6C.end(); ++it) {
            if (*it != NULL) {
                delete *it;
                *it = NULL;
            }
        }
        res_6C.clear();

        mSlotCount = 0;
        memset(mLightSlots, 0, 0x200);
        return;
    }

    reslist<CVirtualLightObj*>::iterator found = std::find(res_0C.begin(), res_0C.end(), light);
    if (found != res_0C.end()) {
        if (*found != NULL) {
            delete *found;
            *found = NULL;
        }
        res_0C.erase(found);
        return;
    }

    found = std::find(res_2C.begin(), res_2C.end(), light);
    if (found != res_2C.end()) {
        if (*found != NULL) {
            delete *found;
            *found = NULL;
        }
        res_2C.erase(found);
        return;
    }

    found = std::find(res_4C.begin(), res_4C.end(), light);
    if (found != res_4C.end()) {
        if (*found != NULL) {
            delete *found;
            *found = NULL;
        }
        res_4C.erase(found);
        return;
    }

    found = std::find(res_6C.begin(), res_6C.end(), light);
    if (found != res_6C.end()) {
        if (*found != NULL) {
            delete *found;
            *found = NULL;
        }
        res_6C.erase(found);
        return;
    }
}

// Default lights: one ambient and one directional set.
void CScnVirtualLight::initLights() {
    reset(NULL);
    addAmb0C(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  1.0f);
    addDir0C(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  ml::CVec3(-4.0f, 4.0f, -4.0f), 1.0f);
    addDir0C(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  ml::CVec3(4.0f, 4.0f, 4.0f), 1.0f);
    addDir0C(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  ml::CVec3(4.0f, 4.0f, 4.0f), 1.0f);
    addDir0C(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  ml::CVec3(4.0f, 4.0f, 4.0f), 1.0f);
    addDir0C(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  ml::CVec3(4.0f, 4.0f, 4.0f), 1.0f);
    addAmb4C(sVlBlendVec, 1.0f);
    addAmb2C(sVlBlendVec, 1.0f);
    addDir2C(ml::CCol4(0.4000000059604645f, 0.34117648005485535f,
                            0.29411765933036804f, 1.0f),
                  ml::CVec3(-3.0f, 5.0f, -3.0f),
                  1.0f);
    addAmb6C(sVlBlendVec, 1.0f);
    field_0x8C = field_0x9C = field_0xAC = ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f);
    field_0xBC = 0.0f;
}

void CScnVirtualLight::addAmb0C(const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(this, &res_0C, arg, val);
}

void CScnVirtualLight::addDir0C(const ml::CCol4& arg, const ml::CVec3& val, f32 value) {
    scnVlDirFromVec(this, &res_0C, arg, &val, value);
}

void CScnVirtualLight::addAmb4C(const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(this, &res_4C, arg, val);
}

void CScnVirtualLight::addAmb2C(const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(this, &res_2C, arg, val);
}

void CScnVirtualLight::addDir2C(const ml::CCol4& arg, const ml::CVec3& val, f32 value) {
    scnVlDirFromVec(this, &res_2C, arg, &val, value);
}

void CScnVirtualLight::addAmb6C(const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(this, &res_6C, arg, val);
}

// Default lights with five directional ones.
void CScnVirtualLight::initLights2() {

    reset(NULL);
    addAmb0C(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  1.0f);
    addDir0C(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             ml::CVec3(-0.578272f, 0.575502f, -0.578272f) * 4.0f,
             1.0f);
    addDir0C(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             ml::CVec3(0.577489f, 0.577074f, 0.577489f) * 4.0f,
             1.0f);
    addDir0C(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             ml::CVec3(-0.56259f, 0.556509f, 0.611383f) * 4.0f,
             1.0f);
    addDir0C(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             ml::CVec3(0.554256f, 0.578181f, -0.598755f) * 4.0f,
             1.0f);
    addDir0C(ml::CCol4(0.1f, 0.1f, 0.1f, 1.0f),
             ml::CVec3(0.001649f, -0.8954f, 0.445259f) * 4.0f,
             1.0f);
    addAmb4C(sVlBlendVec, 1.0f);
    addAmb2C(sVlBlendVec, 1.0f);
    addDir2C(ml::CCol4(0.4000000059604645f, 0.34117648005485535f,
                            0.29411765933036804f, 1.0f),
                  ml::CVec3(-3.0f, 5.0f, -3.0f),
                  1.0f);
    // Fresh address expression for the tail call keeps the label web short.
    addAmb6C(sVlBlendVec, 1.0f);
    field_0x8C = field_0x9C = field_0xAC = ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f);
    field_0xBC = 0.0f;
}

// Adds an ambient light to `list`.
extern "C" CVirtualLightAmb* scnVlCreateAmb(CScnVirtualLight* lightMgr, reslist<CVirtualLightObj*>* list,
                                           const ml::CCol4& data, f32 val) {
    CVirtualLightAmb* ptr;
    ptr = new (lightMgr->value08) CVirtualLightAmb;
    list->push_back(ptr);
    ptr->setColor(data);
    ptr->setIntensity(val);
    return ptr;
}

// Adds a directional light to `list`.
CVirtualLightDir* CScnVirtualLight::createDir(reslist<CVirtualLightObj*>* list, const ml::CCol4& data,
                                             f32 val1, f32 val2, f32 val3) {
    CVirtualLightDir* ptr;
    ptr = new (value08) CVirtualLightDir;
    list->push_back(ptr);
    ptr->setColor(data);
    ptr->setIntensity(val1);
    VirtLight_SetPair(ptr, val2, val3);
    return ptr;
}

// Adds a directional light that shines along `val`; its angles are taken from the vector.
extern "C" CVirtualLightDir* scnVlDirFromVec(CScnVirtualLight* lightMgr, reslist<CVirtualLightObj*>* list,
                                            const ml::CCol4& data, const ml::CVec3* val, f32 value) {
    f32 t1 = ml::math::radToDeg(-ml::math::atan2Rad(-val->x, val->z));
    f32 len = ml::math::sqrt(val->x * val->x + val->z * val->z);
    f32 t2 = ml::math::radToDeg(ml::math::atan2Rad(-val->y, len));
    return lightMgr->createDir(list, data, value, t1, t2);
}

// Sibling of CScnVirtualLight::applyDir6C over the +0x4C reslist: applies `value`/`src` to
// every armed dir light, then stores the scaled vec4 into the +0x8C blend
// target and copies that into the +0xAC blend-current field.
void CScnVirtualLight::applyDir4C(const ml::CCol4* src, f32 value) {
    for (reslist<CVirtualLightObj*>::const_iterator it = res_4C.begin(); it != res_4C.end(); ++it) {
        if ((*it)->getType() == 1) {
            (*it)->setColor(*src);
            (*it)->setIntensity(value);
        }
    }
    field_0x8C = *src * value;
    field_0xAC = field_0x8C;
}

// Sets value and colour of every enabled directional light.
void CScnVirtualLight::applyDir6C(const ml::CCol4* src, f32 value) {
    for (reslist<CVirtualLightObj*>::const_iterator it = res_6C.begin(); it != res_6C.end(); ++it) {
        if ((*it)->getType() == 1) {
            (*it)->setColor(*src);
            (*it)->setIntensity(value);
        }
    }
    field_0x9C = *src * value;
}

// Hands this frame's lights to `env`: the light lists by slot, then the point lights near it.
void CScnVirtualLight::pushFrame(CLightEnv* env) {
    u32 slotFields[4];   // env mSlotFields (sp+0x68)
    u32 slotCounts[4];   // env mSlotCounts (sp+0x58)
    CLight* slotPtrs[4]; // env mSlotPtrs (sp+0x48)
    // AA74 is the 0.9f literal at its single use site
    f32 range;           // light range returned by scnVlGetRange

    if (mScene->getLgtCtrl()->isSinkBit1()) {
        mScene->getLgtCtrl()->dispatchEnv(env);
    } else {
        env->selectSlot(0);
        for (reslist<CVirtualLightObj*>::iterator it = res_0C.begin(); it != res_0C.end(); ++it) {
            dispatchNode(env, it);
        }
        env->resetSlotIndex();
        env->selectSlot(1);
        for (reslist<CVirtualLightObj*>::iterator it = res_4C.begin(); it != res_4C.end(); ++it) {
            dispatchNode(env, it);
        }
        env->resetSlotIndex();
        env->selectSlot(2);
        for (reslist<CVirtualLightObj*>::iterator it = res_2C.begin(); it != res_2C.end(); ++it) {
            dispatchNode(env, it);
        }
        env->resetSlotIndex();
        env->selectSlot(3);
        for (reslist<CVirtualLightObj*>::iterator it = res_6C.begin(); it != res_6C.end(); ++it) {
            dispatchNode(env, it);
        }
        env->resetSlotIndex();
    }
    if (mSlotCount != 0) {
        u32* p58;
        u32* p68;
        CLight** p48;
        CScnItemCamera* cam = scnVlGetCamera(scnVlGetVal68(mScene));
        slotFields[0] = scnVlGetSlotFld(env, 0);
        slotFields[1] = scnVlGetSlotFld(env, 1);
        slotFields[2] = scnVlGetSlotFld(env, 2);
        slotFields[3] = scnVlGetSlotFld(env, 3);
        slotCounts[0] = scnVlGetSlotCnt(env, 0);
        slotCounts[1] = scnVlGetSlotCnt(env, 1);
        slotCounts[2] = scnVlGetSlotCnt(env, 2);
        slotCounts[3] = scnVlGetSlotCnt(env, 3);
        slotPtrs[0] = scnVlGetSlotPtr(env, 0);
        slotPtrs[1] = scnVlGetSlotPtr(env, 1);
        slotPtrs[2] = scnVlGetSlotPtr(env, 2);
        slotPtrs[3] = scnVlGetSlotPtr(env, 3);
        int slotCount = 0;
        // AA74 literal is used directly at its single use site
        int j = 0;
        for (;;) {
            if (mLightSlots[j] != 0) {
                if (scnVlTestArmed(mLightSlots[j]) != 0) {
                    p58 = &slotCounts[0];
                    p68 = &slotFields[0];
                    p48 = &slotPtrs[0];
                    for (int i = 0; i < 4; i++) {
                        if ((s32)*p68 < (s32)*p58) {
                            if (scnVlTestFlags(mLightSlots[j],
                                              1u << i) != 0) {
                                ml::CVec3 v38;
                                ml::CVec3* camPos = scnVlGetCameraPos(cam);
                                scnVlVecSub(scnVlGetPad04(mLightSlots[j]), &v38, camPos);
                                f32 dist2 = v38.lenSq();
                                range = scnVlGetRange(mLightSlots[j]);
                                if (range * range >= dist2) {
                                    (*p48)[*p68].copy(
                                        mLightSlots[j]);
                                    f32 scaled = range * 0.9f;
                                    if (scaled * scaled < dist2) {
                                        (*p48)[*p68].scaleColor(
                                            (range - ml::math::sqrt(dist2)) /
                                                (range - scaled));
                                    } else {
                                        (*p48)[*p68].scaleColor(
                                            1.0f);
                                    }
                                    (*p68)++;
                                }
                            }
                        }
                        p58++;
                        p68++;
                        p48++;
                    }
                }
                slotCount++;
                if (slotCount >= (int)mSlotCount) break;
            }
            j++;
            if (j >= 0x80) break;
        }
        scnVlSetSlotFld(env, slotFields[0], 0);
        scnVlSetSlotFld(env, slotFields[1], 1);
        scnVlSetSlotFld(env, slotFields[2], 2);
        scnVlSetSlotFld(env, slotFields[3], 3);
    }
}

CScnItemCamera* scnVlGetCamera(CScnCameraMan* cam) {
    return (CScnItemCamera*)cam->findItem(cam->mCamId);
}

CScnCameraMan* scnVlGetVal68(CScn* scene) { return scene->mCamWork; }

u32 scnVlGetSlotFld(CLightEnv* env, u32 idx) { return env->mSlotFields[idx]; }

u32 scnVlGetSlotCnt(CLightEnv* env, u32 idx) { return env->mSlotCounts[idx]; }

CLight* scnVlGetSlotPtr(CLightEnv* env, u32 idx) { return env->mSlotPtrs[idx]; }

s32 scnVlTestArmed(CLight* light) {
    return light->unk30.test(0x10000);
}

s32 scnVlTestFlags(CLight* light, u32 flags) {
    return light->unk30.test(flags);
}

// out = a - b
void scnVlVecSub(const ml::CVec3* a, ml::CVec3* out, const ml::CVec3* b) {
    nw4r::math::VEC3Sub((nw4r::math::VEC3*)out, (const nw4r::math::VEC3*)a, (const nw4r::math::VEC3*)b);
}

ml::CVec3* scnVlGetPad04(CLight* light) { return &light->mPos; }

// The camera's position of the last transform update.
ml::CVec3* scnVlGetCameraPos(CScnItemCamera* camera) { return scnVlGetPrevPos(&camera->mTransform); }
ml::CVec3* scnVlGetPrevPos(ml::CAttrTransform* transform) { return &transform->mPrevPos; }

float scnVlGetRange(CLight* light) { return light->unk3C; }

void scnVlSetSlotFld(CLightEnv* env, u32 val, u32 idx) { env->mSlotFields[idx] = val; }

// Applies the light data of the map: the slots, then the point lights within range of `vec`
// (at most 8), which fade with the distance.
void CScnVirtualLight::update(CScnEnvLgtData* data, const ml::CVec3* vec, int mode, f32 height) {
    u32 enabled = getEnabled();
    CLight* dst;
    data->updateShape(vec, mode, enabled, height + getFade());
    if (mScene->getLgtCtrl()->isSinkBit1()) {
        mScene->getLgtCtrl()->scnLgtGatherLights(data, vec, height);
    } else {
        ml::CCol4 unused;
        CLightEnv* p = scnVlPtrVal14(scnVlGetHandle(scnVlGetVal64(mScene)));
        if (scnVlTestBit0(data) != 0) {
            p->exportSlotLights(data, 3);
        } else {
            p->exportSlotLights(data, 0);
        }
    }
    if (mSlotCount != 0) {
        int step;
        int count;
        int i;
        int j;
        f32 f31v;
        CLight* base;
        if (scnVlTestBit0(data) != 0) {
            step = 8;
        } else {
            step = 1;
        }
        count = (int)scnVlGetCount(data);
        base = scnVlSlotAt(data, 0);
        f31v = 0.9f;
        dst = base + count;
        i = 0;
        j = 0;
        while (true) {
            if (mLightSlots[j] != 0) {
                if (scnVlTestArmed(mLightSlots[j]) != 0 &&
                    scnVlTestFlags(mLightSlots[j],
                                  (u32)step) != 0 &&
                    count < 8) {
                    ml::CVec3 v8;
                    scnVlVecSub(scnVlGetPad04(mLightSlots[j]), &v8, vec);
                    f32 dist2 = v8.lenSq();
                    f32 range = height + scnVlGetRange(
                                         mLightSlots[j]);
                    if (range * range >= dist2) {
                        dst->copy(mLightSlots[j]);
                        f32 scaled = f31v * range;
                        if (scaled * scaled < dist2) {
                            dst->scaleColor((range - ml::math::sqrt(dist2)) /
                                                   (range - scaled));
                        } else {
                            dst->scaleColor(1.0f);
                        }
                        dst++;
                        count++;
                    }
                }
                i++;
                if (i >= (int)mSlotCount) break;
            }
            j++;
            if (j >= 0x80) break;
        }
    }
    data->updateColor();
}

float CScnVirtualLight::getFade() { return valueD4; }

u32 CScnVirtualLight::getEnabled() {
    return enabled;
}

CLightEnv* scnVlPtrVal14(CScnItemLight* light) { return &light->mEnv; }

CScnItemLight* scnVlGetHandle(CScnLightMan* lightMan) { return lightMan->mLight; }

CScnLightMan* scnVlGetVal64(CScn* scene) { return scene->mLightMan; }

s32 scnVlTestBit0(CScnEnvLgtData* data) {
    return data->mFlags.test(1);
}

u32 scnVlGetCount(CScnEnvLgtData* data) { return data->mActiveLightCount; }

CLight* scnVlSlotAt(CScnEnvLgtData* data, u32 idx) { return &data->mLights[idx]; }

// Binds the light to `env` by its type.
void CScnVirtualLight::dispatchNode(CLightEnv* env, reslist<CVirtualLightObj*>::iterator it) {
    f32 spotAngleX;
    f32 spotAngleY;
    f32 spotDist;
    f32 dirAngleY;
    f32 spotCutoff;
    f32 dirAngleX;
    f32 pointDist;
    switch ((*it)->getType()) {
    case 1: {
        CVirtualLightObj* light = *it;
        ml::CCol4 color = light->getColor();
        env->blendSlotAmbient(&color);
        break;
    }
    case 2: {
        CVirtualLightDir* light = static_cast<CVirtualLightDir*>(*it);
        dirAngleY = scnVlGetAngleY(light);
        dirAngleX = scnVlGetAngleX(light);
        ml::CCol4 color = light->getColor();
        env->bindOrientedLight(&color, dirAngleX, dirAngleY);
        break;
    }
    case 3: {
        CVirtualLightPoint* light = static_cast<CVirtualLightPoint*>(*it);
        pointDist = scnVlGetPointDist(light);
        ml::CVec3* pos = scnVlPtrPointPos(light);
        ml::CCol4 color = light->getColor();
        env->bindAttenuatedLight(&color, pos, pointDist);
        break;
    }
    case 4: {
        ml::CVec3* pos;
        CVirtualLightSpot* light = static_cast<CVirtualLightSpot*>(*it);
        spotCutoff = scnVlGetSpotCutoff(light);
        spotDist = scnVlGetSpotDist(light);
        pos = scnVlPtrSpotPos(light);
        spotAngleY = scnVlGetSpotAngleY(light);
        spotAngleX = scnVlGetSpotAngleX(light);
        ml::CCol4 color = light->getColor();
        env->bindSpotLight(spotAngleX, spotAngleY, &color, pos, spotDist, spotCutoff);
        break;
    }
    }
}

float scnVlGetAngleX(CVirtualLightDir* light) { return light->mAngleX; }

float scnVlGetAngleY(CVirtualLightDir* light) { return light->mAngleY; }

ml::CVec3* scnVlPtrPointPos(CVirtualLightPoint* light) { return &light->mPos; }

float scnVlGetPointDist(CVirtualLightPoint* light) { return light->mDist; }

float scnVlGetSpotAngleX(CVirtualLightSpot* light) { return light->mAngleX; }

float scnVlGetSpotAngleY(CVirtualLightSpot* light) { return light->mAngleY; }

ml::CVec3* scnVlPtrSpotPos(CVirtualLightSpot* light) { return &light->mPos; }

float scnVlGetSpotDist(CVirtualLightSpot* light) { return light->mDist; }

float scnVlGetSpotCutoff(CVirtualLightSpot* light) { return light->mCutoff; }

// Takes a free light of the pool, NULL when there is none.
CLight* CScnVirtualLight::allocSlot() {
    for (int i = 0; i < 128; i++) {
        if (mLightSlots[i] == 0) {
            mLightSlots[i] = &mCLights[i];
            mSlotCount++;
            return mLightSlots[i];
        }
    }
    return 0;
}

void CScnVirtualLight::freeSlot(CLight* slot) {
    for (int i = 0; i < 128; i++) {
        if (mLightSlots[i] == slot) {
            slot->setAttnMode(0);
            mLightSlots[i] = 0;
            u32 count = mSlotCount - 1;
            mSlotCount = count;
            if ((s32)count < 0) {
                mSlotCount = 0;
            }
        }
    }
}

// Moves the blend one step towards the new colour (`flag` set) or back.
void CScnVirtualLight::blendStep(int flag) {
    if (flag != 0) {
        f32 lim = 1.0f;
        f32 step;
        f32 cur = field_0xBC;
        step = 0.04f;
        f32 v = cur + step;
        field_0xBC = v;
        if (v > lim) {
            field_0xBC = lim;
        }
    } else {
        f32 lim = 0.0f;
        f32 step;
        f32 cur = field_0xBC;
        step = 0.04f;
        f32 v = cur - step;
        field_0xBC = v;
        if (v < lim) {
            field_0xBC = lim;
        }
    }
    field_0xAC = field_0x9C * field_0xBC;
    field_0xAC += field_0x8C * (1.0f - field_0xBC);
}

// Colour shared by the default lights.
ml::CCol4 sVlBlendVec(0.5f, 0.5f, 0.5f, 1.0f);
