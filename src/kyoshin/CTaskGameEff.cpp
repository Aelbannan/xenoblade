// CTaskGameEff: battle effect task (kyoshin/CTaskGameEff)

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

// name-guess
CTaskGameEff* spGameEffTask;

CTaskGameEff::CTaskGameEff(CScn* scene)
    : mScene(scene), mMemAlloc(0), mActive(1), mFlags(0), mSpeed(1.0f) {}

CTaskGameEff::~CTaskGameEff() {}

CTaskGameEff* CTaskGameEff::getInstance() { return spGameEffTask; }

void CTaskGameEff::Init() {
    spGameEffTask = this;

    mMemAlloc = (u32)mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(),
                                                     EffSys_GetConstBase(), 0x20);
    gEffectSystem.EffSys_Startup(mMemAlloc, EffSys_GetConstBase());
    gEffectSystem.EffSys_InitScene(mScene, 1);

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

// The clock of the effects stands still while bit 0x2 is set.
void CTaskGameEff::Move() {
    if (mFlags & 0x2) {
        gEffectSystem.EffSys_DriveRandom(0.0f);
    } else {
        gEffectSystem.EffSys_DriveRandom(mSpeed);
    }
}

// Despite the name a value other than 0 stops the clock of the effects.
void CTaskGameEff::setEnabled(u32 enable) {
    CTaskGameEff* gTask = spGameEffTask;
    if (gTask == nullptr) return;
    f32 time = (enable != 0) ? 0.0f : gTask->mSpeed;
    gEffectSystem.EffSys_DriveRandom(time);
    gTask = spGameEffTask;
    if (enable != 0) {
        gTask->mFlags |= 0x2;
    } else {
        gTask->mFlags &= ~0x2;
    }
}

void CTaskGameEff::cbRenderPair(CScn*, u32) {
    gEffectSystem.EffSys_StepSchedules();
}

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

CTaskGameEff* CTaskGameEff::create(CProcess* parent, CScn* scene) {
    CTaskGameEff* task = new (CWorkThreadSystem::getWorkMem()) CTaskGameEff(scene);
    task->Regist(parent, false);
    CTaskGameEffAfter::create(CTaskManager::GetRootProcScn());
    return task;
}

// `mode` 1 is an effect of the caster itself, 2 one of the map, anything else a common one.
cf::CfObjectEff* CTaskGameEff::attachEffect(cf::CfObjectActor* target, cf::CfObjectActor* host, u32 id, u32 mode) {
    cf::CfObjectEff* obj;
    if (mode == 1) {
        obj = host->createEffect(id);
    } else if (mode == 2) {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(id, 0));
    } else {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(id));
    }
    if (obj != nullptr) {
        obj->setCaster(target, NULL);
    }
    return obj;
}

// Creates the effect `index` and attaches it to the caster.
cf::CfObjectEff* CTaskGameEff::bindIndexedEffect(int index, cf::CfObjectMove* caster) {
    if (cf::CfGameManager::getInstance() == nullptr) {
        return nullptr;
    }
    if (spGameEffTask == nullptr) {
        return nullptr;
    }
    cf::CfObject* eff = cf::CfGameManager::createCommonEffect(index);
    cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(eff);
    if (obj != nullptr && caster != nullptr) {
        obj->setCaster(caster, NULL);
        CScnItemModelNw4r* data = caster->mModel;
        if (data != nullptr) {
            obj->setScale(&data->mScale);
        }
    }
    return obj;
}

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

// Draws the effects in this scene too.
void CTaskGameEff::registerScene(CScn* scene) {
    if (spGameEffTask != nullptr && scene != nullptr) {
        spGameEffTask->mSceneList.push_back(scene);
        scene->addRenderPair(spGameEffTask, 8);
        scene->addRenderCB(spGameEffTask, 1, 0);
        scene->addRenderCB(&spGameEffTask->mHighPrio, 0xe, 0);
    }
}

void CTaskGameEff::unregisterScene(CScn* scene) {
    if (spGameEffTask == nullptr) return;
    if (scene == nullptr) return;

    reslist<CScn*>::iterator it = spGameEffTask->mSceneList.find(scene);
    if (it == spGameEffTask->mSceneList.end()) return;

    (*it)->removeRenderCB(spGameEffTask);
    (*it)->removeRenderPair(spGameEffTask, 8);
    (*it)->removeRenderCB(&spGameEffTask->mHighPrio);
    spGameEffTask->mSceneList.erase(it);
}

void CTaskGameEff::Draw() {}
