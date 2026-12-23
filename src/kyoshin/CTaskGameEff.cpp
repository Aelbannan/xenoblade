// CTaskGameEff: battle effect task (kyoshin/CTaskGameEff)
// Retail ~CTaskGameEff calls __dt__8CProcessFv directly (CTTask dtor inline).
#define CTTASK_INLINE_DTOR

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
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

CTaskGameEff::CTaskGameEff(CScn* scene)
    : mScene(scene), mMemAlloc(0), mActive(1), field_0x68(0), field_0x6C(1.0f) {}


// The scene list, the high-prio callback and the CProcess base are destroyed
// in reverse order; the IScnRenderPair/IScnRender base dtors are inline-empty.
CTaskGameEff::~CTaskGameEff() {}

// Returns a global word from the sdata2/sdata pool (single lwz+sda21 reloc).
CTaskGameEff* getEffectTask() { return spGameEffTask; }

void CTaskGameEff::Init() {
    spGameEffTask = this;

    mMemAlloc = (u32)mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(),
                                                     EffSys_GetConstBase(), 0x20);
    gEffectSystem.EffSys_Startup(mMemAlloc, EffSys_GetConstBase());
    gEffectSystem.EffSys_InitScene(mScene, 1);

    // Register the render callbacks (base conversions null-check `this`).
    mScene->addRenderPair(this, 8);
    mScene->addRenderCB(this, 1, 0);
    mScene->addRenderCB(&mHighPrio, 0xe, 0);

    mSceneList.reserve(mtl::MemManager::getHandleMEM2(), 4);
}

void CTaskGameEff::Term() {
    mScene->removeRenderCB(this);
    mScene->removeRenderPair(this, 8);
    mScene->removeRenderCB(&mHighPrio);
    gEffectSystem.EffSys_Teardown();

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
        gEffectSystem.EffSys_DriveRandom(0.0f);
    } else {
        gEffectSystem.EffSys_DriveRandom(field_0x6C);
    }
}

// setEffectEnabled: toggle the effect singleton's visibility. Non-zero `enable`
// uses the default effect time constant (lbl_eu_80665D94) and sets bit 0x2 of
// field_0x68; zero uses the per-instance field_0x6C time and clears the bit.
void setEffectEnabled(u32 enable) {
    CTaskGameEff* gTask = spGameEffTask;
    if (gTask == nullptr) return;
    f32 time = (enable != 0) ? 0.0f : gTask->field_0x6C;
    gEffectSystem.EffSys_DriveRandom(time);
    gTask = spGameEffTask;
    if (enable != 0) {
        gTask->field_0x68 |= 0x2;
    } else {
        gTask->field_0x68 &= ~0x2;
    }
}

void CTaskGameEff::cbRenderPair(CScn*, u32) {
    gEffectSystem.EffSys_StepSchedules();
}

// Main effect pass: flush GX state, fold mActive into the effect singleton's
// mActive flag (0x800), run the per-frame effect update pass, then flush GX
// state again.
void CTaskGameEff::cbRenderBefore(CScn* scene) {
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
    gEffectSystem.mFlags.mActive = mActive;
    gEffectSystem.EffSys_PrepareFrame(scene);
    gEffectSystem.EffRender_PassFirst();
    gEffectSystem.EffRender_PassFilteredA();
    gEffectSystem.EffRender_PassSecond();
    gEffectSystem.EffSys_ResetAlpha();
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}

void noopGameEffTask() {}

// createGameEffTask: allocate a CTaskGameEff (0x94) from work memory, construct it
// with `scene`, register it under `parent`, then spin up the after-task factory
// under the scene root process. Returns the new task (or null if the allocation
// failed; Regist still runs on the null pointer - retail behaviour, same as the
// CTaskGameEffAfter::create).
CTaskGameEff* createGameEffTask(CProcess* parent, CScn* scene) {
    CTaskGameEff* task = new (CWorkThreadSystem::getWorkMem()) CTaskGameEff(scene);
    task->Regist(parent, false);
    CTaskGameEffAfter::create(CTaskManager::GetRootProcScn());
    return task;
}

// attachEffectById: resolve an effect object by id and attach it to the battle
// host's +0x3E9C container. mode selects the resolver: 1 = the host
// container's vtable slot 0x220, 2 = createBattleActor, otherwise createNpcActor.
// The attach target is the caller's +0x3E9C container (or null itself).
extern "C" cf::CfObjectEff* attachEffectById(cf::CfObjectActor* target, cf::CfObjectActor* host, u32 id, u32 mode) {
    cf::CfObjectEff* obj;
    if (mode == 1) {
        obj = host->CfObjectMove_loadResourceById(id);
    } else if (mode == 2) {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createBattleActor(id, 0));
    } else {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createNpcActor(id));
    }
    if (obj != nullptr) {
        // Null-checked CfObjectActor -> CfObjectMove base conversion (+0x3E9C).
        obj->bindPartnerO_(target, NULL);
    }
    return obj;
}

// bindIndexedEffect: resolve an effect by table index off the game-manager instance,
// dynamic-cast it to the base effect type, attach it to `manager`, and copy the
// manager's 0x304 data block. Returns the resolved effect (or 0).
void* bindIndexedEffect(int index, void* manager) {
    if (cf::CfGameManager::getInstance() == nullptr) {
        return nullptr;
    }
    if (spGameEffTask == nullptr) {
        return nullptr;
    }
    cf::CfObject* eff = cf::CfGameManager::createNpcActor(index);
    cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(eff);
    if (obj != nullptr && manager != nullptr) {
        obj->bindPartnerO_((cf::CfObjectModel*)manager, NULL);
        cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(manager);
        CScnItemModelNw4r* data = move->mSubObj98;
        if (data != nullptr) {
            obj->setChild34Sc_(&data->mScale);
        }
    }
    return obj;
}

// High-priority effect pass for `scene`; the cache/ViewRoot pair flushes GX
// state before and after the effect calls.
void CTaskGameEff::CEffRenderHighPrio::cbRenderBefore(CScn* scene) {
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
    gEffectSystem.EffSys_PrepareFrame(scene);
    gEffectSystem.EffRender_PassFilteredB();
    gEffectSystem.EffSys_ResetAlpha();
    gEffectSystem.EffSys_Thunk8688();
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}

// registerEffScene: register `scene` with the effect task - push it onto the
// scene list (inlined reslist push_back incl. setItem's guarded item store)
// and attach the task's three render callbacks to the scene.
// The inlined setItem try-block SP store targets 0x1c(r31).
void registerEffScene(CScn* scene) {
    CTaskGameEff* gTask = spGameEffTask;
    if (gTask != nullptr && scene != nullptr) {
        gTask->mSceneList.push_back(scene);
        scene->addRenderPair(spGameEffTask, 8);
        scene->addRenderCB(spGameEffTask, 1, 0);
        scene->addRenderCB(&spGameEffTask->mHighPrio, 0xe, 0);
    }
}

// unregisterEffectScene: find the list entry for `scene`, detach the task's
// render callbacks from it, then unlink the entry.
void unregisterEffectScene(CScn* scene) {
    CTaskGameEff* gTask = spGameEffTask;
    if (gTask == nullptr) return;
    if (scene == nullptr) return;

    reslist<CScn*>::iterator it = gTask->mSceneList.find(scene);
    if (it == gTask->mSceneList.end()) return;

    (*it)->removeRenderCB(spGameEffTask);
    (*it)->removeRenderPair(spGameEffTask, 8);
    (*it)->removeRenderCB(&spGameEffTask->mHighPrio);
    gTask->mSceneList.erase(it);
}

void CTaskGameEff::Draw() {}

// --- CTTask<CTaskGameEff> out-of-line Move/Draw (template specializations) ---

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
