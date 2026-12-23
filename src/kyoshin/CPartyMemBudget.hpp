#pragma once

#include <types.h>
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

// Free space left in MEM1 and in the scene heap while the party screens load
// their files (class and member names are guesses). Retail emits both members
// after CPartyStateWin::OpenWindow, their first caller, and CModelDispEquip
// calls the same copies, so they are inline members of a shared header.
class CPartyMemBudget {
public:
    CPartyMemBudget() {
        mMem1Free = mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM1());
        mSceneFree = mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle());
    }

    // Picks the heap for a block of the given size: MEM1 or the scene heap
    // while they keep a reserve (0x10000 / 0x80000), else MEM2. The block and
    // its 0x80 header are taken off the chosen heap's free space.
    mtl::ALLOC_HANDLE pickHandle(s32 size) {
        mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
        if (size < mMem1Free - 0x10000) {
            handle = mtl::MemManager::getHandleMEM1();
            mMem1Free -= size + 0x80;
        } else if (size < mSceneFree - 0x80000) {
            handle = gmScene->getBaseHandle();
            mSceneFree -= size + 0x80;
        }
        return handle;
    }

private:
    s32 mMem1Free;  // 0x0
    s32 mSceneFree; // 0x4
};
