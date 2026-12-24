#include "kyoshin/cf/CTaskGameEffAfter.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

CTaskGameEffAfter* CTaskGameEffAfter::create(CProcess* parent) {
    CTaskGameEffAfter* obj = new (CWorkThreadSystem::getWorkMem()) CTaskGameEffAfter();
    obj->Regist(parent, false);
    return obj;
}


// ============================================================================
// CTaskGameEffAfter methods.
// ============================================================================

void CTaskGameEffAfter::Draw() {}
void CTaskGameEffAfter::Term() {}
void CTaskGameEffAfter::Init() {}

// Empty derived dtor: the compiler inlines the (empty) CTTask base dtor, which
// itself null-checks `this` again - reproducing retail's dead second beq.
CTaskGameEffAfter::~CTaskGameEffAfter() {}
