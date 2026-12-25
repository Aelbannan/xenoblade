#include "kyoshin/cf/CfTaskMain.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf {

CfTaskMain::CfTaskMain(CScn* scene) : mScene(scene) {}

CfTaskMain::~CfTaskMain() {}

void CfTaskMain::Init() {}
void CfTaskMain::Term() {}

void CfTaskMain::Move() {
    if ((gmPauseFlags & PAUSE_FLAG_EXITING) != 0) return;
    CfGameManager::updateField();
}

void CfTaskMain::Draw() {
    CfGameManager::refreshCameraIfCurrentView();
}

void CfTaskMain::Tail() {
    CfGameManager::resetCameraIfCurrentView();
}

CfTaskMain* CfTaskMain::create(CProcess* parent, CScn* scene) {
    CfTaskMain* task = new (CWorkThreadSystem::getWorkMem()) CfTaskMain(scene);
    task->Regist(parent, false);
    return task;
}

} // namespace cf
