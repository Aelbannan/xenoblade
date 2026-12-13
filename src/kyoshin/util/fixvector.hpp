#pragma once

#include <types.h>

// Fixed-capacity vector: N inline elements followed by the live count.
// Retail RTTI: "fixvector<cf::CfObjEnumList::sObjInfo *, 384>" (global
// namespace; distinct from monolib's mtl::fixed_vector).
template <typename T, int N>
class fixvector {
public:
    fixvector() : mCount(0) {}

    T mItems[N];
    u32 mCount;
};
