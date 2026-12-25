#pragma once

#include <types.h>

// Types that the chain needs of the objects in a battle. A header of its own, as CChainTimer has to be declared behind
// CChainMember: that gives the order of the vtables in CChain.cpp.
namespace cf {
    class CArtsSet;
    class CArtsParam;

    // Headers only forward-declare the actor (CfObjectActor.hpp cannot be pulled
    // into every CBattleManager.hpp includer); the TUs that dereference it
    // include CfObjectActor.hpp.
    class CfObjectActor;
}
