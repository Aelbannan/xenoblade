// CEvent1 - array-indexed payload slot accessors

#include "monolib/work/CEvent1.hpp"

f32 CEvent1::getFloatParam(int index) {
    return *reinterpret_cast<f32*>(mPtrArray[index]);
}

// Callers cast the slot to the payload type they expect.
void* CEvent1::getPtrParam(int index) {
    return mPtrArray[index];
}
