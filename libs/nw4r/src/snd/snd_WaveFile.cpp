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

WaveFileReader::WaveFileReader(const WaveFile::FileHeader* pFileHeader)
    : mWaveInfo(NULL) {
    // retail: add. ptr+offset; beqlr (null check folded into the pointer sum)
    const u8* p = (const u8*)((u32)pFileHeader->infoBlockOffset + (u32)pFileHeader);
    if (p != NULL) {
        mWaveInfo = (const WaveFile::WaveInfo*)(p + 8);
    }
}

WaveFileReader::WaveFileReader(const WaveFile::WaveInfo* pWaveInfo)
    : mWaveInfo(pWaveInfo) {}

bool WaveFileReader::ReadWaveInfo(WaveInfo* pWaveInfo,
                                  const void* pWaveAddr) const {
    SampleFormat format;
    switch (mWaveInfo->format) {
    case WaveFile::FORMAT_ADPCM:
        format = SAMPLE_FORMAT_DSP_ADPCM;
        break;
    case WaveFile::FORMAT_PCM16:
        format = SAMPLE_FORMAT_PCM_S16;
        break;
    case WaveFile::FORMAT_PCM8:
        format = SAMPLE_FORMAT_PCM_S8;
        break;
    default:
        format = SAMPLE_FORMAT_DSP_ADPCM;
        break;
    }

    pWaveInfo->sampleFormat = format;
    pWaveInfo->numChannels = mWaveInfo->numChannels;
    pWaveInfo->sampleRate =
        (mWaveInfo->sampleRate24 << 16) + mWaveInfo->sampleRate;
    pWaveInfo->loopFlag = mWaveInfo->loopFlag != 0;
    pWaveInfo->loopStart =
        AxVoice::GetSampleByDspAddress(NULL, mWaveInfo->loopStart, format);
    pWaveInfo->loopEnd =
        AxVoice::GetSampleByDspAddress(NULL, mWaveInfo->loopEnd, format) + 1;

    const u32* pInfoOffsetTable = static_cast<const u32*>(
        ut::AddOffsetToPtr(mWaveInfo, mWaveInfo->channelInfoTableOffset));

    for (int i = 0; i < mWaveInfo->numChannels; i++) {
        if (i >= CHANNEL_MAX) {
            continue;
        }

        ChannelParam& rParam = pWaveInfo->channelParam[i];

        const WaveFile::WaveChannelInfo* pChannelInfo =
            static_cast<const WaveFile::WaveChannelInfo*>(
                ut::AddOffsetToPtr(mWaveInfo, pInfoOffsetTable[i]));

        if (pChannelInfo->adpcmOffset != 0) {
            const WaveFile::AdpcmParamSet* pParamSet =
                static_cast<const WaveFile::AdpcmParamSet*>(
                ut::AddOffsetToPtr(mWaveInfo, pChannelInfo->adpcmOffset));
            rParam.adpcmParam = pParamSet->adpcmParam;
            rParam.adpcmLoopParam = pParamSet->adpcmLoopParam;
        }

        rParam.dataAddr = GetWaveDataAddress(pChannelInfo, pWaveAddr);
    }

    return true;
}

void* WaveFileReader::GetWaveDataAddress(const WaveFile::WaveChannelInfo* info,
                                           const void* addr) const {
    const void* dataAddr = addr;
    bool addrNull = (addr == NULL);
    if (addr == NULL) {
        dataAddr = mWaveInfo;
    }

    const WaveFile::WaveInfo* wi = mWaveInfo;
    const u8* result;

    switch (wi->dataType) {
    case 0:
        result = reinterpret_cast<const u8*>(
            wi->dataOffset + reinterpret_cast<u32>(dataAddr));
        if (addrNull) {
            result += 8;
        }
        break;
    case 1:
        result = reinterpret_cast<const u8*>(wi->dataOffset);
        break;
    default:
        return NULL;
    }

    return reinterpret_cast<u8*>(
        info->channelDataOffset + reinterpret_cast<u32>(result));
}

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

} // namespace detail
} // namespace snd
} // namespace nw4r
