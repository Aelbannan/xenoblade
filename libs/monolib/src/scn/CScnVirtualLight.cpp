// Like CScnFilterMan, this file was built with inlining off.

#include <types.h>
#include "monolib/scn/CScnVirtualLight.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/CScnRoot.hpp"
#include "monolib/scn/CVirtualLightDir.hpp"
#include "monolib/scn/CVirtualLightPoint.hpp"
#include "monolib/scn/CVirtualLightSpot.hpp"
#include "monolib/scn/CScnEnvLgtData.hpp"
#include "monolib/math/CAttrTransform.hpp"
#include "libs/monolib/src/scn/CVirtualLightAmb.hpp"
#include "libs/monolib/src/scn/LightDraw.hpp"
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

// Colour shared by the default lights.
ml::CCol4 sDefaultAmbient(0.5f, 0.5f, 0.5f, 1.0f);

CScnVirtualLight::CScnVirtualLight(CScn* scene)
    : mScene(scene), mRegion(mtl::INVALID_HANDLE), mEnabled(1), mGroundRange(5.0f) {
    mRegion = mtl::MemManager::create(scene->getRoot()->getBaseHandle(), 0x10000, "VLGT Mem");
    mModelLights.reserve(mRegion, 8);
    mMapLights.reserve(mRegion, 8);
    mMapAmbientLights.reserve(mRegion, 8);
    mIndoorLights.reserve(mRegion, 2);
    mCLights = new (mRegion) CLight[LIGHT_MAX];
    mLightObjs = new (mRegion) nw4r::g3d::LightObj[LIGHT_MAX];
    int i = 0;
    do {
        mCLights[i].setObj(&mLightObjs[i]);
        i++;
    } while (i < LIGHT_MAX);
    mLightSlots = (CLight**)mtl::MemManager::allocate_head(mRegion, LIGHT_MAX * sizeof(CLight*), 4);
    initLights();
}

CScnVirtualLight::~CScnVirtualLight() {
    reset(nullptr);
    mModelLights.destroy();
    mMapAmbientLights.destroy();
    mMapLights.destroy();
    mIndoorLights.destroy();
    if (mCLights != nullptr) {
        delete[] mCLights;
        mCLights = nullptr;
    }
    if (mLightObjs != nullptr) {
        delete[] mLightObjs;
        mLightObjs = nullptr;
    }
    mtl::MemManager::deallocate(mLightSlots);
    mtl::MemManager::erase(mRegion);
}

void CScnVirtualLight::reset(CVirtualLightObj* light) {
    if (light == nullptr) {
        for (reslist<CVirtualLightObj*>::iterator it = mModelLights.begin(); it != mModelLights.end(); ++it) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
        }
        mModelLights.clear();
        for (reslist<CVirtualLightObj*>::iterator it = mMapLights.begin(); it != mMapLights.end(); ++it) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
        }
        mMapLights.clear();
        for (reslist<CVirtualLightObj*>::iterator it = mMapAmbientLights.begin(); it != mMapAmbientLights.end(); ++it) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
        }
        mMapAmbientLights.clear();
        for (reslist<CVirtualLightObj*>::iterator it = mIndoorLights.begin(); it != mIndoorLights.end(); ++it) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
        }
        mIndoorLights.clear();

        mSlotCount = 0;
        memset(mLightSlots, 0, LIGHT_MAX * sizeof(CLight*));
        return;
    }

    reslist<CVirtualLightObj*>::iterator found = std::find(mModelLights.begin(), mModelLights.end(), light);
    if (found != mModelLights.end()) {
        if (*found != nullptr) {
            delete *found;
            *found = nullptr;
        }
        mModelLights.erase(found);
        return;
    }

    found = std::find(mMapLights.begin(), mMapLights.end(), light);
    if (found != mMapLights.end()) {
        if (*found != nullptr) {
            delete *found;
            *found = nullptr;
        }
        mMapLights.erase(found);
        return;
    }

    found = std::find(mMapAmbientLights.begin(), mMapAmbientLights.end(), light);
    if (found != mMapAmbientLights.end()) {
        if (*found != nullptr) {
            delete *found;
            *found = nullptr;
        }
        mMapAmbientLights.erase(found);
        return;
    }

    found = std::find(mIndoorLights.begin(), mIndoorLights.end(), light);
    if (found != mIndoorLights.end()) {
        if (*found != nullptr) {
            delete *found;
            *found = nullptr;
        }
        mIndoorLights.erase(found);
        return;
    }
}

// Default lights: one ambient and one directional set.
void CScnVirtualLight::initLights() {
    reset(nullptr);
    addModelAmbient(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), 1.0f);
    addModelLight(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), ml::CVec3(-4.0f, 4.0f, -4.0f), 1.0f);
    addModelLight(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), ml::CVec3(4.0f, 4.0f, 4.0f), 1.0f);
    addModelLight(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f), ml::CVec3(4.0f, 4.0f, 4.0f), 1.0f);
    addModelLight(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f), ml::CVec3(4.0f, 4.0f, 4.0f), 1.0f);
    addModelLight(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f), ml::CVec3(4.0f, 4.0f, 4.0f), 1.0f);
    addMapAmbientLight(sDefaultAmbient, 1.0f);
    addMapAmbient(sDefaultAmbient, 1.0f);
    addMapLight(ml::CCol4(0.4f, 87 / 255.0f, 75 / 255.0f, 1.0f), ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    addIndoorAmbient(sDefaultAmbient, 1.0f);
    mMapAmbient = mIndoorAmbient = mAmbient = ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f);
    mIndoorRate = 0.0f;
}

void CScnVirtualLight::addModelAmbient(const ml::CCol4& color, f32 intensity) {
    createAmbient(&mModelLights, color, intensity);
}

void CScnVirtualLight::addModelLight(const ml::CCol4& color, const ml::CVec3& dir, f32 intensity) {
    createDir(&mModelLights, color, &dir, intensity);
}

void CScnVirtualLight::addMapAmbientLight(const ml::CCol4& color, f32 intensity) {
    createAmbient(&mMapAmbientLights, color, intensity);
}

void CScnVirtualLight::addMapAmbient(const ml::CCol4& color, f32 intensity) {
    createAmbient(&mMapLights, color, intensity);
}

void CScnVirtualLight::addMapLight(const ml::CCol4& color, const ml::CVec3& dir, f32 intensity) {
    createDir(&mMapLights, color, &dir, intensity);
}

void CScnVirtualLight::addIndoorAmbient(const ml::CCol4& color, f32 intensity) {
    createAmbient(&mIndoorLights, color, intensity);
}

// Default lights with five directional ones.
void CScnVirtualLight::initLights2() {
    reset(nullptr);
    addModelAmbient(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f), 1.0f);
    addModelLight(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             ml::CVec3(-0.578272f, 0.575502f, -0.578272f) * 4.0f,
             1.0f);
    addModelLight(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             ml::CVec3(0.577489f, 0.577074f, 0.577489f) * 4.0f,
             1.0f);
    addModelLight(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             ml::CVec3(-0.56259f, 0.556509f, 0.611383f) * 4.0f,
             1.0f);
    addModelLight(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             ml::CVec3(0.554256f, 0.578181f, -0.598755f) * 4.0f,
             1.0f);
    addModelLight(ml::CCol4(0.1f, 0.1f, 0.1f, 1.0f), ml::CVec3(0.001649f, -0.8954f, 0.445259f) * 4.0f, 1.0f);
    addMapAmbientLight(sDefaultAmbient, 1.0f);
    addMapAmbient(sDefaultAmbient, 1.0f);
    addMapLight(ml::CCol4(0.4f, 87 / 255.0f, 75 / 255.0f, 1.0f), ml::CVec3(-3.0f, 5.0f, -3.0f), 1.0f);
    addIndoorAmbient(sDefaultAmbient, 1.0f);
    mMapAmbient = mIndoorAmbient = mAmbient = ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f);
    mIndoorRate = 0.0f;
}

CVirtualLightAmb* CScnVirtualLight::createAmbient(reslist<CVirtualLightObj*>* list, const ml::CCol4& color,
                                                  f32 intensity) {
    CVirtualLightAmb* light;
    light = new (mRegion) CVirtualLightAmb;
    list->push_back(light);
    light->setColor(color);
    light->setIntensity(intensity);
    return light;
}

CVirtualLightDir* CScnVirtualLight::createDir(reslist<CVirtualLightObj*>* list, const ml::CCol4& color, f32 intensity,
                                              f32 angleX, f32 angleY) {
    CVirtualLightDir* light;
    light = new (mRegion) CVirtualLightDir;
    list->push_back(light);
    light->setColor(color);
    light->setIntensity(intensity);
    light->setAngles(angleX, angleY);
    return light;
}

// `dir` points to the light.
CVirtualLightDir* CScnVirtualLight::createDir(reslist<CVirtualLightObj*>* list, const ml::CCol4& color,
                                              const ml::CVec3* dir, f32 intensity) {
    f32 angleX = ml::math::radToDeg(-ml::math::atan2Rad(-dir->x, dir->z));
    f32 len = ml::math::sqrt(dir->x * dir->x + dir->z * dir->z);
    f32 angleY = ml::math::radToDeg(ml::math::atan2Rad(-dir->y, len));
    return createDir(list, color, intensity, angleX, angleY);
}

void CScnVirtualLight::setMapAmbient(const ml::CCol4* color, f32 intensity) {
    for (reslist<CVirtualLightObj*>::const_iterator it = mMapAmbientLights.begin(); it != mMapAmbientLights.end(); ++it) {
        if ((*it)->getType() == CVirtualLightObj::TYPE_AMBIENT) {
            (*it)->setColor(*color);
            (*it)->setIntensity(intensity);
        }
    }
    mMapAmbient = *color * intensity;
    mAmbient = mMapAmbient;
}

void CScnVirtualLight::setIndoorAmbient(const ml::CCol4* color, f32 intensity) {
    for (reslist<CVirtualLightObj*>::const_iterator it = mIndoorLights.begin(); it != mIndoorLights.end(); ++it) {
        if ((*it)->getType() == CVirtualLightObj::TYPE_AMBIENT) {
            (*it)->setColor(*color);
            (*it)->setIntensity(intensity);
        }
    }
    mIndoorAmbient = *color * intensity;
}

// Hands this frame's lights to `env`: the light lists by slot, then the point lights near it.
void CScnVirtualLight::pushFrame(CLightEnv* env) {
    u32 slotUsed[4];
    u32 slotMax[4];
    CLight* slotPtrs[4];
    f32 range;

    if (mScene->getLgtCtrl()->hasControllers()) {
        mScene->getLgtCtrl()->dispatchEnv(env);
    } else {
        env->selectSlot(CLightEnv::SLOT_MODEL);
        for (reslist<CVirtualLightObj*>::iterator it = mModelLights.begin(); it != mModelLights.end(); ++it) {
            dispatchNode(env, it);
        }
        env->resetSlotIndex();
        env->selectSlot(CLightEnv::SLOT_MAP_AMBIENT);
        for (reslist<CVirtualLightObj*>::iterator it = mMapAmbientLights.begin(); it != mMapAmbientLights.end(); ++it) {
            dispatchNode(env, it);
        }
        env->resetSlotIndex();
        env->selectSlot(CLightEnv::SLOT_MAP);
        for (reslist<CVirtualLightObj*>::iterator it = mMapLights.begin(); it != mMapLights.end(); ++it) {
            dispatchNode(env, it);
        }
        env->resetSlotIndex();
        env->selectSlot(CLightEnv::SLOT_INDOOR);
        for (reslist<CVirtualLightObj*>::iterator it = mIndoorLights.begin(); it != mIndoorLights.end(); ++it) {
            dispatchNode(env, it);
        }
        env->resetSlotIndex();
    }
    if (mSlotCount != 0) {
        u32* max;
        u32* used;
        CLight** lights;
        CScnItemCamera* cam = mScene->getCameraMan()->getCurrentCamera();
        slotUsed[0] = env->getSlotUsed(0);
        slotUsed[1] = env->getSlotUsed(1);
        slotUsed[2] = env->getSlotUsed(2);
        slotUsed[3] = env->getSlotUsed(3);
        slotMax[0] = env->getSlotMax(0);
        slotMax[1] = env->getSlotMax(1);
        slotMax[2] = env->getSlotMax(2);
        slotMax[3] = env->getSlotMax(3);
        slotPtrs[0] = env->getSlotPtr(0);
        slotPtrs[1] = env->getSlotPtr(1);
        slotPtrs[2] = env->getSlotPtr(2);
        slotPtrs[3] = env->getSlotPtr(3);
        int slotCount = 0;
        int j = 0;
        for (;;) {
            if (mLightSlots[j] != nullptr) {
                if (mLightSlots[j]->isEnabled()) {
                    max = &slotMax[0];
                    used = &slotUsed[0];
                    lights = &slotPtrs[0];
                    for (int i = 0; i < 4; i++) {
                        if ((s32)*used < (s32)*max) {
                            if (mLightSlots[j]->isInSlot(1u << i)) {
                                ml::CVec3 toLight;
                                mLightSlots[j]->getPos()->getDifference(&toLight, cam->getPrevPos());
                                f32 dist2 = toLight.lenSq();
                                range = mLightSlots[j]->getRange();
                                if (range * range >= dist2) {
                                    (*lights)[*used].copyFrom(mLightSlots[j]);
                                    f32 full = range * 0.9f;
                                    if (full * full < dist2) {
                                        (*lights)[*used].scaleColor(
                                            (range - ml::math::sqrt(dist2)) /
                                                (range - full));
                                    } else {
                                        (*lights)[*used].scaleColor(1.0f);
                                    }
                                    (*used)++;
                                }
                            }
                        }
                        max++;
                        used++;
                        lights++;
                    }
                }
                slotCount++;
                if (slotCount >= (int)mSlotCount) break;
            }
            j++;
            if (j >= LIGHT_MAX) break;
        }
        env->setSlotUsed(slotUsed[0], 0);
        env->setSlotUsed(slotUsed[1], 1);
        env->setSlotUsed(slotUsed[2], 2);
        env->setSlotUsed(slotUsed[3], 3);
    }
}

// The lights of the slot, then the point lights near the model (8 in all), which fade with the
// distance.
void CScnVirtualLight::update(CScnEnvLgtData* data, const ml::CVec3* pos, int visible, f32 radius) {
    CLight* dst;
    data->updateGround(pos, visible, radius + getGroundRange(), getEnabled());
    if (mScene->getLgtCtrl()->hasControllers()) {
        mScene->getLgtCtrl()->exportToModel(data, pos, radius);
    } else {
        ml::CCol4 unused;
        CLightEnv* env = mScene->getLightMan()->getLight()->getEnv();
        if (data->isIndoor()) {
            env->exportSlotLights(data, CLightEnv::SLOT_INDOOR);
        } else {
            env->exportSlotLights(data, CLightEnv::SLOT_MODEL);
        }
    }
    if (mSlotCount != 0) {
        int slot;
        int count;
        int i;
        int j;
        f32 fullRate;
        CLight* base;
        if (data->isIndoor()) {
            slot = 1 << CLightEnv::SLOT_INDOOR;
        } else {
            slot = 1 << CLightEnv::SLOT_MODEL;
        }
        count = (int)data->getLightCount();
        base = data->getLight(0);
        fullRate = 0.9f;
        dst = base + count;
        i = 0;
        j = 0;
        while (true) {
            if (mLightSlots[j] != nullptr) {
                if (mLightSlots[j]->isEnabled() && mLightSlots[j]->isInSlot((u32)slot) && count < 8) {
                    ml::CVec3 toLight;
                    mLightSlots[j]->getPos()->getDifference(&toLight, pos);
                    f32 dist2 = toLight.lenSq();
                    f32 range = radius + mLightSlots[j]->getRange();
                    if (range * range >= dist2) {
                        dst->copyFrom(mLightSlots[j]);
                        f32 full = fullRate * range;
                        if (full * full < dist2) {
                            dst->scaleColor((range - ml::math::sqrt(dist2)) / (range - full));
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
            if (j >= LIGHT_MAX) break;
        }
    }
    data->updateColor();
}

// Adds the light to the current slot of `env`.
void CScnVirtualLight::dispatchNode(CLightEnv* env, reslist<CVirtualLightObj*>::iterator it) {
    switch ((*it)->getType()) {
    case CVirtualLightObj::TYPE_AMBIENT: {
        CVirtualLightObj* light = *it;
        env->blendSlotAmbient(&light->getColor());
        break;
    }
    case CVirtualLightObj::TYPE_DIRECTIONAL: {
        CVirtualLightDir* light = static_cast<CVirtualLightDir*>(*it);
        env->bindOrientedLight(&light->getColor(), light->getAngleX(), light->getAngleY());
        break;
    }
    case CVirtualLightObj::TYPE_POINT: {
        CVirtualLightPoint* light = static_cast<CVirtualLightPoint*>(*it);
        env->bindAttenuatedLight(&light->getColor(), light->getPos(), light->getDist());
        break;
    }
    case CVirtualLightObj::TYPE_SPOT: {
        CVirtualLightSpot* light = static_cast<CVirtualLightSpot*>(*it);
        env->bindSpotLight(&light->getColor(), light->getAngleX(), light->getAngleY(), light->getPos(),
                           light->getDist(), light->getCutoff());
        break;
    }
    }
}

CLight* CScnVirtualLight::allocSlot() {
    for (int i = 0; i < LIGHT_MAX; i++) {
        if (mLightSlots[i] == nullptr) {
            mLightSlots[i] = &mCLights[i];
            mSlotCount++;
            return mLightSlots[i];
        }
    }
    return nullptr;
}

void CScnVirtualLight::freeSlot(CLight* light) {
    for (int i = 0; i < LIGHT_MAX; i++) {
        if (mLightSlots[i] == light) {
            light->setType(CLight::TYPE_NONE);
            mLightSlots[i] = nullptr;
            u32 count = mSlotCount - 1;
            mSlotCount = count;
            if ((s32)count < 0) {
                mSlotCount = 0;
            }
        }
    }
}

void CScnVirtualLight::blendIndoor(int indoor) {
    if (indoor != 0) {
        f32 lim = 1.0f;
        f32 step;
        f32 cur = mIndoorRate;
        step = 0.04f;
        f32 v = cur + step;
        mIndoorRate = v;
        if (v > lim) {
            mIndoorRate = lim;
        }
    } else {
        f32 lim = 0.0f;
        f32 step;
        f32 cur = mIndoorRate;
        step = 0.04f;
        f32 v = cur - step;
        mIndoorRate = v;
        if (v < lim) {
            mIndoorRate = lim;
        }
    }
    mAmbient = mIndoorAmbient * mIndoorRate;
    mAmbient += mMapAmbient * (1.0f - mIndoorRate);
}
