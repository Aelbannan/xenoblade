#pragma once

#include <types.h>
#include "monolib/util/MemManager.hpp"

template <typename T>
class resvector {
public:
    resvector() : mArray(nullptr), mCount(0), mHandle(mtl::INVALID_HANDLE) {
    }
    resvector(mtl::ALLOC_HANDLE handle) : mArray(nullptr), mCount(0), mHandle(handle) {
    }
    ~resvector(){   
        destroy();
    }
    
    T* begin(){
        return &mArray[0];
    }

    T* end(){
        return &mArray[mCount];
    }

    const T* begin() const{
        return &mArray[0];
    }

    const T* end() const{
        return &mArray[mCount];
    }

    u32 size() const {
        return mCount;
    }

    T& operator[](int index){
        return mArray[index];
    }

    const T& operator[](int index) const {
        return mArray[index];
    }

    void reserve(mtl::ALLOC_HANDLE handle, u32 capacity){
        mHandle = handle;
        mArray = static_cast<T*>(mtl::MemManager::allocate_head(handle, capacity * sizeof(T), 4));
        mCount = 0;
        mCapacity = capacity;
    }

    // Adopts caller-provided storage; the handle stays invalid, so destroy()
    // does not release it. Returns the storage size in bytes.
    u32 attach(void* buffer, u32 capacity){
        mArray = static_cast<T*>(buffer);
        mCount = 0;
        mCapacity = capacity;
        return capacity * sizeof(T);
    }

    void push_back(const T& item){
        //NOTE: no bounds check
        mArray[mCount++] = item;
    }

    void destroy(){
        mCount = 0;
        if(mHandle != mtl::INVALID_HANDLE){
            DELETE_OBJ(mArray);
        }

        mArray = nullptr;
        mCapacity = 0;
        mHandle = mtl::INVALID_HANDLE;
    }

    void destroyItems(){
        for(u32 i = 0; i < mCount; i++){
            (&mArray[i])->~T();
        }
    }

    // Destroys every element, then releases the storage.
    void clear(){
        destroyItems();
        destroy();
    }

    void clearList(){
        T* ptr = mArray;
        while(ptr != &mArray[mCount]){
            DELETE_OBJ(*ptr);
            ptr++;
        }
    }

    void resetCount(){
        mCount = 0;
    }

public:
    T* mArray; //0x0
    u32 mCount; //0x4
private:
    u32 mCapacity; //0x8
    u32 mHandle; //0xC
};
