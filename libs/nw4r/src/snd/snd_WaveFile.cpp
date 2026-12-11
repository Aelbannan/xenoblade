#include <nw4r/snd.h>

namespace nw4r {
namespace snd {
namespace detail {

// RWAV 'wave info' block that WaveArchiveReader::mFileStart refers to.
// Each table entry is a 12-byte DataRef (refType/dataType/reserved/value)
// plus padding.
namespace WaveFile {
struct WaveInfoFile { // 0xC
    Util::DataRef<const void> dataRef; // at 0x0 (8 bytes)
    u32 reserved2;                    // at 0x8
};

struct WaveInfoBlock {
    ut::BinaryBlockHeader blockHeader; // at 0x0
    u32 numWaves;                      // at 0x8
    WaveInfoFile table[1];             // at 0xC
};
} // namespace WaveFile

WaveArchiveReader::WaveArchiveReader(const void* pData) {
    mFileStart = NULL;
    mWaveData = NULL;

    const u8* bytes = reinterpret_cast<const u8*>(pData);

    // FULL_MATCH (2026-08): the version check booleanizes ARITHMETICALLY.
    // The retail idiom subfic(256-v)/orc(256|~v)/srwi(1)/subf/srwi(31) is
    // MWCC's booleanization of `version <= 0x100` (constant-first operand
    // form) -- `version >= 0x100` booleanizes to the mirrored addi(v-256)/
    // orc(v|~256) form. The if/else-if/else chain with the redundant
    // `ok = (version <= 0x100)` in the else keeps the arithmetic idiom AND
    // the retail's out-of-line block layout (magic beq / fail li r0,0 / b
    // shared cmpi; bge / fail / shared cmpi) under GC/3.0a5.2.
    u32 ok;
    if (*(reinterpret_cast<const u32*>(bytes)) != 0x52574152) {
        ok = 0;
    } else if (*(reinterpret_cast<const u16*>(bytes + 6)) < 0x100) {
        ok = 0;
    } else {
        ok = (*(reinterpret_cast<const u16*>(bytes + 6)) <= 0x100);
    }
    if (!ok) {
        return;
    }
    mWaveData = (const u8*)(*(reinterpret_cast<const u32*>(bytes + 0x18)) + (u32)bytes);
    mFileStart = (const u8*)(*(reinterpret_cast<const u32*>(bytes + 0x10)) + (u32)bytes);
}

const void* WaveArchiveReader::GetWaveFile(int index) const {
    if (mFileStart == NULL) {
        return NULL;
    }
    if (mWaveData == NULL) {
        return NULL;
    }
    if (index < 0) {
        return NULL;
    }

    const WaveFile::WaveInfoBlock* pBlock =
        static_cast<const WaveFile::WaveInfoBlock*>(mFileStart);

    if (static_cast<u32>(index) >= pBlock->numWaves) {
        return NULL;
    }

    const WaveFile::WaveInfoFile& fileInfo = pBlock->table[index];

    // Copy the DataRef into a local: this reproduces the retail stack spill.
    const Util::DataRef<const void> ref = fileInfo.dataRef;
    return Util::GetDataRefAddress0<const void>(ref, mWaveData);
}

WaveFileReader::WaveFileReader(const WaveFile::FileHeader* pFileHeader)
    : mWaveInfo(NULL) {
    const WaveFile::InfoBlock* pInfoBlock =
        static_cast<const WaveFile::InfoBlock*>(
            ut::AddOffsetToPtr(pFileHeader, pFileHeader->infoBlockOffset));

    if (pInfoBlock == NULL) {
        return;
    }

    mWaveInfo = &pInfoBlock->waveInfo;
}

WaveFileReader::WaveFileReader(const WaveFile::WaveInfo* pWaveInfo)
    : mWaveInfo(pWaveInfo) {}

bool WaveFileReader::ReadWaveInfo(WaveInfo* pWaveInfo,
                                  const void* pWaveAddr) const {
    NW4R_ASSERT_PTR(mWaveInfo);

    SampleFormat sampleFormat =
        GetSampleFormatFromWaveFileFormat(mWaveInfo->format);

    pWaveInfo->sampleFormat = sampleFormat;
    pWaveInfo->numChannels = mWaveInfo->numChannels;
    pWaveInfo->sampleRate =
        (mWaveInfo->sampleRate24 << 16) + mWaveInfo->sampleRate;
    pWaveInfo->loopFlag = mWaveInfo->loopFlag;
    pWaveInfo->loopStart = AxVoice::GetSampleByDspAddress(
        NULL, mWaveInfo->loopStart, sampleFormat);
    pWaveInfo->loopEnd = AxVoice::GetSampleByDspAddress(
        NULL, mWaveInfo->loopEnd, sampleFormat) + 1;

    const u32* pChannelInfoOffset = static_cast<const u32*>(
        ut::AddOffsetToPtr(mWaveInfo, mWaveInfo->channelInfoTableOffset));

    for (int i = 0; i < mWaveInfo->numChannels; i++) {
        if (i >= CHANNEL_MAX) {
            continue;
        }

        ChannelParam& rParam = pWaveInfo->channelParam[i];

        const WaveFile::WaveChannelInfo* pChannelInfo =
            static_cast<const WaveFile::WaveChannelInfo*>(
                ut::AddOffsetToPtr(mWaveInfo, pChannelInfoOffset[i]));

        if (pChannelInfo->adpcmOffset != 0) {
            const WaveFile::AdpcmParamSet* pParamSet =
                static_cast<const WaveFile::AdpcmParamSet*>(
                    ut::AddOffsetToPtr(mWaveInfo, pChannelInfo->adpcmOffset));

            rParam.adpcmParam = pParamSet->adpcmParam;
            rParam.adpcmLoopParam = pParamSet->adpcmLoopParam;
        }

        rParam.dataAddr = const_cast<void*>(
            GetWaveDataAddress(pChannelInfo, pWaveAddr));
    }

    return true;
}

const void*
WaveFileReader::GetWaveDataAddress(const WaveFile::WaveChannelInfo* pInfo,
                                   const void* pWaveAddr) const {
    NW4R_ASSERT_PTR(mWaveInfo);
    NW4R_ASSERT_PTR(pInfo);

    const void* pWaveDataAddress = NULL;
    bool offsetIsDataBlock = pWaveAddr == NULL;

    if (pWaveAddr == NULL) {
        pWaveAddr = mWaveInfo;
    }

    switch (mWaveInfo->dataType) {
    case 0:
        pWaveDataAddress = ut::AddOffsetToPtr(pWaveAddr, mWaveInfo->dataOffset);

        if (offsetIsDataBlock) {
            pWaveDataAddress = ut::AddOffsetToPtr(pWaveDataAddress, 8);
        }
        break;

    case 1:
        pWaveDataAddress = reinterpret_cast<const void*>(mWaveInfo->dataOffset);
        break;

    default:
        return NULL;
    }

    pWaveDataAddress =
        ut::AddOffsetToPtr(pWaveDataAddress, pInfo->channelDataOffset);

    return pWaveDataAddress;
}

SampleFormat WaveFileReader::GetSampleFormatFromWaveFileFormat(u8 format) {
    switch (format) {
    case WaveFile::FORMAT_ADPCM:
        return SAMPLE_FORMAT_DSP_ADPCM;

    case WaveFile::FORMAT_PCM16:
        return SAMPLE_FORMAT_PCM_S16;

    case WaveFile::FORMAT_PCM8:
        return SAMPLE_FORMAT_PCM_S8;

    default:
        return SAMPLE_FORMAT_DSP_ADPCM;
    }
}

} // namespace detail
} // namespace snd
} // namespace nw4r
