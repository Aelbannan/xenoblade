#pragma once

#include "monolib/util/reslist.hpp"

namespace cf {
class CfObject;
}

// Object lists owned by the factory manager singleton (UnkClass_805764CC,
// defined in code_800B06A4.cpp). Each accessor returns the manager's
// reslist at that offset; the items are the objects' cf::CfObject bases
// (for actors that is the CfObjectMove sub-object at actor +0x3E9C).
reslist<cf::CfObject*>* getListB28();     // +0xB28 party (PC) actors
reslist<cf::CfObject*>* getReslistB48();  // +0xB48 enemy actors
reslist<cf::CfObject*>* getReslistB68();  // +0xB68
reslist<cf::CfObject*>* getReslistB88();  // +0xB88
reslist<cf::CfObject*>* getReslistBC8();  // +0xBC8
reslist<cf::CfObject*>* getReslistBE8();  // +0xBE8
reslist<cf::CfObject*>* getReslistC08();  // +0xC08

// +0xC28 scratch list: prepareReslistArg(id) refills it with the BC8 objects of
// type 5 whose id matches; prepareReslistC28 returns it as-is.
extern "C" reslist<cf::CfObject*>* prepareReslistC28();
extern "C" reslist<cf::CfObject*>* prepareReslistArg(int id);
