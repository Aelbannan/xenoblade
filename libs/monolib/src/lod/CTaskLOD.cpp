#include <types.h>
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"

// The one live CTaskLOD instance (published by create).
CTaskLOD* CTaskLOD::spInstance;

CTaskLOD::CTaskLOD(CScn* scn, CView* view, u32 handle, u32 size)
    : mScn(scn), mView(view), mpSecondaryLOD(0), mpActiveLOD(&mLODMemMan) {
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
            mpSecondaryLOD = 0;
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
                    t->mpSecondaryLOD = 0;
                }
            }
            LOD::LODManager* lod =
                new (mtl::MemManager::getHandleMEM1()) LOD::LODManager();
            t->mpSecondaryLOD = lod;
            t->mpActiveLOD = lod;
            t->mLODMemMan.setPauseFlag(0);
        }
        return spInstance->mpActiveLOD->resetAndReload(
            static_cast<LODFileHeader*>(data), spInstance->mScn);
    }
    return 0;
}

// Stops drawing the file and goes back to the usual manager.
void CTaskLOD::resetActiveLOD(int param) {
    if (spInstance) {
        spInstance->mpActiveLOD->teardownG3dObjects(param);
        CTaskLOD* t = spInstance;
        if (t->mpSecondaryLOD) {
            if (t->mpSecondaryLOD) {
                delete t->mpSecondaryLOD;
                t->mpSecondaryLOD = 0;
            }
        }
        t->mpActiveLOD = &t->mLODMemMan;
        t->mLODMemMan.setPauseFlag(1);
    }
}

void CTaskLOD::enableLOD() {
    if (spInstance) {
        spInstance->mpActiveLOD->setPauseFlag(1);
    }
}

void CTaskLOD::disableLOD() {
    if (spInstance) {
        spInstance->mpActiveLOD->setPauseFlag(0);
    }
}

void CTaskLOD::restorePrimaryLOD() {
    if (spInstance) {
        CTaskLOD* t = spInstance;
        if (t->mpSecondaryLOD) {
            if (t->mpSecondaryLOD) {
                delete t->mpSecondaryLOD;
                t->mpSecondaryLOD = 0;
            }
        }
        t->mpActiveLOD = &t->mLODMemMan;
        t->mLODMemMan.setPauseFlag(1);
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

void CTaskLOD::updateLODFrame(float scale) {
    if (spInstance) {
        spInstance->mpActiveLOD->setPlaySpeed(scale);
    }
}

// Always 1.0f: the value it reads is not used.
float CTaskLOD::getLODScale() {
    if (spInstance) {
        spInstance->mpActiveLOD->getPlaySpeed();
    }
    return 1.0f;
}

void CTaskLOD::setLODFilterFlag(u32 enable) {
    if (spInstance) {
        LOD::LODManager* lod = spInstance->mpActiveLOD;
        if (enable) {
            lod->mFlags |= 0x40;
        } else {
            lod->mFlags &= ~0x40;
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

void CTaskLOD::syncLODTask(int type) {
    if (spInstance) {
        spInstance->mpActiveLOD->setVariation(type);
    }
}

void CTaskLOD::dispatchLODArgs(u16 a, u16 b, u16 c) {
    if (spInstance) {
        spInstance->mpActiveLOD->setTime(a, b, c);
    }
}

// The elements and the lights with this id.
void CTaskLOD::activateLOD(int id) {
    if (spInstance) {
        spInstance->mpActiveLOD->showElements(id);
        spInstance->mScn->mLgtCtrl->setLightBit(id, 1);
    }
}

void CTaskLOD::deactivateLOD(int id) {
    if (spInstance) {
        spInstance->mpActiveLOD->hideElements(id);
        spInstance->mScn->mLgtCtrl->setLightBit(id, 0);
    }
}

void CTaskLOD::setLODEnable(int id, int flag) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementsVisible(id, flag);
        spInstance->mScn->mLgtCtrl->setLightBit(id, flag);
    }
}

bool CTaskLOD::getLODData(int id) {
    if (spInstance) {
        return spInstance->mpActiveLOD->isElementVisible(id);
    }
    return 0;
}

void CTaskLOD::refreshLOD(int id, f32 value) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementAlpha(id, value);
    }
}

void CTaskLOD::setLODParam(u32 id, u32 flag, f32 value) {
    if (spInstance) {
        spInstance->mpActiveLOD->fadeElements(value, id, flag);
        spInstance->mScn->mLgtCtrl->startLightFade(id, flag, value);
    }
}

void CTaskLOD::addLODEntry(int id, int a) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementLoop(id, a);
    }
}

void CTaskLOD::removeLODEntry(int id, f32 value) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementFrame(id, value);
    }
}

void CTaskLOD::clearLODEntry(int id) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementLastFrame(id);
    }
}

f32 CTaskLOD::getLODDistance(int id) {
    if (spInstance) {
        return spInstance->mpActiveLOD->getElementFrame(id);
    }
    return 0.0f;
}
void CTaskLOD::attachLODObject(int id, int a) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementPlaying(id, a);
    }
}

void CTaskLOD::detachLODObject(int id, int a) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementReverse(id, a);
    }
}

void CTaskLOD::setLODObject(int id, u16 a) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementGroup(id, a);
    }
}
u16 CTaskLOD::getLODObject(int id) {
    if (spInstance) {
        return spInstance->mpActiveLOD->getElementGroup(id);
    }
    return 0;
}

void CTaskLOD::updateLODObject(int id, f32 value) {
    if (spInstance) {
        spInstance->mpActiveLOD->setElementEndFrame(id, value);
    }
}

f32 CTaskLOD::getLODLevel(int id) {
    if (spInstance) {
        return spInstance->mpActiveLOD->getElementEndFrame(id);
    }
    return 0.0f;
}

void CTaskLOD::getLODOrSelf(int id) {
    if (spInstance) {
        spInstance->mpActiveLOD->updateElement(id);
    }
}
