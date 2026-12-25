#include "kyoshin/CNandData.hpp"

CNandData CNandData::sInstance;

const char* CNandData::scNandBannerFilename = "bannerTexture.tpl";

const char* CNandData::sNandIconTextureFilenames[9] = {
    "iconTexture[0].tpl",
    "iconTexture[1].tpl",
    "iconTexture[2].tpl",
    "iconTexture[3].tpl",
    "iconTexture[4].tpl",
    "iconTexture[5].tpl",
    "iconTexture[6].tpl",
    "iconTexture[7].tpl",
    nullptr,
};

int CNandData::sNandIconTextureSomething[9] = {
    2, 2, 2, 2, 2, 2, 2, 2, 0,
};

// Name, text, banner and icons of the save file in the system menu.
void CNandData::setupBanner()
{
    const char* title = getBannerTitleText();
    sInstance.mNandBanner.setTitle(title);

    const char* desc = getBannerSubtitleText();
    sInstance.mNandBanner.setSubtitle(desc);

    sInstance.mNandBanner.setBannerPath(scNandBannerFilename);
    sInstance.mNandBanner.setIcons(sNandIconTextureFilenames, sNandIconTextureSomething);
    sInstance.mNandBanner.mFlags &= ~0x10;
}
