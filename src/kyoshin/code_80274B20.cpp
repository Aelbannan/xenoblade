// Two empty functions between CSysWinBuff and ICamControl. They follow
// CSysWinBuff's vtable thunks, which MWCC emits last in a TU, so they are not
// part of that TU. CBattleManager calls them on the CSuddenCommu member at
// +0x28, once per frame and once per battle action.

#include "kyoshin/CSysWinBuff.hpp"

extern "C" void SysWinBuff_EmptyStubB20(u32* state) {}

extern "C" void SysWinBuff_EmptyStubB24(u32* state, cf::CfObjectActor* actor) {}
