#pragma once

#include "monolib/monolib_types.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

class CWorkUtil{
public:
    static reslist<CWorkThread*>::const_iterator getFirstNode(reslist<CWorkThread*>* pList);
    static CWorkThread* getWorkThread(WORK_ID wid);
    static void dispTree(const CWorkThread* pThread, int indent = 0);
    static void entryWork(CWorkThread* pChild, CWorkThread* pParent, bool prepend);
};

// Possibly member of CWorkThread?
extern bool hasChild(CWorkThread* pThread);
