#pragma once

#include <types.h>

// Fixed-capacity vector: N inline elements followed by the live count.
// Retail RTTI: "fixvector<cf::CfObjEnumList::sObjInfo *, 384>" (global
// namespace; distinct from monolib's mtl::fixed_vector).
template <typename T, int N>
class fixvector {
public:
    fixvector() : mCount(0) {}

    void push_back(const T& value) { mItems[mCount++] = value; }
    T& back() { return mItems[mCount - 1]; }
    T* begin() { return mItems; }
    T* end() { return mItems + mCount; }
    T& operator[](u32 index) { return mItems[index]; }
    void clear() { mCount = 0; }
    u32 size() const { return mCount; }

    T mItems[N];
    u32 mCount;
};
