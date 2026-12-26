#include "decomp.h"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/plugin/pluginMain.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CGame.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "monolib/nand/CNand.hpp"
#include "monolib/nand/CNReqtask.hpp" // set...NandErrorMessage
#include "monolib/vm/yvm2.h"
#include "monolib/core.hpp"
#include "monolib/lib.hpp"
#include "monolib/device.hpp"
#include "monolib/work.hpp"
#include "monolib/util.hpp"
#include "monolib/device/CDeviceFileCri.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/scn/CScnEnvLgtAnim.hpp"
#include "revolution/gx/GXTypes.h"

#include "monolib/core/CDesktop.hpp"
#include "kyoshin/CErrMes.hpp"
#include "kyoshin/CNandData.hpp"

#if defined(VERSION_JP)
// The JP version orders its data differently.
static DesktopIcon sGameMainIcon = {
    "ゲームメイン",
    &CGame::GameMain
};
static const char* sLanguageFolderPaths[8] = {
    "/jp/", "/en/", "/en/", "/de/", "/fr/", "/sp/", "/it/", nullptr,
};
const char* languageFolderPaths[8] = {
    "\\jp\\", "\\en\\", "\\en\\", "\\de\\", "\\fr\\", "\\sp\\", "\\it\\", nullptr,
};

#else

DesktopIcon sGameMainIcon = {
    "GAME_MAIN",
    &CGame::GameMain
};

static const char* const scStaticArcStr[2] = { "lang/jp/static.arc", nullptr };

// Called when a file of the static archive is loaded or released.

void OnBdatFileLoaded(void* pData, u32 length) {
    CBdat::setBdatEntry(0, pData);
}

void OnBdatFileUnloaded(void* pData, u32 length) {
    CBdat::clearEntry(0);
}

void OnAidatFileLoaded(void* pData, u32 length){
    initAIActionTable(static_cast<cf::CAIActionTable*>(pData));
}

void OnAidatFileUnloaded(void* pData, u32 length){
    clearAIActionTable();
}

void OnHbmstopFileLoaded(void* pData, u32 length){
    CLibHbm::loadTplImage(static_cast<TPLPalette*>(pData));
}

void OnHbmstopFileUnloaded(void* pData, u32 length){
    CLibHbm::removeTplImage();
}

const char* const sPkhFilenames[13] = {
    "ahx/jp/ahx.pkh",
    "common/jp/common.pkh",
    "mapbdat/jp/mapbdat.pkh",
    "menu/jp/menu.pkh",
    "script/jp/script.pkh",
    "adx.pkh",
    "chr/jp/chr.pkh",
    "eff.pkh",
    "font.pkh",
    "map.pkh",
    "obj.pkh",
    "snd.pkh",
    nullptr
};

const char* sLanguageFolderPaths[8] = {
    "/jp/",
    "/en/",
    "/en/",
    "/de/",
    "/fr/",
    "/sp/",
    "/it/",
    nullptr,
};

const char* languageFolderPaths[8] = {
    "\\jp\\",
    "\\en\\",
    "\\en\\",
    "\\de\\",
    "\\fr\\",
    "\\sp\\",
    "\\it\\",
    nullptr,
};

//List of files contained in the static.arc archive
StaticArcFileData sStaticArcFiles[10] = {
    {"SHA", "dvddata/etc/shadow.sha", HANDLE_MEM2, nullptr, nullptr},
    {"CAM", "dvddata/etc/cam.chr", HANDLE_MEM2, nullptr, nullptr},
    {"EFF", "dvddata/etc/eff.chr", HANDLE_MEM2, nullptr, nullptr},
    {"ARROW", "dvddata/etc/arrow.mdo", HANDLE_MEM2, nullptr, nullptr},
    {"43", "dvddata/menu/jp/Mode43.arc", HANDLE_MEM2, nullptr, nullptr},
    {"BDAT", "common/jp/bdat_common.bin", HANDLE_MEM2, &OnBdatFileLoaded, &OnBdatFileUnloaded},
    {"AIDAT", "dvddata/etc/ai.bin", HANDLE_MEM2, &OnAidatFileLoaded, &OnAidatFileUnloaded},
    {"HIKARI", "dvddata/etc/hikari.brres", HANDLE_MEM2, nullptr, nullptr},
    {"HBMSTOP", "dvddata/etc/hbmstop.tpl", HANDLE_MEM2, &OnHbmstopFileLoaded, &OnHbmstopFileUnloaded},
    {nullptr, nullptr, HANDLE_MEM1, nullptr, nullptr}
};
#endif

// The first runs once when the VM starts, the second each time it is initialised.

void vmInitPluginRegistCallback(){
    vmInit();
    pluginRegist();
}

void vmInitCallback() {
    vmInit();
}

#ifdef __MWERKS__
void main(){
#else
int main(){
#endif
    nand.setShare(false);
    CBdat::clearEntries();
    loadErrMesTable();
    CNandData::setupBanner();
    CDeviceFile::addLanguagePathTable(getImePaths());
    CDeviceFile::addLanguagePathTable(getAhxPaths());
    CDeviceFile::addLanguagePathTable(getChrPaths());
#if !defined(VERSION_JP)
    CDeviceFile::addLanguagePathTable(sLanguageFolderPaths);
    CDeviceFile::addLanguagePathTable(languageFolderPaths);
#endif
    CDeviceFileCri::setNoDiscMessage(getNoDiscText());
    CDeviceFileCri::setReadErrorMessage(getDiscErrorText());
    CDeviceFileCri::setRetryMessage(getRetryText());
    setGeneralNandErrorMessage(getNandErrorText());
    setSaveNandErrorMessage(getSaveNandErrorText());
    setExtraNandErrorMessage(getExtraNandErrorText());
    gScnEnvLgtAnimFlag = false;
    mtl::MemManager::MemRegion::setRegionMaxSize(0x686000, 0);
    CDeviceVI::setUseStaticHandle(true);
    CDeviceGX::setValues(GX_PF_RGB8_Z24, 0x180000);
    CDesktop::entryTable(&sGameMainIcon, 1);
    CLibStaticData::setStaticFiles(sStaticArcFiles);
    CLibVM::setCallbacks(&vmInitPluginRegistCallback, &vmInitCallback);
    CWorkSystemPack::setStaticArcFilenames(scStaticArcStr);
    CWorkSystemPack::setPkhFilenames(sPkhFilenames);
    CActParamData::initParamStatics();
    CLibHbm::setHomeIgnored(true);
    CDeviceFont::setSharedText(getRetryText());
    CWorkRoot::run();
    unloadErrMesTable();
}
