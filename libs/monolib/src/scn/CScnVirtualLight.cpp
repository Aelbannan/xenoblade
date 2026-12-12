// Auto-scaffolded catalog TU for monolib/src/scn/CScnVirtualLight
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/monolib/src/scn/CScnVirtualLight.hpp"
#include "monolib/util/MemManager.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnFilterMan.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include <new>

void scnVlInitVec4(void* vec) {}

// _reslist_base<CVirtualLightObjPtr> ctor (retail __ct__804920B0): installs
// the base vtable, zeroes the storage fields and links the sentinel node
// onto itself. The unit's -inline noauto policy keeps the bl from the derived
// ctor __ct__80492074 (retail keeps the base init out-of-line, cf.
// CScnFilterMan). extern "C" keeps the bl reloc flat-named (C++ linkage would
// mangle the __ct__ name with the arg types).
extern "C" void __ct__804920B0(CScnVirtualLightReslist* obj) {
    obj->mVtable = (void*)lbl_eu_80526448;
    obj->mList = nullptr;
    obj->mCapacity = 0;
    obj->field_0x1C = false;
    obj->mStartNodePtr = &obj->mStartNode;
    obj->mStartNodePtr->mNext = &obj->mStartNode;
    obj->mStartNodePtr->mPrev = obj->mStartNode.mNext;
}

// reslist<CVirtualLightObjPtr> ctor (retail __ct__80492074): base init then
// install the derived vtable (flattened-name pattern, cf. CScnFilterMan).
// extern "C" keeps the emitted symbol flat-named so the exact-name match
// (unit sweep) resolves it; the bl to the base ctor stays flat too.
extern "C" CScnVirtualLightReslist* __ct__80492074(CScnVirtualLightReslist* obj) {
    __ct__804920B0(obj);
    obj->mVtable = (void*)lbl_eu_80526430;
    return obj;
}

// CScnVirtualLight constructor: stores the scene pool, seeds the allocation
// handle to INVALID, default-constructs the four reslists (__ct__80492074)
// and the three blend vec4s (scnVlInitVec4), arms the enabled byte, then
// fetches the pool's ALLOC_HANDLE through CScnItemPool_resolveScene + the
// vtable+0x2C virtual and creates the manager region. The reslists reserve
// 8/8/8/2 nodes, the CLight[0x80] / LightObj[0x80] arrays are built with
// __construct_new_array and cross-linked via LightCtlSetObj, the 128-slot
// allocation is created, and the lights are initialized by scnVlInitLights.
CScnVirtualLight::CScnVirtualLight(CScnVirtualLightSrc* src) {
    this->mSub = src;
    this->value08 = (u32)-1;
    __ct__80492074(&this->res_0C);
    __ct__80492074(&this->res_2C);
    __ct__80492074(&this->res_4C);
    __ct__80492074(&this->res_6C);
    scnVlInitVec4(&this->field_0x8C);
    scnVlInitVec4(&this->field_0x9C);
    scnVlInitVec4(&this->field_0xAC);
    f32 d4 = 5.0f;
    // comma sequencing pins the byte store ahead of the float store
    this->enabled = 1, this->valueD4 = d4;
    u32 handle = ((CScnVirtualLightHandleSrc*)CScnItemPool_resolveScene(src))->GetHandle();
    this->value08 = mtl::MemManager::create(handle, 0x10000, "VLGT Mem");
    scnVlReserve(&this->res_0C, this->value08, 8);
    scnVlReserve(&this->res_2C, this->value08, 8);
    scnVlReserve(&this->res_4C, this->value08, 8);
    scnVlReserve(&this->res_6C, this->value08, 2);
    this->mCLights = (CLight*)__construct_new_array(
        mtl::MemManager::allocate_array(0x2010, this->value08),
        &__ct__6CLightFv, &__dt__6CLightFv, 0x40, 0x80);
    this->mLightObjs = (nw4r::g3d::LightObj*)__construct_new_array(
        mtl::MemManager::allocate_array(0x2210, this->value08),
        &__ct__Q34nw4r3g3d8LightObjFv, &__dt__Q34nw4r3g3d8LightObjFv, 0x44,
        0x80);
    int i = 0;
    do {
        LightCtlSetObj(&this->mCLights[i], reinterpret_cast<int>(&this->mLightObjs[i]));
        i++;
    } while (i < 0x80);
    this->mExtraAlloc = (u32*)mtl::MemManager::allocate_head(this->value08, 0x200, 4);
    scnVlInitLights(this);
}

// Empty deleting destructor (retail keeps the delete-if-flag epilogue).
CLight::~CLight() {}

// Empty deleting destructor (retail keeps the delete-if-flag epilogue).
CVirtualLightObj::~CVirtualLightObj() {}

// Item-destroy hook for the reslist clear walk (retail body is just blr);
// the bl from scnVlClearList's clear loop stays out-of-line.
void scnVlItemNop(CVirtualLightObj** item) {}

// Reset a node's mNext to null after its item is destroyed (retail
// scnVlZeroNext: li r0,0; stw r0,0(r4); blr). The bl from scnVlClearList's
// clear loop stays out-of-line (the trivial body would otherwise be inlined,
// dropping the retail call-site reloc; see -inline noauto).
void scnVlZeroNext(void* node, void* out) { *(u32*)out = 0; }

// (memberized: scnVlAllocNodes -> CScnVirtualLightReslist::VlAllocNodes; declaration moved into class CScnVirtualLightReslist)
void scnVlReserve(void* list, u32 handle, int capacity) {
    ((CScnVirtualLightReslist*)list)->VlAllocNodes(handle, capacity);
}


// Base reslist teardown helper (retail scnVlClearList; the unit's
// -inline noauto policy keeps it out-of-line).
// (memberized: scnVlClearList -> CScnVirtualLightReslist::VlClearList; declaration moved into class CScnVirtualLightReslist)

extern "C" void __dt__804923A0(CScnVirtualLightReslist* obj);
void scnVlDtorList(CScnVirtualLightReslist* list) {
    __dt__804923A0(list);
}

// Destroy the scene light manager: reset via scnVlResetMgr, destroyList the
// four reslists (scnVlDtorList), free the CLight/LightObj arrays and the
// extra allocation, erase the resource id, then run each reslist's explicit
// dtor (retail __dt__reslist_CVirtualLightObj, flat-name import) in reverse
// member order. The virtual dtor supplies the deleting epilogue
// (flag > 0 -> __dl__FPv).
CScnVirtualLight::~CScnVirtualLight() {
    scnVlResetMgr(this, 0);
    scnVlDtorList(&res_0C);
    scnVlDtorList(&res_4C);
    scnVlDtorList(&res_2C);
    scnVlDtorList(&res_6C);
    if (mCLights != nullptr) {
        delete[] mCLights;
        mCLights = nullptr;
    }
    if (mLightObjs != nullptr) {
        delete[] mLightObjs;
        mLightObjs = nullptr;
    }
    mtl::MemManager::deallocate(mExtraAlloc);
    mtl::MemManager::erase(value08);
    __dt__reslist_CVirtualLightObj(&res_6C, -1);
    __dt__reslist_CVirtualLightObj(&res_4C, -1);
    __dt__reslist_CVirtualLightObj(&res_2C, -1);
    __dt__reslist_CVirtualLightObj(&res_0C, -1);
}

// destroyList for the virtual-light reslist (retail __dt__804923A0): run the
// base list teardown, free the node array unless it is externally owned
// (field_0x1C), and reset the capacity. The tail call `b __dt__804923A0`
// from scnVlDtorList stays out-of-line (-inline noauto).
void __dt__804923A0(CScnVirtualLightReslist* obj) {
    obj->VlClearList();
    if (obj->field_0x1C == false && obj->mList != nullptr) {
        delete[] obj->mList;
        obj->mList = nullptr;
    }
    obj->mCapacity = 0;
}


// Walk the ring from `b` while the value at scnVlNodeItem(b) differs from
// *d (scnVlWordsNe tests the pair, scnVlAdvance advances), then copy `b`
// into `a` (retail scnVlFindNode).
// Walk the ring from `b` while the value at scnVlNodeItem(b) differs from
// *d (scnVlWordsNe tests the pair, scnVlAdvance advances), then copy `b`
// into `a` (retail scnVlFindNode). The body/check/end labels mirror the
// retail loop rotation (body below the head with an initial jump over); the
// `cur` local keeps MWCC's cmplw operand order (rA = the call-derived value).
void scnVlFindNode(int* a, u32* b, const u32* c, const u32* d) {
    goto check;
body:
    scnVlAdvance(b);
check:
    if (!scnVlWordsNe(b, c)) {
        goto end;
    }
    CVirtualLightObj* cur = *scnVlNodeItem(b);
    if ((u32)cur == *d) {
        goto end;
    }
    goto body;
end:
    scnVlCopyWord(a, (int*)b);
}

void scnVlSetValue(void* lightData, u32 val) { ((CScnVirtualLightData*)lightData)->value00 = val; }

void scnVlLoadValue(CScnVirtualLightData* lightData, CScnVirtualLightValueSrc* src) {
    scnVlSetValue(lightData, *src->mValue);
}

CVirtualLightObj** scnVlNodeItem(void* node){ return &(*(CScnVirtualLightNode**)node)->mItem; }

void scnVlAdvance(u32* cursor) { *cursor = *(u32*)(*(u32**)cursor); }

// retail: lwz r4,0x4(r4); b scnVlSetValue (r3 passes through). The bl from
// scnVlInsertItem stays out-of-line (retail calls it).
void scnVlCopyValue(void* lightData, void* src) { scnVlSetValue(lightData, (u32)((CScnVirtualLightValueSrc*)src)->mValue); }

// Word-compare helper (retail scnVlWordsNe): returns *a != *b. The bl from
// scnVlFindNode stays out-of-line (retail calls it).
u32 scnVlWordsNe(const u32* a, const u32* b) {
    return *a != *b;
}

// (memberized: scnVlClearList -> CScnVirtualLightReslist::VlClearList; declaration moved into class CScnVirtualLightReslist)
void scnVlClearThunk(void* list) { ((CScnVirtualLightReslist*)list)->VlClearList(); }

int* scnVlCopyWord(int* dst, int* src){
    *dst = *src;
    return dst;
}

// Erase the node pointed to by *in from its ring: unlink it, destroy its
// item (scnVlItemNop), reset it (scnVlZeroNext) and write the following
// node to *out via scnVlSetValue (retail scnVlUnlinkNode). The *in re-reads
// mirror the retail aliasing reloads around the two calls.
void scnVlUnlinkNode(CScnVirtualLightData* out, CScnVirtualLightReslist* list,
                              CScnVirtualLightNode** in) {
    CScnVirtualLightNode* node = *in;
    CScnVirtualLightNode* prev = node->mPrev;
    CScnVirtualLightNode* next = node->mNext;
    prev->mNext = next;
    next->mPrev = prev;
    scnVlItemNop(&(*in)->mItem);
    scnVlZeroNext(list, *in);
    scnVlSetValue(out, (u32)next);
}

void scnVlStoreWord(int* dst, int* src){
    *dst = *src;
}

// Retail scnVlInitLights: reset the manager (scnVlResetMgr), then build the
// light slots. Each slot is a pair of vector builders - a vec3 direction
// (writeVec3f) and a vec4 color (ml::CCol4) - feeding
// scnVlMakeAmb0C (ambient) / scnVlMakeDir0C (directional); the +0x4C/+0x2C/
// +0x6C reslists share the sVlBlendVec vec4 (scnVlMakeAmb4C/DE0/DFC).
// Ends by seeding the blend fields (+0x8C/+0x9C/+0xAC) with the AA14 vec4
// and the +0xBC factor with AA24.
void scnVlInitLights(CScnVirtualLight* lightMgr) {
    ml::CVec3 v_b8;
    ml::CVec3 v_98;
    ml::CVec3 v_78;
    ml::CVec3 v_58;
    ml::CVec3 v_38;
    ml::CVec3 v_18;
    // Direction-pointer group declared as plain locals (colors r30 in
    // retail); the B60C result feeding scnVlMakeDir2C is a nested call temp,
    // not a named local, so it takes its own callee-saved register (r31).
    ml::CVec3* p_b8;
    ml::CVec3* p_98;
    ml::CVec3* p_78;
    ml::CVec3* p_58;
    ml::CVec3* p_38;
    scnVlResetMgr(lightMgr, 0);
    scnVlMakeAmb0C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  1.0f);
    p_b8 = writeVec3f(&v_b8, -4.0f, 4.0f,
                         -4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  p_b8, 1.0f);
    p_98 = writeVec3f(&v_98, 4.0f, 4.0f,
                         4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  p_98, 1.0f);
    p_78 = writeVec3f(&v_78, 4.0f, 4.0f,
                         4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  p_78, 1.0f);
    p_58 = writeVec3f(&v_58, 4.0f, 4.0f,
                         4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  p_58, 1.0f);
    p_38 = writeVec3f(&v_38, 4.0f, 4.0f,
                         4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f),
                  p_38, 1.0f);
    scnVlMakeAmb4C((CScnVirtualLightData*)lightMgr, sVlBlendVec, 1.0f);
    scnVlMakeAmb2C((CScnVirtualLightData*)lightMgr, sVlBlendVec, 1.0f);
    scnVlMakeDir2C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.4000000059604645f, 0.34117648005485535f,
                            0.29411765933036804f, 1.0f),
                  writeVec3f(&v_18, -3.0f, 5.0f, -3.0f),
                  1.0f);
    scnVlMakeAmb6C((CScnVirtualLightData*)lightMgr, sVlBlendVec, 1.0f);
    ml::CCol4 v_8(0.5f, 0.5f, 0.5f, 1.0f);
    u32* d = copyWord4((u32*)&lightMgr->field_0xAC, (const u32*)&v_8);
    d = copyWord4((u32*)&lightMgr->field_0x9C, d);
    copyWord4((u32*)&lightMgr->field_0x8C, d);
    lightMgr->field_0xBC = 0.0f;
}

// Creates a CVirtualLightAmb for the given light-data field and initializes it
// from `data` (4 words) and `val`, returning the new light. Wrapper family:
// scnVlMakeAmb0C/DD4/DE0/DFC. extern "C" keeps the caller relocs (and the
// emitted symbol) flat; taking &ptr pins the light to the frame like retail.
extern "C" CVirtualLightAmb* scnVlCreateAmb(CScnVirtualLightData* lightData, u8* field,
                              const ml::CCol4& data, f32 val) {
    CVirtualLightAmb* ptr;
    ptr = new (lightData->value08) CVirtualLightAmb;
    scnVlInsertItem((CScnVirtualLightData*)field, (u32)&ptr);
    copyWord4Offset((u32*)ptr, (const u32*)&data);
    scnVlSetIntens((CScnVirtualLightData*)ptr, val);
    return ptr;
}

// Same family as scnVlCreateAmb but with the extra 3-float `val` pointer (r6)
// and the f32 scalar in f1; creates+initializes the light object at `field`.
// Direction-vector -> dir-light angles (cfCam_vecToAngles family):
// t1 = mulSda(-atan2(-x, z)), len = sqrt(x*x + z*z) feeds the second atan2
// as t2 = mulSda(atan2(-y, len)). Passing z/len explicitly is what makes
// MWCC hoist the z load (f2) up front and keep the fmr f2,f1 of the sqrt
// result like retail.
extern "C" void scnVlDirFromVec(CScnVirtualLightData* lightData, u8* field,
                              const ml::CCol4& data, const ml::CVec3* val,
                              f32 value) {
    f32 t1 = cfCam_mulSda2Const(-atan2AnimFIdx(-val->x, val->z));
    f32 len = safeFSqrt(val->x * val->x + val->z * val->z);
    f32 t2 = cfCam_mulSda2Const(atan2AnimFIdx(-val->y, len));
    scnVlCreateDir(lightData, field, data, value, t1, t2);
}

void scnVlMakeAmb0C(CScnVirtualLightData* lightData, const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(lightData, &lightData->_0C[0], arg, val);
}

// scnVlDirFromVec variant: also passes a 3-float `val` (direction) in r6, and an
// f32 scalar in f1 (see scnVlDirFromVec's own body for how it consumes them).
void scnVlMakeDir0C(CScnVirtualLightData* lightData, const ml::CCol4& arg,
                   const ml::CVec3* val, f32 value) {
    scnVlDirFromVec(lightData, &lightData->_0C[0], arg, val, value);
}

void scnVlMakeAmb4C(CScnVirtualLightData* lightData, const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(lightData, (u8*)&lightData->value4C, arg, val);
}

void scnVlMakeAmb2C(CScnVirtualLightData* lightData, const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(lightData, (u8*)&lightData->value2C, arg, val);
}

void scnVlMakeDir2C(CScnVirtualLightData* lightData, const ml::CCol4& arg,
                   const ml::CVec3* val, f32 value) {
    scnVlDirFromVec(lightData, (u8*)&lightData->value2C, arg, val, value);
}

void scnVlMakeAmb6C(CScnVirtualLightData* lightData, const ml::CCol4& arg, f32 val) {
    scnVlCreateAmb(lightData, &lightData->_6C[0], arg, val);
}

// Retail scnVlInitLights2: richer sibling of scnVlInitLights - five directional
// slots built from (vec3 direction via writeVec3f, vec3 copy via
// scaleVec3f, vec4 color via ml::CCol4) before the shared
// sVlBlendVec vec4 feeds scnVlMakeAmb4C/DE0/DFC, plus the same blend
// seed tail.
void scnVlInitLights2(CScnVirtualLight* lightMgr) {
    ml::CVec3 v_e4;
    ml::CVec3 v_d8;
    ml::CVec3 v_bc;
    ml::CVec3 v_b0;
    ml::CVec3 v_94;
    ml::CVec3 v_88;
    ml::CVec3 v_6c;
    ml::CVec3 v_60;
    ml::CVec3 v_44;
    ml::CVec3 v_38;
    ml::CVec3 v_18;
    // The four main directional slots share one colour.
    ml::CCol4 dirColor(0.25f, 0.25f, 0.25f, 1.0f);
    // No named local for the B60C result feeding scnVlMakeDir2C: as a nested
    // call temp it gets its own callee-saved register (r31), leaving r30 for
    // the sVlBlendVec address constant, matching retail.

    scnVlResetMgr(lightMgr, 0);
    scnVlMakeAmb0C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f),
                  1.0f);
    scaleVec3f(&v_e4, writeVec3f(&v_d8, -0.578272f, 0.575502f,
                                        -0.578272f),
                  4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr, dirColor, &v_e4, 1.0f);
    scaleVec3f(&v_bc, writeVec3f(&v_b0, 0.577489f, 0.577074f,
                                        0.577489f),
                  4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr, dirColor, &v_bc, 1.0f);
    scaleVec3f(&v_94, writeVec3f(&v_88, -0.56259f, 0.556509f,
                                        0.611383f),
                  4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr, dirColor, &v_94, 1.0f);
    scaleVec3f(&v_6c, writeVec3f(&v_60, 0.554256f, 0.578181f,
                                        -0.598755f),
                  4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr, dirColor, &v_6c, 1.0f);
    // The fifth directional slot uses its own colour.
    ml::CCol4 fifthColor(0.1f, 0.1f, 0.1f, 1.0f);
    scaleVec3f(&v_44, writeVec3f(&v_38, 0.001649f, -0.8954f,
                                        0.445259f),
                  4.0f);
    scnVlMakeDir0C((CScnVirtualLightData*)lightMgr, fifthColor, &v_44, 1.0f);
    scnVlMakeAmb4C((CScnVirtualLightData*)lightMgr, sVlBlendVec, 1.0f);
    scnVlMakeAmb2C((CScnVirtualLightData*)lightMgr, sVlBlendVec, 1.0f);
    scnVlMakeDir2C((CScnVirtualLightData*)lightMgr,
                  ml::CCol4(0.4000000059604645f, 0.34117648005485535f,
                            0.29411765933036804f, 1.0f),
                  writeVec3f(&v_18, -3.0f, 5.0f, -3.0f),
                  1.0f);
    // Fresh address expression for the tail call keeps the label web short.
    scnVlMakeAmb6C((CScnVirtualLightData*)lightMgr, sVlBlendVec, 1.0f);
    ml::CCol4 v_8(0.5f, 0.5f, 0.5f, 1.0f);
    u32* d = copyWord4((u32*)&lightMgr->field_0xAC, (const u32*)&v_8);
    d = copyWord4((u32*)&lightMgr->field_0x9C, d);
    copyWord4((u32*)&lightMgr->field_0x8C, d);
    lightMgr->field_0xBC = 0.0f;
}

// Retail scnVlSetIntens: store `val` into the light's +0x14 field. The bl from
// scnVlCreateAmb stays out-of-line (retail calls it; the trivial store body
// would otherwise be inlined, dropping the call-site reloc).
void scnVlSetIntens(CScnVirtualLightData* lightData, float val) { lightData->value14 = val; }

// Forward decls for the reslist item-insert helpers (defined below; the
// scnVlCopyValue / scnVlInsertItem wrappers reference them).
extern "C" CScnVirtualLightNode* scnVlAllocNode(CScnVirtualLightReslist* list, u32 val);
CScnVirtualLightNode* scnVlFindFree(CScnVirtualLightReslist* list);
void scnVlSetItem(CVirtualLightObj** item, u32 val);
void scnVlLinkNode(u32* out, CScnVirtualLightData* lightData,
                                                   u32* in, u32 arg2);

// Copy the light-data value at lightData+4 into *inValue, then hand off to the
// reslist insert helper (retail scnVlInsertItem). outValue is declared first so
// MWCC gives it the higher stack slot (sp+0xC) and inValue sp+0x8 (retail
// order: first call writes sp+8, second call reads sp+8 / writes sp+0xC).
// The bl from scnVlCreateAmb stays out-of-line (retail calls it).
void scnVlInsertItem(CScnVirtualLightData* lightData, u32 arg2) {
    u32 outValue;
    u32 inValue;
    scnVlCopyValue(&inValue, lightData);
    scnVlLinkNode(&outValue, lightData, &inValue, arg2);
}

// (retail scnVlLinkNode) reslist item-insert step: allocate a node for arg2,
// link it before the node pointed to by *in (the sentinel; this is the
// push_back shape) and write the new node to *out via scnVlSetValue. The
// repeated *in loads mirror the retail aliasing reloads (non-const in keeps
// MWCC from caching the pointee across the node stores).
void scnVlLinkNode(u32* out, CScnVirtualLightData* lightData,
                                                   u32* in, u32 arg2) {
    CScnVirtualLightNode* node = scnVlAllocNode((CScnVirtualLightReslist*)lightData, arg2);
    node->mNext = (CScnVirtualLightNode*)*in;
    node->mPrev = ((CScnVirtualLightNode*)*in)->mPrev;
    ((CScnVirtualLightNode*)*in)->mPrev->mNext = node;
    ((CScnVirtualLightNode*)*in)->mPrev = node;
    scnVlSetValue(out, (u32)node);
}

// Allocate a node from the free slot and install `val` into its item slot
// (retail scnVlAllocNode; the push_front/back item-insert step).
CScnVirtualLightNode* scnVlAllocNode(CScnVirtualLightReslist* list, u32 val) {
    CScnVirtualLightNode* node = scnVlFindFree(list);
    scnVlSetItem(&node->mItem, val);
    return node;
}

// setItem for the reslist node (retail scnVlSetItem): placement-new a
// CVirtualLightObj* cell at *item via the placement-new operator
// (scnVlPlaceNew) and copy *val into it. try/catch is the retail setItem
// shape (forces MWCC's frame-pointer prologue).
void scnVlSetItem(CVirtualLightObj** item, u32 val) {
    CVirtualLightObj** p = (CVirtualLightObj**)scnVlPlaceNew((u8*)4, (u8*)item);
    if (p != NULL) {
        try {
            *p = *(CVirtualLightObj**)val;
        } catch (...) {
            throw;
        }
    }
}

// Placement-new operator (retail: mr r3,r4; blr). The `bl
// scnVlPlaceNew` at the setItem call sites out-of-line (a trivial body here
// would be inlined by MWCC, dropping the reloc the retail call sites have).
void* scnVlPlaceNew(void* obj, void* param){ return param; }

// Find the first free slot (mNext == 0) in the node array and return its
// address (retail scnVlFindFree). Retail uses the counted-loop form
// (mtctr/bdnz) with a byte-offset induction variable plus the index for the
// final mulli; the bl from scnVlAllocNode stays out-of-line.
CScnVirtualLightNode* scnVlFindFree(CScnVirtualLightReslist* list) {
    int capacity = list->mCapacity;
    int i;
    for (i = 0; i < capacity; i++) {
        if (list->mList[i].mNext == 0) {
            break;
        }
    }
    return &list->mList[i];
}

// Creates a CVirtualLightDir for the given light-data field and initializes it
// from `data` (4 words), `val1` and the two direction floats, returning the
// new light. Sibling of scnVlCreateAmb (amb variant); the if/else phi shape
// pins the store to the merge point like retail. The bl from
// scnVlDirFromVec out-of-line (retail calls it).
CVirtualLightDir* scnVlCreateDir(CScnVirtualLightData* lightData, u8* field, const ml::CCol4& data,
                   f32 val1, f32 val2, f32 val3) {
    CVirtualLightDir* ptr;
    ptr = new (lightData->value08) CVirtualLightDir;
    scnVlInsertItem((CScnVirtualLightData*)field, (u32)&ptr);
    copyWord4Offset((u32*)ptr, (const u32*)&data);
    scnVlSetIntens((CScnVirtualLightData*)ptr, val1);
    VirtLight_SetPair(ptr, val2, val3);
    return ptr;
}

// Sibling of scnVlApplyDir6C over the +0x4C reslist: applies `value`/`src` to
// every armed dir light, then stores the scaled vec4 into the +0x8C blend
// target and copies that into the +0xAC blend-current field.
extern "C" void scnVlApplyDir4C(CScnVirtualLight* lightMgr, const ml::CVec4* src, f32 value) {
    ml::CVec4 v18;                  // sp+0x18
    CScnVirtualLightNode* it;       // sp+0x14
    CScnVirtualLightNode* itTmp;    // sp+0x10
    CScnVirtualLightNode* end;      // sp+0xC
    CScnVirtualLightNode* endTmp;   // sp+0x8
    scnVlLoadValue((CScnVirtualLightData*)&itTmp, (CScnVirtualLightValueSrc*)&lightMgr->res_4C);
    scnVlCopyInt((int*)&it, (int*)&itTmp);
    while ((scnVlCopyValue(&endTmp, (CScnVirtualLightValueSrc*)&lightMgr->res_4C),
            scnVlIterNe((const u32*)&it, (const u32*)scnVlCopyInt((int*)&end, (int*)&endTmp))) != 0) {
        if (scnVlGetType((CScnVirtualLightData*)*(CVirtualLightObj**)scnVlIterItem(&it)) == 1) {
            copyWord4Offset((u32*)*(CVirtualLightObj**)scnVlIterItem(&it), (const u32*)src);
            scnVlSetIntens((CScnVirtualLightData*)*(CVirtualLightObj**)scnVlIterItem(&it), value);
        }
        scnVlIterNext((u32*)&it);
    }
    Env_ScaleVec4(&v18, src, value);
    copyWord4((u32*)&lightMgr->field_0x8C, (const u32*)&v18);
    copyWord4((u32*)&lightMgr->field_0xAC, (const u32*)&lightMgr->field_0x8C);
}

s32 scnVlGetType(CScnVirtualLightData* lightData) { return lightData->value2C; }

int* scnVlCopyInt(int* dst, int* src){
    *dst = *src;
    return dst;
}

void* scnVlIterItem(void* node){ return &(*(CScnVirtualLightNode**)node)->mItem; }

void scnVlIterNext(u32* cursor) { *cursor = *(u32*)(*(u32**)cursor); }

s32 scnVlIterNe(const u32* a, const u32* b) {
    return *a != *b;
}

// Apply `value` and the source vec4 `src` to every armed dir light in the
// +0x6C reslist (item +0x2C == 1), then copy the scaled vec4 into the +0x9C
// blend-start field. Iterates the reslist ring with the iterator-helper calls
// as retail does: begin via scnVlLoadValue + word copy, end re-fetched every
// iteration (scnVlCopyValue + copy), advance scnVlIterNext, deref scnVlIterItem.
// The item is re-dereferenced at every use (retail calls scnVlIterItem three
// times; MWCC cannot CSE the call across the other calls).
void scnVlApplyDir6C(CScnVirtualLight* lightMgr, const ml::CVec4* src, f32 value) {
    ml::CVec4 v18;                  // sp+0x18
    CScnVirtualLightNode* it;       // sp+0x14
    CScnVirtualLightNode* itTmp;    // sp+0x10
    CScnVirtualLightNode* end;      // sp+0xC
    CScnVirtualLightNode* endTmp;   // sp+0x8
    scnVlLoadValue((CScnVirtualLightData*)&itTmp, (CScnVirtualLightValueSrc*)&lightMgr->res_6C);
    scnVlCopyInt((int*)&it, (int*)&itTmp);
    while ((scnVlCopyValue(&endTmp, (CScnVirtualLightValueSrc*)&lightMgr->res_6C),
            scnVlIterNe((const u32*)&it, (const u32*)scnVlCopyInt((int*)&end, (int*)&endTmp))) != 0) {
        if (scnVlGetType((CScnVirtualLightData*)*(CVirtualLightObj**)scnVlIterItem(&it)) == 1) {
            copyWord4Offset((u32*)*(CVirtualLightObj**)scnVlIterItem(&it), (const u32*)src);
            scnVlSetIntens((CScnVirtualLightData*)*(CVirtualLightObj**)scnVlIterItem(&it), value);
        }
        scnVlIterNext((u32*)&it);
    }
    Env_ScaleVec4(&v18, src, value);
    copyWord4((u32*)&lightMgr->field_0x9C, (const u32*)&v18);
}

// Retail scnVlPushFrame: per-frame environment push. When the pool's flag bit
// is set, forwards (sub, env) to scnLgtDispatchEnv. Otherwise re-selects each of
// the four light slots (selectLightSlot) and re-dispatches every node of the
// reslists into the env (scnVlDispatchNode); then - when the manager is armed
// (valueCC) - walks the 128-slot light pool and copies nearby lights into the
// env's per-slot CLight banks (mSlotPtrs/mSlotCounts/mSlotFields). The local
// declaration order mirrors the retail stack layout (slot banks at sp+0x68..
// sp+0x38, then the four reslist-walk value/copy/end triples descending).
extern "C" void scnVlPushFrame(CScnVirtualLight* lightMgr, CLightEnv* env) {
    u32 slotFields[4];   // env mSlotFields (sp+0x68)
    u32 slotCounts[4];   // env mSlotCounts (sp+0x58)
    u32 slotPtrs[4];     // env mSlotPtrs (sp+0x48)
    ml::CVec3 v38;       // sp+0x38 (slot/camera delta)
    u32 v34, v30, v2c, v28;  // reslist walk values (sp+0x34/0x30/0x2c/0x28)
    u32 v24, v20;        // walk 1: copy/end (sp+0x24/0x20)
    u32 v1c, v18;        // walk 2
    u32 v14, v10;        // walk 3
    u32 vc, v8;          // walk 4
    // AA74 is the 0.9f literal at its single use site
    f32 range;           // light range returned by scnVlGetRange

    if (checkBitFlag(getSubField7C(lightMgr->mSub)) != 0) {
        scnLgtDispatchEnv(getSubField7C(lightMgr->mSub), env);
    } else {
        selectLightSlot(env, 0);
        scnVlLoadValue((CScnVirtualLightData*)&v34, (CScnVirtualLightValueSrc*)&lightMgr->res_0C);
        goto check1;
    body1:
        scnVlDispatchNode(lightMgr, env,
                      (CScnVirtualLightNode*)scnVlCopyWord((int*)&v24, (int*)&v34));
        scnVlAdvance(&v34);
    check1:
        scnVlCopyValue(&v20, &lightMgr->res_0C);
        if (scnVlWordsNe(&v34, &v20) != 0) {
            goto body1;
        }
        resetLightSlotIndex(env);
        selectLightSlot(env, 1);
        scnVlLoadValue((CScnVirtualLightData*)&v30, (CScnVirtualLightValueSrc*)&lightMgr->res_4C);
        goto check2;
    body2:
        scnVlDispatchNode(lightMgr, env,
                      (CScnVirtualLightNode*)scnVlCopyWord((int*)&v1c, (int*)&v30));
        scnVlAdvance(&v30);
    check2:
        scnVlCopyValue(&v18, &lightMgr->res_4C);
        if (scnVlWordsNe(&v30, &v18) != 0) {
            goto body2;
        }
        resetLightSlotIndex(env);
        selectLightSlot(env, 2);
        scnVlLoadValue((CScnVirtualLightData*)&v2c, (CScnVirtualLightValueSrc*)&lightMgr->res_2C);
        goto check3;
    body3:
        scnVlDispatchNode(lightMgr, env,
                      (CScnVirtualLightNode*)scnVlCopyWord((int*)&v14, (int*)&v2c));
        scnVlAdvance(&v2c);
    check3:
        scnVlCopyValue(&v10, &lightMgr->res_2C);
        if (scnVlWordsNe(&v2c, &v10) != 0) {
            goto body3;
        }
        resetLightSlotIndex(env);
        selectLightSlot(env, 3);
        scnVlLoadValue((CScnVirtualLightData*)&v28, (CScnVirtualLightValueSrc*)&lightMgr->res_6C);
        goto check4;
    body4:
        scnVlDispatchNode(lightMgr, env,
                      (CScnVirtualLightNode*)scnVlCopyWord((int*)&vc, (int*)&v28));
        scnVlAdvance(&v28);
    check4:
        scnVlCopyValue(&v8, &lightMgr->res_6C);
        if (scnVlWordsNe(&v28, &v8) != 0) {
            goto body4;
        }
        resetLightSlotIndex(env);
    }
    if (lightMgr->valueCC != 0) {
        u32* p58;
        u32* p68;
        u32* p48;
        u32 cam = scnVlGetCamId((CScnCameraMan*)scnVlGetVal68((CScnVirtualLightData*)lightMgr->mSub));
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
            if (lightMgr->mExtraAlloc[j] != 0) {
                if (scnVlTestArmed((CScnVirtualLightData*)lightMgr->mExtraAlloc[j]) != 0) {
                    p58 = &slotCounts[0];
                    p68 = &slotFields[0];
                    p48 = &slotPtrs[0];
                    for (int i = 0; i < 4; i++) {
                        if ((s32)*p68 < (s32)*p58) {
                            if (scnVlTestFlags((CScnVirtualLightData*)lightMgr->mExtraAlloc[j],
                                              1u << i) != 0) {
                                noopAnimVec3(&v38);
                                Vec* camPos =
                                    (Vec*)scnVlGetOff10C((void*)cam);
                                scnVlVecSub((Vec*)scnVlGetPad04(
                                                  (CScnVirtualLightData*)lightMgr->mExtraAlloc[j]),
                                              (Vec*)&v38, camPos);
                                f32 dist2 = cfCam_vecLenSq(&v38);
                                range = scnVlGetRange((CScnVirtualLightData*)lightMgr->mExtraAlloc[j]);
                                if (range * range >= dist2) {
                                    LightCtlCopyObj(
                                        (CLight*)(*p48 + *p68 * 64),
                                        lightMgr->mExtraAlloc[j]);
                                    f32 scaled = range * 0.9f;
                                    if (scaled * scaled < dist2) {
                                        LightCtlScaleColor(
                                            (CLight*)(*p48 + *p68 * 64),
                                            (range - safeFSqrt(dist2)) /
                                                (range - scaled));
                                    } else {
                                        LightCtlScaleColor(
                                            (CLight*)(*p48 + *p68 * 64),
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
                if (slotCount >= (int)lightMgr->valueCC) break;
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

// Item-destroy helper family used by scnVlPushFrame / scnVlUpdate. The retail
// `bl` at the scnVlPushFrame call sites stays out-of-line (-inline noauto; the
// trivial load bodies would otherwise be inlined, dropping the retail call
// relocs).
int scnVlGetCamId(CScnCameraMan* cam) {
    return (int)cam->findItem(cam->mCamId);
}

u32 scnVlGetVal68(CScnVirtualLightData* lightData) { return lightData->value68; }

u32 scnVlGetSlotFld(void* env, u32 idx) { return *(u32*)((u8*)env + idx*4 + 0x1160); }

u32 scnVlGetSlotCnt(void* env, u32 idx) { return *(u32*)((u8*)env + idx*4 + 0x1150); }

u32 scnVlGetSlotPtr(void* env, u32 idx) { return *(u32*)((u8*)env + idx*4 + 0x1140); }

s32 scnVlTestArmed(CScnVirtualLightData* lightData) {
    return testFlagMask(&lightData->value30, 0x10000);
}

s32 scnVlTestFlags(CScnVirtualLightData* lightData, u32 flags) {
    return testFlagMask(&lightData->value30, flags);
}

// scnVlVecSub (out = a - b): retail psq_l/ps_sub/psq_st kernel with the
// mr-swap entry and `b .+4` scheduler barrier (MWCC never emits ps from a
// pure scalar subtract; see CScnVirtualLight_ps.inl for the PS backend).
// The scalar body below is the PC/NONMATCHING fallback.
#include "monolib/scn/CScnVirtualLight_ps.inl"

u8* scnVlGetPad04(CScnVirtualLightData* lightData) { return &lightData->_04[0]; }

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
void* func_80493C10(void* lightData) {
    return (void*)((u8*)lightData + 0xB8);
}
void* scnVlGetOff10C(void* lightData) {
    return func_80493C10((void*)((u8*)lightData + 0x54));
}

float scnVlGetRange(CScnVirtualLightData* lightData) { return lightData->value3C; }

void scnVlSetSlotFld(void* env, u32 val, u32 idx) { *(u32*)((u8*)env + idx*4 + 0x1160) = val; }

// Retail scnVlUpdate: per-frame virtual-light update. Applies the pooled
// light data (`data`) with the given position/fade inputs, then - when the
// pool's flag is clear - pushes the environment's slots into the scene data
// (exportSlotLights). Finally walks the 128 light-handle slots (mExtraAlloc):
// every armed slot within range of `vec` gets a CLight record from the
// data's light array (0x40 stride, at most 8), with distance-based intensity
// falloff toward AA74 * range.
void scnVlUpdate(CScnVirtualLight* lightMgr, CScnEnvLgtData* data,
                              const ml::CVec3* vec, int mode, f32 f1) {
    ml::CCol4 v18;
    ml::CVec3 v8;
    u32 enabled = scnVlGetEnabled((CScnVirtualLightData*)lightMgr);
    CLight* dst;
    scnVlUpdateShape(data, vec, mode, enabled, f1 + scnVlGetFade((CScnVirtualLightData*)lightMgr));
    if (checkBitFlag(getSubField7C(lightMgr->mSub)) != 0) {
        scnLgtGatherLights((CScnEnvLgtCtrlResList*)getSubField7C(lightMgr->mSub), data, (void*)vec, f1);
    } else {
        scnVlInitVec4(&v18);
        CScnVirtualLightData* p = (CScnVirtualLightData*)scnVlPtrVal14(
            (CScnVirtualLightData*)scnVlGetHandle((CScnVirtualLightData*)scnVlGetVal64((CScnVirtualLightData*)lightMgr->mSub)));
        if (scnVlTestBit0((CScnVirtualLightData*)data) != 0) {
            exportSlotLights((CLightEnv*)p, data, 3);
        } else {
            exportSlotLights((CLightEnv*)p, data, 0);
        }
    }
    if (lightMgr->valueCC != 0) {
        // Declaration order drives callee-saved coloring (first -> highest):
        // retail colors dst>step>count>i>j descending.
        int step;
        int count;
        int i;
        int j;
        f32 f31v;
        void* base;
        // if/else (not ternary): gives step a two-path merged web like retail.
        if (scnVlTestBit0((CScnVirtualLightData*)data) != 0) {
            step = 8;
        } else {
            step = 1;
        }
        count = (int)scnVlGetCount((CScnVirtualLightData*)data);
        base = scnVlSlotAt((void*)data, 0);
        f31v = 0.9f;
        dst = (CLight*)base + count;
        i = 0;
        j = 0;
        while (true) {
            if (lightMgr->mExtraAlloc[j] != 0) {
                if (scnVlTestArmed((CScnVirtualLightData*)lightMgr->mExtraAlloc[j]) != 0 &&
                    scnVlTestFlags((CScnVirtualLightData*)lightMgr->mExtraAlloc[j],
                                  (u32)step) != 0 &&
                    count < 8) {
                    noopAnimVec3(&v8);
                    scnVlVecSub((Vec*)scnVlGetPad04(
                                      (CScnVirtualLightData*)lightMgr->mExtraAlloc[j]),
                                  (Vec*)&v8, (const Vec*)vec);
                    f32 dist2 = cfCam_vecLenSq(&v8);
                    f32 range = f1 + scnVlGetRange(
                                         (CScnVirtualLightData*)lightMgr->mExtraAlloc[j]);
                    if (range * range >= dist2) {
                        LightCtlCopyObj(dst, lightMgr->mExtraAlloc[j]);
                        f32 scaled = f31v * range;
                        if (scaled * scaled < dist2) {
                            LightCtlScaleColor(dst, (range - safeFSqrt(dist2)) /
                                                   (range - scaled));
                        } else {
                            LightCtlScaleColor(dst, 1.0f);
                        }
                        dst++;
                        count++;
                    }
                }
                i++;
                if (i >= (int)lightMgr->valueCC) break;
            }
            j++;
            if (j >= 0x80) break;
        }
    }
    scnVlUpdateColor(data);
}

float scnVlGetFade(CScnVirtualLightData* lightData) { return lightData->valueD4; }

u32 scnVlGetEnabled(CScnVirtualLightData* lightData) {
    return lightData->enabled;
}

f32* scnVlPtrVal14(CScnVirtualLightData* lightData) { return &lightData->value14; }

u32 scnVlGetHandle(CScnVirtualLightData* lightData) { return lightData->value08; }

u32 scnVlGetVal64(CScnVirtualLightData* lightData) { return lightData->value64; }

s32 scnVlTestBit0(CScnVirtualLightData* lightData) {
    return testFlagMask(&lightData->value484, 1);
}

u32 scnVlGetCount(CScnVirtualLightData* lightData) { return lightData->value480; }

void* scnVlSlotAt(void* envData, u32 idx){ CLight* slots = (CLight*)envData; return &slots[idx]; }

// Retail scnVlDispatchNode: dispatch a light-environment slot setup on the type
// of the light object at *scnVlNodeItem(node) (+0x2C). The light's position
// comes from the vtable+0x0C virtual (ml::CVec3 by value); each type arms the
// slot's next light through the matching CVirtualLightObj.cpp helper:
// 1 = ambient (blendSlotAmbient), 2 = directional with Euler angles
// (bindOrientedLight), 3 = directional with a direction pointer (bindAttenuatedLight),
// 4 = spot with full params (bindSpotLight). The first parameter is unused
// (retail keeps r3 untouched). The dispatch is an if/else-if compare chain in
// retail (not a jump-table switch), and each case re-fetches the object via
// scnVlNodeItem like retail (the call result is never cached).
void scnVlDispatchNode(void* unused, CLightEnv* env,
                              CScnVirtualLightNode* node) {
    ml::CVec3 v38;   // sp+0x38 (case 1 position)
    ml::CVec3 v28;   // sp+0x28 (case 2 position)
    ml::CVec3 v18;   // sp+0x18 (case 3 position)
    ml::CVec3 v8;    // sp+0x08 (case 4 position)
    CScnVirtualLightData* obj;
    f32 angleY;
    f32 angleX;
    f32 color;
    void* p34;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    s32 type = scnVlGetType((CScnVirtualLightData*)*scnVlNodeItem(node));
    if (type == 1) {
        obj = (CScnVirtualLightData*)*scnVlNodeItem(node);
        v38 = ((CVirtualLightDispatch*)(void*)obj)->GetPosition();
        blendSlotAmbient(env, &v38);
    } else if (type == 2) {
        obj = (CScnVirtualLightData*)*scnVlNodeItem(node);
        angleY = scnVlGetAngleY((CScnVirtualLightData*)obj);
        angleX = scnVlGetAngleX((CScnVirtualLightData*)obj);
        v28 = ((CVirtualLightDispatch*)(void*)obj)->GetPosition();
        bindOrientedLight(env, (u32)&v28, angleX, angleY);
    } else if (type == 3) {
        obj = (CScnVirtualLightData*)*scnVlNodeItem(node);
        color = scnVlGetColor((void*)obj);
        p34 = scnVlPtrDir((void*)obj);
        v18 = ((CVirtualLightDispatch*)(void*)obj)->GetPosition();
        bindAttenuatedLight(env, (u32)&v18, (u32)p34, color);
    } else if (type == 4) {
        obj = (CScnVirtualLightData*)*scnVlNodeItem(node);
        // Fetch order mirrors retail (+0x48, +0x4C, ptr, +0x44, +0x40); the
        // spot helper receives d,c in f1/f2 and b,a in f3/f4.
        a = scnVlGetSpotA((void*)obj);
        b = scnVlGetSpotB((void*)obj);
        p34 = scnVlPtrSpotDir((void*)obj);
        c = scnVlGetSpotC((void*)obj);
        d = scnVlGetSpotD((void*)obj);
        v8 = ((CVirtualLightDispatch*)(void*)obj)->GetPosition();
        bindSpotLight(env, d, c, &v8, p34, b, a);
    }
}

float scnVlGetAngleX(CScnVirtualLightData* lightData) { return lightData->value34; }

float scnVlGetAngleY(CScnVirtualLightData* lightData) { return lightData->value38; }

void* scnVlPtrDir(void* lightData) { return (void*)((u8*)lightData + 0x34); }

float scnVlGetColor(void* lightData) { return ((CScnVirtualLightData*)lightData)->value40; }

float scnVlGetSpotD(void* lightData) { return ((CScnVirtualLightData*)lightData)->value40; }

float scnVlGetSpotC(void* lightData) { return ((CScnVirtualLightData*)lightData)->value44; }

void* scnVlPtrSpotDir(void* lightData) { return (void*)((u8*)lightData + 0x34); }

float scnVlGetSpotB(void* lightData) { return ((CScnVirtualLightData*)lightData)->value4C; }

float scnVlGetSpotA(void* lightData) { return ((CScnVirtualLightData*)lightData)->value48; }

// Allocate a free slot from the 128-slot light pool: find the first handle
// slot whose pointer is null, link it to the record array entry and bump the
// slot count, returning the handle (retail scnVlAllocSlot). The member
// re-reads in the success path (mHandles / mCount) mirror the retail loads.
extern "C" void* scnVlAllocSlot(CScnVirtualLightPool* pool) {
    for (int i = 0; i < 128; i++) {
        if (pool->mHandles[i] == 0) {
            pool->mHandles[i] = &pool->mRecords[i];
            pool->mCount++;
            return pool->mHandles[i];
        }
    }
    return 0;
}

// Free a pool slot: find the handle that points at `slot`, reset the light
// (LightCtlSetAttnMode), clear the handle and decrement the slot count, clamped at
// 0. The mHandles base reload every iteration mirrors the retail aliasing
// loads around the bl (retail scnVlFreeSlot).
extern "C" void scnVlFreeSlot(CScnVirtualLightPool* pool, CScnVirtualLightPoolSlot* slot) {
    for (int i = 0; i < 128; i++) {
        if (pool->mHandles[i] == slot) {
            LightCtlSetAttnMode((u8*)slot, 0);
            pool->mHandles[i] = 0;
            u32 count = pool->mCount - 1;
            pool->mCount = count;
            if ((s32)count < 0) {
                pool->mCount = 0;
            }
        }
    }
}

// Advance the light blend: bump the +0xBC factor toward a clamp (add+upper
// bound when `flag` is set, subtract+lower bound otherwise), then blend the
// two position vec4s (+0x9C scaled by t, +0x8C scaled by 1-t) into +0xAC
// (retail scnVlBlendStep).
extern "C" void scnVlBlendStep(CScnVirtualLightData* lightData, int flag) {
    if (flag != 0) {
        // Declaration order fixes fpr assignment (lim=f0, step=f1,
        // cur=f2); initializing cur before step puts the member load first
        // in the instruction stream, as retail.
        f32 lim = 1.0f;
        f32 step;
        f32 cur = lightData->field_0xBC;
        step = 0.04f;
        f32 v = cur + step;
        lightData->field_0xBC = v;
        if (v > lim) {
            lightData->field_0xBC = lim;
        }
    } else {
        f32 lim = 0.0f;
        f32 step;
        f32 cur = lightData->field_0xBC;
        step = 0.04f;
        f32 v = cur - step;
        lightData->field_0xBC = v;
        if (v < lim) {
            lightData->field_0xBC = lim;
        }
    }
    ml::CVec4 v18;
    ml::CVec4 v8;
    Env_ScaleVec4(&v18, (const ml::CVec4*)&lightData->field_0x9C, lightData->field_0xBC);
    copyWord4((u32*)&lightData->field_0xAC, (const u32*)&v18);
    Env_ScaleVec4(&v8, (const ml::CVec4*)&lightData->field_0x8C, 1.0f - lightData->field_0xBC);
    scnVlVec4Add((f32*)&lightData->field_0xAC, (const f32*)&v8);
}

// Retail scnVlVec4Add: vec4 += (a[i] += b[i]). The bl from
// scnVlBlendStep out-of-line (retail calls it; the trivial body would otherwise
// be inlined, dropping the call-site reloc).
void scnVlVec4Add(f32* a, const f32* b) {
    a[0] += b[0];
    a[1] += b[1];
    a[2] += b[2];
    a[3] += b[3];
}

// --- hard-symbol stubs (scaffold_hard_symbols) ---
// Static-init for the retail-owned vec4 object sVlBlendVec: fills it with
// (v, v, v, w) from the two sdata2 constants and tail-calls the vec4 setter.
extern "C" void sinit_80494300() {
    new (&sVlBlendVec) ml::CCol4(0.5f, 0.5f, 0.5f, 1.0f);
}

// clearList for the virtual-light reslist (retail scnVlClearList): walk the
// ring from the first node, destroy each node's item (scnVlItemNop) and
// reset its mNext (scnVlZeroNext), then relink the sentinel onto itself
// (reslist.hpp clearList shape).
void CScnVirtualLightReslist::VlClearList() {
    CScnVirtualLightNode* node = this->mStartNodePtr->mNext;
    while (node != this->mStartNodePtr) {
        CScnVirtualLightNode* cur = node;
        node = node->mNext;
        scnVlItemNop(&cur->mItem);
        scnVlZeroNext(this, cur);
    }
    this->mStartNodePtr->mNext = this->mStartNodePtr;
    this->mStartNodePtr->mPrev = this->mStartNodePtr;
}
// reserve the reslist node array (retail scnVlAllocNodes): allocate count*0xC
// bytes via MemManager::allocate_array, zero the mNext of the first `count`
// nodes (MWCC auto-unrolls the fill loop 8x with its overflow guards), then
// set the capacity. `handle` is passed through untouched to allocate_array.
void CScnVirtualLightReslist::VlAllocNodes(u32 handle, int capacity) {
    this->mList = (CScnVirtualLightNode*)mtl::MemManager::allocate_array((u32)capacity * 0xC, handle);
    for (int i = 0; i < capacity; i++) {
        this->mList[i].mNext = nullptr;
    }
    this->mCapacity = capacity;
}
// Retail scnVlResetMgr: scene-light reset. arg == 0 destroys every light
// object held by the four reslists (virtual deleting-dtor dispatch at vtable
// +0x8), clears each ring, zeroes the pool bound count and the 128-slot
// handle array. arg != 0 instead removes the single node whose item equals
// *arg, searching the four reslists in order and unlinking it via
// scnVlUnlinkNode. Frame slots mirror retail (first-declared -> higher
// offset); the destroy sequence re-calls scnVlNodeItem at every step like
// retail (the call result is never cached).
void scnVlResetMgr(CScnVirtualLight* lightMgr, int arg) {
    u32 it0;     // 0x88
    u32 it1;     // 0x84
    u32 it2;     // 0x80
    u32 it3;     // 0x7C
    u32 found;   // 0x78
    u32 e0;      // 0x74
    u32 e1;      // 0x70
    u32 e2;      // 0x6C
    u32 e3;      // 0x68
    u32 itA;     // 0x64
    u32 endA;    // 0x60
    u32 endA2;   // 0x5C
    u32 outA;    // 0x58
    u32 cpA;     // 0x54
    u32 foundB;  // 0x50
    u32 itB;     // 0x4C
    u32 endB;    // 0x48
    u32 endB2;   // 0x44
    u32 outB;    // 0x40
    u32 cpB;     // 0x3C
    u32 foundC;  // 0x38
    u32 itC;     // 0x34
    u32 endC;    // 0x30
    u32 endC2;   // 0x2C
    u32 outC;    // 0x28
    u32 cpC;     // 0x24
    u32 foundD;  // 0x20
    u32 itD;     // 0x1C
    u32 endD;    // 0x18
    u32 endD2;   // 0x14
    u32 outD;    // 0x10
    u32 cpD;     // 0x0C

    if (arg == 0) {
        // ---- clear walk: res_0C ----
        scnVlLoadValue((CScnVirtualLightData*)&it0, (CScnVirtualLightValueSrc*)&lightMgr->res_0C);
        goto check0;
    body0:
        if (*(u32*)scnVlNodeItem(&it0) != 0) {
            delete (CVirtualLightDispatch*)(*(void**)scnVlNodeItem(&it0));
            *(u32*)scnVlNodeItem(&it0) = 0;
        }
        scnVlAdvance(&it0);
    check0:
        scnVlCopyValue(&e0, &lightMgr->res_0C);
        if (scnVlWordsNe(&it0, &e0) != 0) {
            goto body0;
        }
        scnVlClearThunk(&lightMgr->res_0C);
        // ---- res_2C ----
        scnVlLoadValue((CScnVirtualLightData*)&it1, (CScnVirtualLightValueSrc*)&lightMgr->res_2C);
        goto check1;
    body1:
        if (*(u32*)scnVlNodeItem(&it1) != 0) {
            delete (CVirtualLightDispatch*)(*(void**)scnVlNodeItem(&it1));
            *(u32*)scnVlNodeItem(&it1) = 0;
        }
        scnVlAdvance(&it1);
    check1:
        scnVlCopyValue(&e1, &lightMgr->res_2C);
        if (scnVlWordsNe(&it1, &e1) != 0) {
            goto body1;
        }
        scnVlClearThunk(&lightMgr->res_2C);
        // ---- res_4C ----
        scnVlLoadValue((CScnVirtualLightData*)&it2, (CScnVirtualLightValueSrc*)&lightMgr->res_4C);
        goto check2;
    body2:
        if (*(u32*)scnVlNodeItem(&it2) != 0) {
            delete (CVirtualLightDispatch*)(*(void**)scnVlNodeItem(&it2));
            *(u32*)scnVlNodeItem(&it2) = 0;
        }
        scnVlAdvance(&it2);
    check2:
        scnVlCopyValue(&e2, &lightMgr->res_4C);
        if (scnVlWordsNe(&it2, &e2) != 0) {
            goto body2;
        }
        scnVlClearThunk(&lightMgr->res_4C);
        // ---- res_6C ----
        scnVlLoadValue((CScnVirtualLightData*)&it3, (CScnVirtualLightValueSrc*)&lightMgr->res_6C);
        goto check3;
    body3:
        if (*(u32*)scnVlNodeItem(&it3) != 0) {
            delete (CVirtualLightDispatch*)(*(void**)scnVlNodeItem(&it3));
            *(u32*)scnVlNodeItem(&it3) = 0;
        }
        scnVlAdvance(&it3);
    check3:
        scnVlCopyValue(&e3, &lightMgr->res_6C);
        if (scnVlWordsNe(&it3, &e3) != 0) {
            goto body3;
        }
        scnVlClearThunk(&lightMgr->res_6C);

        lightMgr->valueCC = 0;
        memset(lightMgr->mExtraAlloc, 0, 0x200);
        return;
    }

    // ---- arg != 0: remove the single node holding *arg ----
    // res_0C: find writes straight into `found`.
    scnVlCopyValue(&endA, &lightMgr->res_0C);
    scnVlLoadValue((CScnVirtualLightData*)&itA, (CScnVirtualLightValueSrc*)&lightMgr->res_0C);
    scnVlFindNode((int*)&found, &itA, &endA, (const u32*)&arg);
    scnVlCopyValue(&endA2, &lightMgr->res_0C);
    if (scnVlWordsNe(&found, &endA2) != 0) {
        if (*(u32*)scnVlNodeItem(&found) != 0) {
            delete (CVirtualLightDispatch*)(*(void**)scnVlNodeItem(&found));
            *(u32*)scnVlNodeItem(&found) = 0;
        }
        scnVlUnlinkNode((CScnVirtualLightData*)&outA, &lightMgr->res_0C,
                      (CScnVirtualLightNode**)scnVlCopyWord((int*)&cpA, (int*)&found));
        return;
    }

    // res_2C: find result is staged in foundB, then copied into `found`.
    scnVlCopyValue(&endB, &lightMgr->res_2C);
    scnVlLoadValue((CScnVirtualLightData*)&itB, (CScnVirtualLightValueSrc*)&lightMgr->res_2C);
    scnVlFindNode((int*)&foundB, &itB, &endB, (const u32*)&arg);
    scnVlStoreWord((int*)&found, (int*)&foundB);
    scnVlCopyValue(&endB2, &lightMgr->res_2C);
    if (scnVlWordsNe(&found, &endB2) != 0) {
        if (*(u32*)scnVlNodeItem(&found) != 0) {
            delete (CVirtualLightDispatch*)(*(void**)scnVlNodeItem(&found));
            *(u32*)scnVlNodeItem(&found) = 0;
        }
        scnVlUnlinkNode((CScnVirtualLightData*)&outB, &lightMgr->res_2C,
                      (CScnVirtualLightNode**)scnVlCopyWord((int*)&cpB, (int*)&found));
        return;
    }

    // res_4C
    scnVlCopyValue(&endC, &lightMgr->res_4C);
    scnVlLoadValue((CScnVirtualLightData*)&itC, (CScnVirtualLightValueSrc*)&lightMgr->res_4C);
    scnVlFindNode((int*)&foundC, &itC, &endC, (const u32*)&arg);
    scnVlStoreWord((int*)&found, (int*)&foundC);
    scnVlCopyValue(&endC2, &lightMgr->res_4C);
    if (scnVlWordsNe(&found, &endC2) != 0) {
        if (*(u32*)scnVlNodeItem(&found) != 0) {
            delete (CVirtualLightDispatch*)(*(void**)scnVlNodeItem(&found));
            *(u32*)scnVlNodeItem(&found) = 0;
        }
        scnVlUnlinkNode((CScnVirtualLightData*)&outC, &lightMgr->res_4C,
                      (CScnVirtualLightNode**)scnVlCopyWord((int*)&cpC, (int*)&found));
        return;
    }

    // res_6C
    scnVlCopyValue(&endD, &lightMgr->res_6C);
    scnVlLoadValue((CScnVirtualLightData*)&itD, (CScnVirtualLightValueSrc*)&lightMgr->res_6C);
    scnVlFindNode((int*)&foundD, &itD, &endD, (const u32*)&arg);
    scnVlStoreWord((int*)&found, (int*)&foundD);
    scnVlCopyValue(&endD2, &lightMgr->res_6C);
    if (scnVlWordsNe(&found, &endD2) != 0) {
        if (*(u32*)scnVlNodeItem(&found) != 0) {
            delete (CVirtualLightDispatch*)(*(void**)scnVlNodeItem(&found));
            *(u32*)scnVlNodeItem(&found) = 0;
        }
        scnVlUnlinkNode((CScnVirtualLightData*)&outD, &lightMgr->res_6C,
                      (CScnVirtualLightNode**)scnVlCopyWord((int*)&cpD, (int*)&found));
        return;
    }
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.bss] 0x80658648-0x80658658 (16B): shared vec4 written by sinit_80494300
// (declared extern in CScnVirtualLight.hpp).
ml::CCol4 sVlBlendVec;
