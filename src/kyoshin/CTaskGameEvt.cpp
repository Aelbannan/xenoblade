#include "kyoshin/cf/CTaskREvent.hpp"
#include "kyoshin/CTaskGameEvt.hpp"

#include "kyoshin/cf/CTaskGameCf.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"

// Event-sequence entry points defined in cf/CTaskREvent.cpp.
void evtReleaseSeqStart();

CTaskGameEvt::CTaskGameEvt(CScn* scene) : mScene(scene), mFlags(0) {}

CTaskGameEvt::~CTaskGameEvt() {}

void CTaskGameEvt::clearSeqState() { evtReleaseSeqStart(); }

void CTaskGameEvt::teardownSeq() { cf::CTaskREvent::endSequence(); }

void CTaskGameEvt::Init() {
    mScene->addRenderCB(this, 11, 0);
}

void CTaskGameEvt::Term() {
    mScene->removeRenderCB(this);
}

void CTaskGameEvt::Move() {
    u32 flags = mFlags;
    if ((flags & FLAG_ENABLED) && !(flags & FLAG_RUNNING) &&
        cf::CTaskGameCf::getInstance() != 0 &&
        cf::CTaskREvent::isFullyIdle() != 0) {
        if (cf::CTaskREvent::beginShuffledSeq()) {
            mFlags |= FLAG_RUNNING;
        } else {
            mFlags &= ~FLAG_RUNNING;
        }
    }
}

void CTaskGameEvt::cbRenderBefore(CScn*) {}

bool CTaskGameEvt::OnFileEvent(CEventFile* event) {
    return false;
}

CTaskGameEvt* CTaskGameEvt::create(CProcess* parent, CScn* scene) {
    CTaskGameEvt* task = new (CWorkThreadSystem::getWorkMem()) CTaskGameEvt(scene);
    task->Regist(parent, false);
    return task;
}

void CTaskGameEvt::Draw() {}
