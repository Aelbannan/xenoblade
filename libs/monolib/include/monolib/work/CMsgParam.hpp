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

// Payload of a queued message: up to 31 bytes, read and written as the type the tag names.
struct CMsgParamData{
    u8 bytes[31]; //0x0
};

// One queued message: command, payload and the payload's type tag. Retail copies the
// three members one by one (the payload as a 31-byte block).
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

    // Tag of a payload type.
    static u8 typeOf(const u8&){ return TYPE_U8; }
    static u8 typeOf(const u32&){ return TYPE_U32; }
    static u8 typeOf(const GXColor&){ return TYPE_COLOR; }
    static u8 typeOf(const CGXBlendParam&){ return TYPE_4WORDS; }
    static u8 typeOf(const ml::CCol4&){ return TYPE_CCOL4; }
    static u8 typeOf(const ml::CRect16&){ return TYPE_RECT16; }

    template <typename T>
    T& get(){
        return *reinterpret_cast<T*>(data.bytes);
    }

    template <typename T>
    const T& get() const{
        return *reinterpret_cast<const T*>(data.bytes);
    }

    u32 command; //0x0
    CMsgParamData data; //0x4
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
        mCurrent = 0;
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
    u32 mCurrent; // index of the entry that last() returns, from mFront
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

        CMsgParamEntry& slot = mRing.mArrayPtr[(int)(mRing.mFront + mRing.mSize) % (int)mRing.mCapacity];
        slot.command = entry.command;
        slot.data = entry.data;
        slot.type = entry.type;
        mRing.mSize++;
        mRing.mCurrent = mRing.mSize - 1;
    }

    // Queues a message with a one-word payload.
    void enqueue(u32 msg, u32 value){
        enqueue(msg);
        mRing[mRing.mCurrent].type = CMsgParamEntry::TYPE_U32;
        mRing[mRing.mCurrent].template get<u32>() = value;
    }

    template <typename V>
    void enqueue(u32 msg, V* pValue){
        enqueue(msg);
        mRing[mRing.mCurrent].type = CMsgParamEntry::TYPE_U32;
        mRing[mRing.mCurrent].template get<V*>() = pValue;
    }

    CMsgParamEntry& last(){
        return mRing[mRing.mCurrent];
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
            mRing.mCurrent = index;
        }else{
            enqueue(msg);
        }
    }

    // Updates the payload of msg. A member template: that is what makes retail emit its
    // instances in reverse order of use.
    template <typename T>
    void set(u32 msg, const T& value){
        select(msg);
        last().type = CMsgParamEntry::typeOf(value);
        last().template get<T>() = value;
    }

    CMsgParamRing<N> mRing; //0x4
};
