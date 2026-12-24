#pragma once

#include <types.h>

// Fixed-capacity ring queue (inferred name). Retail evidence: CVision's FX ring
// (+0x261C4, 0x70 bytes) and CAIAction's slot queue share this layout
// ({entries[N]; ptr; front; size; capacity}), the same constructor store order
// (capacity, ptr, size, front) and a destructor that clears size/front.
// monolib's CMsgParamRing is a different container: it carries a fifth word
// (last-pushed index, written on every push and read by CMsgParam::last()).
namespace mtl {
    template <typename T, int N>
    class fixed_ring {
    public:
        fixed_ring(){
            mCapacity = N;
            mArrayPtr = mEntries;
            mSize = 0;
            mFront = 0;
        }

        ~fixed_ring(){
            clear();
        }

        void clear(){
            mSize = 0;
            mFront = 0;
        }

        u32 size() const {
            return mSize;
        }

        u32 capacity() const {
            return mCapacity;
        }

        bool empty() const {
            return mSize == 0;
        }

        void push_back(const T& value){
            mArrayPtr[(int)(mFront + mSize) % (int)mCapacity] = value;
            mSize++;
        }

        void push_front(const T& value){
            mFront--;
            if ((int)mFront < 0) {
                mFront += mCapacity;
            }
            mArrayPtr[mFront] = value;
            mSize++;
        }

        // Removes and returns the oldest entry.
        T pop_front(){
            int index = mFront;
            mFront = (index + 1) % (int)mCapacity;
            mSize--;
            return mArrayPtr[index];
        }

        void pop_back(){
            mSize--;
        }

        T& back(){
            return mArrayPtr[(int)(mFront + mSize - 1) % (int)mCapacity];
        }

        T& front(){
            return mArrayPtr[mFront];
        }

        // Removes and returns the entry at `index`, shifting whichever side of
        // the ring is shorter over the gap.
        T erase(int index){
            T value = mArrayPtr[(int)(mFront + index) % (int)mCapacity];
            mSize--;
            if (index < (int)mSize / 2) {
                for (int i = index - 1; i >= 0; i--) {
                    int pos = (int)(mFront + i) % (int)mCapacity;
                    mArrayPtr[(pos + 1) % (int)mCapacity] = mArrayPtr[pos];
                }
                mFront = (int)(mFront + 1) % (int)mCapacity;
            } else {
                for (int i = index; i < (int)mSize; i++) {
                    int pos = (int)(mFront + i) % (int)mCapacity;
                    mArrayPtr[pos] = mArrayPtr[(pos + 1) % (int)mCapacity];
                }
            }
            return value;
        }

        // const member: its loads are const-qualified, so Wii 1.1 never CSEs them with
        // erase()'s loads (retail ringCompact re-reads mFront/mCapacity in erase).
        T& operator[](u32 index) const {
            return mArrayPtr[(mFront + index) % mCapacity];
        }

        T mEntries[N];
        T* mArrayPtr;
        u32 mFront;
        u32 mSize;
        u32 mCapacity;
    };
} //namespace mtl
