// CTaskGameEff: battle effect task (kyoshin/CTaskGameEff)
#define ISCN_RENDER_NO_DTOR // retail keeps ~IScnRender only as the forced-name __dt__80044BB0 copy

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CTaskGameEffAfter.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/core/CViewRoot.hpp"
#include "monolib/core/CTaskManager.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// name-guess: .sbss:0x80663D40 singleton set by Init/Term and read by the effect helpers.
CTaskGameEff* spGameEffTask;

// RTTI typeinfos for the __dynamic_cast of effect objects (CfObject ->
// CfObjectEff). Declared here rather than in the header: CfObjectEff.cpp
// generates __RTTI__Q22cf8CfObject itself and MWCC rejects an extern of that
// name there (10322).
extern "C" const void* __RTTI__Q22cf11CfObjectEff;
extern "C" const void* __RTTI__Q22cf8CfObject;

extern u32 __ptmf_null[3];

__declspec(noinline) CTaskGameEff* __ct__CTaskGameEff(CTaskGameEff* pThis, CScn* scene) {
    __ct__8CProcessFv(pThis);

    // Sub-object vtables, kept as locals so MWCC holds the bases in registers
    // across the member stores.
    char* vtbl = reinterpret_cast<char*>(const_cast<u8*>(lbl_eu_80525BFC)); // final CTaskGameEff vtable
    u32 v54 = (u32)(vtbl + 0x24);      // 0x54 render-callback sub-vtable
    u32 v58 = (u32)(vtbl + 0x34);      // 0x58 render-callback sub-vtable
    u32 v70 = (u32)lbl_eu_80525C90;    // CEffRenderHighPrio vtable
    u32 v74i = (u32)lbl_eu_80525C84;   // scene-list interim vtable
    u32 v74f = (u32)lbl_eu_80525C6C;   // scene-list final vtable
    EffResListNode* node = &pThis->mSceneList.mStartNode;

    u32* p = reinterpret_cast<u32*>(pThis);

    // Interim CTTask<CTaskGameEff> vtable (overwritten by the final vptr).
    p[4] = reinterpret_cast<u32>(lbl_eu_80525CAC);

    f32 time = 1.0f;        // default effect time

    // NULL PTMF -> mMoveFunc (0x3C) / mDrawFunc (0x48): whole 12-byte
    // pointer-to-member assignments; MWCC picks the load/store schedule.
    CTaskGameEffPtmf* pMf = reinterpret_cast<CTaskGameEffPtmf*>(reinterpret_cast<char*>(pThis) + 0x3c);
    const CTaskGameEffPtmf* pNull = reinterpret_cast<const CTaskGameEffPtmf*>(__ptmf_null);
    *pMf = *pNull;
    u32 zero = 0;
    CTaskGameEffPtmf* pDf = reinterpret_cast<CTaskGameEffPtmf*>(reinterpret_cast<char*>(pThis) + 0x48);
    *pDf = *pNull;

    // Final vtable + member fields.
    p[4] = (u32)vtbl;
    p[0x15] = v54;
    p[0x16] = v58;
    p[0x17] = (u32)scene;           // 0x5C mScene
    p[0x18] = zero;                 // 0x60 mMemAlloc
    reinterpret_cast<u8*>(pThis)[0x64] = 1;  // mActive
    p[0x1A] = zero;                 // 0x68
    pThis->field_0x6C = time;       // 0x6C default effect time
    p[0x1C] = v70;                  // 0x70
    p[0x1D] = v74i;                 // 0x74 (interim)
    p[0x22] = zero;                 // 0x88 mSceneList.mList
    p[0x23] = zero;                 // 0x8C mSceneList.mCapacity
    reinterpret_cast<u8*>(pThis)[0x90] = (u8)zero;  // mSceneList.unk1C
    // Self-linked sentinel header node.
    pThis->mSceneList.mHead = node;   // 0x78
    node->mNext = node;               // 0x7C
    node->mPrev = node;               // 0x80
    p[0x1D] = v74f;                 // 0x74 (final)
    return pThis;
}

void* __dt__80044BB0(void* obj, int mode) {
    if (obj != 0 && mode > 0) {
        operator delete(obj);
    }
    return obj;
}

// High-priority render callback dtor (retail __dt__Q212CTaskGameEff18CEffRenderHighPrioFv).
// Declared-only in the header so the containing dtor emits an out-of-line call.
CTaskGameEff::CEffRenderHighPrio::~CEffRenderHighPrio() {}

// reslist<CScn> destructor - standard MWCC virtual dtor pattern (retail
// __dt__reslist_CScn; complete-object flavor). The base-list dtor
// __dt___reslist_base_CScn is defined below (flat template mangling).
#pragma optimize_for_size on

// _reslist_base<CScn> deleting destructor (retail __dt___reslist_base_CScn).
// Old flat template mangling -> plain global function over the ResListCScn
// layout mirror (same shape as the matched CUIBattleManager reslist dtors).
// The C-linkage forward declaration makes the definition adopt the flat
// retail name instead of MWCC's parameterized mangling.
extern "C" void* __dt___reslist_base_CScn(ResListCScn* self, int mode);
__declspec(noinline) void* __dt___reslist_base_CScn(ResListCScn* self, int mode) {
    if (self != NULL) {
        self->mVtable = (void*)lbl_eu_80525C84;
        // Walk the node chain nulling each next pointer (nodes are
        // pool-allocated, not freed here), then reset the sentinel.
        EffResListNode* node = self->mHead->mNext;
        while (node != self->mHead) {
            EffResListNode* cur = node;
            node = cur->mNext;
            cur->mNext = NULL;
        }
        self->mHead->mNext = self->mHead;
        self->mHead->mPrev = self->mHead;
        if (self->unk1C == false && self->mList != NULL) {
            delete[] self->mList;
            self->mList = NULL;
        }
        if (mode > 0) {
            operator delete(self);
        }
    }
    return self;
}

void* __dt__reslist_CScn(void* _this, int flags) {
    if (_this != NULL) {
        // Retail bl's straight to the out-of-line _reslist_base<CScn> dtor
        // (no vtable dispatch), then conditionally deletes the object.
        __dt___reslist_base_CScn((ResListCScn*)_this, 0);
        if (flags > 0) {
            operator delete(_this);
        }
    }
    return _this;
}
#pragma optimize_for_size off

extern "C" void __dt__Q212CTaskGameEff18CEffRenderHighPrioFv(void* self,
                                                            int flags);
extern "C" void __dt__8CProcessFv(void* self, int flags);

// Retail dtor is a plain free function: destroy the scene list (guarded),
// the high-prio render callback, and the CProcess base, then free the object
// when the delete flag is positive. The redundant `if (self != 0)` re-check
// reproduces the retail's dead second beq.
#pragma optimize_for_size on
extern "C" __declspec(noinline) void* __dt__12CTaskGameEffFv(void* self, int flags) {
    if (self != 0) {
        CTaskGameEff* eff = static_cast<CTaskGameEff*>(self);
        if (&eff->mSceneList != nullptr) {
            __dt___reslist_base_CScn(&eff->mSceneList, 0);
        }
        __dt__Q212CTaskGameEff18CEffRenderHighPrioFv(&eff->field_0x70, -1);
        if (self != 0) {
            __dt__8CProcessFv(self, 0);
        }
        if (flags > 0)
            operator delete(self);
    }
    return self;
}
#pragma optimize_for_size off

// Returns a global word from the sdata2/sdata pool (single lwz+sda21 reloc).
CTaskGameEff* getEffectTask() { return spGameEffTask; }

#pragma optimize_for_size on
void CTaskGameEff::Init() {
    spGameEffTask = this;

    mMemAlloc = (u32)mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(),
                                                     (u32)EffSys_GetConstBase(), 0x20);
    EffSys_Startup(gEffectSystem, (void*)mMemAlloc, EffSys_GetConstBase());
    EffSys_InitScene(gEffectSystem, mScene, 1);

    // Register render callbacks. Retail re-evaluates the null-guard at each
    // call site via the two-statement guard idiom.
    IScnRender* cb = reinterpret_cast<IScnRender*>(this);
    if (this) cb = &field_0x54;
    mScene->addRenderPair(cb, 8);

    cb = reinterpret_cast<IScnRender*>(this);
    if (this) cb = &field_0x58;
    mScene->addRenderCB(cb, 1, 0);

    mScene->addRenderCB(&field_0x70, 0xe, 0);

    mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
    mSceneList.mList = (EffResListNode*)mtl::MemManager::allocate_array(0x30, mem2);

    // Zero the first word of each of the 4 effect-list slots (stride 0xC).
    // Access mSceneList.mList directly inside the loop so MWCC reloads it each pass.
    for (u32 j = 0; j < 4; j++) {
        reinterpret_cast<u32*>(mSceneList.mList)[j * 3] = 0;
    }
    mSceneList.mCapacity = 4;
}
#pragma optimize_for_size off

// createGameEffTask: allocate a CTaskGameEff (0x94) from work memory, construct it
// with `scene`, register it under `parent`, then spin up the after-task factory
// under the scene root process. Returns the new task (or null if the allocation
// failed; Regist still runs on the null pointer - retail behaviour, same as the
// CTaskGameEffAfter::create).
// optimize_for_size on: retail saves r29-r31 via stmw, not individual stw.
#pragma optimize_for_size on
CTaskGameEff* createGameEffTask(CProcess* parent, CScn* scene) {
    CTaskGameEff* task = (CTaskGameEff*)mtl::MemManager::allocate(0x94, CWorkThreadSystem::getWorkMem());
    if (task != nullptr) {
        task = __ct__CTaskGameEff(task, scene);
    }
    task->Regist(parent, false);
    CTaskGameEffAfter::create(CTaskManager::GetRootProcScn());
    return task;
}
#pragma optimize_for_size off

void CTaskGameEff::Term() {
    IScnRender* cb58 = reinterpret_cast<IScnRender*>(this);
    if (this) cb58 = &field_0x58;
    mScene->removeRenderCB(cb58);

    IScnRender* cb54 = reinterpret_cast<IScnRender*>(this);
    if (this) cb54 = &field_0x54;
    mScene->removeRenderPair(cb54, 8);

    mScene->removeRenderCB(&field_0x70);
    EffSys_Teardown(&gEffectSystem[0]);

    if (mMemAlloc != 0) {
        mtl::MemManager::deallocate((void*)mMemAlloc);
        mMemAlloc = 0;
    }
    spGameEffTask = nullptr;
}



// Per-frame effect drive: bit 0x2 of field_0x68 (set by setEffectEnabled)
// freezes the effect clock at 0; otherwise it advances by field_0x6C.
void CTaskGameEff::Move() {
    if (field_0x68 & 0x2) {
        EffSys_DriveRandom(gEffectSystem, 0.0f);
    } else {
        EffSys_DriveRandom(gEffectSystem, field_0x6C);
    }
}

// setEffectEnabled: toggle the effect singleton's visibility. Non-zero `enable`
// uses the default effect time constant (lbl_eu_80665D94) and sets bit 0x2 of
// field_0x68; zero uses the per-instance field_0x6C time and clears the bit.
void setEffectEnabled(u32 enable) {
    CTaskGameEff* gTask = spGameEffTask;
    if (gTask == nullptr) return;
    f32 time = (enable != 0) ? 0.0f : gTask->field_0x6C;
    EffSys_DriveRandom(gEffectSystem, time);
    gTask = spGameEffTask;
    if (enable != 0) {
        gTask->field_0x68 |= 0x2;
    } else {
        gTask->field_0x68 &= ~0x2;
    }
}

__declspec(noinline) void CTaskGameEff::cbRenderBefore() {
    EffSys_StepSchedules(gEffectSystem);
}

// runEffectPassA: flush GX state, fold this->mActive into bit 11 (0x800) of the
// effect-singleton flag word at gEffectSystem, run the per-frame effect
// update pass, then flush GX state again.
#pragma optimize_for_size on
__declspec(noinline) void runEffectPassA(CTaskGameEff* task, void* param) {
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
    // Bitfield assign folds to the retail lhz/rlwimi/sth insert of mActive
    // into bit 11 (0x800) of the singleton flag halfword.
    struct EffFlagBits {
        u16 unkHi : 4;
        u16 activeBit : 1;
        u16 unkLo : 11;
    };
    ((EffFlagBits*)&gEffectSystem[0])->activeBit = task->mActive;
    func_804CBB84(&gEffectSystem[0], param);
    EffRender_PassFirst(&gEffectSystem[0]);
    EffRender_PassFilteredA(&gEffectSystem[0]);
    EffRender_PassSecond(&gEffectSystem[0]);
    EffSys_ResetAlpha(&gEffectSystem[0]);
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}
#pragma optimize_for_size off

void noopGameEffTask() {}

// attachEffectById: resolve an effect object by id and attach it to the battle
// host's +0x3E9C container. mode selects the resolver: 1 = the host
// container's vtable slot 0x220, 2 = createBattleActor, otherwise createNpcActor.
// The attach target is the caller's +0x3E9C container (or null itself).
#pragma optimize_for_size on
extern "C" cf::CfObjectEff* attachEffectById(EffHostObj* target, EffHostObj* host, u32 id, u32 mode) {
    cf::CfObjectEff* obj;
    if (mode == 1) {
        obj = (cf::CfObjectEff*)host->field_0x3E9C.vfn220(id);
    } else if (mode == 2) {
        obj = (cf::CfObjectEff*)cf::CfGameManager::createBattleActor(id, 0);
    } else {
        obj = (cf::CfObjectEff*)cf::CfGameManager::createNpcActor(id);
    }
    if (obj != nullptr) {
        // Retail folds the +0x3E9C container offset into the target variable
        // itself (null stays null), then attaches the resolved effect.
        u8* dst = (u8*)target;
        if (dst != nullptr) {
            dst += 0x3E9C;
        }
        bindPartnerO_(obj, (cf::CfObjectModel*)dst, NULL);
    }
    return obj;
}
#pragma optimize_for_size off

// bindIndexedEffect: resolve an effect by table index off the game-manager instance,
// dynamic-cast it to the base effect type, attach it to `manager`, and copy the
// manager's 0x304 data block. Returns the resolved effect (or 0).
// optimize_for_size on: retail prologue saves r30+r31 via stmw, not stw.
#pragma optimize_for_size on
void* bindIndexedEffect(int index, void* manager) {
    if (cf::CfGameManager::getInstance() == nullptr) {
        return nullptr;
    }
    if (spGameEffTask == nullptr) {
        return nullptr;
    }
    cf::CfObject* eff = (cf::CfObject*)cf::CfGameManager::createNpcActor(index);
    cf::CfObjectEff* obj = (cf::CfObjectEff*)__dynamic_cast(eff, 0, &__RTTI__Q22cf11CfObjectEff, &__RTTI__Q22cf8CfObject, 0);
    if (obj != nullptr && manager != nullptr) {
        bindPartnerO_(obj, (cf::CfObjectModel*)manager, NULL);
        cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(manager);
        CScnItemModelNw4r* data = move->mSubObj98;
        if (data != nullptr) {
            setChild34Sc_(obj, &data->mScale);
        }
    }
    return obj;
}
#pragma optimize_for_size off

// Renders/updates effect resources via the global effect singleton at gEffectSystem.
// First parameter (this) is unused; second parameter is forwarded to func_804CBB84.
// The cache/ViewRoot pair flushes GX state before and after the effect calls.
// NOTE: runEffectPassB and registerEffScene share one `optimize_for_size on`
// region - retail saves r30+r31 via stmw in both.
#pragma optimize_for_size on
void runEffectPassB(void*, void* param) {
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
    func_804CBB84(gEffectSystem, param);
    EffRender_PassFilteredB(gEffectSystem);
    EffSys_ResetAlpha(gEffectSystem);
    EffSys_Thunk8688(gEffectSystem);
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}

// registerEffScene: register `scene` with the effect task - push it onto the
// scene list (inlined reslist push_back incl. setItem's guarded item store)
// and attach the task's three render callbacks to the scene.
// optimize_for_size on: retail saves r30+r31 via stmw and keeps sp in r31
// (the inlined setItem try-block SP store targets 0x1c(r31)).
void registerEffScene(CScn* scene) {
    CTaskGameEff* gTask = spGameEffTask;
    if (gTask != nullptr && scene != nullptr) {
        gTask->mSceneList.push_back(scene);

        // Retail re-reads the singleton and null-guards each callback thunk.
        CTaskGameEff* gt = spGameEffTask;
        IScnRender* cb54 = reinterpret_cast<IScnRender*>(gt);
        if (gt != nullptr) cb54 = &gt->field_0x54;
        scene->addRenderPair(cb54, 8);

        gt = spGameEffTask;
        IScnRender* cb58 = reinterpret_cast<IScnRender*>(gt);
        if (gt != nullptr) cb58 = &gt->field_0x58;
        scene->addRenderCB(cb58, 1, 0);

        gt = spGameEffTask;
        scene->addRenderCB(&gt->field_0x70, 0xe, 0);
    }
}

// unregisterEffectScene: unregister the render callbacks for `scene` and unlink it
// from the effect-task's scene list. Finds the list node whose scene matches,
// detaches the task's callbacks, then unlinks the node.
void unregisterEffectScene(CScn* scene) {
    CTaskGameEff* gTask = spGameEffTask;
    if (gTask == nullptr) return;
    if (scene == nullptr) return;

    EffResListNode* header = gTask->mSceneList.mHead;
    EffResListNode* node = header->mNext;
    while (node != header && node->mItem != scene) {
        node = node->mNext;
    }
    if (node == header) return;

    // Retail re-reads the singleton and null-guards each callback thunk.
    CTaskGameEff* gt = spGameEffTask;
    IScnRender* cb = reinterpret_cast<IScnRender*>(gt);
    if (gt != nullptr) cb = &gt->field_0x58;
    node->mItem->removeRenderCB(cb);

    gt = spGameEffTask;
    cb = reinterpret_cast<IScnRender*>(gt);
    if (gt != nullptr) cb = &gt->field_0x54;
    node->mItem->removeRenderPair(cb, 8);

    gt = spGameEffTask;
    node->mItem->removeRenderCB(&gt->field_0x70);

    EffResListNode* p = node->mPrev;
    EffResListNode* n = node->mNext;
    p->mNext = n;
    n->mPrev = p;
    node->mNext = nullptr;
}

void CTaskGameEff::Draw() {}

// IWorkEvent/IScnRender vtable this-adjusting thunks (retail fwdEffScnCb54..
// 80045558): subi the subobject pointer, tail-branch to the real impl.
void fwdEffScnCb54(void* cb54) {
    ((CTaskGameEff*)((char*)cb54 - 0x54))->cbRenderBefore();
}

void fwdEffDtor54(void* cb54, int flags) {
    __dt__12CTaskGameEffFv((char*)cb54 - 0x54, flags);
}

void fwdEffFrameCb58(CTaskGameEff* cb58, void* param) {
    runEffectPassA(reinterpret_cast<CTaskGameEff*>(reinterpret_cast<char*>(cb58) - 0x58), param);
}

void fwdEffDtor58(void* cb58, int flags) {
    __dt__12CTaskGameEffFv((char*)cb58 - 0x58, flags);
}

// --- hard-symbol stubs (scaffold_hard_symbols) ---
// CTTask<CTaskGameEff> is declared in kyoshin/CTaskGameEff.hpp; the out-of-line
// template specializations below emit the retail Move/Draw/dtor symbols.

// CTTask<CTaskGameEff> constructor - out-of-line
template<>
CTTask<CTaskGameEff>::CTTask() : mMoveFunc(nullptr), mDrawFunc(nullptr) {}

// CTTask<CTaskGameEff>::~CTTask - dtor body is empty; compiler emits:
//   null check → CProcess::~CProcess(this, 0) → conditional operator delete
// #pragma optimize_for_size on keeps stmw r30 instead of individual stw.
#pragma optimize_for_size on
template<>
CTTask<CTaskGameEff>::~CTTask() {}
#pragma optimize_for_size off

// CTTask<CTaskGameEff>::Move - test PTMF at +0x3C, call if non-null
template<>
void CTTask<CTaskGameEff>::Move() {
    if (mMoveFunc) {
        (static_cast<CTaskGameEff*>(this)->*mMoveFunc)();
    }
}

// CTTask<CTaskGameEff>::Draw - test PTMF at +0x48, call if non-null
template<>
void CTTask<CTaskGameEff>::Draw() {
    if (mDrawFunc) {
        (static_cast<CTaskGameEff*>(this)->*mDrawFunc)();
    }
}
