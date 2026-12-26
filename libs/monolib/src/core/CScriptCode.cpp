// CScriptCode: runs the commands of script files. The handlers of the commands are IWorkEvent objects,
// whose WorkEvent1 gets the parsed words and the format of the command.

#include <types.h>
#include <string.h>

#include "monolib/work/CWorkThread.hpp"
#include "monolib/core/CToken.hpp"
#include "monolib/work/CWorkSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/core/CProcRoot.hpp"
#include "monolib/core/CViewRoot.hpp"
#include "libs/monolib/src/core/CScriptCode.hpp"

CScriptCode* CScriptCode::spInstance;

CScriptCode::~CScriptCode() {
    for (s16 i = 0; i < m_cnt0; i++) {
        if (m_slot0[i] != nullptr) {
            ::operator delete(m_slot0[i]);
            m_slot0[i] = nullptr;
        }
    }

    for (s16 i = 0; i < m_cnt1; i++) {
        if (m_slot1[i] != nullptr) {
            ::operator delete(m_slot1[i]);
            m_slot1[i] = nullptr;
        }
    }

    m_cnt0 = 0;
    m_cnt1 = 0;
    CScriptCode::spInstance = nullptr;
}

CScriptCode* CScriptCode::getInstance() {
    return CScriptCode::spInstance;
}

// Copies whitespace-delimited lines from pData into a local buffer, calls
// dispatchCommand on each, then skips to the next line.
void CScriptCode::parseLines(IWorkEvent* pEvent, u8* pData, u32 dataSize) {
    u32 offset = 0;

    if (pData != nullptr) {
        while ((s8)pData[offset] != '\0') {
            char lineBuf[256];
            u32 count = 0;

            // Copy printable characters and tabs into lineBuf, converting
            // tabs to spaces.
            while ((u8)((char*)pData)[offset] >= 0x20 || pData[offset] == '\t') {
                lineBuf[count++] = pData[offset++];
                if (lineBuf[count - 1] == '\t') {
                    lineBuf[count - 1] = ' ';
                }
                if (count >= 0xFF || offset >= dataSize) break;
            }

            if (offset >= dataSize) return;

            // Null-terminate the line and process it
            lineBuf[count] = '\0';
            dispatchCommand(pEvent, lineBuf, 1);

            // Skip forward to the end of the line
            while (true) {
                s8 ch = (s8)pData[offset];
                if (ch == '\n') {
                    offset++;
                    break;
                }
                if (offset >= dataSize || ch == '\0') break;
                offset++;
            }
        }
    }
}

// Splits pIn on '|' into 256-byte segments stored into pOut. Each
// segment is null-terminated. Returns the number of segments (incl. the final
// one) when the input ends with '\0', or 8 once 8 segments have been filled.
s16 CScriptCode::splitSegments(char* pOut, const char* pIn) {
    s16 seg = 0;
    s16 pos = 0;

    for (;;) {
        char c = *pIn;
        if (c == '|') {
            pOut[seg * 0x100 + pos] = '\0';
            pos = 0;
            pIn++;
            seg++;
            if (seg >= 8) return 8;
        } else if (c == '\0') {
            pOut[seg * 0x100 + pos] = '\0';
            return seg + 1;
        } else {
            pOut[seg * 0x100 + pos] = *pIn;
            pIn++;
            pos++;
        }
    }
}

// Runs one line of a script. The parts between '|' are tried in turn; the first one that matches the
// format of a command goes to pEvent and to the handler of the command, whose result is returned, 1 when
// none matches. The commands of registerCmd count only when searchRegistered is set.
int CScriptCode::dispatchCommand(IWorkEvent* pEvent, const char* pData, int searchRegistered) {
    char buf[0x800];
    s16 segCount = CScriptCode::spInstance->splitSegments(buf, pData);

    for (s16 s = 0; s < segCount; s++) {
        const char* seg = &buf[s * 0x100];

        for (s16 i = 0; i < spInstance->m_cnt1; i++) {
            if (spInstance->m_token.matchKeyWords(spInstance->m_slot1[i]->key, seg)) {
                int r = 0;
                if (pEvent != nullptr) {
                    r = pEvent->WorkEvent1(&spInstance->m_token, spInstance->m_slot1[i]->key);
                }
                if (spInstance->m_slot1[i]->handler != nullptr) {
                    r = spInstance->m_slot1[i]->handler->WorkEvent1(&spInstance->m_token, spInstance->m_slot1[i]->key);
                }
                return r;
            }
        }

        if (searchRegistered) {
            for (s16 i = 0; i < CScriptCode::spInstance->m_cnt0; i++) {
                CScriptCodeEntry* entry = CScriptCode::spInstance->m_slot0[i];
                if (CScriptCode::spInstance->m_token.matchKeyWords(entry->key, seg)) {
                    int r = 0;
                    if (pEvent != nullptr) {
                        r = pEvent->WorkEvent1(&CScriptCode::spInstance->m_token, entry->key);
                    }
                    if (entry->handler != nullptr) {
                        r = entry->handler->WorkEvent1(&CScriptCode::spInstance->m_token, entry->key);
                    }
                    CScriptCode::spInstance->mLastEntry = entry;
                    return r;
                }
            }
        }
    }

    return 1;
}

// Removes the command that was registered with this very string.
void CScriptCode::unregisterCmd(const char* pKey) {
    for (s16 i = 0; i < spInstance->m_cnt0; i++) {
        if (spInstance->m_slot0[i]->key == pKey) {
            if (spInstance->m_slot0[i] != nullptr) {
                delete spInstance->m_slot0[i];
                spInstance->m_slot0[i] = nullptr;
            }
            for (; i < spInstance->m_cnt0 - 1; i++) {
                spInstance->m_slot0[i] = spInstance->m_slot0[i + 1];
            }
            spInstance->m_cnt0--;
            return;
        }
    }

    for (s16 i = 0; i < spInstance->m_cnt1; i++) {
        if (spInstance->m_slot1[i]->key == pKey) {
            if (spInstance->m_slot1[i] != nullptr) {
                delete spInstance->m_slot1[i];
                spInstance->m_slot1[i] = nullptr;
            }
            for (; i < spInstance->m_cnt1 - 1; i++) {
                spInstance->m_slot1[i] = spInstance->m_slot1[i + 1];
            }
            spInstance->m_cnt1--;
            return;
        }
    }
}

// Adds a command, unless it is registered already.
void CScriptCode::registerCmd(char* pKey, IWorkEvent* pValue) {
    CScriptCode* inst = CScriptCode::spInstance;
    for (s16 i = 0; i < inst->m_cnt0; i++) {
        if (inst->m_slot0[i]->key == pKey) return;
    }

    mtl::ALLOC_HANDLE mem = CWorkSystem::getMem();
    CScriptCodeEntry* entry =
        (CScriptCodeEntry*)::operator new(8, mem);
    memset(entry, 0, 8);
    entry->key = pKey;
    entry->handler = pValue;

    inst = CScriptCode::spInstance;
    inst->m_slot0[inst->m_cnt0++] = entry;
}

// Logs out only while the child list is empty and neither the proc root nor
// the view root has been created yet; otherwise reports failure.
bool CScriptCode::wkStandbyLogout() {
    if (mChildren.empty()
        && CProcRoot::getInstance() == nullptr
        && CViewRoot::getInstance() == nullptr) {
        return CWorkThread::wkStandbyLogout();
    }
    return false;
}

CScriptCode* CScriptCode::create(CWorkThread* pParent) {
    const char* name = "CScriptCode";
    CScriptCode* ths = new (CWorkThreadSystem::getWorkMem()) CScriptCode(name, pParent);
    CWorkUtil::entryWork(ths, pParent, false);
    return ths;
}
