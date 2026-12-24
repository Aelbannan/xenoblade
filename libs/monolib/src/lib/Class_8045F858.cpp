#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"

using namespace mtl;

CLayoutRegionScope::CLayoutRegionScope(CLayoutRegion* region) {
    mRegion = region;

    CLibLayout::spInstance->mCurrentRegions.push_back(region);

    MemManager::setMemInitFlag(false);
}

CLayoutRegionScope::~CLayoutRegionScope() {
    CLibLayout::spInstance->mCurrentRegions.pop_back();

    MemManager::setMemInitFlag(true);
}
