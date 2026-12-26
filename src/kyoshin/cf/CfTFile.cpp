#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/ResToken.hpp"
#include <decomp.h>
#include <string.h>

cf::CfTFile::CfTFile() {
    mFile = nullptr;
    mFlags = 0;
    mToken = 0;
    mText = (char*)(((u32)mBuffer + 31) & ~31);
    memset(&mData, 0, sizeof(CmTextTable));
}

// Stops reading and forgets the file.
void cf::CfTFile::cancel() {
    if (mFile != nullptr) {
        CDeviceFile::cancel(mFile);
        mFile = nullptr;
        memset(&mData, 0, sizeof(CmTextTable));
    }
    mToken = 0;
    mFlags &= ~(FLAG_LOADED | FLAG_LOAD_FAILED);
}

// The same, and clears all flags.
void cf::CfTFile::reset() {
    if (mFile != nullptr) {
        CDeviceFile::cancel(mFile);
        mFile = nullptr;
        memset(&mData, 0, sizeof(CmTextTable));
    }
    mToken = 0;
    mFlags = 0;
}

// Takes over the tables of `src` and the name of its file.
void cf::CfTFile::copyPayload(CfTFile* src) {
    if (src != nullptr) {
        memcpy(&mData, &src->mData, sizeof(CmTextTable));
        mToken = src->mToken;
    }
}

// Starts to read the event file `packed`; what was read before is dropped. A token without a third number is
// the file of a map. Whether the file exists.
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
    mFlags &= ~(FLAG_LOADED | FLAG_LOAD_FAILED);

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

    memset(&mBuffer, 0, sizeof(mBuffer));
    mFile = CDeviceFile::readCommonArchiveFile(mText, buf.mString, this, 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFile, 3);
    if (mFile == nullptr) {
        mFlags |= FLAG_LOAD_FAILED;
        return 0;
    }
    mToken = packed;
    return 1;
}

bool CfTFile::isFileIdle() {
    // Whether no file is being read; mFile == nullptr gives other code.
    return !(0 - (u32)mFile);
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
            this->mText[pEventFile->mLength] = 0;
            parseTextTable(this->mText, &this->mData);
        }
        this->mFile = nullptr;
        result = true;
    }
    return result;
}

cf::CfTFile::~CfTFile() {}
