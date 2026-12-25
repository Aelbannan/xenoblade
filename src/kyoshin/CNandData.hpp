#pragma once

#include <types.h>
#include "kyoshin/CErrMes.hpp"
#include "monolib/nand/CNBanner.hpp"





class CNandData {
public:
    CNBanner mNandBanner;

    CNandData() : mNandBanner() {
    }

    ~CNandData() {
    }


    static CNandData& instance() { return sInstance; }

    static void setupBanner();

private:
    static CNandData sInstance;

    static const char* scNandBannerFilename;
    static const char* sNandIconTextureFilenames[9];
    static int sNandIconTextureSomething[9];
};
