// Two empty functions. They stand behind the thunks of CSysWinBuff, which come last in a file, so they are another
// one. CBattleManager calls them on a member of CSuddenCommu.

#include "kyoshin/CSysWinBuff.hpp"

void emptyStubB20(u32* state) {}

void emptyStubB24(u32* state, cf::CfObjectActor* actor) {}
