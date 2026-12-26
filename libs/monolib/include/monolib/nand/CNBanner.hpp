#pragma once

#include <types.h>

#include "monolib/util/FixStr.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include <revolution/NAND.h>

class CEventFile;

// Builds the save banner (banner.bin) from textures loaded off the disc.
class CNBanner : public IWorkEvent {
public:
    CNBanner();
    ~CNBanner();
    // IWorkEvent override: only OnFileEvent is ever specialised here.
    virtual bool OnFileEvent(CEventFile* event);
    // name-guess: the icon file of each animation frame and its NAND speed.
    void setIcons(const char** paths, int* speeds);
    void setTitle(const char* str);
    void setSubtitle(const char* str);
    void setBannerPath(const char* str);

    // Allocates the banner block and starts reading its textures; mBusy stays
    // set until they have all arrived. Returns false on failure.
    bool load();
    // Cancels pending reads and frees the banner block.
    void unload();

    // The field names are guesses from load() and OnFileEvent().
    NANDBanner* mBanner;       // 0x004 allocated by load()
    u32 mSize;                 // 0x008 bytes of the block in use
    u32 mFlags;                // 0x00C NANDInitBanner flags
    ml::FixStr<64> mTitle;     // 0x010
    ml::FixStr<64> mSubtitle;  // 0x054
    ml::FixStr<64> mBannerPath; // 0x098
    ml::FixStr<64> mIconPaths[8]; // 0x0DC
    u32 mIconSpeeds[8];        // 0x2FC two bits of NANDBanner::iconSpeed each
    s32 mIconCount;            // 0x31C
    s32 mPendingReads;         // 0x320
    u8 mBusy;                  // 0x324
    u8 mReadFailed;            // 0x325
    bool mPrevDriveCheck;       // 0x326 CDeviceFile::isDriveCheck() before load()
};
