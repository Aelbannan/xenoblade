#include <nw4r/snd.h>
#include <nw4r/ut.h>

#include <string.h>

namespace nw4r {
namespace snd {
namespace detail {

bool SeqFileReader::IsValidFileHeader(const void* pSeqBin) {
    const ut::BinaryFileHeader* pFileHeader =
        static_cast<const ut::BinaryFileHeader*>(pSeqBin);

    if (pFileHeader->signature != SIGNATURE) {
        return false;
    }

    u16 version = Util::ReadBigEndian(pFileHeader->version);

    version = Util::ReadBigEndian(pFileHeader->version);
    if (version < NW4R_VERSION(1, 0)) {
        return false;
    }

    if (version > VERSION) {
        return false;
    }

    return true;
}

SeqFileReader::SeqFileReader(const void* pSeqBin)
    : mHeader(NULL), mDataBlock(NULL) {
    if (!IsValidFileHeader(pSeqBin)) {
        return;
    }

    mHeader = static_cast<const SeqFile::Header*>(pSeqBin);

    mDataBlock = static_cast<const SeqFile::DataBlock*>(ut::AddOffsetToPtr(
        mHeader, Util::ReadBigEndian(mHeader->dataBlockOffset)));
}

const void* SeqFileReader::GetBaseAddress() const {
    return ut::AddOffsetToPtr(mDataBlock,
                              Util::ReadBigEndian(mDataBlock->baseOffset));
}

bool SeqFileReader::ReadOffsetByLabel(const char* pLabel,
                                      u32* pOffset) const {
    NW4R_ASSERT_PTR(pOffset);

    const SeqFile::LabelBlock* pLabelBlock =
        reinterpret_cast<const SeqFile::LabelBlock*>(ut::AddOffsetToPtr(
            mHeader, Util::ReadBigEndian(mHeader->labelBlockOffset)));

    if (pLabelBlock == NULL) {
        return false;
    }

    u32 labelNameLen = strlen(pLabel);

    for (int i = 0;
         i < Util::ReadBigEndian(pLabelBlock->labelInfoTable.count); i++) {
        u32 ofs = pLabelBlock->labelInfoTable.items[i];

        const SeqFile::LabelInfo* pLabelInfo =
            reinterpret_cast<const SeqFile::LabelInfo*>(ut::AddOffsetToPtr(
                pLabelBlock, Util::ReadBigEndian(ofs) + 8));

        NW4R_ASSERT_PTR(pLabelInfo);

        if (labelNameLen == Util::ReadBigEndian(pLabelInfo->nameLen) &&
            strncmp(pLabel, pLabelInfo->name, labelNameLen) == 0) {
            *pOffset = Util::ReadBigEndian(pLabelInfo->offset);
            return true;
        }
    }

    return false;
}

} // namespace detail
} // namespace snd
} // namespace nw4r