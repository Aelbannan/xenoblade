#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include <decomp.h>
#include <string.h>

cf::CfTFile::CfTFile() {
    mFile = 0;
    mField82C = 0;
    mField830 = 0;
    // 32-byte aligned sub-buffer pointer inside the object.
    mDataAligned = (char*)(((u32)this + 0x23) & ~0x1Fu);
    memset(&mData, 0, sizeof(CmTextTable));
}

// Cancel the active file (if any), wipe the payload and reset the file-event
// flag word down to its top nibble.
void cf::CfTFile::cancelResetNibble() {
    if (mFile != 0) {
        CDeviceFile::cancel(mFile);
        mFile = 0;
        memset(&mData, 0, sizeof(CmTextTable));
    }
    mField830 = 0;
    // Top-nibble mask keeps only bits 28-31 of the flag word (wrap-form
    // rlwinm encoding, matching the retail instruction).
    mField82C = DECOMP_PPC_RLWINM(mField82C, 0, 31, 28);
}

// Cancel the active file (if any), wipe the payload and reset the counters.
void cf::CfTFile::cancelResetFull() {
    if (mFile != 0) {
        CDeviceFile::cancel(mFile);
        mFile = 0;
        memset(&mData, 0, sizeof(CmTextTable));
    }
    mField830 = 0;
    mField82C = 0;
}

// Copy the payload block and the current-entry counter from src.
void cf::CfTFile::copyPayload(CfTFile* src) {
    if (src != 0) {
        memcpy(&mData, &src->mData, sizeof(CmTextTable));
        mField830 = src->mField830;
    }
}

// Load a file-event archive identified by the packed token `param`. Cancels
// any in-flight read, rebuilds the file name (either through the packed-token
// formatter Tok_FormatStr when the token's low 10 bits are non-zero, or from
// the static format string otherwise), then opens the common archive through
// the device layer. Returns 1 on success (token recorded in mField830), 0 on
// failure (flag word gets its bit 2 set).
int cf::CfTFile::loadEventArchive(u32 param) {
    if (mField830 == param) {
        return 1;
    }
    if (mFile != 0) {
        CDeviceFile::cancel(mFile);
        mFile = 0;
        memset(&mData, 0, sizeof(CmTextTable));
    }
    mField830 = 0;
    // Clear the completed/error flags (bits 1-2) of the event flag word.
    mField82C &= ~6;

    // Decode the token's upper fields; the format path consumes them as
    // varargs, while the token formatter takes its own hard-coded flags.
    u32 field1 = Tok_GetParam1(param);
    u32 field2 = Tok_GetParam2(param);

    ml::FixStr<64> buf(true);
    if (Tok_GetParam3(param) != 0) {
        Tok_FormatStr(buf, param, 1, 1);
    } else {
        buf.format("script/%02d%02d.t", field1, field2);
    }

    if (CDeviceFile::getFileSize(buf.mString, 1) < 0) {
        mField82C |= 4;
        return 0;
    }

    memset(&mPad004, 0, sizeof(mPad004));
    mFile = CDeviceFile::readCommonArchiveFile(
        mDataAligned, buf.mString,
        this, 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFile, 3);
    if (mFile == 0) {
        mField82C |= 4;
        return 0;
    }
    mField830 = param;
    return 1;
}

u32 CfTFile::isFileIdle() {
    u32 x = (u32)mFile;
    return !(0 - x);
}

// First entry of the fourth set that has a name hash.
// name-guess: inlined into its only caller, no symbol survives.
static TextEntry* CmText_FindFirstEntry3(CmTextTable* data) {
    if (data != 0) {
        for (int i = 0; i < data->cnt3; i++) {
            if (data->set3[i].hash != 0) {
                return &data->set3[i];
            }
        }
    }
    return 0;
}

TextEntry* cf::CfTFile::firstEntry3() {
    return CmText_FindFirstEntry3(getTable());
}

// Match a file-event key against this file's event tables.
TextEntry* cf::CfTFile::findEntryByKey(int key) {
    return CmText_FindEntryBySeq(getTable(), key);
}

// Search the first five tables in order for the entry with sequence number `key`.
// Returns null when the key is zero or not present in any table.
TextEntry* CmText_FindEntryBySeq(CmTextTable* data, int key) {
    if (data != 0 && key != 0) {
        for (int i = 0; i < data->cnt0; i++) {
            if (key == data->set0[i].seq) return &data->set0[i];
        }
        for (int i = 0; i < data->cnt1; i++) {
            if (key == data->set1[i].seq) return &data->set1[i];
        }
        for (int i = 0; i < data->cnt2; i++) {
            if (key == data->set2[i].seq) return &data->set2[i];
        }
        for (int i = 0; i < data->cnt3; i++) {
            if (key == data->set3[i].seq) return &data->set3[i];
        }
        for (int i = 0; i < data->cnt4; i++) {
            if (key == data->set4[i].seq) return &data->set4[i];
        }
    }
    return 0;
}

// Dispatch a completed file-event to the shared handler: fires only when the
// event's handle matches the active file and the payload byte is pending
// (field_14 non-zero), then clears the handle and reports success.
bool cf::CfTFile::OnFileEvent(CEventFile* pEventFile) {
    bool result = false;
    if (this->mFile == pEventFile->mFileHandle) {
        if (pEventFile->unk0 == 1 && pEventFile->field_14 != 0) {
            this->mField82C |= 2;
            this->mDataAligned[pEventFile->field_14] = 0;
            CmText_ParseWithStaticProc(this->mDataAligned, &this->mData);
        }
        this->mFile = 0;
        result = true;
    }
    return result;
}

cf::CfTFile::~CfTFile() {}
