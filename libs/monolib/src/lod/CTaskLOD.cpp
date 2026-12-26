#include <types.h>
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"

// The one live CTaskLOD instance (published by create).
CTaskLOD* CTaskLOD::spInstance;

CTaskLOD::CTaskLOD(CScn* scn, CView* view, u32 handle, u32 size)
    : mScn(scn), mView(view), mpSecondaryLOD(nullptr), mpActiveLOD(&mLODMemMan) {
    if (size) {
        LOD::LODMemMan::allocPersistentBuffer(handle, size);
    }
    mpActiveLOD->initElementBuffers(handle, size);
}

CTaskLOD::~CTaskLOD() {

}

void CTaskLOD::Init() {}

void CTaskLOD::Term() {
    if (mpSecondaryLOD) {
        if (mpSecondaryLOD) {
            delete mpSecondaryLOD;
            mpSecondaryLOD = nullptr;
        }
    }
    mpActiveLOD->clearManagers();
    LOD::LODMemMan::freePersistentBuffer();
}

void CTaskLOD::Move() { mpActiveLOD->updateLodTick(); }

CTaskLOD* CTaskLOD::create(CProcess* parent, CScn* scn, CView* view, u32 handle, u32 size) {
    CTaskLOD* t = new (CWorkThreadSystem::getWorkMem()) CTaskLOD(scn, view, handle, size);
    t->Regist(parent, false);
    spInstance = t;
    return t;
}

// Shows a map LOD file. With `enable` in a manager of its own, while the usual one
// is paused.
bool CTaskLOD::acquireLODResource(void* data, bool enable) {
    if (spInstance) {
        if (enable) {
            CTaskLOD* t = spInstance;
            if (t->mpSecondaryLOD) {
                if (t->mpSecondaryLOD) {
                    delete t->mpSecondaryLOD;
                    t->mpSecondaryLOD = nullptr;
                }
            }
            LOD::LODManager* lod =
                new (mtl::MemManager::getHandleMEM1()) LOD::LODManager();
            t->mpSecondaryLOD = lod;
            t->mpActiveLOD = lod;
            t->mLODMemMan.setRunning(0);
        }
        return spInstance->mpActiveLOD->resetAndReload(
            static_cast<LODFileHeader*>(data), spInstance->mScn);
    }
    return false;
}

// Stops drawing the file and goes back to the usual manager.
void CTaskLOD::resetActiveLOD(int forgetFile) {
    if (spInstance) {
        spInstance->mpActiveLOD->teardownG3dObjects(forgetFile);
        CTaskLOD* t = spInstance;
        if (t->mpSecondaryLOD) {
            if (t->mpSecondaryLOD) {
                delete t->mpSecondaryLOD;
                t->mpSecondaryLOD = nullptr;
            }
        }
        t->mpActiveLOD = &t->mLODMemMan;
        t->mLODMemMan.setRunning(1);
    }
}

void CTaskLOD::enableLOD() {
    if (spInstance) {
        spInstance->mpActiveLOD->setRunning(1);
    }
}

void CTaskLOD::disableLOD() {
    if (spInstance) {
        spInstance->mpActiveLOD->setRunning(0);
    }
}

void CTaskLOD::restorePrimaryLOD() {
    if (spInstance) {
        CTaskLOD* t = spInstance;
        if (t->mpSecondaryLOD) {
            if (t->mpSecondaryLOD) {
                delete t->mpSecondaryLOD;
                t->mpSecondaryLOD = nullptr;
            }
        }
        t->mpActiveLOD = &t->mLODMemMan;
        t->mLODMemMan.setRunning(1);
    }
}

void CTaskLOD::bindTaskToLOD(CScnItem* item) {
    if (spInstance) {
        spInstance->mpActiveLOD->attachSceneObjects(item);
    }
}

void CTaskLOD::notifyLODTick(float scale) {
    if (spInstance) {
        spInstance->mpActiveLOD->setLodScaleAndRefresh(scale);
    }
}

void CTaskLOD::setLODPlaySpeed(float scale) {
    if (spInstance) {
        spInstance->mpActiveLOD->setPlaySpeed(scale);
    }
}

// Always 1.0f: the value it reads is not used.
float CTaskLOD::getLODPlaySpeed() {
    if (spInstance) {
        spInstance->mpActiveLOD->getPlaySpeed();
    }
    return 1.0f;
}

void CTaskLOD::setLODFilterFlag(u32 enable) {
    if (spInstance) {
        LOD::LODManager* lod = spInstance->mpActiveLOD;
        if (enable) {
            lod->mFlags |= LOD::LODManager::FLAG_RED_ONLY;
        } else {
            lod->mFlags &= ~LOD::LODManager::FLAG_RED_ONLY;
        }
    }
}

// `value`: number of the look, 0 for none.
void CTaskLOD::updateLODRange(u16 value, float amount) {
    if (spInstance) {
        if (value) {
            spInstance->mpActiveLOD->configureFadeMode(1, value - 1, amount);
        } else {
            spInstance->mpActiveLOD->configureFadeMode(0, 0, amount);
        }
    }
}

void CTaskLOD::setLODVariation(int type) {
    if (spInstance) {
        spInstance->mpActiveLOD->setVariation(type);
    }
}

void CTaskLOD::setLODTime(u16 hour, u16 minute, u16 second) {
    if (spInstance) {
        spInstance->mpActiveLOD->setTime(hour, minute, second);
    }
}

// The elements and the lights with this id.
void CTaskLOD::showLOD(int id) {
    if (spInstance) {
        spInstance->mpActiveLOD->showElements(id);
        spInstance->mScn->mLgtCtrl->setLightBit(id, 1);
    }
}

void CTaskLOD::hideLOD(int id) {
    if (spInstance) {
        spInstance->mpActiveLOD->hideElements(id);
        spInstance->mScn->mLgtCtrl->setLightBit(id, 0);
    }
}

void CTaskLOD::setLODVisible(int id, int flag) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementsVisible(id, flag);
        spInstance->mScn->mLgtCtrl->setLightBit(id, flag);
    }
}

bool CTaskLOD::isLODVisible(int id) {
    if (spInstance) {
        return spInstance->mpActiveLOD->isElementVisible(id);
    }
    return false;
}

void CTaskLOD::setLODAlpha(int id, f32 value) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementAlpha(id, value);
    }
}

void CTaskLOD::fadeLOD(u32 id, u32 flag, f32 value) {
    if (spInstance) {
        spInstance->mpActiveLOD->fadeElements(value, id, flag);
        spInstance->mScn->mLgtCtrl->startLightFade(id, flag, value);
    }
}

void CTaskLOD::setLODLoop(int id, int a) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementLoop(id, a);
    }
}

void CTaskLOD::setLODFrame(int id, f32 value) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementFrame(id, value);
    }
}

void CTaskLOD::setLODLastFrame(int id) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementLastFrame(id);
    }
}

f32 CTaskLOD::getLODFrame(int id) {
    if (spInstance) {
        return spInstance->mpActiveLOD->getElementFrame(id);
    }
    return 0.0f;
}
void CTaskLOD::setLODPlaying(int id, int a) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementPlaying(id, a);
    }
}

void CTaskLOD::setLODReverse(int id, int a) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementReverse(id, a);
    }
}

void CTaskLOD::setLODGroup(int id, u16 a) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementGroup(id, a);
    }
}
u16 CTaskLOD::getLODGroup(int id) {
    if (spInstance) {
        return spInstance->mpActiveLOD->getElementGroup(id);
    }
    return 0;
}

void CTaskLOD::setLODEndFrame(int id, f32 value) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementEndFrame(id, value);
    }
}

f32 CTaskLOD::getLODEndFrame(int id) {
    if (spInstance) {
        return spInstance->mpActiveLOD->getElementEndFrame(id);
    }
    return 0.0f;
}

void CTaskLOD::updateLOD(int id) {
    if (spInstance) {
        spInstance->mpActiveLOD->updateElement(id);
    }
}
