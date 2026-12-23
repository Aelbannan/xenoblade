#include "kyoshin/cf/CTaskGameEffAfter.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

// The optimize_for_size pragma stays OPEN for the whole TU: the factory (with the
// inlined ctor) and both dtors need the size-priority frame (retail stmw r30 prologues),
// and the Move/Draw dispatchers + empty overrides compile identically under
// either priority. Definition order follows retail .text order.
#pragma optimize_for_size on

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
