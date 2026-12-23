#pragma once

#include <types.h>

// Fixed-size array wrapper (inferred name). Retail evidence: the element constructors of
// CfMapItemManager's items and CfMapMineManager's sound timers run one inline level below the
// manager's own constructor, the items are read through an int index accessor, and the timers
// are walked with iterators and reset through one fill loop with an unsigned bound.
namespace mtl {
    template <typename T, size_t N>
    class fixed_array {
    public:
        T& operator[](int index){
            return mArray[index];
        }

        size_t size() const {
            return N;
        }

        T* begin(){
            return mArray;
        }

        T* end(){
            return mArray + N;
        }

        void fill(const T& value){
            for (int i = 0; i < N; i++) {
                mArray[i] = value;
            }
        }

    private:
        T mArray[N];
    };
} //namespace mtl
