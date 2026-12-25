// Pools of the effect system: schedule resources, elements, items, effects and nodes.
// The code of a single schedule resource entry is CResEntry.cpp.

#include <harness_catalog.h>

#include <string.h>

#include "monolib/core/CSchedule.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/core/CResEntry.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/effect/CERand.hpp"

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/GX.h>
#include <revolution/TPL.h>

// Texture loaded last into a map. name-guess
struct CTexLoadCacheEntry {
    CResEntry* mRes; // 0x00
    s32 mIndex;    // 0x04
    s32 mWrap;     // 0x08
};

CTexLoadCacheEntry sTexLoadCache[8];

// The offsets of the file are not turned into addresses (TPLBind). name-guess
template <typename T>
static inline T* getTplData(TPLPalette* pal, T* offset) {
    return (T*)((u8*)pal + (u32)offset);
}

void SchedTex_ClearCache() {
    memset(sTexLoadCache, 0, sizeof(sTexLoadCache));
}

void CResEntry::loadTexture(s32 index, GXTexMapID texMap, GXTexWrapMode wrapMode) {
    if (!(sTexLoadCache[texMap].mRes == this && index == sTexLoadCache[texMap].mIndex &&
          wrapMode == sTexLoadCache[texMap].mWrap)) {
        TPLPalette* pal = mTextures;
        TPLDescriptor* desc = getTplData(pal, pal->descriptorArray) + index;
        TPLHeader* tex = getTplData(pal, desc->textureHeader);
        void* data = getTplData(pal, tex->data);
        GXBool mipMap;
        if (tex->minLOD == tex->maxLOD) {
            mipMap = GX_FALSE;
        } else {
            mipMap = GX_TRUE;
        }
        GXTexObj obj;
        GXInitTexObj(&obj, data, tex->width, tex->height, (GXTexFmt)tex->format, wrapMode, wrapMode, mipMap);
        if (mipMap) {
            GXInitTexObjLOD(&obj, tex->minFilter, tex->magFilter, tex->minLOD, tex->maxLOD, tex->LODBias, GX_FALSE,
                            tex->edgeLODEnable, GX_ANISO_1);
        }
        GXLoadTexObj(&obj, texMap);
        sTexLoadCache[texMap].mRes = this;
        sTexLoadCache[texMap].mIndex = index;
        sTexLoadCache[texMap].mWrap = wrapMode;
    }
}

TPLHeader* CResEntry::getTexture(int index) {
    TPLPalette* pal = mTextures;
    TPLDescriptor* desc = getTplData(pal, pal->descriptorArray);
    return getTplData(pal, desc[index].textureHeader);
}

IEffectAct* CResEntry::createModel(CScn* scene, int index) {
    nw4r::g3d::ResFileData* entry = mTable[index];
    if (entry != 0) {
        return scene->createModel(entry, -1);
    }
    return 0;
}

const char* CResEntry::findName(ScheduleEntry* key) {
    if (key != NULL) {
        int count = mCount;
        int off; // byte offset of entry i
        int i = 0;
        off = 0;
        for (; i < count; i++) {
            CResLookupEntry* entry = (CResLookupEntry*)((u8*)mEntries + off);
            if (entry->mSchedule == key) {
                return mEntries[i].mName;
            }
            off += sizeof(CResLookupEntry);
        }
    }
    return NULL;
}

CResEntry* spSchedResTable;
s32 sSchedResCount;
s32 sSchedResLiveCount[2]; // only the first is used

u32 SchedRes_AllocEntries(u32 mem, u32 count) {
    CResEntry* table = (CResEntry*)((mem + 0x1f) & ~0x1f);
    mem = (u32)(table + count);
    sSchedResCount = count;
    spSchedResTable = table;
    sSchedResLiveCount[0] = 0;
    for (s32 i = 0; i < (s32)count; i++) {
        spSchedResTable[i].clear();
    }
    return mem;
}

static inline bool SchedRes_IsLoaded(CResEntry* p, s32 n, SchedResData* key) {
    for (s32 i = 0; i < n; i++, p++) {
        if (p->mKey != 0 && key == p->mKey) {
            return true;
        }
    }
    return false;
}

// Returns 1 when the resource is loaded, now or already.
s32 SchedRes_FindOrClaim(SchedResData* key) {
    CResEntry* p = spSchedResTable;
    s32 n = sSchedResCount;
    if (SchedRes_IsLoaded(p, n, key)) {
        return 1;
    }
    if (n <= sSchedResLiveCount[0]) {
        return 0;
    }
    u32 flagBit = gEffectSystem.mFlags.mResBank ? 1 : 0;
    for (s32 i = 0; i < n; i++, p++) {
        if (p->mKey == 0) {
            if (p->bind(key, flagBit) != 0) {
                sSchedResLiveCount[0]++;
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

// Releases the resource `key`, or every resource for NULL.
s32 SchedRes_ReleaseEntries(SchedResData* key) {
    u32 flagBit = gEffectSystem.mFlags.mResBank ? 1 : 0;
    if (key != 0) {
        CResEntry* p = spSchedResTable;
        for (s32 j = 0; j < sSchedResCount; j++, p++) {
            if (p->mKey != 0 && key == p->mKey && (p->mHeapFlag ? 1 : 0) == flagBit) {
                p->release();
                if (sSchedResLiveCount[0] > 0) {
                    sSchedResLiveCount[0]--;
                }
                return 1;
            }
        }
    } else {
        for (s32 i = 0; i < sSchedResCount; i++) {
            CResEntry* e = &spSchedResTable[i];
            if (e->mKey != 0 && (e->mHeapFlag ? 1 : 0) == flagBit) {
                e->release();
                if (sSchedResLiveCount[0] > 0) {
                    sSchedResLiveCount[0]--;
                }
            }
        }
        return 1;
    }
    return 0;
}

s32 SchedRes_FindEntryValue(CResEntry** outEntry, ScheduleEntry** outValue, SchedResData* key, u32 index) {
    s32 i = 0;
    while (i < sSchedResCount) {
        CResEntry* entry = &spSchedResTable[i];
        if (entry->mKey != 0 && key == entry->mKey) {
            ScheduleEntry* v = entry->getSchedule(index);
            *outValue = v;
            if (v != NULL) {
                *outEntry = entry;
                return 1;
            }
        }
        i++;
    }
    return 0;
}

CEffectDrawGroup* sEffectDrawList;
CEffectDrawGroup* sEffectDrawGroups;
CEffectDrawNode* sEffectDrawNodes;
s32 sEffectDrawCount;
s32 sEffectDrawNodeCount;

void EffDrawList_Alloc(u32 count) {
    sEffectDrawList = 0;
    u32 groupSize = count * sizeof(CEffectDrawGroup);
    if (groupSize <= mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle)) {
        sEffectDrawGroups = (CEffectDrawGroup*)::operator new[](groupSize, gEffectSystem.allocHandle);
    } else {
        sEffectDrawGroups = NULL;
    }
    u32 nodeSize = count * sizeof(CEffectDrawNode);
    if (nodeSize <= mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle)) {
        sEffectDrawNodes = (CEffectDrawNode*)::operator new[](nodeSize, gEffectSystem.allocHandle);
    } else {
        sEffectDrawNodes = NULL;
    }
    sEffectDrawCount = count;
}

void EffDrawList_Free() {
    CEffectDrawGroup* groups = sEffectDrawGroups;
    sEffectDrawList = 0;
    if (groups) {
        operator delete[](groups);
        sEffectDrawGroups = NULL;
    }
    CEffectDrawNode* nodes = sEffectDrawNodes;
    if (nodes) {
        operator delete[](nodes);
        sEffectDrawNodes = NULL;
    }
    sEffectDrawCount = 0;
}

CEffectPool<CScheduleItem> sScheduleItemPool;
CEffectPool<CEffectObj> sEffectPool;
CEffectPool<EffectScene> sEffectNodePool;
RenderNode* spEffectNodeWork;

void EffDrawList_Clear() {
    sEffectDrawList = 0;
    memset(sEffectDrawGroups, 0, sEffectDrawCount * sizeof(CEffectDrawGroup));
    memset(sEffectDrawNodes, 0, sEffectDrawCount * sizeof(CEffectDrawNode));
    sEffectDrawNodeCount = 0;
}

void EffDrawList_Reset() { sEffectDrawList = 0; }

static void EffDrawList_AddGroup(s32 i, CSchedule* sched, s32 priority, CEffectObj* obj, f32 distance);
static void EffDrawList_AddNode(s32 i, s32 priority, CEffectObj* obj);

void EffDrawList_Add(CSchedule* sched, s32 priority, CEffectObj* obj, f32 distance) {
    CEffectDrawGroup* group = sEffectDrawGroups;
    for (s32 i = 0; i < sEffectDrawCount; group++, i++) {
        if (group->mSchedule != NULL) {
            if (group->mSchedule == sched) {
                EffDrawList_AddNode(i, priority, obj);
                return;
            }
        } else {
            EffDrawList_AddGroup(i, sched, priority, obj, distance);
            return;
        }
    }
}

// Starts the group of `sched`. The groups are ordered by layer and, within layer 0x40, from
// far to near.
static void EffDrawList_AddGroup(s32 i, CSchedule* sched, s32 priority, CEffectObj* obj, f32 distance) {
    CEffectDrawGroup* group = &sEffectDrawGroups[i];
    CEffectDrawNode* node = &sEffectDrawNodes[sEffectDrawNodeCount];
    group->mNodes = node;
    group->mDistance = distance;
    group->mSchedule = sched;
    group->mScreenCount = obj->mObjFlags.mEmitType != 0;
    node->mNext = NULL;
    node->mPriority = priority;
    node->mObj = obj;
    CEffectDrawGroup* head = sEffectDrawList;
    if (head != NULL) {
        CEffectDrawGroup* cur = head;
        CEffectDrawGroup* prev = NULL;
        while (cur != NULL) {
            if ((s8)sched->mPriority != CSchedule::PRIORITY_BY_DISTANCE ||
                (s8)cur->mSchedule->mPriority != CSchedule::PRIORITY_BY_DISTANCE) {
                if ((s8)sched->mPriority < (s8)cur->mSchedule->mPriority) {
                    break;
                }
            } else if (distance > cur->mDistance) {
                break;
            }
            prev = cur;
            cur = cur->mNext;
        }
        if (prev != NULL) {
            group->mNext = prev->mNext;
            prev->mNext = group;
        } else {
            group->mNext = head;
            sEffectDrawList = group;
        }
    } else {
        group->mNext = NULL;
        sEffectDrawList = group;
    }
    sEffectDrawNodeCount++;
}

static void EffDrawList_AddNode(s32 i, s32 priority, CEffectObj* obj) {
    CEffectDrawGroup* group = &sEffectDrawGroups[i];
    CEffectDrawNode* node = &sEffectDrawNodes[sEffectDrawNodeCount];
    CEffectDrawNode* prev = NULL;
    CEffectDrawNode* cur = group->mNodes;
    while (cur != NULL) {
        if (priority < cur->mPriority) {
            break;
        }
        prev = cur;
        cur = cur->mNext;
    }
    node->mNext = NULL;
    node->mPriority = priority;
    node->mObj = obj;
    if (prev != NULL) {
        node->mNext = prev->mNext;
        prev->mNext = node;
    } else {
        node->mNext = group->mNodes;
        group->mNodes = node;
    }
    if (obj->mObjFlags.mEmitType) {
        group->mScreenCount++;
    }
    sEffectDrawNodeCount++;
}

u32 SchedItem_AllocPool(u32 mem, s32 count) {
    return sScheduleItemPool.init(mem, count);
}

s16 SchedItem_ClaimFree(ScheduleEntry* entries, const ScheduleEntry* data, CSchedule* owner) {
    CScheduleItem* node = sScheduleItemPool.claim();
    if (node == NULL) {
        return -1;
    }
    if (node->InitFromData(entries, data, owner) != 0) {
        return node->mPoolIndex;
    }
    return -1;
}

void SchedItem_ReleaseHandle(s16 handle) {
    if (handle < 0) {
        return;
    }
    sScheduleItemPool.release(handle);
}

CScheduleItem* SchedItem_FetchByHandle(s16 handle) {
    if (handle < 0) {
        return NULL;
    }
    if (sScheduleItemPool.isValid(handle)) {
        return &sScheduleItemPool.mBase[handle];
    }
    return NULL;
}

u32 SchedFx_AllocPool(u32 mem, s32 count) {
    return sEffectPool.init(mem, count);
}

// Returns the handle of the new object, or -1.
s32 SchedFx_ClaimConstruct(ScheduleEntry* entries, CItemEntry* entry, CSchedule* sched,
                           s32 slot, u8 index) {
    CEffectObj* node = sEffectPool.claim();
    if (node == NULL) {
        return -1;
    }
    if (node->init(entries, entry, sched, slot, index) == 0) {
        sEffectPool.release(node->mPoolIndex);
        return -1;
    }
    return node->mPoolIndex;
}

void SchedFx_ReleaseHandle(s16 handle) {
    if (handle < 0) {
        return;
    }
    sEffectPool.release(handle);
}

u32 SchedFx_CountActive() { return sEffectPool.mActiveCount; }

u32 SchedFx_CountTotal() { return sEffectPool.mCount; }

CEffectObj* SchedFx_FetchByHandle(s16 handle) {
    if (handle < 0) {
        return NULL;
    }
    if (sEffectPool.isValid(handle)) {
        return &sEffectPool.mBase[handle];
    }
    return NULL;
}

// The render nodes follow the pool.
u32 SchedNode_AllocPool(u32 mem, s32 count) {
    mem = sEffectNodePool.init((mem + 0x1f) & ~0x1f, count);
    spEffectNodeWork = (RenderNode*)((mem + 0x1f) & ~0x1f);
    u32 workSize = count * sizeof(RenderNode);
    memset(spEffectNodeWork, 0, workSize);
    return (u32)spEffectNodeWork + workSize;
}

s32 SchedNode_ClaimActivate(const EffSrc3* src) {
    EffectScene* node = sEffectNodePool.claim();
    if (node == NULL) {
        return -1;
    }
    node->init(src);
    return node->mPoolIndex;
}

void SchedNode_ReleaseHandle(s16 handle) {
    if (handle < 0) {
        return;
    }
    sEffectNodePool.release(handle);
}

u32 SchedNode_CountTotal() { return sEffectNodePool.mCount; }

EffectScene* SchedNode_FetchByIndex(s32 index) {
    if (index < 0) {
        return NULL;
    }
    if (sEffectNodePool.isValid(index)) {
        return &sEffectNodePool.mBase[index];
    }
    return NULL;
}

RenderNode* SchedNode_FetchRenderNode(s32 index) {
    if (index < 0) {
        return NULL;
    }
    return &spEffectNodeWork[index];
}

GXColor sSchedScratch;
