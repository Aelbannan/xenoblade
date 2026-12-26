// Two empty functions. They stand behind the thunks of CSysWinBuff, which come last in a file, so they are another
// one. CBattleManager calls them on a member of CSuddenCommu.

#include "kyoshin/cf/CSuddenCommu.hpp"

void suddenCommuStubUpdate(u32* state) {}

void suddenCommuStubHit(u32* state, cf::CfObjectActor* actor) {}
