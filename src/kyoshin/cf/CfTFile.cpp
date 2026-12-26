#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/ResToken.hpp"
#include <decomp.h>
#include <string.h>

cf::CfTFile::CfTFile() {
    mFile = nullptr;
    mFlags = 0;
    mToken = 0;
    // 32-byte aligned sub-buffer pointer inside the object.
    mDataAligned = (char*)(((u32)this + 0x23) & ~0x1Fu);
    memset(&mData, 0, sizeof(CmTextTable));
}

// Cancel the active file (if any), wipe the payload and reset the file-event
// flag word down to its top nibble.
void cf::CfTFile::cancelResetNibble() {
    if (mFile != nullptr) {
        CDeviceFile::cancel(mFile);
        mFile = nullptr;
        memset(&mData, 0, sizeof(CmTextTable));
    }
    mToken = 0;
    // Clears all but the top four bits.
    mFlags = DECOMP_PPC_RLWINM(mFlags, 0, 31, 28);
}

// Cancel the active file (if any), wipe the payload and reset the counters.
void cf::CfTFile::cancelResetFull() {
    if (mFile != nullptr) {
        CDeviceFile::cancel(mFile);
        mFile = nullptr;
        memset(&mData, 0, sizeof(CmTextTable));
    }
    mToken = 0;
    mFlags = 0;
}

// Copy the payload block and the current-entry counter from src.
void cf::CfTFile::copyPayload(CfTFile* src) {
    if (src != nullptr) {
        memcpy(&mData, &src->mData, sizeof(CmTextTable));
        mToken = src->mToken;
    }
}

// Load a file-event archive identified by the packed token `packed`. Cancels
// any in-flight read, rebuilds the file name (either through the packed-token
// formatter formatToken when the token's low 10 bits are non-zero, or from
// the static format string otherwise), then opens the common archive through
// the device layer. Returns 1 on success (token recorded in mToken), 0 on
// failure (FLAG_LOAD_FAILED is set).
int cf::CfTFile::loadEventArchive(u32 packed) {
    if (mToken == packed) {
        return 1;
    }
    if (mFile != nullptr) {
        CDeviceFile::cancel(mFile);
        mFile = nullptr;
        memset(&mData, 0, sizeof(CmTextTable));
    }
    mToken = 0;
    // Clear the completed/error flags (bits 1-2) of the event flag word.
    mFlags &= ~(FLAG_LOADED | FLAG_LOAD_FAILED);

    // Decode the token's upper fields; the format path consumes them as
    // varargs, while the token formatter takes its own hard-coded flags.
    u32 mapId = Tok_GetParam1(packed);
    u32 areaId = Tok_GetParam2(packed);

    ml::FixStr<64> buf(true);
    if (Tok_GetParam3(packed) != 0) {
        formatToken(buf, packed, 1, 1);
    } else {
        buf.format("script/%02d%02d.t", mapId, areaId);
    }

    if (CDeviceFile::getFileSize(buf.mString, 1) < 0) {
        mFlags |= FLAG_LOAD_FAILED;
        return 0;
    }

    memset(&mPad004, 0, sizeof(mPad004));
    mFile = CDeviceFile::readCommonArchiveFile(
        mDataAligned, buf.mString,
        this, 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFile, 3);
    if (mFile == nullptr) {
        mFlags |= FLAG_LOAD_FAILED;
        return 0;
    }
    mToken = packed;
    return 1;
}

bool CfTFile::isFileIdle() {
    u32 x = (u32)mFile;
    return !(0 - x);
}

// First entry of the fourth set that has a name hash. name-guess
static TextEntry* CmText_FindFirstEntry3(CmTextTable* data) {
    if (data != nullptr) {
        for (int i = 0; i < data->cnt3; i++) {
            if (data->set3[i].hash != 0) {
                return &data->set3[i];
            }
        }
    }
    return nullptr;
}

TextEntry* cf::CfTFile::firstEntry3() {
    return CmText_FindFirstEntry3(getTable());
}

// Match a file-event key against this file's event tables.
TextEntry* cf::CfTFile::findEntryByKey(int key) {
    return findTextEntryBySeq(getTable(), key);
}

// Search the first five tables in order for the entry with sequence number `key`.
// Returns null when the key is zero or not present in any table.
TextEntry* findTextEntryBySeq(CmTextTable* data, int key) {
    if (data != nullptr && key != 0) {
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
    return nullptr;
}

// Parses the file that has been read. Whether the event was for this file.
bool cf::CfTFile::OnFileEvent(CEventFile* pEventFile) {
    bool result = false;
    if (this->mFile == pEventFile->mFileHandle) {
        if (pEventFile->mResult == CBM_DONE && pEventFile->mLength != 0) {
            this->mFlags |= FLAG_LOADED;
            this->mDataAligned[pEventFile->mLength] = 0;
            parseTextTable(this->mDataAligned, &this->mData);
        }
        this->mFile = nullptr;
        result = true;
    }
    return result;
}

cf::CfTFile::~CfTFile() {}
