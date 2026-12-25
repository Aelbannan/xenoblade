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

// --- constructor ---------------------------------------------------------

// us-804f96c0: initialise the banner manager. The compiler stores the vtable,
// default-constructs the FixStr members (inline stb/stw clears plus a counted
// loop over slots 1..7), then this body zeroes the id array and resets the
// count/flag fields (mPrevDriveCheck armed to 1).
CNBanner::CNBanner() {
    this->mBanner = 0;
    this->mSize = 0;
    this->mFlags = 0;
    memset(mIconSpeeds, 0, sizeof(mIconSpeeds));
    this->mIconCount = 0;
    this->mPendingReads = 0;
    this->mBusy = 0;
    this->mReadFailed = 0;
    this->mPrevDriveCheck = 1;
}

// --- destructor ----------------------------------------------------------

CNBanner::~CNBanner() {
    unload();
}

void CNBanner::setTitle(const char* str) { mTitle.format(str); }

void CNBanner::setSubtitle(const char* str) { mSubtitle.format(str); }

void CNBanner::setBannerPath(const char* str) { mBannerPath.format(str); }

// --- setIcons -------------------------------------------------------

// us-804f9894: (re)build the banner slot list from a NULL-terminated array of
// path strings. Copies each name into a FixStr slot, records its id, then
// fills any remaining slots up to 8 with the empty format string.
void CNBanner::setIcons(const char** paths, int* speeds) {
    int i = 0;
    while (paths[i] != 0) {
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

// --- load ------------------------------------------------------------------

// us-804f9954: CNBanner::load
// Builds and starts loading the NAND banner block. Allocates a NANDBanner
// (0xF0A0) from MEM2, renders the UTF-8 title/subtitle fields to UTF-16 locals,
// zeroes the block and initialises its header with NANDInitBanner, packs the
// per-slot file ids into the u16 icon-speed bitset (2 bits per slot), then
// issues async archive reads of the banner texture and each icon's texture
// through CDeviceFile. Returns 1 on success, or 0 if the allocation or either
// encoding conversion failed.
bool CNBanner::load() {
    this->mReadFailed = 0;

    // Allocate the NAND banner data block from the MEM2 heap.
    this->mBanner = static_cast<NANDBanner*>(::operator new(
        sizeof(NANDBanner), mtl::MemManager::getHandleMEM2(), 0x20));
    if (this->mBanner == 0) {
        return 0;
    }

    // UTF-16 render buffers and their length words. The string pointers are
    // kept in one reused local so MWCC holds them in a single callee-saved
    // register (retail reuses r29 for title/desc/files); the success flags
    // are separate booleans tested after each conversion (retail r4/r5).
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
        return 0;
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
        return 0;
    }

    memset(mBanner, 0, sizeof(NANDBanner));
    NANDInitBanner(this->mBanner, this->mFlags,
                   reinterpret_cast<const wchar_t*>(title),
                   reinterpret_cast<const wchar_t*>(subtitle));

    // Pack each live slot's file id into the u16 icon-speed bitset (2 bits per
    // slot); the second loop clears the remaining idle slots.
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

    // Register the primary banner texture for async load, then each icon.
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
    CDeviceFile::setDriveCheck(1);
    this->mSize = this->mIconCount * 0x1200 + 0x60A0;
    return 1;
}

// --- task-block destructor ------------------------------------------------

// us-804f9cc4: destroys the banner data block (the object held at +0x000 of a
// CNReqtaskSaveBannerData). Same teardown as the member destructor but without
// the object-delete scaffold: it always frees the dynamic buffer alone.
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
    if (this->mBanner != 0) {
        ::operator delete(this->mBanner);
        this->mBanner = 0;
    }
}

// --- OnFileEvent ----------------------------------------------------------

// us-804f9d7c: match a completed file-load event against the primary path and
// then the per-slot paths. On a match, decrement the pending counter; the last
// one out (counter reaches 0) re-arms the count latch. Returns whether the
// event belonged to this banner.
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
