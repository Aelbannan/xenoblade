// Auto-scaffolded catalog TU for monolib/src/scn/CScnVirtualLight
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/monolib/src/scn/CScnVirtualLight.hpp"
#include "monolib/util/MemManager.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"
#include "libs/monolib/src/scn/CScnFilterMan.hpp"
#include "monolib/math/CVec3.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include "monolib/math/CVec4.hpp"
#include <new>

// Retail builds this TU with inlining off (like CScnFilterMan): every inline
// it uses - ml::CCol4(), CLight::~CLight, the reslist<CVirtualLightObj*>
// members and iterators, std::find - is emitted out of line after its first
// caller. The reslist dtors / vtables are the kept copies in
// kyoshin/CTimeLightGrp.cpp.

// CScnVirtualLight constructor: stores the scene pool, seeds the allocation
// handle to INVALID, default-constructs the four reslists and the three blend
// colours, arms the enabled byte, then fetches the pool's ALLOC_HANDLE through
// CScnItemPool_resolveScene + the vtable+0x2C virtual and creates the manager
// region. The reslists reserve 8/8/8/2 nodes, the CLight[0x80] / LightObj[0x80]
// arrays are built with __construct_new_array and cross-linked via setObj, the
// 128-slot allocation is created, and the lights are initialized by initLights.
CScnVirtualLight::CScnVirtualLight(CScn* scene)
    : mScene(scene), value08(mtl::INVALID_HANDLE), enabled(1), valueD4(5.0f) {
    this->value08 = mtl::MemManager::create(CScnItemPool_resolveScene(scene)->getBaseHandle(), 0x10000, "VLGT Mem");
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

// Retail CScnVirtualLight::initLights: reset the manager (CScnVirtualLight::reset), then build the
// light slots. Each slot is a pair of vector builders - a vec3 direction
// (writeVec3f) and a vec4 color (ml::CCol4) - feeding
// CScnVirtualLight::addAmb0C (ambient) / CScnVirtualLight::addDir0C (directional); the +0x4C/+0x2C/
// +0x6C reslists share the sVlBlendVec vec4 (CScnVirtualLight::addAmb4C/DE0/DFC).
// Ends by seeding the blend fields (+0x8C/+0x9C/+0xAC) with the AA14 vec4
// and the +0xBC factor with AA24.
void CScnVirtualLight::initLights() {
    Vec v_b8;
    Vec v_98;
    Vec v_78;
    Vec v_58;
    Vec v_38;
    Vec v_18;
    // Direction-pointer group declared as plain locals (colors r30 in
    // retail); the B60C result feeding CScnVirtualLight::addDir2C is a nested call temp,
    // not a named local, so it takes its own callee-saved register (r31).
    ml::CVec3* p_b8;
    ml::CVec3* p_98;
    ml::CVec3* p_78;
    ml::CVec3* p_58;
    ml::CVec3* p_38;
    reset(NULL);
    addAmb0C(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  1.0f);
    p_b8 = writeVec3f(&v_b8, -4.0f, 4.0f,
                         -4.0f);
    addDir0C(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  *p_b8, 1.0f);
    p_98 = writeVec3f(&v_98, 4.0f, 4.0f,
                         4.0f);
    addDir0C(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  *p_98, 1.0f);
    p_78 = writeVec3f(&v_78, 4.0f, 4.0f,
                         4.0f);
    addDir0C(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  *p_78, 1.0f);
    p_58 = writeVec3f(&v_58, 4.0f, 4.0f,
                         4.0f);
    addDir0C(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  *p_58, 1.0f);
    p_38 = writeVec3f(&v_38, 4.0f, 4.0f,
                         4.0f);
    addDir0C(ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  *p_38, 1.0f);
    addAmb4C(sVlBlendVec, 1.0f);
    addAmb2C(sVlBlendVec, 1.0f);
    addDir2C(ml::CCol4(0.4000000059604645f, 0.34117648005485535f,
                            0.29411765933036804f, 1.0f),
                  *writeVec3f(&v_18, -3.0f, 5.0f, -3.0f),
                  1.0f);
    addAmb6C(sVlBlendVec, 1.0f);
    ml::CCol4 v_8(0.5f, 0.5f, 0.5f, 1.0f);
    ml::CCol4* d = copyCol4(&field_0xAC, &v_8);
    d = copyCol4(&field_0x9C, d);
    copyCol4(&field_0x8C, d);
    field_0xBC = 0.0f;
}

void CScnVirtualLight::addAmb0C(const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(this, &res_0C, arg, val);
}

// scnVlDirFromVec variant: also passes a 3-float `val` (direction) in r6, and an
// f32 scalar in f1 (see scnVlDirFromVec's own body for how it consumes them).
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

// Retail CScnVirtualLight::initLights2: richer sibling of CScnVirtualLight::initLights - five directional
// slots built from (vec3 direction via writeVec3f, vec3 copy via
// scaleVec3f, vec4 color via ml::CCol4) before the shared
// sVlBlendVec vec4 feeds CScnVirtualLight::addAmb4C/DE0/DFC, plus the same blend
// seed tail.
void CScnVirtualLight::initLights2() {
    Vec v_d8;
    Vec v_b0;
    Vec v_88;
    Vec v_60;
    Vec v_38;
    Vec v_18;
    // No named local for the B60C result feeding CScnVirtualLight::addDir2C: as a nested
    // call temp it gets its own callee-saved register (r31), leaving r30 for
    // the sVlBlendVec address constant, matching retail.

    reset(NULL);
    addAmb0C(ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  1.0f);
    addDir0C(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             scaleVec3f(writeVec3f(&v_d8, -0.578272f, 0.575502f, -0.578272f), 4.0f),
             1.0f);
    addDir0C(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             scaleVec3f(writeVec3f(&v_b0, 0.577489f, 0.577074f, 0.577489f), 4.0f),
             1.0f);
    addDir0C(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             scaleVec3f(writeVec3f(&v_88, -0.56259f, 0.556509f, 0.611383f), 4.0f),
             1.0f);
    addDir0C(ml::CCol4(0.25f, 0.25f, 0.25f, 1.0f),
             scaleVec3f(writeVec3f(&v_60, 0.554256f, 0.578181f, -0.598755f), 4.0f),
             1.0f);
    addDir0C(ml::CCol4(0.1f, 0.1f, 0.1f, 1.0f),
             scaleVec3f(writeVec3f(&v_38, 0.001649f, -0.8954f, 0.445259f), 4.0f),
             1.0f);
    addAmb4C(sVlBlendVec, 1.0f);
    addAmb2C(sVlBlendVec, 1.0f);
    addDir2C(ml::CCol4(0.4000000059604645f, 0.34117648005485535f,
                            0.29411765933036804f, 1.0f),
                  *writeVec3f(&v_18, -3.0f, 5.0f, -3.0f),
                  1.0f);
    // Fresh address expression for the tail call keeps the label web short.
    addAmb6C(sVlBlendVec, 1.0f);
    ml::CCol4 v_8(0.5f, 0.5f, 0.5f, 1.0f);
    ml::CCol4* d = copyCol4(&field_0xAC, &v_8);
    d = copyCol4(&field_0x9C, d);
    copyCol4(&field_0x8C, d);
    field_0xBC = 0.0f;
}

// Creates a CVirtualLightAmb for the given light-data field and initializes it
// from `data` (4 words) and `val`, returning the new light. Wrapper family:
// CScnVirtualLight::addAmb0C/DD4/DE0/DFC. extern "C" keeps the caller relocs (and the
// emitted symbol) flat; taking &ptr pins the light to the frame like retail.
extern "C" CVirtualLightAmb* scnVlCreateAmb(CScnVirtualLight* lightMgr, reslist<CVirtualLightObj*>* list,
                                           const ml::CCol4& data, f32 val) {
    CVirtualLightAmb* ptr;
    ptr = new (lightMgr->value08) CVirtualLightAmb;
    list->push_back(ptr);
    ptr->setColor(data);
    ptr->setIntensity(val);
    return ptr;
}

// Creates a CVirtualLightDir for the given light-data field and initializes it
// from `data` (4 words), `val1` and the two direction floats, returning the
// new light. Sibling of scnVlCreateAmb (amb variant); the if/else phi shape
// pins the store to the merge point like retail. The bl from
// scnVlDirFromVec out-of-line (retail calls it).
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

// Same family as scnVlCreateAmb but with the extra 3-float `val` pointer (r6)
// and the f32 scalar in f1; creates+initializes the light object at `field`.
// Direction-vector -> dir-light angles (cfCam_vecToAngles family):
// t1 = mulSda(-atan2(-x, z)), len = sqrt(x*x + z*z) feeds the second atan2
// as t2 = mulSda(atan2(-y, len)). Passing z/len explicitly is what makes
// MWCC hoist the z load (f2) up front and keep the fmr f2,f1 of the sqrt
// result like retail.
extern "C" CVirtualLightDir* scnVlDirFromVec(CScnVirtualLight* lightMgr, reslist<CVirtualLightObj*>* list,
                                            const ml::CCol4& data, const ml::CVec3* val, f32 value) {
    f32 t1 = cfCam_mulSda2Const(-atan2AnimFIdx(-val->x, val->z));
    f32 len = safeFSqrt(val->x * val->x + val->z * val->z);
    f32 t2 = cfCam_mulSda2Const(atan2AnimFIdx(-val->y, len));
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
    ml::CCol4 v18 = *src * value;  // sp+0x18
    copyCol4(&field_0x8C, &v18);
    copyCol4(&field_0xAC, &field_0x8C);
}

// Apply `value` and the source vec4 `src` to every armed dir light in the
// +0x6C reslist (item +0x2C == 1), then copy the scaled vec4 into the +0x9C
// blend-start field. Iterates the reslist ring with the iterator-helper calls
// as retail does: begin via scnVlLoadValue + word copy, end re-fetched every
// iteration (scnVlCopyValue + copy), advance scnVlIterNext, deref scnVlIterItem.
// The item is re-dereferenced at every use (retail calls scnVlIterItem three
// times; MWCC cannot CSE the call across the other calls).
void CScnVirtualLight::applyDir6C(const ml::CCol4* src, f32 value) {
    for (reslist<CVirtualLightObj*>::const_iterator it = res_6C.begin(); it != res_6C.end(); ++it) {
        if ((*it)->getType() == 1) {
            (*it)->setColor(*src);
            (*it)->setIntensity(value);
        }
    }
    ml::CCol4 v18 = *src * value;  // sp+0x18
    copyCol4(&field_0x9C, &v18);
}

// Retail CScnVirtualLight::pushFrame: per-frame environment push. When the pool's flag bit
// is set, forwards (sub, env) to scnLgtDispatchEnv. Otherwise re-selects each of
// the four light slots (CLightEnv::selectSlot) and re-dispatches every node of the
// reslists into the env (CScnVirtualLight::dispatchNode); then - when the manager is armed
// (mSlotCount) - walks the 128-slot light pool and copies nearby lights into the
// env's per-slot CLight banks (mSlotPtrs/mSlotCounts/mSlotFields). The local
// declaration order mirrors the retail stack layout (slot banks at sp+0x68..
// sp+0x38, then the four reslist-walk value/copy/end triples descending).
void CScnVirtualLight::pushFrame(CLightEnv* env) {
    u32 slotFields[4];   // env mSlotFields (sp+0x68)
    u32 slotCounts[4];   // env mSlotCounts (sp+0x58)
    CLight* slotPtrs[4]; // env mSlotPtrs (sp+0x48)
    Vec v38;             // sp+0x38 (slot/camera delta)
    // AA74 is the 0.9f literal at its single use site
    f32 range;           // light range returned by scnVlGetRange

    if (checkBitFlag(getSubField7C(mScene)) != 0) {
        getSubField7C(mScene)->dispatchEnv(env);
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
        u32 cam = scnVlGetCamId(scnVlGetVal68(mScene));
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
                                noopAnimVec3(&v38);
                                Vec* camPos =
                                    scnVlGetOff10C((void*)cam);
                                scnVlVecSub((Vec*)scnVlGetPad04(
                                                  mLightSlots[j]),
                                              (Vec*)&v38, camPos);
                                f32 dist2 = cfCam_vecLenSq(&v38);
                                range = scnVlGetRange(mLightSlots[j]);
                                if (range * range >= dist2) {
                                    (*p48)[*p68].copy(
                                        mLightSlots[j]);
                                    f32 scaled = range * 0.9f;
                                    if (scaled * scaled < dist2) {
                                        (*p48)[*p68].scaleColor(
                                            (range - safeFSqrt(dist2)) /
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

// Item-destroy helper family used by CScnVirtualLight::pushFrame / CScnVirtualLight::update. The retail
// `bl` at the CScnVirtualLight::pushFrame call sites stays out-of-line (-inline noauto; the
// trivial load bodies would otherwise be inlined, dropping the retail call
// relocs).
int scnVlGetCamId(CScnCameraMan* cam) {
    return (int)cam->findItem(cam->mCamId);
}

CScnCameraMan* scnVlGetVal68(CScn* scene) { return scene->mCamWork; }

u32 scnVlGetSlotFld(CLightEnv* env, u32 idx) { return env->mSlotFields[idx]; }

u32 scnVlGetSlotCnt(CLightEnv* env, u32 idx) { return env->mSlotCounts[idx]; }

CLight* scnVlGetSlotPtr(CLightEnv* env, u32 idx) { return env->mSlotPtrs[idx]; }

s32 scnVlTestArmed(CLight* light) {
    return testFlagMask(&light->unk30, 0x10000);
}

s32 scnVlTestFlags(CLight* light, u32 flags) {
    return testFlagMask(&light->unk30, flags);
}

// scnVlVecSub (out = a - b): retail psq_l/ps_sub/psq_st kernel with the
// mr-swap entry and `b .+4` scheduler barrier (MWCC never emits ps from a
// pure scalar subtract; see CScnVirtualLight_ps.inl for the PS backend).
// The scalar body below is the PC/NONMATCHING fallback.
#include "monolib/scn/CScnVirtualLight_ps.inl"

ml::CVec3* scnVlGetPad04(CLight* light) { return &light->mPos; }

// Retail: addi r3,r3,0x54; b .+4; addi r3,r3,0xB8; blr. The b .+4 scheduler
// barrier is the documented unreproducible MWCC artifact (MWCC_CASES sec. 4;
// GetTextColor is the only getter precedent and was never byte-matched).
// 2026 probe (~80 shapes, Wii/1.1 + GC/2.6/2.7/3.0a5/3.0a5.2, -O4,p/-O4,s,
// -ipa file/off, -inline auto/on/smart, -proc gekko/750/603/7400, scheduling/
// peephole/opt_propagation/optimization_level/global_optimizer pragmas, goto/
// Retail scnVlGetOff10C is a tail-call thunk: `addi r3,r3,0x54; b func_80493C10`
// into the adjacent getter (the retail annotation originally merged the two
// 0x8-byte bodies into one 0x10 symbol).  MWCC emits the tail call `b` only
// when the getter is a separate non-inlined leaf placed immediately after.
Vec* func_80493C10(void* lightData) {
    return (Vec*)((u8*)lightData + 0xB8);
}
Vec* scnVlGetOff10C(void* lightData) {
    return func_80493C10((void*)((u8*)lightData + 0x54));
}

float scnVlGetRange(CLight* light) { return light->unk3C; }

void scnVlSetSlotFld(CLightEnv* env, u32 val, u32 idx) { env->mSlotFields[idx] = val; }

// Retail CScnVirtualLight::update: per-frame virtual-light update. Applies the pooled
// light data (`data`) with the given position/fade inputs, then - when the
// pool's flag is clear - pushes the environment's slots into the scene data
// (exportSlotLights). Finally walks the 128 light-handle slots (mLightSlots):
// every armed slot within range of `vec` gets a CLight record from the
// data's light array (0x40 stride, at most 8), with distance-based intensity
// falloff toward AA74 * range.
void CScnVirtualLight::update(CScnEnvLgtData* data, const ml::CVec3* vec, int mode, f32 height) {
    u32 enabled = getEnabled();
    CLight* dst;
    data->updateShape(vec, mode, enabled, height + getFade());
    if (checkBitFlag(getSubField7C(mScene)) != 0) {
        getSubField7C(mScene)->scnLgtGatherLights(data, (void*)vec, height);
    } else {
        // Retail default-constructs an unused colour here (the ml::CCol4()
        // call at the head of this branch).
        ml::CCol4 unused;
        CLightEnv* p = scnVlPtrVal14(scnVlGetHandle(scnVlGetVal64(mScene)));
        if (scnVlTestBit0(data) != 0) {
            p->exportSlotLights(data, 3);
        } else {
            p->exportSlotLights(data, 0);
        }
    }
    if (mSlotCount != 0) {
        Vec v8;
        // Declaration order drives callee-saved coloring (first -> highest):
        // retail colors dst>step>count>i>j descending.
        int step;
        int count;
        int i;
        int j;
        f32 f31v;
        CLight* base;
        // if/else (not ternary): gives step a two-path merged web like retail.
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
                    noopAnimVec3(&v8);
                    scnVlVecSub((Vec*)scnVlGetPad04(
                                      mLightSlots[j]),
                                  (Vec*)&v8, (const Vec*)vec);
                    f32 dist2 = cfCam_vecLenSq(&v8);
                    f32 range = height + scnVlGetRange(
                                         mLightSlots[j]);
                    if (range * range >= dist2) {
                        dst->copy(mLightSlots[j]);
                        f32 scaled = f31v * range;
                        if (scaled * scaled < dist2) {
                            dst->scaleColor((range - safeFSqrt(dist2)) /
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
    return testFlagMask(&data->mFlags, 1);
}

u32 scnVlGetCount(CScnEnvLgtData* data) { return data->mActiveLightCount; }

CLight* scnVlSlotAt(CScnEnvLgtData* data, u32 idx) { return &data->mLights[idx]; }

// Retail CScnVirtualLight::dispatchNode: switch on the type of the light the
// reslist iterator points at and bind it into the light environment:
// 1 = ambient (blendSlotAmbient), 2 = directional with Euler angles
// (bindOrientedLight), 3 = point (bindAttenuatedLight), 4 = spot
// (bindSpotLight). Each case dereferences the iterator again (retail calls
// operator* per case) and passes the light's colour (getColor, by value).
void CScnVirtualLight::dispatchNode(CLightEnv* env, reslist<CVirtualLightObj*>::iterator it) {
    // Function-scope floats in this order give retail's f28-f31 colouring
    // across the cases (searched over all 5040 declaration orders).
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

// Allocate a free slot from the 128-slot light pool: find the first handle
// slot whose pointer is null, link it to the record array entry and bump the
// slot count, returning the handle. The member
// re-reads in the success path (mLightSlots / mSlotCount) mirror the retail loads.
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

// Free a pool slot: find the handle that points at `slot`, reset the light
// (LightCtlSetAttnMode), clear the handle and decrement the slot count, clamped at
// 0. The mLightSlots base reload every iteration mirrors the retail aliasing
// loads around the bl.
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

// Advance the light blend: bump the +0xBC factor toward a clamp (add+upper
// bound when `flag` is set, subtract+lower bound otherwise), then blend the
// two position vec4s (+0x9C scaled by t, +0x8C scaled by 1-t) into +0xAC
// (retail CScnVirtualLight::blendStep).
void CScnVirtualLight::blendStep(int flag) {
    if (flag != 0) {
        // Declaration order fixes fpr assignment (lim=f0, step=f1,
        // cur=f2); initializing cur before step puts the member load first
        // in the instruction stream, as retail.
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
    ml::CCol4 v18 = field_0x9C * field_0xBC;
    copyCol4(&field_0xAC, &v18);
    ml::CCol4 v8 = field_0x8C * (1.0f - field_0xBC);
    scnVlCol4Add(&field_0xAC, &v8);
}

// Retail scnVlCol4Add: colour += (a.c += b.c per component). The bl from
// CScnVirtualLight::blendStep out-of-line (retail calls it; the trivial body would otherwise
// be inlined, dropping the call-site reloc).
void scnVlCol4Add(ml::CCol4* a, const ml::CCol4* b) {
    a->r += b->r;
    a->g += b->g;
    a->b += b->b;
    a->a += b->a;
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.bss] 0x80658648-0x80658658 (16B): shared vec4 (declared extern in
// CScnVirtualLight.hpp). Retail's static initializer tail-calls
// ml::CCol4(f32, f32, f32, f32) on it.
ml::CCol4 sVlBlendVec(0.5f, 0.5f, 0.5f, 1.0f);
