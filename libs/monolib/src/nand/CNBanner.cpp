#include <string.h>
#include <decomp.h>
#include <monolib/util/FixStr.hpp>
#include <monolib/util/MemManager.hpp>
#include <monolib/work/IWorkEvent.hpp>
#include <monolib/nand/CNBanner.hpp>
#include <monolib/work/CEventFile.hpp>
#include <monolib/device/CDeviceFile.hpp>
#include <monolib/device/CDeviceFileCri.hpp>
#include <revolution/NAND.h>
#include <revolution/ENC.h>

CNBanner::CNBanner() {
    this->mBanner = nullptr;
    this->mSize = 0;
    this->mFlags = 0;
    memset(mIconSpeeds, 0, sizeof(mIconSpeeds));
    this->mIconCount = 0;
    this->mPendingReads = 0;
    this->mBusy = 0;
    this->mReadFailed = 0;
    this->mPrevDriveCheck = true;
}

CNBanner::~CNBanner() {
    unload();
}

void CNBanner::setTitle(const char* str) { mTitle.format(str); }

void CNBanner::setSubtitle(const char* str) { mSubtitle.format(str); }

void CNBanner::setBannerPath(const char* str) { mBannerPath.format(str); }

// Sets the files and the speeds of the icon's animation frames; `paths` ends with a null pointer.
void CNBanner::setIcons(const char** paths, int* speeds) {
    int i = 0;
    while (paths[i] != nullptr) {
        this->mIconPaths[i].format(paths[i]);
        this->mIconSpeeds[i] = speeds[i];
        i++;
    }
    this->mIconCount = i;
    while (i < 8) {
        this->mIconPaths[i].format("");
        this->mIconSpeeds[i] = 0;
        i++;
    }
}

bool CNBanner::load() {
    this->mReadFailed = 0;

    this->mBanner = static_cast<NANDBanner*>(::operator new(
        sizeof(NANDBanner), mtl::MemManager::getHandleMEM2(), 0x20));
    if (this->mBanner == nullptr) {
        return false;
    }

    // UTF-16 texts and their lengths.
    u16 title[0x20];
    u16 subtitle[0x20];
    u32 titleLen;
    u32 titleSrcLen;
    u32 subtitleLen;
    u32 subtitleSrcLen;
    const char* str;

    str = this->mTitle.c_str();
    titleLen = 0x20;
    titleSrcLen = strlen(str) * 2;
    s32 titleOk;
    if (ENCConvertStringUtf8ToUtf16(title, &titleLen,
            reinterpret_cast<const u8*>(str), &titleSrcLen) != 0) {
        titleOk = 0;
    } else {
        title[titleLen] = 0;
        titleOk = 1;
    }
    if (titleOk == 0) {
        return false;
    }

    str = this->mSubtitle.c_str();
    subtitleLen = 0x20;
    subtitleSrcLen = strlen(str) * 2;
    s32 subtitleOk;
    if (ENCConvertStringUtf8ToUtf16(subtitle, &subtitleLen,
            reinterpret_cast<const u8*>(str), &subtitleSrcLen) != 0) {
        subtitleOk = 0;
    } else {
        subtitle[subtitleLen] = 0;
        subtitleOk = 1;
    }
    if (subtitleOk == 0) {
        return false;
    }

    memset(mBanner, 0, sizeof(NANDBanner));
    NANDInitBanner(this->mBanner, this->mFlags,
                   reinterpret_cast<const wchar_t*>(title),
                   reinterpret_cast<const wchar_t*>(subtitle));

    // Two bits of speed for each frame; 0 ends the animation.
    int i = 0;
    for (; i < this->mIconCount; i++) {
        u16 v = this->mBanner->iconSpeed;
        this->mBanner->iconSpeed =
            (u16)((v & ~(3 << (2 * i))) | (this->mIconSpeeds[i] << (2 * i)));
    }
    for (; i < 8; i++) {
        u16 v = this->mBanner->iconSpeed;
        this->mBanner->iconSpeed =
            (u16)(v & ~(3 << (2 * i)));
    }

    this->mBusy = 1;
    this->mPendingReads = 0;
    CDeviceFile::readCommonArchiveFile(
        this->mBanner->bannerTexture,
        this->mBannerPath.c_str(), this, 0x40, 0x6000);
    this->mPendingReads++;

    for (int j = 0; j < this->mIconCount; j++) {
        CDeviceFile::readCommonArchiveFile(
            this->mBanner->iconTexture[j],
            this->mIconPaths[j].c_str(), this, 0x40, 0x1200);
        this->mPendingReads++;
    }

    this->mPrevDriveCheck = CDeviceFile::isDriveCheck();
    CDeviceFile::setDriveCheck(true);
    this->mSize = this->mIconCount * 0x1200 + 0x60A0;
    return true;
}

// Cancels the reads that still run and frees the banner. The destructor calls it too.
void CNBanner::unload() {
    if (this->mBusy != 0) {
        CDeviceFile::cancelJobsForPath(this->mBannerPath.c_str());
        for (int i = 0; i < this->mIconCount; i++) {
            if ((s8)this->mIconPaths[i].mString[0] != 0) {
                CDeviceFile::cancelJobsForPath(this->mIconPaths[i].c_str());
            }
        }
        this->mBusy = 0;
        CDeviceFile::setDriveCheck(this->mPrevDriveCheck);
    }
    if (this->mBanner != nullptr) {
        ::operator delete(this->mBanner);
        this->mBanner = nullptr;
    }
}

// Counts the textures that have arrived. Returns whether the file belonged to this banner.
bool CNBanner::OnFileEvent(CEventFile* event) {
    const char* name = event->mName;
    u32 type = (u32)event->mResult;
    u8 notPrimary = (type != CBM_DONE);

    if (strcmp(name, this->mBannerPath.c_str()) == 0) {
        s32 c = this->mPendingReads - 1;
        this->mPendingReads = c;
        s32 busy = (c > 0);
        this->mBusy = (u8)busy;
        this->mReadFailed = (u8)((this->mReadFailed | notPrimary) != 0);
        if (busy == 0) {
            CDeviceFile::setDriveCheck(this->mPrevDriveCheck);
        }
        return true;
    }

    for (int i = 0; i < this->mIconCount; i++) {
        if (strcmp(name, this->mIconPaths[i].c_str()) == 0) {
            s32 c = this->mPendingReads - 1;
            this->mPendingReads = c;
            s32 busy = (c > 0);
            this->mBusy = (u8)busy;
            this->mReadFailed = (u8)((this->mReadFailed | notPrimary) != 0);
            if (busy == 0) {
                CDeviceFile::setDriveCheck(this->mPrevDriveCheck);
            }
            return true;
        }
    }
    return false;
}
