#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/core/CView.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CGameOption.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include <nw4r/math/math_types.h>
#include <nw4r/lyt/lyt_animation.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_textBox.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <nw4r/lyt/material.h>
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include <revolution/gx/GXTransform.h>
#include <revolution/gx/GXPixel.h>
#include <revolution/mtx/mtx44.h>
#include <revolution/enc/encunicode.h>
#include <revolution/mtx/vec.h>
#include <nw4r/math/math_arithmetic.h>
#include <math.h>
#include <string.h>
#include <wchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "kyoshin/cf/CItem.hpp"
#include "monolib/scn/CScnColiHandle.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"

char gTplNameBuffer[0x80];
char gIconNameBuffer[0x80];
char gItemNameBuffer[0x20];

bool gSimpleEvent;
bool gKizunaTalk;
bool gQuestAffinity;
bool gQuestAffinityRefused;
u32 gQuestAffinityGain;
u32 gQuestAffinityShown;
bool gTalkVoiceWait;
BdatHeader* gSysFileListBdat;
BdatHeader* gSysIconListBdat;
u8 gPartyPcIds[7];
u8 gPartyCount;
u16 gPartyNpcIds[3];
u8 gPartyNpcCount;
u8 gLastPlayAward;
u8 gMenuDepth[8];

bool gMenuEnabled = true;
const wchar_t* gSjisTablePtr = L"SJIS";

void initMenuState() {
    gSimpleEvent = false;
    gKizunaTalk = false;
    gQuestAffinity = false;
    gQuestAffinityRefused = false;
    gQuestAffinityGain = 0;
    gMenuEnabled = true;
    gSysFileListBdat = nullptr;
    gSysIconListBdat = nullptr;
    gLastPlayAward = 0;
}

u8 BdatGetU8ByTableKey(const char* tableName, const char* column, u32 key) {
    BdatValue result = getBdatStringColumnValue(CBdat::getInstance()->getFP(tableName),
                                        column, (s32)key);
    return result.b;
}

u16 BdatGetU16ByTableKey(const char* tableName, const char* column, u32 key) {
    BdatValue result = getBdatStringColumnValue(CBdat::getInstance()->getFP(tableName),
                                        column, (s32)key);
    return result.h;
}

s8 BdatGetS8ByTableKey(const char* tableName, const char* column, u32 key) {
    BdatValue result = getBdatStringColumnValue(CBdat::getInstance()->getFP(tableName),
                                        column, (s32)key);
    return (s8)result.b;
}

s16 BdatGetS16ByTableKey(const char* tableName, const char* column, u32 key) {
    BdatValue result = getBdatStringColumnValue(CBdat::getInstance()->getFP(tableName),
                                        column, (s32)key);
    return result.s;
}

char* BdatGetStrByTableKey(const char* table, const char* column, int row) {
    return getBdatStringColumnValue(CBdat::getInstance()->getFP(table), column, row).str;
}

u8 BdatGetU8Direct(BdatHeader* bdat, const char* column, int row) {
    if (bdat == nullptr) return 0;
    CBdat::getInstance();
    BdatValue result = getBdatStringColumnValue(bdat, column, row);
    return result.b;
}

u16 BdatGetU16Direct(BdatHeader* bdat, const char* column, int row) {
    if (bdat == nullptr) return 0;
    CBdat::getInstance();
    BdatValue result = getBdatStringColumnValue(bdat, column, row);
    return result.h;
}

int BdatGetS8Direct(BdatHeader* bdat, const char* column, int row) {
    if (bdat == nullptr) return 0;
    CBdat::getInstance();
    BdatValue result = getBdatStringColumnValue(bdat, column, row);
    return (s8)(result.b);
}

s16 BdatGetS16Direct(BdatHeader* bdat, const char* column, int row) {
    if (bdat == nullptr) return 0;
    CBdat::getInstance();
    BdatValue result = getBdatStringColumnValue(bdat, column, row);
    return result.s;
}

char* BdatGetStrDirect(BdatHeader* bdat, const char* column, int row) {
    if (bdat == nullptr) return nullptr;
    CBdat::getInstance();
    return getBdatStringColumnValue(bdat, column, row).str;
}

// Turns the '@' line marks of a converted text into newlines.
static inline void ReplaceLineMarks(wchar_t* text, int len) {
    for (int i = 0; text[i] != 0 && i < len; i++) {
        if (text[i] == L'@') text[i] = L'\n';
    }
}

// Converts a text to UTF-16. `destLen` takes the room in `dst` and becomes the length. (name-guess)
static inline ENCResult Utf8ToWcs(const char* src, u32* srcLen, wchar_t* dst, u32* destLen) {
    return ENCConvertStringUtf8ToUtf16(
        reinterpret_cast<u16*>(dst), destLen, reinterpret_cast<const u8*>(src), srcLen);
}

u32 Utf8ToWcsCopyFix(const char* src, wchar_t* dst, u32 destLen) {
    u32 srcLen = strlen(src);
    ENCResult result = Utf8ToWcs(src, &srcLen, dst, &destLen);
    if (result != 0) {
        wcscpy(dst, gSjisTablePtr);
        return 1;
    }
    dst[destLen] = 0;
    ReplaceLineMarks(dst, destLen);
    return 1;
}

// European languages write numbers with a comma. The second byte of a two-byte character
// is skipped.
void SjisDotToCommaEU(char* str) {
    u8 lang = CDeviceSC::getLanguage();
    if (lang >= 2 && lang <= 4) {
        int len = strlen(str);
        for (int i = 0; i < len; i++, str++) {
            if (*str == '.') {
                *str = ',';
            } else if ((0x81 <= *str && *str <= 0x9F) || (0xE0 <= *str && *str <= 0xEF)) {
                i++;
                str++;
            }
        }
    }
}

int SplitStringTrim(char* src, char delim, char** outTokens) {
    int i;
    int count = 1;
    *outTokens = src;
    int len = strlen(src);
    i = 0;
    while (i < len) {
        char c = src[i];
        if (delim == c) {
            src[i] = 0;
            char* q = &src[i] + 1;
            int j = 1;
            while (true) {
                if (' ' != *q) {
                    outTokens[count++] = &src[i] + j;
                    break;
                }
                q++;
                j++;
            }
        } else if ((0x81 <= c && c <= 0x9F) || (0xE0 <= src[i] && src[i] <= 0xEF)) {
            i++;
        }
        i++;
    }
    // Cut the spaces at the end of each part.
    for (int k = 0; k < count; k++) {
        for (int pos = strlen(outTokens[k]) - 1; pos >= 0; pos--) {
            if (outTokens[k][pos] != ' ') {
                outTokens[k][pos + 1] = 0;
                break;
            }
        }
    }
    return count;
}

int SplitWStringTrim(wchar_t* src, wchar_t delim, wchar_t** outTokens) {
    wchar_t* p = src;
    int count = 1;
    outTokens[0] = src;
    int len = wcslen(src);
    for (int i = 0; i < len; i++) {
        if (delim == *p) {
            *p = 0;
            wchar_t* q = p + 1;
            int j = 1;
            while (true) {
                if (L' ' != *q) {
                    outTokens[count++] = p + j;
                    break;
                }
                q++;
                j++;
            }
        }
        p++;
    }
    // Cut the spaces at the end of each part.
    for (int k = 0; k < count; k++) {
        for (int pos = wcslen(outTokens[k]) - 1; pos >= 0; pos--) {
            if (outTokens[k][pos] != L' ') {
                outTokens[k][pos + 1] = 0;
                break;
            }
        }
    }
    return count;
}

void WcsToUpperInPlace(wchar_t* str) {
    int len = wcslen(str);
    for (int i = 0; i < len; i++) {
        str[i] = toupper(str[i]);
    }
}

void ApplyFontToTxtPanes(nw4r::lyt::Pane* node, const nw4r::ut::Font* font) {
    if (node == nullptr) return;
    for (nw4r::lyt::Pane::PaneList::Iterator it = node->GetChildList().GetBeginIter();
         it != node->GetChildList().GetEndIter(); ++it) {
        nw4r::lyt::Pane* type = &*it;
        char buf[32];
        sprintf(buf, "%s", type->GetName());
        char* tokens[18];
        SplitStringTrim(buf, '_', tokens);
        char* prefix = tokens[0];
        int len = strlen(prefix);
        for (int i = 0; i < len; i++) {
            prefix[i] = toupper(prefix[i]);
        }
        if (strcmp(tokens[0], "TXT") == 0) {
            nw4r::lyt::TextBox* box = static_cast<nw4r::lyt::TextBox*>(type);
            if (box != nullptr) {
                box->SetFont(font);
            }
        }
        ApplyFontToTxtPanes(type, font);
    }
}

void setLayoutTextBoxFont(
    nw4r::lyt::Layout* layout, const char* name, const nw4r::ut::Font* font) {
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane != nullptr) {
        (static_cast<nw4r::lyt::TextBox*>(pane))->SetFont(font);
    }
}

void setLayoutTextBoxNumber(
    nw4r::lyt::Layout* layout, const char* name, int value) {
    char buf[512];
    sprintf(buf, "%d", value);
    LayoutSetTextBoxText(layout, name, buf, nullptr);
}

// Stripped from the game.
void setLayoutTextBoxFloat(nw4r::lyt::Layout* layout, const char* name, f32 value) {
    char buf[512];
    sprintf(buf, "%.1f", value);
    LayoutSetTextBoxText(layout, name, buf, nullptr);
}

void LayoutSetTextBoxText(
    nw4r::lyt::Layout* layout, const char* name, const char* text, CTagProcessorBase* tagProc) {
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) return;

    u32 destLen = 1024;
    u32 srcLen = strlen(text);

    wchar_t buf[1024];
    ENCResult result = Utf8ToWcs(text, &srcLen, buf, &destLen);

    if (result != 0) {
        wcscpy(buf, gSjisTablePtr);
    } else {
        buf[destLen] = 0;
        ReplaceLineMarks(buf, destLen);
    }

    if (tagProc != nullptr) {
        const wchar_t* res = tagProc->Proc(buf, 0, 38.0f, 38.0f);
        wcscpy(buf, res);
    }

    static_cast<nw4r::lyt::TextBox*>(pane)->SetString(buf, 0);
}

void LayoutSetTextBoxFmtValue(
    nw4r::lyt::Layout* layout, const char* name, const char* text, CTagProcessorBase* tagProc) {
    char buf[520];
    sprintf(buf, "%s", text);
    LayoutSetTextBoxText(layout, name, buf, tagProc);
}

void LayoutSetTextBoxInt(nw4r::lyt::Pane* textBox, u32 value) {
    char buf[512];
    sprintf(buf, "%d", value);
    SetLayoutSelfText(textBox, buf, nullptr);
}

void SetLayoutSelfText(
    nw4r::lyt::Pane* textBox, const char* text, CTagProcessorBase* tagProc) {
    u32 destLen = 1024;
    u32 srcLen = strlen(text);

    wchar_t buf[1024];
    ENCResult result = Utf8ToWcs(text, &srcLen, buf, &destLen);

    if (result != 0) {
        wcscpy(buf, gSjisTablePtr);
    } else {
        buf[destLen] = 0;
        ReplaceLineMarks(buf, destLen);
    }

    if (tagProc != nullptr) {
        const wchar_t* res = tagProc->Proc(buf, 0, 38.0f, 38.0f);
        wcscpy(buf, res);
    }

    static_cast<nw4r::lyt::TextBox*>(textBox)->SetString(buf, 0);
}

void buildLayout(
    nw4r::lyt::Layout** ppLayout,
    nw4r::lyt::ArcResourceAccessor* accessor,
    const char* name) {
    *ppLayout = CLibLayout::createLayout();
    (*ppLayout)->Build(accessor->GetResource(0, name, nullptr), accessor);
}

void bindLayoutAnimTransform(
    nw4r::lyt::Layout* layout,
    nw4r::lyt::AnimTransform** ppAnimTrans,
    nw4r::lyt::ArcResourceAccessor* accessor,
    const char* name) {
    nw4r::lyt::AnimTransform* animTrans =
        layout->CreateAnimTransform(accessor->GetResource(0, name, nullptr), accessor);
    *ppAnimTrans = animTrans;
    layout->BindAnimation(animTrans);
}

void LayoutBindAnimResource(
    nw4r::lyt::Layout* layout,
    nw4r::lyt::AnimResource** ppAnimRes,
    nw4r::lyt::ArcResourceAccessor* accessor,
    const char* name) {
    const nw4r::lyt::res::BinaryFileHeader* resource =
        static_cast<const nw4r::lyt::res::BinaryFileHeader*>(
            accessor->GetResource(0, name, nullptr));
    nw4r::lyt::AnimResource* mem = new (CLibLayout::getAllocHandle()) nw4r::lyt::AnimResource(resource);
    *ppAnimRes = mem;
    layout->BindAnimationAuto(*mem, accessor);
}

void drawLayout(
    nw4r::lyt::Layout* layout,
    nw4r::lyt::DrawInfo* drawInfo,
    int useProjection,
    int calcMtx) {
    if (layout == nullptr) return;

    nw4r::ut::Rect rect = layout->GetLayoutRect();

    if (useProjection) {
        CScn* camera = gmScene;
        CView* view = CView::getCurrentView();
        CScnItemCamera* viewCamera = camera->findViewCamera(view);
        GXSetProjection(viewCamera->mProjMtx2.mtx, GX_PERSPECTIVE);

        drawInfo->SetViewMtx(*viewCamera->mTransform.mLocalMatInv);
        drawInfo->SetViewRect(rect);
        GXSetZMode(true, GX_LEQUAL, false);
    } else {
        f32 right = rect.right;
        f32 left = rect.left;
        f32 bottom = rect.bottom;
        Mtx44 ortho;
        C_MTXOrtho(ortho, rect.top, bottom, left, right,
                   -1000.0f, 1000.0f);
        GXSetProjection(ortho, GX_ORTHOGRAPHIC);

        drawInfo->SetViewMtx(*ml::CMat34::identity);
        drawInfo->SetViewRect(rect);
        GXSetZMode(false, GX_NEVER, false);
    }

    if (calcMtx) {
        layout->CalculateMtx(*drawInfo);
    }
    layout->Draw(*drawInfo);
}

void SetWideLocAdjust(nw4r::lyt::DrawInfo* drawInfo) {
    if (!CDeviceSC::isWideAspectRatio()) return;

    bool adj = !drawInfo->IsLocationAdjust();
    nw4r::math::VEC2 scale;
    scale.x = 0.75f;
    scale.y = 1.0f;
    drawInfo->SetLocationAdjustScale(scale);
    drawInfo->SetLocationAdjust(adj);
}

u8 getMapTown(int mapId) {
    enum Town {
        TOWN_NONE = 0,
        TOWN_1 = 1,
        TOWN_2 = 2,
        TOWN_3 = 3,
        TOWN_4 = 4,
        TOWN_5 = 5
    };
    switch (mapId) {
    case 2:
    case 3:
        return TOWN_1;
    case 4:
    case 5:
    case 6:
    case 17:
    case 18:
        return TOWN_2;
    case 7:
    case 8:
    case 9:
    case 10:
        return TOWN_3;
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        return TOWN_4;
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
        return TOWN_5;
    }
    return TOWN_NONE;
}

// Stripped from the game.
u8 GetLandmarkMapId(u16 landmark) {
    return BdatGetU8ByTableKey("landmarklist", "mapID", landmark);
}

u32 getNpcTown(u32 row) {
    BdatHeader* list = cf::CfBdat::spFldNpcListFileData;
    u16 landmark = BdatGetU16Direct(list, "rlt_lnd", row);
    return getMapTown(GetLandmarkMapId(landmark));
}

u32 advanceAnimTransform(
    nw4r::lyt::AnimTransform* anim, float delta) {
    float newFrame = delta + anim->GetFrame();
    u32 result = 0;
    if (CDeviceVI::isTvFormatPal()) {
        newFrame += 0.2f;
    }
    u16 frameSize = anim->GetFrameSize();
    if (newFrame >= static_cast<float>(frameSize)) {
        if (anim->IsLoopData()) {
            newFrame = 0.0f;
        } else {
            newFrame = static_cast<float>(anim->GetFrameSize()) - 1.0f;
        }
        result = 1;
    }
    anim->SetFrame(newFrame);
    return result;
}

u32 AnimRewindFrame(nw4r::lyt::AnimTransform* anim, float delta) {
    float newFrame = anim->GetFrame() - delta;
    u32 result = 0;
    if (CDeviceVI::isTvFormatPal()) {
        newFrame -= 0.2f;
    }
    if (newFrame <= 0.0f) {
        if (anim->IsLoopData()) {
            newFrame = static_cast<float>(anim->GetFrameSize()) - 1.0f;
        } else {
            newFrame = 0.0f;
        }
        result = 1;
    }
    anim->SetFrame(newFrame);
    return result;
}

nw4r::math::VEC3 AccumPaneWorldPos(nw4r::lyt::Pane* pane) {
    nw4r::math::VEC3 v(0.0f, 0.0f, 0.0f);
    if (pane == nullptr) return v;
    v = pane->GetTranslate();
    v += AccumPaneWorldPos(pane->GetParent());
    return v;
}

nw4r::math::VEC3 AccumPaneWorldPosB(nw4r::lyt::Pane* pane) {
    nw4r::math::VEC3 v(0.0f, 0.0f, 0.0f);
    if (pane == nullptr) return v;
    if (pane->GetParent() == nullptr) return v;
    v = pane->GetTranslate();
    v += AccumPaneWorldPosB(pane->GetParent());
    return v;
}

nw4r::math::VEC3 ScalePaneWorldPos(nw4r::lyt::Pane* node, nw4r::lyt::Pane* scale,
                                   nw4r::lyt::Pane* offset) {
    nw4r::math::VEC3 v = AccumPaneWorldPosB(node);
    v.x *= scale->GetScale().x;
    v += offset->GetTranslate();
    return v;
}

static inline void setPaneVtxGradient(nw4r::lyt::Pane* pane, u32 top, u32 bottom) {
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_LT, top);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_LB, bottom);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_RT, top);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_RB, bottom);
}

void PaneSetVtxColorByName(nw4r::lyt::Layout* layout, const char* name, u32 color) {
    if (layout == nullptr) return;
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) return;
    setPaneVtxGradient(pane, color, color);
}

void PaneSetVtxColorAll(nw4r::lyt::Pane* pane, u32 color) {
    if (pane == nullptr) return;
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_LT, color);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_LB, color);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_RT, color);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_RB, color);
}

void PaneSetVtxColorPairsByName(nw4r::lyt::Layout* layout, const char* name, u32 top, u32 bottom) {
    if (layout == nullptr) return;
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) return;
    setPaneVtxGradient(pane, top, bottom);
}

void PaneSetVtxColorPairs(nw4r::lyt::Pane* pane, u32 top, u32 bottom) {
    if (pane == nullptr) return;
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_LT, top);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_LB, bottom);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_RT, top);
    pane->SetVtxColor(nw4r::lyt::VERTEXCOLOR_RB, bottom);
}

void PaneSetTexPaletteByName(nw4r::lyt::Layout* layout, const char* name, TPLPalette* palette) {
    if (layout == nullptr) return;
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) return;
    if (palette == nullptr) return;

    nw4r::lyt::Material* mat = pane->GetMaterial();

    nw4r::lyt::TexMap texMap(palette, 0);
    mat->SetTexture(0, texMap);
}

void PaneSetTexPalette(nw4r::lyt::Pane* pane, TPLPalette* palette) {
    if (pane == nullptr || palette == nullptr) return;
    nw4r::lyt::Material* mat = pane->GetMaterial();
    nw4r::lyt::TexMap texMap(palette, 0);
    mat->SetTexture(0, texMap);
}

void playUISound(u32 id) {
    cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, id, 0, 0, 0.6f);
}

void stopSoundSlots(s32 sound) {
    cf::CfSoundMan::stopSound(cf::CfSoundMan::RECORD_COMMON, sound, 0);
}

// Stripped from the game. Number of quests of each map, for the ranges of
// getFirstQuestId.
u32 getQuestCount(u32 mapId) {
    u32 counts[28] = {
        1, 86, 30, 58, 87, 15, 35, 40, 114, 1, 30, 40, 75, 15,
        15, 40, 40, 30, 0, 60, 39, 1, 40, 30, 40, 0, 0, 0xFFFFFFFF
    };
    return counts[mapId - 1];
}

u16 getFirstQuestId(u32 mapId) {
    u32 n = mapId - 1;
    u16 firstIds[28] = {
        0, 1, 86, 116, 174, 261, 276, 311, 351, 465, 466, 496, 536, 611,
        626, 641, 681, 721, 751, 811, 811, 850, 851, 891, 921, 961, 970, 0
    };
    return firstIds[n];
}

u32 getQuestMapId(u32 questId) {
    u32 firstIds[28] = {
        0xFFFFFFFF, 1, 86, 116, 174, 261, 276, 311,
        351, 465, 466, 496, 536, 611, 626, 641,
        681, 721, 751, 0xFFFFFFFF, 811, 850, 851, 891,
        921, 961, 0xFFFFFFFF, 0xFFFFFFFF
    };
    for (int i = 27; i >= 0; i--) {
        if (questId >= firstIds[i]) return i;
    }
    return 0;
}

static inline u16 readBdatU16(BdatHeader* bdat, const char* col, u32 id) {
    if (bdat == nullptr) {
        return 0;
    }
    CBdat::getInstance();
    BdatValue result = getBdatStringColumnValue(bdat, col, id);
    return result.h;
}

static inline u8 readBdatU8(BdatHeader* bdat, const char* col, u32 id) {
    if (bdat == nullptr) {
        return 0;
    }
    CBdat::getInstance();
    BdatValue result = getBdatStringColumnValue(bdat, col, id);
    return result.b;
}

bool canTakeQuest(BdatHeader* bdat, u32 id) {
    if (getGameFlag(id + FLAG_QUEST) != QUEST_STATE_NONE) return false;

    u16 scenario = readBdatU16(bdat, "flg_s", id);
    u16 questBefore = readBdatU16(bdat, "cnd_questID", id);
    u8 area = readBdatU8(bdat, "flg_famous", id);
    u16 popularity = readBdatU16(bdat, "cnd_famous", id);
    u16 meetNpc1 = readBdatU16(bdat, "npcmeetID1", id);
    u16 meetNpc2 = readBdatU16(bdat, "npcmeetID2", id);
    u16 relateFlag = readBdatU16(bdat, "flg_relate", id);
    u8 relate = readBdatU8(bdat, "cnd_relate", id);

    // A quest without any condition is not offered.
    if (scenario + questBefore + area + popularity + meetNpc1 + meetNpc2 + relateFlag + relate == 0) {
        return false;
    }
    if ((u16)getGameFlag(FLAG_SCENARIO) < scenario) return false;
    u8 state = getGameFlag(questBefore + FLAG_QUEST);
    if (questBefore != 0 && state < QUEST_STATE_FINISHED_A) return false;
    if ((u16)getGameFlag(area + FLAG_POPULAR) < popularity) return false;

    bool isNotMet1 = false;
    if (meetNpc1 != 0) {
        BdatValue result = getBdatStringColumnValue(cf::CfBdat::spFldNpcListFileData, "rlt_meet", meetNpc1);
        if (getGameFlag(result.h + FLAG_NPC_MEET) == 0) {
            isNotMet1 = true;
        }
    }
    if (isNotMet1) return false;

    bool isNotMet2 = false;
    if (meetNpc2 != 0) {
        BdatValue result = getBdatStringColumnValue(cf::CfBdat::spFldNpcListFileData, "rlt_meet", meetNpc2);
        if (getGameFlag(result.h + FLAG_NPC_MEET) == 0) {
            isNotMet2 = true;
        }
    }
    if (isNotMet2) return false;

    u16 current = getGameFlag(relateFlag + FLAG_RELATE);
    return (relate - current) == 0;
}

bool isMapMarkShown(BdatHeader* bdat, u32 id) {
    cf::CfObject* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return false;

    u8 pcId = BdatGetU8Direct(bdat, "main_PC", id);
    if (pcId != 0 && pcId != player->mDataIndex) return false;

    u16 scenarioStart = BdatGetU16Direct(bdat, "scenario_s", id);
    u16 scenarioEnd = BdatGetU16Direct(bdat, "scenario_e", id);

    u32 scenario = getGameFlag(FLAG_SCENARIO) & 0xFFFF;
    if (scenarioStart > scenario || scenario > scenarioEnd) return false;

    if (BdatGetU8Direct(bdat, "type", id) == QUEST_MARK_VALUABLE) {
        BdatHeader* fp = CBdat::getFP("FLD_valpoplist");
        u16 key = BdatGetU16Direct(bdat, "marker", id);
        u8 popTime = BdatGetU8Direct(fp, "popTime", key);
        if (popTime != 0 && popTime != getClockTimeOfDay()) return false;

        u8 weather = BdatGetU8Direct(fp, "wtrType", key);
        if (weather != 0 && weather != getWeather()) return false;
    } else {
        u16 hour = 0;
        u16 minute = 0;
        getPlayClock(&hour, &minute);
        if (hour >= 21) {
            if (BdatGetU8Direct(bdat, "OCLOCK_21", id) == 0) return false;
        } else if (hour >= 18) {
            if (BdatGetU8Direct(bdat, "OCLOCK_18", id) == 0) return false;
        } else if (hour >= 15) {
            if (BdatGetU8Direct(bdat, "OCLOCK_15", id) == 0) return false;
        } else if (hour >= 12) {
            if (BdatGetU8Direct(bdat, "OCLOCK_12", id) == 0) return false;
        } else if (hour >= 9) {
            if (BdatGetU8Direct(bdat, "OCLOCK_9", id) == 0) return false;
        } else if (hour >= 6) {
            if (BdatGetU8Direct(bdat, "OCLOCK_6", id) == 0) return false;
        } else if (hour >= 3) {
            if (BdatGetU8Direct(bdat, "OCLOCK_3", id) == 0) return false;
        } else {
            if (BdatGetU8Direct(bdat, "OCLOCK_0", id) == 0) return false;
        }
    }

    u16 questNo = BdatGetU16Direct(bdat, "quest_no", id);
    if (questNo != 0) {
        u8 questState = BdatGetU8Direct(bdat, "quest", id);
        u8 have = getGameFlag(questNo + FLAG_QUEST);
        if (have != questState) return false;
    }
    u8 selectNo = BdatGetU8Direct(bdat, "select_no", id);
    if (selectNo != 0) {
        u8 select = BdatGetU8Direct(bdat, "select", id);
        u8 have = getGameFlag(selectNo + FLAG_SELECT);
        if (have != select) return false;
    }
    u8 popularNo = BdatGetU8Direct(bdat, "popular_no", id);
    if (popularNo != 0) {
        u16 popular = BdatGetU16Direct(bdat, "popular", id);
        if ((u16)getGameFlag(popularNo + FLAG_POPULAR) < popular) return false;
    }
    u16 meetNo = BdatGetU16Direct(bdat, "npcmeet_no", id);
    if (meetNo != 0) {
        if (getGameFlag(meetNo + FLAG_NPC_MEET) == 0) return false;
    }
    u8 pointsNo = BdatGetU8Direct(bdat, "col6_h_no", id);
    if (pointsNo != 0) {
        u16 points = BdatGetU16Direct(bdat, "col6_h", id);
        if ((u16)getGameFlag(pointsNo + FLAG_COL6_POINTS) < points) return false;
    }
    u8 buildingNo = BdatGetU8Direct(bdat, "col6_k_no", id);
    if (buildingNo != 0) {
        BdatGetU8Direct(bdat, "col6_k", id);
        if (getGameFlag(buildingNo + FLAG_COL6_K) == 0) return false;
    }
    return true;
}

static inline char* BdatMenuName(int v) {
    const char* col = "name";
    const char* file = "MNU_name";
    BdatHeader* fp = CBdat::getInstance()->getFP(file);
    return getBdatStringColumnValue(fp, col, v).str;
}

const char* GetBdatNameByNumId(const char* str) {
    int v = atoi(str);
    if (v <= 0) return str;
    return BdatMenuName(v);
}

u8 getNpcSex(u32 row) {
    BdatHeader* list = cf::CfBdat::spFldNpcListFileData;
    return BdatGetU8Direct(list, "rlt_sex", row);
}

u32 getNpcRace(u32 row) {
    BdatHeader* list = cf::CfBdat::spFldNpcListFileData;
    u32 result = 0;
    u8 v = BdatGetU8Direct(list, "rlt_sex", row);
    switch (v) {
    case 0:
    case 1:
        result = 1;
        break;
    case 2:
    case 3:
    case 9:
    case 10:
        result = 2;
        break;
    case 4:
    case 5:
        result = 3;
        break;
    case 6:
    case 7:
        result = 4;
        break;
    case 8:
        result = 5;
        break;
    default:
        break;
    }
    return result;
}

char* MakeTplNameSysFile(u32 row) {
    if (gSysFileListBdat == nullptr) {
        gSysFileListBdat = CBdat::getInstance()->getFP("SYS_filelist");
    }
    sprintf(gTplNameBuffer, "%s.tpl", BdatGetStrDirect(gSysFileListBdat, "filename", row));
    return gTplNameBuffer;
}

// Stripped from the game.
char* MakeIconTplName1(u32 row) {
    if (gSysIconListBdat == nullptr) {
        gSysIconListBdat = CBdat::getInstance()->getFP("SYS_iconlist");
    }
    sprintf(gIconNameBuffer, "%s.tpl", BdatGetStrDirect(gSysIconListBdat, "filename_1", row));
    return gIconNameBuffer;
}

char* MakeIconTplName(u32 row) {
    if (gSysIconListBdat == nullptr) {
        gSysIconListBdat = CBdat::getInstance()->getFP("SYS_iconlist");
    }
    sprintf(gIconNameBuffer, "%s.tpl", BdatGetStrDirect(gSysIconListBdat, "filename_2", row));
    return gIconNameBuffer;
}

void closeFileHandle(CFileHandle** handlePtr) {
    if (*handlePtr) {
        CDeviceFile::cancel(*handlePtr);
        *handlePtr = nullptr;
    }
}

void releaseArcResourceAccessor(nw4r::lyt::ArcResourceAccessor* accessor) {
    if (accessor != nullptr) {
        void* resource = accessor->Detach();
        if (accessor != nullptr) {
            delete accessor;
        }
        if (resource != nullptr) {
            mtl::MemManager::deallocate(resource);
        }
    }
}

void updatePartyList(int skipFlagged) {
    gPartyCount = 0;
    gPartyNpcCount = 0;
    cf::CtrlObjectParamPartyIds* list = &cf::CtrlObjectParamWork::getSlots()->ids;
    for (u8 i = 0; i < 7; i++) {
        u32 v;
        if (i < 3) {
            v = list->battle[i];
        } else {
            v = list->reserve[i - 3];
        }
        if ((s32)v > 0) {
            if (skipFlagged != 0) {
                cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(v & 0xFFFF);
                if (obj->mParam.mNamed != 1) {
                    gPartyPcIds[gPartyCount++] = v;
                }
            } else {
                gPartyPcIds[gPartyCount++] = v;
            }
        }
    }
    for (int j = 0; j < 3; j++) {
        int v = list->guests[j];
        if (v > 0) {
            gPartyNpcIds[gPartyNpcCount++] = v;
        }
    }
}

u8 getPartyPcId(u8 idx) {
    return gPartyPcIds[idx];
}

u8 getPartyCount() { return gPartyCount; }

u8 getPartyNpcId(u32 idx) {
    return gPartyNpcIds[(u8)idx];
}

u8 getPartyNpcCount() { return gPartyNpcCount; }

u16 BdatGetItemType(u16 row) {
    BdatHeader* list = cf::CfBdat::spItmItemListFileData;
    return BdatGetU16Direct(list, "itemType", row);
}

u16 BdatGetItemId(u16 row) {
    BdatHeader* list = cf::CfBdat::spItmItemListFileData;
    return BdatGetU16Direct(list, "itemID", row);
}

BdatHeader* LookupItemTypeTable(u32 row) {
    BdatHeader* list = cf::CfBdat::spItmItemListFileData;
    BdatHeader* result = nullptr;
    u16 type = BdatGetU16Direct(list, "itemType", row);
    switch (type) {
    case ITEM_KIND_NULL: result = cf::CfBdat::spItmNullListFileData; break;
    case ITEM_KIND_WEAPON: result = cf::CfBdat::spItmWpnListFileData; break;
    case ITEM_KIND_GEM: result = cf::CfBdat::spBtlSkillListFileData; break;
    case ITEM_KIND_HEAD: result = cf::CfBdat::spItmEquipListFileData; break;
    case ITEM_KIND_BODY: result = cf::CfBdat::spItmEquipListFileData; break;
    case ITEM_KIND_ARM: result = cf::CfBdat::spItmEquipListFileData; break;
    case ITEM_KIND_WAIST: result = cf::CfBdat::spItmEquipListFileData; break;
    case ITEM_KIND_LEGG: result = cf::CfBdat::spItmEquipListFileData; break;
    case ITEM_KIND_CRYSTAL: result = cf::CfBdat::spItmCrystalListFileData; break;
    case ITEM_KIND_COLLECT: result = cf::CfBdat::spItmCollectListFileData; break;
    case ITEM_KIND_MATERIAL: result = cf::CfBdat::spItmMaterialListFileData; break;
    case ITEM_KIND_VALUABLE: result = cf::CfBdat::spItmValuableListFileData; break;
    case ITEM_KIND_ARTS: result = cf::CfBdat::spItmArtsListFileData; break;
    default: break;
    }
    return result;
}

char* BuildItemNameStr(u32 row) {
    BdatHeader* table = LookupItemTypeTable(row);
    BdatHeader* list = cf::CfBdat::spItmItemListFileData;
    u16 id = BdatGetU16Direct(list, "itemID", row);
    list = cf::CfBdat::spItmItemListFileData;
    u16 type = BdatGetU16Direct(list, "itemType", row);
    char* name = BdatGetStrDirect(table, "name", id);
    sprintf(gItemNameBuffer, "%s", name);
    if (type == ITEM_KIND_GEM) {
        list = cf::CfBdat::spItmItemListFileData;
        u8 rank = BdatGetU8Direct(list, "rankType", row);
        sprintf(gItemNameBuffer, "%s%s", gItemNameBuffer,
                BdatGetStrByTableKey("MNU_item", "name", 0x1E - (rank - 1)));
    }
    return gItemNameBuffer;
}

// TEV colour of the pane's material, zero without one.
static inline GXColorS10 PaneTevColorS10(nw4r::lyt::Pane* owner, u8 idx) {
    GXColorS10 color;
    if (owner == nullptr) {
        GXColorS10 r;
        r.a = 0; r.b = 0; r.g = 0; r.r = 0;
        return r;
    }
    nw4r::lyt::Material* mat = owner->GetMaterial();
    if (mat != nullptr) {
        GXColorS10 c = mat->GetTevColor(idx);
        color.r = c.r;
        color.g = c.g;
        color.b = c.b;
        color.a = c.a;
        return color;
    }
    GXColorS10 r;
    r.a = 0; r.b = 0; r.g = 0; r.r = 0;
    return r;
}

GXColorS10 PaneGetTevColorByName(nw4r::lyt::Layout* layout, const char* name, u8 idx) {
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) {
        GXColorS10 r;
        r.a = 0; r.b = 0; r.g = 0; r.r = 0;
        return r;
    }
    return PaneTevColorS10(pane, idx);
}

GXColorS10 PaneGetTevColor(nw4r::lyt::Pane* owner, u8 idx) {
    GXColorS10 color;
    if (owner == nullptr) {
        GXColorS10 r;
        r.a = 0; r.b = 0; r.g = 0; r.r = 0;
        return r;
    }
    nw4r::lyt::Material* mat = owner->GetMaterial();
    if (mat != nullptr) {
        GXColorS10 c = mat->GetTevColor(idx);
        color.r = c.r;
        color.g = c.g;
        color.b = c.b;
        color.a = c.a;
        return color;
    }
    GXColorS10 r;
    r.a = 0; r.b = 0; r.g = 0; r.r = 0;
    return r;
}

static inline void setPaneTevColor(nw4r::lyt::Pane* pane, const GXColorS10* color, u8 idx) {
    if (pane == nullptr) return;
    nw4r::lyt::Material* mat = pane->GetMaterial();
    if (mat == nullptr) return;
    mat->SetTevColor(idx, *color);
}

void PaneSetTevColorByName(nw4r::lyt::Layout* layout, const char* name, const GXColorS10* color, u8 idx) {
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) return;
    setPaneTevColor(pane, color, idx);
}

void PaneSetTevColor(nw4r::lyt::Pane* pane, const GXColorS10* color, u8 idx) {
    setPaneTevColor(pane, color, idx);
}

static inline void setPaneTevColors(nw4r::lyt::Pane* pane, const GXColorS10* black, const GXColorS10* white) {
    if (pane == nullptr) return;
    nw4r::lyt::Material* mat = pane->GetMaterial();
    if (mat == nullptr) return;
    mat->SetTevColor(0, *black);
    mat->SetTevColor(1, *white);
}

void PaneSetTevColorsByName(nw4r::lyt::Layout* layout, const char* name, const GXColorS10* black,
                               const GXColorS10* white) {
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) return;
    setPaneTevColors(pane, black, white);
}

void PaneSetTevColors(nw4r::lyt::Pane* pane, const GXColorS10* black, const GXColorS10* white) {
    setPaneTevColors(pane, black, white);
}

static inline void setPaneTextColors(nw4r::lyt::Pane* pane, nw4r::ut::Color top, nw4r::ut::Color bottom) {
    if (pane == nullptr) return;
    nw4r::lyt::TextBox* box = static_cast<nw4r::lyt::TextBox*>(pane);
    if (box == nullptr) return;
    box->SetTextColor(nw4r::lyt::TEXTCOLOR_TOP, top);
    box->SetTextColor(nw4r::lyt::TEXTCOLOR_BOTTOM, bottom);
}

void TextBoxSetColorByName(nw4r::lyt::Layout* layout, const char* name, u32 color) {
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) return;
    setPaneTextColors(pane, color, color);
}

void TextBoxSetColorsByName(nw4r::lyt::Layout* layout, const char* name, u32 top, u32 bottom) {
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName(name, true);
    if (pane == nullptr) return;
    setPaneTextColors(pane, top, bottom);
}

f32 calcDamageRate(u32 low, u32 high, u32 bonus, f32 interval) {
    f32 fLow = (f32)low;
    f32 fHigh = (f32)high;
    f32 fBonus = (f32)bonus;
    return (0.5f * (fLow + fHigh) + fBonus) / interval;
}

// name-guess: shows or hides a part of the map, with its collision and its map parts.
static inline void showCol6Part(cf::CfObjectMap* map, int id) {
    CTaskLOD::showLOD(id);
    getScnHandle()->enableVolume(id);
    map->mMpf.showPart(id);
}

static inline void hideCol6Part(cf::CfObjectMap* map, int id) {
    CTaskLOD::hideLOD(id);
    getScnHandle()->disableVolume(id);
    map->mMpf.hidePart(id);
}

void ShowCol6Parts() {
    CBdat::getInstance()->getFP("CL6_uplist");
    cf::CfObjectMap* map = cf::CfGameManager::getMap();
    if (map == nullptr) return;

    for (u8 i = 0; i <= 0x63; i++) {
        hideCol6Part(map, i);
    }

    // The parts that are there from the start.
    s8 openIds[] = {
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A,
        0x47, 0x48, 0x49, 0x4A, 0x4B, 0x51, 0x52, 0x53, 0x54, -1
    };
    for (u8 i = 0;; i++) {
        s8 id = openIds[i];
        if (id < 0) break;
        showCol6Part(map, id);
    }

    if (getGameFlag(FLAG_SELECT + 56) == 1) {
        showCol6Part(map, 0x50);
        showCol6Part(map, 0x63);
        showCol6Part(map, 0x09);
    }

    for (u8 i = 0; i < 4; i++) {
        u8 level = getGameFlag(i + FLAG_COL6_LEVEL);
        int first = (i + 1) * 10;
        for (u8 k = 1; k <= level; k++) {
            u8 building = first + k;
            showCol6Part(map, building);

            u8 upgrade = k + 0x3C;
            showCol6Part(map, upgrade);

            u8 oldPart = k + 0x46;
            hideCol6Part(map, oldPart);

            if (upgrade == 0x3D) {
                showCol6Part(map, 0x55);
            }
            if (upgrade == 0x3E) {
                showCol6Part(map, 0x56);
            }
            if (upgrade == 0x3D) {
                showCol6Part(map, 0x57);
            }
            if (upgrade == 0x3D) {
                showCol6Part(map, 0x58);
            }
            if (getGameFlag(FLAG_SCENARIO) >= 0x16E) {
                showCol6Part(map, 0x59);
                if (building == 0x0E) {
                    showCol6Part(map, 0x5A);
                }
            }
            if (upgrade == 0x3D) {
                showCol6Part(map, 0x5B);
            }
            if (upgrade == 0x3D) {
                showCol6Part(map, 0x5C);
            }
            if (upgrade == 0x3E) {
                showCol6Part(map, 0x5D);
            }
            if (upgrade == 0x3F) {
                showCol6Part(map, 0x5E);
            }
            if (upgrade == 0x40) {
                showCol6Part(map, 0x5F);
            }
            if (upgrade == 0x40) {
                showCol6Part(map, 0x60);
            }
            if (upgrade == 0x41) {
                showCol6Part(map, 0x61);
            }
            if (upgrade == 0x41) {
                showCol6Part(map, 0x62);
            }

            if (CTaskLOD::isLODVisible(0x2D)) {
                hideCol6Part(map, 0x50);
            }
            if (CTaskLOD::isLODVisible(0x0E)) {
                hideCol6Part(map, 0x51);
            }
            if (CTaskLOD::isLODVisible(0x2A)) {
                hideCol6Part(map, 0x52);
            }
            if (CTaskLOD::isLODVisible(0x22)) {
                hideCol6Part(map, 0x53);
            }
            if (CTaskLOD::isLODVisible(0x23)) {
                hideCol6Part(map, 0x54);
            }
            if (CTaskLOD::isLODVisible(0x3E)) {
                hideCol6Part(map, 0x55);
            }
            if (CTaskLOD::isLODVisible(0x2D)) {
                hideCol6Part(map, 0x57);
            }
            if (CTaskLOD::isLODVisible(0x2D)) {
                hideCol6Part(map, 0x58);
            }
            if (CTaskLOD::isLODVisible(0x0E)) {
                hideCol6Part(map, 0x59);
            }
            if (CTaskLOD::isLODVisible(0x0B)) {
                hideCol6Part(map, 0x5B);
            }
            if (CTaskLOD::isLODVisible(0x15)) {
                hideCol6Part(map, 0x5C);
            }
            if (CTaskLOD::isLODVisible(0x0C)) {
                hideCol6Part(map, 0x5D);
            }
            if (CTaskLOD::isLODVisible(0x0D)) {
                hideCol6Part(map, 0x5E);
            }
            if (CTaskLOD::isLODVisible(0x0E)) {
                hideCol6Part(map, 0x5F);
            }
            if (CTaskLOD::isLODVisible(0x2C)) {
                hideCol6Part(map, 0x60);
            }
            if (CTaskLOD::isLODVisible(0x0F)) {
                hideCol6Part(map, 0x61);
            }
            if (CTaskLOD::isLODVisible(0x19)) {
                hideCol6Part(map, 0x62);
            }
        }
    }

    u8 totalLevel = getGameFlag(FLAG_COL6_TOTAL_LEVEL);
    for (u8 k = 1; k <= totalLevel; k++) {
        u8 part = k + 0x32;
        showCol6Part(map, part);
    }
}

bool CheckViewAngle60(const ml::CVec3& eye, const ml::CVec3& target, const ml::CVec3& pos) {
    if (target.x == 0.0f && target.z == 0.0f) return false;

    ml::CVec3 toTarget = target - eye;
    ml::CVec3 toPos = pos - eye;
    toTarget.y = 0.0f;
    toPos.y = 0.0f;
    toTarget.normalizeSub();
    toPos.normalizeSub();

    float dot = ml::CVec3::dot(toTarget, toPos);
    float targetLength = toTarget.getLength();
    float posLength = toPos.getLength();
    float length = targetLength * posLength;
    if (ml::math::abs(length) < ml::epsilon) return false;

    float cosine = dot / length;
    if (cosine < -1.0f) cosine = -1.0f;
    else if (cosine > 1.0f) cosine = 1.0f;
    float angle = nw4r::math::AcosRad(cosine);
    angle *= ml::rad2deg;
    return angle <= 60.0f;
}

// The affinity of two characters is the flag of the row of JNL_PClinelist with both of them.
enum {
    RELATE_LINE_COUNT = 21, // pairs of the seven characters
    FACE_OF_CHARACTER = 111, // face number of a character less its id
    MAX_AFFINITY = 5000
};

u16 LookupRelateValue(int pcId1, int pcId2) {
    int face = 0;
    if (getGameFlag(FLAG_SCENARIO) >= BdatGetU16ByTableKey("JNL_PCrelatelist", "flg_s1", 5)) face = 1;

    const char* columns1[2] = { "face_n01", "face_m01" };
    const char* columns2[2] = { "face_n02", "face_m02" };
    BdatHeader* lines = CBdat::getFP("JNL_PClinelist");
    s16 result = -1;
    for (u8 i = 1; i <= RELATE_LINE_COUNT; i++) {
        u16 rowPcId1 = BdatGetU16Direct(lines, columns1[face], i);
        u16 rowPcId2 = BdatGetU16Direct(lines, columns2[face], i);
        rowPcId1 += -FACE_OF_CHARACTER;
        rowPcId2 += -FACE_OF_CHARACTER;
        if ((rowPcId1 == pcId1 && rowPcId2 == pcId2) || (rowPcId1 == pcId2 && rowPcId2 == pcId1)) {
            result = getGameFlag(i + FLAG_PC_RELATE);
            break;
        }
    }
    if (result < 0) result = 0;
    return result;
}

void AdjustRelateValue(int pcId1, int pcId2, s8 delta) {
    int face = 0;
    if (getGameFlag(FLAG_SCENARIO) >= BdatGetU16ByTableKey("JNL_PCrelatelist", "flg_s1", 5)) face = 1;

    const char* columns1[2] = { "face_n01", "face_m01" };
    const char* columns2[2] = { "face_n02", "face_m02" };
    BdatHeader* lines = CBdat::getFP("JNL_PClinelist");
    for (u8 i = 1; i <= RELATE_LINE_COUNT; i++) {
        u16 rowPcId1 = BdatGetU16Direct(lines, columns1[face], i);
        u16 rowPcId2 = BdatGetU16Direct(lines, columns2[face], i);
        rowPcId1 += -FACE_OF_CHARACTER;
        rowPcId2 += -FACE_OF_CHARACTER;
        if ((rowPcId1 == pcId1 && rowPcId2 == pcId2) || (rowPcId1 == pcId2 && rowPcId2 == pcId1)) {
            s16 v = getGameFlag(i + FLAG_PC_RELATE);
            v += delta;
            if (v < 0) v = 0;
            if (v > MAX_AFFINITY) v = MAX_AFFINITY;
            setGameFlag(i + FLAG_PC_RELATE, v);
            break;
        }
    }
}

void FetchRelatePair(u8* out1, u8* out2, int idx) {
    int row = idx - FLAG_PC_RELATE;
    int face = 0;
    if (getGameFlag(FLAG_SCENARIO) >= BdatGetU16ByTableKey("JNL_PCrelatelist", "flg_s1", 5)) face = 1;

    const char* columns1[2] = { "face_n01", "face_m01" };
    const char* columns2[2] = { "face_n02", "face_m02" };
    BdatHeader* lines = CBdat::getFP("JNL_PClinelist");
    u8 pcId1 = BdatGetU16Direct(lines, columns1[face], row);
    u8 pcId2 = BdatGetU16Direct(lines, columns2[face], row);
    pcId1 += -FACE_OF_CHARACTER;
    pcId2 += -FACE_OF_CHARACTER;
    *out1 = pcId1;
    *out2 = pcId2;
}

// The cells of one minimap sheet.
enum {
    MINIMAP_COLUMN_COUNT = 24,
    MINIMAP_CELL_COUNT = 24 * 24,
};

// Marks a cell of a minimap sheet as seen. Cells and sheets count from 1.
static void SetMinimapCellFlag(u8 map, u8 floor, u16 cell) {
    const char* sheets[34] = {
        nullptr, "minimaplist0101", "minimaplist0201", "minimaplist0301",
        "minimaplist0401", "minimaplist0402", "minimaplist0501", "minimaplist0601",
        "minimaplist0701", nullptr, "minimaplist0901", "minimaplist1001",
        "minimaplist1101", "minimaplist1201", "minimaplist1202", "minimaplist1301",
        "minimaplist1401", "minimaplist1501", "minimaplist1601", "minimaplist1601",
        "minimaplist1701", nullptr, "minimaplist1901", "minimaplist2001",
        "minimaplist2101", "minimaplist2201", "minimaplist2301", "minimaplist2401",
    };
    CBdat::getInstance();
    u32 first = 0;
    for (u8 i = 2; i < map; i++) {
        const char* sheet = sheets[i - 1];
        if (sheet != nullptr) {
            first += CBdat::getMaxRow(CBdat::getFP(sheet)) * MINIMAP_CELL_COUNT;
        }
    }
    first += (floor - 1) * MINIMAP_CELL_COUNT;
    cf::CtrlObjectParamWork::setMapCellFlag(first + cell, 1);
}

int GetMinimapCellFlag(u8 map, u8 floor, u16 cell) {
    const char* sheets[31] = {
        nullptr, "minimaplist0101", "minimaplist0201", "minimaplist0301",
        "minimaplist0401", "minimaplist0402", "minimaplist0501", "minimaplist0601",
        "minimaplist0701", nullptr, "minimaplist0901", "minimaplist1001",
        "minimaplist1101", "minimaplist1201", "minimaplist1202", "minimaplist1301",
        "minimaplist1401", "minimaplist1501", "minimaplist1601", "minimaplist1601",
        "minimaplist1701", nullptr, "minimaplist1901", "minimaplist2001",
        "minimaplist2101", "minimaplist2201", "minimaplist2301", "minimaplist2401",
    };
    CBdat::getInstance();
    u32 first = 0;
    for (u8 i = 2; i < map; i++) {
        const char* sheet = sheets[i - 1];
        if (sheet != nullptr) {
            first += CBdat::getMaxRow(CBdat::getFP(sheet)) * MINIMAP_CELL_COUNT;
        }
    }
    first += (floor - 1) * MINIMAP_CELL_COUNT;
    return cf::CtrlObjectParamWork::getMapCellFlag(first + cell);
}

void RevealMinimapArea() {
    if (getGameFlag(FLAG_SCENARIO) <= 4) return;
    if ((gmGameFlags & GAME_FLAG_FIELD_READY) == 0) return;
    f32 alpha = 1.0f - gmScene->getFadeColor()->a;
    if (alpha < 1.0f) return;

    cf::CfObject* player = cf::CfGameManager::getPlayer(0);
    if (player == nullptr) return;
    u8 map = gCurFldMapRow;
    if (map == 0) return;

    BdatHeader* list = cf::CfBdat::spFldMapListFileData;
    u16 origin = BdatGetU16Direct(list, "minimap_origin", map);
    if (origin == 0) return;
    origin--;
    list = cf::CfBdat::spFldMapListFileData;
    f32 radiusSq;
    f32 scale = BdatGetU8Direct(list, "minimap_rate", map);
    scale *= 0.1f;

    const char* sheets[34] = {
        nullptr, "minimaplist0101", "minimaplist0201", "minimaplist0301",
        "minimaplist0401", "minimaplist0402", "minimaplist0501", "minimaplist0601",
        "minimaplist0701", "minimaplist0801", "minimaplist0901", "minimaplist1001",
        "minimaplist1101", "minimaplist1201", "minimaplist1202", "minimaplist1301",
        "minimaplist1401", "minimaplist1501", "minimaplist1601", "minimaplist1601",
        "minimaplist1701", "minimaplist1801", "minimaplist1901", "minimaplist2001",
        "minimaplist2101", "minimaplist2201", "minimaplist2301", "minimaplist2401",
    };
    nw4r::math::VEC3* pos = *player->getPosVector();
    ml::CVec3 mapPos = *pos;
    mapPos.x /= scale;
    mapPos.z /= scale;
    mapPos.x *= 1.5f;
    mapPos.z *= 1.5f;

    CBdat::getInstance();
    const char* name = sheets[map - 1];
    if (name == nullptr) return;
    BdatHeader* fp = CBdat::getFP(name);
    u8 floors = CBdat::getMaxRow(fp);
    u8 floor = 0;
    for (u8 i = 1; i <= floors; i++) {
        if (BdatGetS16Direct(fp, "height", i) > mapPos.y) {
            floor = i;
            break;
        }
    }

    f32 cell = 64.0f;
    int originCol = origin % MINIMAP_COLUMN_COUNT;
    int originRow = origin != 0 ? origin / MINIMAP_COLUMN_COUNT : 0;
    f64 diagonal = cell * sqrt(2.0);
    f32 radius = 0.5 * diagonal;
    radiusSq = radius * radius;
    for (u16 i = 0; i < MINIMAP_CELL_COUNT; i++) {
        int col = i % MINIMAP_COLUMN_COUNT;
        int row = i != 0 ? i / MINIMAP_COLUMN_COUNT : 0;
        f32 cellX = col - originCol;
        f32 cellZ = row - originRow;
        cellX *= cell;
        cellZ *= cell;
        f32 dx = cellX - mapPos.x;
        f32 dz = cellZ - mapPos.z;
        dx = dx * dx;
        dz = dz * dz;
        if (dx + dz <= radiusSq) {
            if (!GetMinimapCellFlag(map, floor, i + 1)) {
                SetMinimapCellFlag(map, floor, i + 1);
            }
        }
    }
}

// Stripped from the game. Cost of one row of the Colony 6 reconstruction: money and one
// of the materials.
u32 GetCol6MaterialCost(u32 row, u32 slot, u16* item, u16* count) {
    BdatHeader* fp = CBdat::getInstance()->getFP("CL6_materiallist");
    u32 money = getBdatStringColumnValue(fp, "money", row).h;
    char col[16];
    sprintf(col, "material%d", slot);
    BdatValue m = getBdatStringColumnValue(fp, col, row);
    *item = m.h;
    sprintf(col, "number%d", slot);
    BdatValue c = getBdatStringColumnValue(fp, col, row);
    *count = c.h;
    return money;
}

void RevealMap(u32 map) {
    if (map == 0 || map > 0x1D) return;
    const char* sheets[34] = {
        nullptr, "minimaplist0101", "minimaplist0201", "minimaplist0301",
        "minimaplist0401", "minimaplist0402", "minimaplist0501", "minimaplist0601",
        "minimaplist0701", nullptr, "minimaplist0901", "minimaplist1001",
        "minimaplist1101", "minimaplist1201", "minimaplist1202", "minimaplist1301",
        "minimaplist1401", "minimaplist1501", "minimaplist1601", "minimaplist1601",
        "minimaplist1701", nullptr, "minimaplist1901", "minimaplist2001",
        "minimaplist2101", "minimaplist2201", "minimaplist2301", "minimaplist2401",
    };
    CBdat::getInstance();
    u32 first = 0;
    for (u8 i = 2; i < map; i++) {
        const char* sheet = sheets[i - 1];
        if (sheet != nullptr) {
            first += CBdat::getMaxRow(CBdat::getFP(sheet)) * MINIMAP_CELL_COUNT;
        }
    }
    u32 last = map - 1;
    int floors = CBdat::getMaxRow(CBdat::getFP(sheets[last]));
    for (u8 floor = 0; floor < floors; floor++) {
        for (u16 cell = 0; cell < MINIMAP_CELL_COUNT; cell++) {
            cf::CtrlObjectParamWork::setMapCellFlag(cell + (first + floor * MINIMAP_CELL_COUNT), 1);
        }
    }
}

void SetDefaultItemSort() {
    CItemBlock::setSortType(ITEM_KIND_WEAPON, 2);
    CItemBlock::setSortType(ITEM_KIND_HEAD, 2);
    CItemBlock::setSortType(ITEM_KIND_BODY, 2);
    CItemBlock::setSortType(ITEM_KIND_ARM, 2);
    CItemBlock::setSortType(ITEM_KIND_WAIST, 2);
    CItemBlock::setSortType(ITEM_KIND_LEGG, 2);
    CItemBlock::setSortType(ITEM_KIND_CRYSTAL, 2);
    CItemBlock::setSortType(ITEM_KIND_GEM, 2);
    CItemBlock::setSortType(ITEM_KIND_ARTS, 2);
    CItemBlock::setSortType(ITEM_KIND_COLLECT, 2);
    CItemBlock::setSortType(ITEM_KIND_MATERIAL, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_VALUABLE, ITEM_SORT_AGE);
}

f32 getAttackInterval(u32 pcId) {
    u32 i = pcId - 1;
    f32 table[13] = { 1.5f, 2.0f, 1.7f, 1.7f, 3.7f, 1.5f, 1.9f, 1.7f, 1.7f, 1.6f, 1.5f, 1.7f, 1.7f };
    return table[i];
}

void countPlayAward(u32 award) {
    if (getGameFlag(FLAG_SCENARIO) <= 3) return;
    u8 id = (int)award % 200;
    bool isDone = getGameFlag(id + FLAG_AWARD);
    if (isDone) return;

    u16 count = getGameFlag(id + FLAG_AWARD_COUNT);
    count++;
    setGameFlag(id + FLAG_AWARD_COUNT, count);

    int isReached = 0;
    switch (id) {
    case AWARD_COL6_POINTS_100 % 200:
        if (getGameFlag(FLAG_QUEST + 256) < QUEST_STATE_FINISHED_A) break;
        if (getGameFlag(FLAG_QUEST + 257) < QUEST_STATE_FINISHED_A) break;
        if (getGameFlag(FLAG_QUEST + 258) < QUEST_STATE_FINISHED_A) break;
        if (getGameFlag(FLAG_QUEST + 259) < QUEST_STATE_FINISHED_A) break;
        if (getGameFlag(FLAG_QUEST + 260) >= QUEST_STATE_FINISHED_A) isReached = 1;
        break;
    case AWARD_GEM_TURNS_1: if (count == 1) isReached = 1; break;
    case AWARD_GEM_TURNS_250: if (count == 250) isReached = 1; break;
    case AWARD_GEM_TURNS_500: if (count == 500) isReached = 1; break;
    case AWARD_GEM_FEVERS_1: if (count == 1) isReached = 1; break;
    case AWARD_GEM_FEVERS_3: if (count == 3) isReached = 1; break;
    case AWARD_GEM_HELPS_1: if (count == 1) isReached = 1; break;
    case AWARD_GEM_HELPS_5: if (count == 5) isReached = 1; break;
    case AWARD_GEM_GAUGE_FULL: if (count == 1) isReached = 1; break;
    case AWARD_COLLECT_PAGES_21: if (count == 21) isReached = 1; break;
    case AWARD_PRESENT_TO_SHULK: if (count == 20) isReached = 1; break;
    case AWARD_PRESENT_FIORA_SHULK: if (count == 20) isReached = 1; break;
    case AWARD_PRESENT_TO_SHARLA: if (count == 20) isReached = 1; break;
    case AWARD_PRESENT_FROM_MELIA: if (count == 30) isReached = 1; break;
    case AWARD_PRESENT_FROM_RIKI: if (count == 30) isReached = 1; break;
    case AWARD_RELATIONS_10: if (count == 10) isReached = 1; break;
    case AWARD_RELATIONS_50: if (count == 50) isReached = 1; break;
    case AWARD_RELATIONS_100: if (count == 100) isReached = 1; break;
    case AWARD_RELATIONS_200: if (count == 200) isReached = 1; break;
    case AWARD_TOWNS_8000: {
        for (u8 i = 1; i <= 5; i++) {
            if (getGameFlag(i + FLAG_POPULAR) < 8000) return;
        }
        isReached = 1;
        break;
    }
    case AWARD_QUESTS_1: if (count == 1) isReached = 1; break;
    case AWARD_QUESTS_10: if (count == 10) isReached = 1; break;
    case AWARD_QUESTS_100: if (count == 100) isReached = 1; break;
    case AWARD_QUESTS_200: if (count == 200) isReached = 1; break;
    case AWARD_QUESTS_300: if (count == 300) isReached = 1; break;
    case AWARD_EXCHANGES_1: if (count == 1) isReached = 1; break;
    case AWARD_EXCHANGES_20: if (count == 20) isReached = 1; break;
    case AWARD_EXCHANGES_100: if (count == 100) isReached = 1; break;
    default: isReached = 1; break;
    }
    if (isReached) {
        cf::CfGameManager::queueAward(id);
    }
}

u8 setLastPlayAward(u8 award) { gLastPlayAward = award; return award; }

u8 getLastPlayAward() { return gLastPlayAward; }

void RevealMapIfComplete(u8 area) {
    if (area == 0 || area > 0x1D) return;
    BdatHeader* list = CBdat::getFP("landmarklist");
    int rows = CBdat::getMaxRow(list);
    u8 count = 0;
    u8 found = 0;
    for (int i = 1; i <= rows; i++) {
        u8 map = BdatGetU8Direct(list, "mapID", i);
        if (map == area) {
            count++;
            if (getGameFlag(i + FLAG_LANDMARK) != 0) {
                found++;
            }
        }
    }
    if (count == found) {
        RevealMap(area);
    }
}

u8 pushMenuDepth() {
    return gMenuDepth[0]++;
}

u8 popMenuDepth() {
    u8 before = gMenuDepth[0];
    u8 depth = before - 1;
    gMenuDepth[0] = depth;
    if ((s8)depth < 0) gMenuDepth[0] = 0;
    return before;
}

u8 getMenuDepth() { return gMenuDepth[0]; }

// The link of the pane, else of its materials, else of its children.
nw4r::lyt::AnimationLink* FindAnimLink(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res) {
    nw4r::lyt::AnimationLink* link = pane->FindAnimationLinkSelf(*res);
    if (link != nullptr) return link;
    u8 count = pane->GetMaterialNum();
    for (u8 i = 0; i < count; i++) {
        nw4r::lyt::Material* item = pane->GetMaterial(i);
        nw4r::lyt::AnimationLink* itemLink = item->FindAnimationLink(*res);
        if (itemLink != nullptr) return itemLink;
    }
    for (nw4r::lyt::Pane::PaneList::Iterator it = pane->GetChildList().GetBeginIter();
         it != pane->GetChildList().GetEndIter(); ++it) {
        nw4r::lyt::AnimationLink* childLink = FindAnimLink(&*it, res);
        if (childLink != nullptr) return childLink;
    }
    return nullptr;
}

void SetAnimLinkFrame(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res, f32 frame) {
    nw4r::lyt::AnimationLink* link = pane->FindAnimationLinkSelf(*res);
    if (link != nullptr) {
        link->GetAnimTransform()->SetFrame(frame);
    }
    u8 count = pane->GetMaterialNum();
    for (u8 i = 0; i < count; i++) {
        nw4r::lyt::Material* item = pane->GetMaterial(i);
        nw4r::lyt::AnimationLink* itemLink = item->FindAnimationLink(*res);
        if (itemLink != nullptr) {
            itemLink->GetAnimTransform()->SetFrame(frame);
        }
    }
    for (nw4r::lyt::Pane::PaneList::Iterator it = pane->GetChildList().GetBeginIter();
         it != pane->GetChildList().GetEndIter(); ++it) {
        SetAnimLinkFrame(&*it, res, frame);
    }
}

int StepAnimLinkFrame(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res) {
    int isAtEnd = 1;
    nw4r::lyt::AnimationLink* link = FindAnimLink(pane, res);
    if (link == nullptr) {
        return 1;
    }
    nw4r::lyt::AnimTransform* anim = link->GetAnimTransform();
    f32 frame = anim->GetFrame();
    f32 last = (anim->GetFrameSize() - 1);
    f32 one = 1.0f;
    if (frame < last) {
        SetAnimLinkFrame(pane, res, nw4r::ut::Min(last, frame + one));
        isAtEnd = 0;
    }
    return isAtEnd;
}

void AnimResetToFirst(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res) {
    if (FindAnimLink(pane, res) != nullptr) {
        SetAnimLinkFrame(pane, res, 0.0f);
    }
}

void AnimJumpToLast(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res) {
    nw4r::lyt::AnimationLink* link = FindAnimLink(pane, res);
    if (link != nullptr) {
        nw4r::lyt::AnimTransform* anim = link->GetAnimTransform();
        f32 last = (anim->GetFrameSize() - 1);
        SetAnimLinkFrame(pane, res, last);
    }
}

void startSimpleEvent() {
    gSimpleEvent = true;
}

void endSimpleEvent() { gSimpleEvent = false; }

bool isSimpleEvent() { return gSimpleEvent; }

void startKizunaTalk() {
    gKizunaTalk = true;
    CUIWindowManager::closeAll(0, 0);
}

void endKizunaTalk() { gKizunaTalk = false; }

bool isKizunaTalk() { return gKizunaTalk; }

void startQuestAffinity() {
    gQuestAffinityRefused = false;
    gQuestAffinityGain = 0;
    gQuestAffinityShown = 0;
    gQuestAffinity = true;
}

void refuseQuestAffinity() { gQuestAffinityRefused = true; }

bool isQuestAffinity() { return gQuestAffinity; }

bool isQuestAffinityRefused() { return gQuestAffinityRefused; }

void setQuestAffinity(u32 gain, u32 shown) {
    gQuestAffinityGain = gain;
    gQuestAffinityShown = shown;
}

int getQuestAffinityGain(void) {
    return gQuestAffinityGain;
}

int getQuestAffinityShown(void) {
    return gQuestAffinityShown;
}

void endQuestAffinity() {
    gQuestAffinity = false;
    gQuestAffinityRefused = false;
    gQuestAffinityGain = 0;
    gQuestAffinityShown = 0;
}

bool isMenuEnabled() { return gMenuEnabled; }

bool isMiniMapRotating() {
    return CGameOption::getInstance()->mRotateMiniMap != 0;
}

bool isMiniMapShown() {
    return CGameOption::getInstance()->mShowMiniMap != 0;
}

bool isArtsHelpShown() {
    return CGameOption::getInstance()->mShowArtsHelp != 0;
}

bool isKeyAssignShown() {
    return CGameOption::getInstance()->mShowKeyAssign != 0;
}

void setTalkVoiceWait() { gTalkVoiceWait = true; }

void clearTalkVoiceWait() { gTalkVoiceWait = false; }

bool isTalkVoiceWait() {
    if (gTalkVoiceWait) return true;
    return CGameOption::getInstance()->mTalkVoiceWait != 0;
}

bool isEnemyIconShown() {
    return CGameOption::getInstance()->mShowEnemyIcon != 0;
}

bool isTalkTextInstant() {
    return CGameOption::getInstance()->mInstantTalkText != 0;
}

bool isBuffHelpOnce() {
    return CGameOption::getInstance()->mBuffHelpOnce != 0;
}

bool isBattleTelopShown() {
    return CGameOption::getInstance()->mShowBattleTelop != 0;
}

bool isSymbolMarkShown() {
    return CGameOption::getInstance()->mShowSymbolMark != 0;
}

bool isGimmickMarkDone(u32 id) {
    return getGameFlag(id + FLAG_GIMMICK) == 1;
}
