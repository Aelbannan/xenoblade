#pragma once

#include <types.h>

#include <revolution/GX.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CRect16.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

// GXSetBlendMode arguments, queued as one payload.
struct CGXBlendParam{
    CGXBlendParam(){}

    struct{
    GXBlendMode type; //0x0
    GXBlendFactor srcFactor; //0x4
    GXBlendFactor dstFactor; //0x8
    GXLogicOp op; //0xC
    };
};

// One queued message: a command id and up to 31 bytes of payload. The payload is a
// byte array: retail copies it as a 31-byte block, and the entry is 0x24 bytes with
// the type tag in its last byte.
struct CMsgParamEntry{
    // Payload type stamped by the setters (names inferred from the values stored).
    enum TYPE{
        TYPE_NONE = 0,
        TYPE_U32 = 3,
        TYPE_U8 = 4,
        TYPE_COLOR = 5,     // 4 bytes
        TYPE_4WORDS = 9,    // 16 bytes
        TYPE_CCOL4 = 0xB,   // 16 bytes
        TYPE_RECT16 = 0xD   // 8 bytes
    };

    template <typename T>
    T& get(){
        return *reinterpret_cast<T*>(data);
    }

    template <typename T>
    const T& get() const{
        return *reinterpret_cast<const T*>(data);
    }

    u32 command; //0x0
    u8 data[31]; //0x4
    u8 type; //0x23
};

// The fixed ring is a non-polymorphic member of the message interface.
// Its destructor clears the counters; CMsgParam itself has an empty virtual
// destructor. This accounts for retail's guarded cleanup at this + 4.
// CMsgParamRing is an inferred name.
template <int N>
class CMsgParamRing {
public:
    CMsgParamRing(){
        mCapacity = N;
        mArrayPtr = mEntries;
        mSize = 0;
        mFront = 0;
        field6 = 0;
    }

    ~CMsgParamRing(){
        clear();
    }

    CMsgParamEntry& operator[](u32 index){
        return mArrayPtr[(mFront + index) % mCapacity];
    }

    void clear(){
        mSize = 0;
        mFront = 0;
    }

    CMsgParamEntry mEntries[N];
    CMsgParamEntry* mArrayPtr;
    u32 mFront;
    u32 mSize;
    u32 mCapacity;
    u32 field6;
};

// vptr + ring: sizeof(CMsgParam<N>) = 0x18 + N * 0x24.
// CView's 10-entry queue spans 0x280..0x400; its name follows at 0x400.
template <int N>
class CMsgParam {
public:
    CMsgParam(){}
    virtual ~CMsgParam(){}

    void clear(){
        mRing.clear();
    }

    bool empty() const{
        return mRing.mSize == 0;
    }

    u32 size() const{
        return mRing.mSize;
    }

    const CMsgParamEntry& front() const{
        return mRing.mArrayPtr[mRing.mFront % mRing.mCapacity];
    }

    // Queues a message without payload (the entry's data stays uninitialised).
    void enqueue(u32 msg){
        CMsgParamEntry entry;
        entry.command = msg;
        entry.type = CMsgParamEntry::TYPE_NONE;

        mRing.mArrayPtr[(int)(mRing.mFront + mRing.mSize) % (int)mRing.mCapacity] = entry;
        mRing.mSize++;
        mRing.field6 = mRing.mSize - 1;
    }

    // Queues a message with a one-word payload.
    void enqueue(u32 msg, u32 value){
        enqueue(msg);
        mRing[mRing.field6].type = CMsgParamEntry::TYPE_U32;
        mRing[mRing.field6].template get<u32>() = value;
    }

    CMsgParamEntry& last(){
        return mRing[mRing.field6];
    }

    void pop(){
        mRing.mFront = (int)(mRing.mFront + 1) % (int)mRing.mCapacity;
        mRing.mSize--;
    }

    // Index of the first queued entry whose command is msg, or -1.
    int find(u32 msg) const {
        for (int i = 0; i < mRing.mSize; i++) {
            if (mRing.mArrayPtr[(mRing.mFront + i) % mRing.mCapacity].command == msg) {
                return i;
            }
        }
        return -1;
    }
    // Unsigned ring scan used by CGXCache's command ring: index of the first
    // entry whose command is msg, or 0xFFFFFFFF. The two returns give retail's
    // `bne skip; b found` loop; the compare order is retail's reversed
    // cmplw msg, command.
    u32 findIndex(u32 msg){
        for (u32 i = 0; i < size(); i++) {
            u32 idx = mRing.mFront + i;
            u32 slot = idx % mRing.mCapacity;
            if (msg == mRing.mArrayPtr[slot].command) return i;
        }
        return 0xFFFFFFFF;
    }

    // Makes the entry for msg the current one, queueing it if there is none yet.
    void select(u32 msg){
        int index = findIndex(msg);
        if(index >= 0){
            mRing.field6 = index;
        }else{
            enqueue(msg);
        }
    }

    // Updates the payload of msg, one overload per payload type.
    void set(u32 msg, const u32& value);
    void set(u32 msg, const CGXBlendParam& value);
    void set(u32 msg, const ml::CCol4& value);
    void set(u32 msg, const GXColor& value);
    void set(u32 msg, const ml::CRect16& value);

    CMsgParamRing<N> mRing; //0x4
};

template <int N>
void CMsgParam<N>::set(u32 msg, const u32& value){
    select(msg);
    last().type = CMsgParamEntry::TYPE_U32;
    last().template get<u32>() = value;
}

template <int N>
void CMsgParam<N>::set(u32 msg, const CGXBlendParam& value){
    select(msg);
    last().type = CMsgParamEntry::TYPE_4WORDS;
    last().template get<CGXBlendParam>() = value;
}

template <int N>
void CMsgParam<N>::set(u32 msg, const ml::CCol4& value){
    select(msg);
    last().type = CMsgParamEntry::TYPE_CCOL4;
    last().template get<ml::CCol4>() = value;
}

template <int N>
void CMsgParam<N>::set(u32 msg, const GXColor& value){
    select(msg);
    last().type = CMsgParamEntry::TYPE_COLOR;
    last().template get<GXColor>() = value;
}

template <int N>
void CMsgParam<N>::set(u32 msg, const ml::CRect16& value){
    select(msg);
    last().type = CMsgParamEntry::TYPE_RECT16;
    last().template get<ml::CRect16>() = value;
}
