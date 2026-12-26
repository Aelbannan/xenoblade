// CTaskGameEff: battle effect task (kyoshin/CTaskGameEff)

#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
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
    : mScene(scene), mMemAlloc(nullptr), mActive(1), mFlags(0), mSpeed(1.0f) {}

CTaskGameEff::~CTaskGameEff() {}

CTaskGameEff* CTaskGameEff::getInstance() { return spGameEffTask; }

void CTaskGameEff::Init() {
    spGameEffTask = this;

    mMemAlloc = mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(),
                                               EffSys_GetPoolSize(), 0x20);
    gEffectSystem.startup(mMemAlloc, EffSys_GetPoolSize());
    gEffectSystem.initScene(mScene, 1);

    mScene->addRenderPair(this, 8);
    mScene->addRenderCB(this, 1, 0);
    mScene->addRenderCB(&mHighPrio, 0xe, 0);

    mSceneList.reserve(mtl::MemManager::getHandleMEM2(), 4);
}

void CTaskGameEff::Term() {
    mScene->removeRenderCB(this);
    mScene->removeRenderPair(this, 8);
    mScene->removeRenderCB(&mHighPrio);
    gEffectSystem.teardown();

    if (mMemAlloc != nullptr) {
        mtl::MemManager::deallocate(mMemAlloc);
        mMemAlloc = nullptr;
    }
    spGameEffTask = nullptr;
}

// The clock of the effects stands still while FLAG_STOPPED is set.
void CTaskGameEff::Move() {
    if (mFlags & FLAG_STOPPED) {
        gEffectSystem.driveRandom(0.0f);
    } else {
        gEffectSystem.driveRandom(mSpeed);
    }
}

void CTaskGameEff::setStopped(u32 stopped) {
    CTaskGameEff* gTask = spGameEffTask;
    if (gTask == nullptr) return;
    f32 time = (stopped != 0) ? 0.0f : gTask->mSpeed;
    gEffectSystem.driveRandom(time);
    gTask = spGameEffTask;
    if (stopped != 0) {
        gTask->mFlags |= FLAG_STOPPED;
    } else {
        gTask->mFlags &= ~FLAG_STOPPED;
    }
}

void CTaskGameEff::cbRenderPair(CScn*, u32) {
    gEffectSystem.stepSchedules();
}

void CTaskGameEff::cbRenderBefore(CScn* scene) {
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
    gEffectSystem.mFlags.mActive = mActive;
    gEffectSystem.prepareFrame(scene);
    gEffectSystem.renderFirst();
    gEffectSystem.renderFilteredA();
    gEffectSystem.renderSecond();
    gEffectSystem.resetAlpha();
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

// Creates an effect of the attacker, of the map or a common one, with `caster` as its caster.
cf::CfObjectEff* CTaskGameEff::createHitEffect(cf::CfObjectActor* caster, cf::CfObjectActor* attacker, u32 id, u32 source) {
    cf::CfObjectEff* obj;
    if (source == EFFECT_OF_ATTACKER) {
        obj = attacker->createEffect(id);
    } else if (source == EFFECT_OF_MAP) {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(id, 0));
    } else {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(id));
    }
    if (obj != nullptr) {
        obj->setCaster(caster, nullptr);
    }
    return obj;
}

// Creates a common effect for the caster (or null), in the size of its model.
cf::CfObjectEff* CTaskGameEff::createCasterEffect(int id, cf::CfObjectMove* caster) {
    if (cf::CfGameManager::getInstance() == nullptr) {
        return nullptr;
    }
    if (spGameEffTask == nullptr) {
        return nullptr;
    }
    cf::CfObject* eff = cf::CfGameManager::createCommonEffect(id);
    cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(eff);
    if (obj != nullptr && caster != nullptr) {
        obj->setCaster(caster, nullptr);
        CScnItemModelNw4r* model = caster->mModel;
        if (model != nullptr) {
            obj->setScale(&model->mScale);
        }
    }
    return obj;
}

void CTaskGameEff::CEffRenderHighPrio::cbRenderBefore(CScn* scene) {
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
    gEffectSystem.prepareFrame(scene);
    gEffectSystem.renderFilteredB();
    gEffectSystem.resetAlpha();
    gEffectSystem.onRenderEnd();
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
