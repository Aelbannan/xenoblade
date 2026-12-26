#include <types.h>
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"

// The one live CTaskLOD instance (published by create).
CTaskLOD* CTaskLOD::spInstance;

CTaskLOD::CTaskLOD(CScn* scn, CView* view, u32 handle, u32 size)
    : mScn(scn), mView(view), mpSecondaryManager(nullptr), mpActiveManager(&mManager) {
    if (size) {
        LOD::LODMemMan::allocPersistentBuffer(handle, size);
    }
    mpActiveManager->allocFileBuffer(handle, size);
}

CTaskLOD::~CTaskLOD() {

}

void CTaskLOD::Init() {}

void CTaskLOD::Term() {
    if (mpSecondaryManager) {
        if (mpSecondaryManager) {
            delete mpSecondaryManager;
            mpSecondaryManager = nullptr;
        }
    }
    mpActiveManager->releaseAll();
    LOD::LODMemMan::freePersistentBuffer();
}

void CTaskLOD::Move() { mpActiveManager->update(); }

CTaskLOD* CTaskLOD::create(CProcess* parent, CScn* scn, CView* view, u32 handle, u32 size) {
    CTaskLOD* task = new (CWorkThreadSystem::getWorkMem()) CTaskLOD(scn, view, handle, size);
    task->Regist(parent, false);
    spInstance = task;
    return task;
}

// Shows a map LOD file. With `ownManager` in a manager of its own, while the usual one
// is paused.
bool CTaskLOD::openLODFile(void* data, bool ownManager) {
    if (spInstance) {
        if (ownManager) {
            CTaskLOD* task = spInstance;
            if (task->mpSecondaryManager) {
                if (task->mpSecondaryManager) {
                    delete task->mpSecondaryManager;
                    task->mpSecondaryManager = nullptr;
                }
            }
            LOD::LODManager* lod =
                new (mtl::MemManager::getHandleMEM1()) LOD::LODManager();
            task->mpSecondaryManager = lod;
            task->mpActiveManager = lod;
            task->mManager.setRunning(0);
        }
        return spInstance->mpActiveManager->openFile(
            static_cast<LODFileHeader*>(data), spInstance->mScn);
    }
    return false;
}

// Stops drawing the file and goes back to the usual manager.
void CTaskLOD::closeLODFile(int forgetFile) {
    if (spInstance) {
        spInstance->mpActiveManager->closeFile(forgetFile);
        CTaskLOD* task = spInstance;
        if (task->mpSecondaryManager) {
            if (task->mpSecondaryManager) {
                delete task->mpSecondaryManager;
                task->mpSecondaryManager = nullptr;
            }
        }
        task->mpActiveManager = &task->mManager;
        task->mManager.setRunning(1);
    }
}

void CTaskLOD::enableLOD() {
    if (spInstance) {
        spInstance->mpActiveManager->setRunning(1);
    }
}

void CTaskLOD::disableLOD() {
    if (spInstance) {
        spInstance->mpActiveManager->setRunning(0);
    }
}

void CTaskLOD::restorePrimaryLOD() {
    if (spInstance) {
        CTaskLOD* task = spInstance;
        if (task->mpSecondaryManager) {
            if (task->mpSecondaryManager) {
                delete task->mpSecondaryManager;
                task->mpSecondaryManager = nullptr;
            }
        }
        task->mpActiveManager = &task->mManager;
        task->mManager.setRunning(1);
    }
}

void CTaskLOD::setLODPaletteModel(CScnItem* item) {
    if (spInstance) {
        spInstance->mpActiveManager->setPaletteModel(item);
    }
}

void CTaskLOD::setLODColiLeadFrames(float frames) {
    if (spInstance) {
        spInstance->mpActiveManager->setColiLeadFrames(frames);
    }
}

void CTaskLOD::setLODPlaySpeed(float speed) {
    if (spInstance) {
        spInstance->mpActiveManager->setPlaySpeed(speed);
    }
}

// Always 1.0f: the value it reads is not used.
float CTaskLOD::getLODPlaySpeed() {
    if (spInstance) {
        spInstance->mpActiveManager->getPlaySpeed();
    }
    return 1.0f;
}

void CTaskLOD::setLODRedOnly(u32 enable) {
    if (spInstance) {
        LOD::LODManager* lod = spInstance->mpActiveManager;
        if (enable) {
            lod->mFlags |= LOD::LODManager::FLAG_RED_ONLY;
        } else {
            lod->mFlags &= ~LOD::LODManager::FLAG_RED_ONLY;
        }
    }
}

// `weather`: WEATHER_AREA_ (CfWeather.hpp).
void CTaskLOD::setLODWeather(u16 weather, float fadeFrames) {
    if (spInstance) {
        if (weather) {
            spInstance->mpActiveManager->setWeather(1, weather - 1, fadeFrames);
        } else {
            spInstance->mpActiveManager->setWeather(0, 0, fadeFrames);
        }
    }
}

void CTaskLOD::setLODWind(int wind) {
    if (spInstance) {
        spInstance->mpActiveManager->setWind(wind);
    }
}

void CTaskLOD::setLODTime(u16 hour, u16 minute, u16 second) {
    if (spInstance) {
        spInstance->mpActiveManager->setTime(hour, minute, second);
    }
}

// The elements and the lights with this id.
void CTaskLOD::showLOD(int id) {
    if (spInstance) {
        spInstance->mpActiveManager->showElements(id);
        spInstance->mScn->mLgtCtrl->enableLight(id, 1);
    }
}

void CTaskLOD::hideLOD(int id) {
    if (spInstance) {
        spInstance->mpActiveManager->hideElements(id);
        spInstance->mScn->mLgtCtrl->enableLight(id, 0);
    }
}

void CTaskLOD::setLODVisible(int id, int visible) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementsVisible(id, visible);
        spInstance->mScn->mLgtCtrl->enableLight(id, visible);
    }
}

bool CTaskLOD::isLODVisible(int id) {
    if (spInstance) {
        return spInstance->mpActiveManager->isElementVisible(id);
    }
    return false;
}

void CTaskLOD::setLODAlpha(int id, f32 value) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementAlpha(id, value);
    }
}

void CTaskLOD::fadeLOD(u32 id, u32 show, f32 frames) {
    if (spInstance) {
        spInstance->mpActiveManager->fadeElements(frames, id, show);
        spInstance->mScn->mLgtCtrl->fadeLight(id, show, frames);
    }
}

void CTaskLOD::setLODLoop(int id, int loop) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementLoop(id, loop);
    }
}

void CTaskLOD::setLODFrame(int id, f32 frame) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementFrame(id, frame);
    }
}

void CTaskLOD::setLODLastFrame(int id) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementLastFrame(id);
    }
}

f32 CTaskLOD::getLODFrame(int id) {
    if (spInstance) {
        return spInstance->mpActiveManager->getElementFrame(id);
    }
    return 0.0f;
}

void CTaskLOD::setLODPlaying(int id, int playing) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementPlaying(id, playing);
    }
}

void CTaskLOD::setLODReverse(int id, int reverse) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementReverse(id, reverse);
    }
}

void CTaskLOD::setLODGroup(int id, u16 group) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementGroup(id, group);
    }
}

u16 CTaskLOD::getLODGroup(int id) {
    if (spInstance) {
        return spInstance->mpActiveManager->getElementGroup(id);
    }
    return 0;
}

void CTaskLOD::setLODEndFrame(int id, f32 frame) {
    if (spInstance) {
        spInstance->mpActiveManager->setElementEndFrame(id, frame);
    }
}

f32 CTaskLOD::getLODEndFrame(int id) {
    if (spInstance) {
        return spInstance->mpActiveManager->getElementEndFrame(id);
    }
    return 0.0f;
}

void CTaskLOD::updateLOD(int id) {
    if (spInstance) {
        spInstance->mpActiveManager->updateElement(id);
    }
}
