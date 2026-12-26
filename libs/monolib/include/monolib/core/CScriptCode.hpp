#pragma once

#include <types.h>

#include "monolib/work/CWorkThread.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/core/CToken.hpp"

// Entry stored in the CScriptCode slot arrays: `key` is the registered
// command string, `handler` an optional work-event object whose WorkEvent1
// receives (token, key) when a script command segment matches the key.
struct CScriptCodeEntry {
    char* key;                     //0x0
    IWorkEvent* handler;           //0x4
};

//size: 0x1740
class CScriptCode : public CWorkThread {
public:
    CScriptCode(const char* pName, CWorkThread* pParent)
        : CWorkThread(pName, pParent, 1), m_cnt0(0), m_cnt1(0), mLastEntry(nullptr) {
        spInstance = this;
        m_token.clear();
        mType = THREAD_CSCRIPTCODE;
    }
    virtual ~CScriptCode();
    virtual bool wkStandbyLogout();

    static CScriptCode* create(CWorkThread* pParent);
    static CScriptCode* getInstance();

    // Script text parsing: lines are split into '|'-separated command
    // segments and each segment is dispatched to the matching registered
    // handler (and to `pEvent`) through IWorkEvent::WorkEvent1.
    static void parseLines(IWorkEvent* pEvent, u8* pData, u32 dataSize);
    s16 splitSegments(char* pOut, const char* pIn);
    static int dispatchCommand(IWorkEvent* pEvent, const char* pData, int searchRegistered); // name-guess
    static void unregisterCmd(const char* pKey);
    static void registerCmd(char* pKey, IWorkEvent* pHandler);

    static CScriptCode* spInstance;

    CScriptCodeEntry* m_slot0[128];   //0x1C4: primary slot array
    s16 m_cnt0;                       //0x3C4: primary count
    s16 pad_0x3C6;                    //0x3C6
    CScriptCodeEntry* m_slot1[128];   //0x3C8: secondary slot array
    s16 m_cnt1;                       //0x5C8: secondary count
    s16 pad_0x5CA;                    //0x5CA
    CToken m_token;                   //0x5CC
    u32 pad_1734;                     //0x1734
    CScriptCodeEntry* mLastEntry;     //0x1738 entry of m_slot0 found last; never read
    u32 pad_173C;                     //0x173C
};
