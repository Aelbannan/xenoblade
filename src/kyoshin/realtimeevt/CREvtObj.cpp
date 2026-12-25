// Base of the objects of a realtime event. They live in the CREvtMem arena.

#include "kyoshin/realtimeevt/CREvtObj.hpp"

namespace cf {

CREvtObj::CREvtObj(int type) : mType(type), mCallback(nullptr) {}

CREvtObj::~CREvtObj() {}

// Runs the stored callback when one is set.
void CREvtObj::updateFrame() {
    if (mCallback) {
        (this->*mCallback)();
    }
}

void* CREvtObj::operator new(size_t size) {
    return CREvtMem::alloc(size, 4, 1);
}

void CREvtObj::operator delete(void* p) {
    CREvtMem::free(p);
}

CScnItemModel* CREvtObj::getModel() { return nullptr; }

} // namespace cf
