#pragma once

#include "monolib/util/reslist.hpp"

namespace cf {
class CfObject;
}

// Object lists of the object manager (CfObjectManager.cpp). The entries are the CfObject bases of the objects.
reslist<cf::CfObject*>* getPcObjList();     // +0xB28 party (PC) actors
reslist<cf::CfObject*>* getEneObjList();  // +0xB48 enemy actors
reslist<cf::CfObject*>* getNpcObjList();  // +0xB68
reslist<cf::CfObject*>* getObjKindList();  // +0xB88
reslist<cf::CfObject*>* getAreaObjList();  // +0xBC8
reslist<cf::CfObject*>* getEffectObjList();  // +0xBE8
reslist<cf::CfObject*>* getTboxObjList();  // +0xC08

// Areas found by the last call: map jumps and warp points, or attribute areas with an id.
reslist<cf::CfObject*>* findJumpAreas();
reslist<cf::CfObject*>* findAttrAreas(int id);
