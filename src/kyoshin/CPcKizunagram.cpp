#define IWORK_EVENT_INLINE_DTOR
// TU for kyoshin/CPcKizunagram - PC affinity chart window.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/CPcKizunagramHelpers.hpp"
#include "monolib/lib/CLibLayout.hpp"

#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// Forward declarations of intra-TU callees.
void KizunagramBuildRowLookup(CPcKizunagram* self);
void KizunaCurDestroyLayout(CPcKizunaCur* self);
void KizunaCurAdvanceSwapAnim(CPcKizunaCur* self);
CPcKizunaSlotEntry* KizunaEntryFindListHead(CPcKizunaSlotEntry* p);


// CPcKizunaCur constructor: the embedded accessor, then the cleared layout
// state (visible flag = 1).
CPcKizunaCur::CPcKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor) {
    mAccessor = accessor;
    mpLayout = 0;
    mpAnim0 = 0;
    mpAnim1 = 0;
    mField14 = 0;
    mField15 = 1;
    mField16 = 0;
}

CPcKizunaCur::~CPcKizunaCur() {}

// Initialise the per-character cursor widget: load its layout and two animation
// transforms, enable the idle anim, pin down two named panes, then reset the
// root pane scale; retail callers (OnFileEvent) emit a real bl.
void KizunaCurInitLayout(CPcKizunaCur* self) {
    buildLayout(&self->mpLayout, self->mAccessor, "mf00_reg00_curs04.brlyt");
    bindLayoutAnimTransform(self->mpLayout, &self->mpAnim0, self->mAccessor, "mf00_reg00_curs04_roop.brlan");
    bindLayoutAnimTransform(self->mpLayout, &self->mpAnim1, self->mAccessor, "mf00_reg00_curs04_on.brlan");
    self->mpLayout->SetAnimationEnable(self->mpAnim1, false);
    self->mpLayout->SetAnimationEnable(self->mpAnim0, true);
    self->mpLayout->Animate(0);
    nw4r::lyt::Pane* p1 = self->mpLayout->GetRootPane()->FindPaneByName("nul_curs02", true);
    setPaneVisible(p1, 0);
    nw4r::lyt::Pane* p2 = self->mpLayout->GetRootPane()->FindPaneByName("nul_curs03", true);
    setPaneVisible(p2, 0);
    self->mpLayout->GetRootPane()->SetScale(nw4r::math::VEC2(0.78f, 0.78f));
}

// Step the current sub-state of the cursor, then always re-animate its layout.
void KizunaCurUpdate(CPcKizunaCur* self) {
    if (self->mpLayout == 0) return;
    switch (self->mField14) {
    case 0:
        advanceAnimTransform(self->mpAnim0, 1.0f);
        break;
    case 1:
        KizunaCurAdvanceSwapAnim(self);
        break;
    }
    self->mpLayout->Animate(0);
}

// Destroy the cursor's layout: delete it through its vtable (deleting dtor,
// slot 2) and null out the pointer. The double null-check is MWCC's `delete`
// lowering for this class (same shape as KizunagramTerm's mLayout delete).
void KizunaCurDestroyLayout(CPcKizunaCur* self) {
    if (self->mpLayout != 0) {
        delete self->mpLayout;
        self->mpLayout = 0;
    }
}

void KizunaTreeSetLeafPos(CPcKizunaTreeRoot* self, CPcKizunaVec3* src) {
    CPcKizunaTreeLeaf* leaf = self->field8->field10;
    leaf->x = src->x;
    leaf->y = src->y;
    leaf->z = src->z;
}

void KizunaCurAdvanceSwapAnim(CPcKizunaCur* self) {
    if (advanceAnimTransform(self->mpAnim1, 1.0f) == 0) return;
    self->mField14 = 0;
    self->mField15 = 1;
    self->mpLayout->SetAnimationEnable(self->mpAnim1, false);
    self->mpLayout->SetAnimationEnable(self->mpAnim0, true);
    self->mpAnim0->SetFrame(0.0f);
}

// CPcKizunagram constructor: the scratch region, the cleared state block, the
// cursor (no accessor yet), then the pulse state.
CPcKizunagram::CPcKizunagram()
    : mFileHandle(0), mArcRes(0), mLayout(0), mAnimTransform(0),
      mStateByte1(0), mStateByte2(0), mIsHidden(0), mIsOpen(1), mField28(0),
      mKizunaCur(0) {
    mByte44 = 0;
    mFloat48 = 0.0f;
}

// CPcKizunagram destructor. MWCC auto-generates the member destruction
// (mMemRegion has a non-trivial dtor; the cursor's is trivial and elided) and
// the delete-flag handling (r4 > 0 -> operator delete) for the
// complete-object destructor.
CPcKizunagram::~CPcKizunagram() {}

// Start an async file read of the affinity-chart layout; stash the handle and
// mark the file job for flag-2 handling.
void KizunagramBeginFileRead(CPcKizunagram* self) {
    self->mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/PcKizunagram.arc", (IWorkEvent*)self, 0, 0);
    CDeviceFile::setHandleFlag2(self->mFileHandle);
}

extern "C" void KizunagramUpdateMainState(CPcKizunagram* self) {
    if (self->mStateByte1 == 0) return;
    if (self->mStateByte2 == 0) return;
    switch (self->mStateByte2) {
    case 1:
        KizunagramFinishOpening(self);
        break;
    case 2:
        KizunagramTickPulse(self);
        break;
    case 3:
        KizunagramFinishClosing(self);
        break;
    }
    self->mLayout->Animate(0);
    KizunaCurUpdate(&self->mKizunaCur);
}

// Draw the main layout and, if present, the embedded cursor layout.
void KizunagramDraw(CPcKizunagram* self, nw4r::lyt::DrawInfo* drawInfo) {
    if (self->mStateByte1 == 0) return;
    if (self->mStateByte2 == 0) return;
    drawLayout(self->mLayout, drawInfo, 0, 1);
    nw4r::lyt::Layout* cursorLayout = self->mKizunaCur.mpLayout;
    if (cursorLayout != 0) {
        drawLayout(cursorLayout, drawInfo, 0, 1);
    }
}

extern "C" void KizunagramTerm(CPcKizunagram* self) {
    closeFileHandle(&self->mFileHandle);
    self->mStateByte1 = 0;
    KizunaCurDestroyLayout(&self->mKizunaCur);
    if (self->mLayout != 0) {
        delete self->mLayout;
        self->mLayout = 0;
    }
    releaseArcResourceAccessor(self->mArcRes);
    self->mMemRegion.deleteRegion();
}

int KizunagramIsHidden(CPcKizunagram* pKizunagram) { return pKizunagram->mIsHidden; }

int KizunagramIsOpen(CPcKizunagram* pKizunagram) { return pKizunagram->mIsOpen; }

void KizunagramOpen(CPcKizunagram* self) {
    if (self->mStateByte2 != 0) return;
    self->mStateByte2 = 1;
    self->mIsOpen = 0;
    playUISound(0x6d);
}

// Close the affinity-chart window: from the open state (2) go to closing (3),
// hide the cursor pane and play the close sound.
void KizunagramClose(CPcKizunagram* self) {
    if (self->mStateByte2 != 2) return;
    self->mStateByte2 = 3;
    self->mIsOpen = 0;
    setPaneVisible(self->mKizunaCur.mpLayout->GetRootPane()
                      ->FindPaneByName("nul_curs02", true),
                  0);
    playUISound(6);
}

void KizunagramCursorUp(CPcKizunagram* self) {
    KizunagramStepRow(self, 1);
    KizunagramPlaceCursor(self);
    KizunagramRefreshRows(self);
    playUISound(1);
}

void KizunagramCursorDown(CPcKizunagram* self) {
    KizunagramStepRow(self, 0);
    KizunagramPlaceCursor(self);
    KizunagramRefreshRows(self);
    playUISound(1);
}

void KizunagramCursorPageUp(CPcKizunagram* self) {
    KizunagramStepRow(self, 1);
    KizunagramPlaceCursor(self);
    KizunagramRefreshRows(self);
    playUISound(1);
}

void KizunagramCursorPageDown(CPcKizunagram* self) {
    KizunagramStepRow(self, 0);
    KizunagramPlaceCursor(self);
    KizunagramRefreshRows(self);
    playUISound(1);
}

void KizunagramFinishOpening(CPcKizunagram* self) {
    if (advanceAnimTransform(self->mAnimTransform, 1.0f) == 0) return;
    self->mStateByte2 = 2;
    self->mIsOpen = 1;
    KizunagramPlaceCursor(self);
    setPaneVisible(self->mKizunaCur.mpLayout->GetRootPane()
                      ->FindPaneByName("nul_curs02", true),
                  1);
}

// Dispatch on the state byte at +0x44; each branch is a tail call.
void KizunagramTickPulse(CPcKizunagram* self) {
    switch (self->mByte44) {
    case 0:
        KizunagramPulseRise(self);
        break;
    case 1:
        KizunagramPulseFall(self);
        break;
    }
}

// When the opening animation (mAnimTransform at +0x20) finishes, mark the
// window as open (sub-state 0, mIsOpen = 1).
void KizunagramFinishClosing(CPcKizunagram* self) {
    if (AnimRewindFrame(self->mAnimTransform, 1.0f) != 0) {
        self->mStateByte2 = 0;
        self->mIsOpen = 1;
    }
}

// These three are large retail functions (0x100/0xc8/0x3dc) not yet
// implemented here; callers emit real bl instructions, and
// extern "C" keeps the unmangled retail symbol names.
// KizunagramRefreshRows: refresh all 6 affinity rows for the current character.
void KizunagramRefreshRows(CPcKizunagram* self) {
    void* table = getFP("JNL_PCrelatelist");
    u8 count = (u8)Bdat_GetMaxRow_B1EC(table);
    CtrlRemote_TouchBitByArg(0x20);

    for (u8 n = 1; n <= count; n++) {
        char* paneName = BdatGetPtrDirect(table, "pain1", (u8)n);
        nw4r::lyt::Pane* pane = self->mLayout->GetRootPane()->FindPaneByName(paneName, true);
        if (KizunagramCheckRowAvailable(self, table, (u8)n) != 0) {
            // --- selected row ---
            if (pane != 0) setPaneVisible(pane, 1);
            if (KizunagramCheckRowHighlight(self, table, (u8)n) != 0) {
                // 64-bit intermediates force MWCC's lis(hi)+addi(lo) synthesis instead
    // of rematerializing the full literal at each use.
    PaneSetVtxColorAll(pane, (u32)((0x7777ull << 16) + 0x77ff));
            }
            for (u32 k = 1; k <= 6; k++) {
                char buf[0x20];
                sprintf(buf, "on_pain%d", (u8)k);
                u8 e8 = BdatGetU8Direct((const void*)table, (const char*)buf, (u8)n);
                int rnd = (e8 & 0xff) + 0x29;
                CtrlRemote_TouchBitByArg(rnd);
                u8 lb9;
                u8 lb8;
                lb9 = 0;
                lb8 = 0;
                FetchRelatePair(&lb9, &lb8, rnd);
                bool visible = false;
                if (KizunagramCheckMappedRowValid(self, table, lb9) != 0 && KizunagramCheckMappedRowValid(self, table, lb8) != 0) {
                    visible = true;
                }
                int id = (e8 & 0xff) + 1;
                char* str = (char*)BdatTouchStringCell("JNL_PClinelist", "pain2", id);
                nw4r::lyt::Pane* p = self->mLayout->GetRootPane()->FindPaneByName(str, true);
                if (p != 0) setPaneVisible(p, visible);
                if (visible != 0) {
                    u32 tex = (u32)self->mArcRes->GetResource(
                        (u32)((0x7469ull << 16) + 0x6d67), "mf40_kiz_pclin_n.tpl", 0);
                    if (tex != 0) PaneSetTexPalette(p, (TPLPalette*)tex);
                }
                char* str2 = (char*)BdatTouchStringCell("JNL_PClinelist", "icon_pain", id);
                nw4r::lyt::Pane* p2 = self->mLayout->GetRootPane()->FindPaneByName(str2, true);
                if (p2 != 0) setPaneVisible(p2, 0);
                char* str3 = (char*)BdatTouchStringCell("JNL_PClinelist", "txt_pain", id);
                nw4r::lyt::Pane* p3 = self->mLayout->GetRootPane()->FindPaneByName(str3, true);
                if (p3 != 0) setPaneVisible(p3, 0);
            }
        } else {
            // --- deselected row ---
            if (pane != 0) setPaneVisible(pane, 0);
            if ((u8)n == 5) {
                u16 touchThreshold = (u16)BdatGetU16ByTableKey("JNL_PCrelatelist", "flg_s1", 5);
                if (CtrlRemote_TouchBitByArg(0x20) >= touchThreshold) {
                    for (u32 k = 1; k <= 6; k++) {
                        char buf[0x20];
                        sprintf(buf, "on_pain%d", (u8)k);
                        u8 e8 = BdatGetU8Direct((const void*)table, (const char*)buf, (u8)n);
                        int id = (e8 & 0xff) + 1;
                        char* str = (char*)BdatTouchStringCell("JNL_PClinelist", "pain2", id);
                        nw4r::lyt::Pane* p = self->mLayout->GetRootPane()->FindPaneByName(str, true);
                        if (p != 0) setPaneVisible(p, 0);
                        char* str2 = (char*)BdatTouchStringCell("JNL_PClinelist", "icon_pain", id);
                        nw4r::lyt::Pane* p2 = self->mLayout->GetRootPane()->FindPaneByName(str2, true);
                        if (p2 != 0) setPaneVisible(p2, 0);
                        char* str3 = (char*)BdatTouchStringCell("JNL_PClinelist", "txt_pain", id);
                        nw4r::lyt::Pane* p3 = self->mLayout->GetRootPane()->FindPaneByName(str3, true);
                        if (p3 != 0) setPaneVisible(p3, 0);
                    }
                }
            }
        }
    }
    KizunagramBuildRowLookup(self);
}

// Speed-style allocation: retail keeps nine values in nonvolatiles across
// the BDAT calls (i=r30, count/e8=r29, base=r28, table=r27, k=r26).
void KizunagramBuildRowLookup(CPcKizunagram* self) {
    // Declaration order drives MWCC's descending nonvolatile coloring
    // (retail: i=r30, count=r29, base=r28, table=r27).
    u8 i;
    u8 count;
    u32 k;
    void* table = getFP("JNL_PCrelatelist");
    // First pass: build the character-row lookup table (BDAT indexed by row).
    // u8 counter/count drive the retail clrlwi + cmplw (unsigned) loop.
    count = (u8)Bdat_GetMaxRow_B1EC(table);
    for (i = 0; i < count; i++) {
        BdatGetPtrDirect(table, "pain1", (u8)i + 1);
    }

    // Second pass: refresh the 6 affinity rows (u32 counter -> cmplwi/ble).
    for (k = 1; k <= 6; k++) {
        char buf[0x20];
        sprintf(buf, "on_pain%d", (u8)k);
        u32 e8 = BdatGetU8Direct((const void*)table, (const char*)buf, (s8)self->mField28 + 1);
        // Two distinct mask forms stop MWCC from CSE-ing a single masked
        // temp; retail recomputes the byte after the rand call from a raw
        // copy held in a nonvolatile.
        u16 val = (u16)CtrlRemote_TouchBitByArg((e8 & 0xff) + 0x29);
        int id = (u8)e8 + 1;

        char* str1 = (char*)BdatTouchStringCell("JNL_PClinelist", "pain2", id);
        nw4r::lyt::Pane* pane = self->mLayout->GetRootPane()->FindPaneByName(str1, true);
        if (pane == 0) continue;
        if (isPaneVisible(pane) == 0) continue;

        // Select a resource name for the mood/face texture by affinity value.
        const char* s1 = 0;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                s1 = (val < 0x3e8) ? "mf40_kiz_pclin_e.tpl" : "mf40_kiz_pclin_d.tpl";
            else
                s1 = "mf40_kiz_pclin_c.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    s1 = "mf40_kiz_pclin_b.tpl";
                else
                    s1 = "mf40_kiz_pclin_a.tpl";
            }
        }
        u32 tex1 = (u32)self->mArcRes->GetResource(0x74696d67, s1, 0);
        if (tex1 != 0) PaneSetTexPalette(pane, (TPLPalette*)tex1);

        char* str2 = (char*)BdatTouchStringCell("JNL_PClinelist", "icon_pain", id);
        const char* s2 = 0;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                s2 = (val < 0x3e8) ? "mf40_kiz_pcicon_e00.tpl" : "mf40_kiz_pcicon_d00.tpl";
            else
                s2 = "mf40_kiz_pcicon_c00.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    s2 = "mf40_kiz_pcicon_b00.tpl";
                else
                    s2 = "mf40_kiz_pcicon_a00.tpl";
            }
        }
        u32 tex2 = (u32)self->mArcRes->GetResource(0x74696d67, s2, 0);
        if (tex2 != 0) {
            nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName(str2, true);
            PaneSetTexPalette(pane2, (TPLPalette*)tex2);
            if (pane2 != 0) setPaneVisible(pane2, 1);
        }

        char* str3 = (char*)BdatTouchStringCell("JNL_PClinelist", "txt_pain", id);
        setLayoutTextBoxNumber(self->mLayout, str3, val);
        nw4r::lyt::Pane* pane3 = self->mLayout->GetRootPane()->FindPaneByName(str3, true);
        if (pane3 != 0) setPaneVisible(pane3, 1);
    }
}

// Move the affinity-chart cursor by one row in the given direction (arg!=0
// steps backward, wrapping 0->7), skipping invalid target rows.
void KizunagramStepRow(CPcKizunagram* self, u32 arg) {
    u8 order[8] = {0, 1, 7, 6, 3, 4, 2, 5};
    Bdat_GetTable_AA34();
    void* table = getFP("JNL_PCrelatelist");
    int count = Bdat_GetMaxRow_B1EC(table);
    // Locate the current character row inside the 8-entry order list.
    // Constant-bound for-loop lets MWCC drive the trip count with mtctr/bdnz
    // while keeping the row index in a register like retail (r6).
    int idx = 0;
    for (u8 k = 0; k < 8; k++) {
        u8 b = order[k];
        if (b == (s8)self->mField28) {
            idx = k;
            break;
        }
    }
    // Step the cursor and commit the first BDAT-valid target row found.
    // Single index variable: retail reuses one register (r26) for both the
    // search result and the stepping cursor.
    int tries = 0;
    do {
        if (arg != 0) {
            idx = idx - 1;
            if (idx < 0) idx = 7;
        } else {
            idx = idx + 1;
            if (idx > 7) idx = 0;
        }
        if (KizunagramCheckRowAvailable(self, table, (u8)(((u8*)order)[idx] + 1)) != 0) {
            self->mField28 = ((u8*)order)[idx];
            break;
        }
        tries++;
    } while (tries <= count);
}

// Target a text pane by name, then move the cursor so it sits over the row
void KizunagramPlaceCursor(CPcKizunagram* self) {
    char* path =
        (char*)BdatTouchStringCell("JNL_PCrelatelist", "pain1", (s8)self->mField28 + 1);
    nw4r::lyt::Pane* pane1 = self->mLayout->GetRootPane()->FindPaneByName(path, true);
    nw4r::lyt::Pane* pane2 =
        self->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    CPcKizunaVec3 pos;
    // Word-wise temp copy: retail moves the 12 bytes as integers (lwz/stw),
    // not through the FP registers.
    u32 tmp[3];
    ScalePaneWorldPos((nw4r::math::VEC3*)&pos, pane1, pane2, self->mLayout->GetRootPane());
    tmp[0] = *(u32*)&pos.x;
    tmp[1] = *(u32*)&pos.y;
    tmp[2] = *(u32*)&pos.z;
    KizunaTreeSetLeafPos((CPcKizunaTreeRoot*)&self->mKizunaCur, (CPcKizunaVec3*)tmp);
}

void KizunagramPulseRise(CPcKizunagram* self) {
    self->mFloat48 += 1.0f;
    if (self->mFloat48 >= 17.0f) {
        self->mByte44 = 1;
        self->mFloat48 = 0.0f;
        KizunagramUpdateMoodIcons(self, 1);
    }
}

void KizunagramPulseFall(CPcKizunagram* self) {
    self->mFloat48 += 1.0f;
    if (self->mFloat48 >= 9.0f) {
        self->mByte44 = 0;
        self->mFloat48 = 0.0f;
        KizunagramUpdateMoodIcons(self, 0);
    }
}

void KizunagramUpdateMoodIcons(CPcKizunagram* self, u32 value) {
    u8 count;
    u8 i;
    u32 k;
    const void* table;
    table = getFP("JNL_PCrelatelist");
    count = (u8)Bdat_GetMaxRow_B1EC((void*)table);
    for (i = 0; i < count; i++) {
        BdatGetPtrDirect(table, "pain1", (u8)i + 1);
    }

    for (k = 1; k <= 6; k++) {
        char buf1[0x20];
        sprintf(buf1, "on_pain%d", (u8)k);
        u8 e8 = BdatGetU8Direct((const void*)table, (const char*)buf1, (s8)self->mField28 + 1);
        // Declare both before the call; the rand column is evaluated first
        // (keeping raw e8 live across it), then the row id is derived.
        int id;
        u16 val;
        val = (u16)CtrlRemote_TouchBitByArg((e8 & 0xff) + 0x29);
        id = (u8)e8 + 1;

        char* str1 = (char*)BdatTouchStringCell("JNL_PClinelist", "pain2", id);
        nw4r::lyt::Pane* pane = self->mLayout->GetRootPane()->FindPaneByName(str1, true);
        if (pane == 0) continue;
        if (isPaneVisible(pane) == 0) continue;

        // Select a fixed resource-name for the mood texture by affinity value.
        // Default-zero init lets MWCC hoist the li r5,0 above the branch chain
        const char* s1 = 0;
        if (val < 0xbb8) {
            if (val < 0x7d0)
                s1 = (val < 0x3e8) ? "mf40_kiz_pclin_e.tpl" : "mf40_kiz_pclin_d.tpl";
            else
                s1 = "mf40_kiz_pclin_c.tpl";
        } else {
            if (val < 0x2711) {
                if (val < 0x1388)
                    s1 = "mf40_kiz_pclin_b.tpl";
                else
                    s1 = "mf40_kiz_pclin_a.tpl";
            }
        }
        u32 tex1 = (u32)self->mArcRes->GetResource(0x74696d67, s1, 0);
        if (tex1 != 0) PaneSetTexPalette(pane, (TPLPalette*)tex1);

        // Second panel: build its resource name from a value-dependent format.
        // Each range chooses a distinct format string; the val>=0x2711 range
        // skips the sprintf entirely (falls straight to the resource fetch).
        char* str2 = (char*)BdatTouchStringCell("JNL_PClinelist", "icon_pain", id);
        char buf2[0x20];
        if (val < 0xbb8) {
            if (val < 0x7d0) {
                if (val < 0x3e8)
                    sprintf(buf2, "mf40_kiz_pcicon_e%02d.tpl", value);
                else
                    sprintf(buf2, "mf40_kiz_pcicon_d%02d.tpl", value);
            } else {
                sprintf(buf2, "mf40_kiz_pcicon_c%02d.tpl", value);
            }
        } else if (val < 0x2711) {
            if (val < 0x1388)
                sprintf(buf2, "mf40_kiz_pcicon_b%02d.tpl", value);
            else
                sprintf(buf2, "mf40_kiz_pcicon_a%02d.tpl", value);
        }
        u32 tex2 = (u32)self->mArcRes->GetResource(0x74696d67, buf2, 0);
        if (tex2 != 0) {
            nw4r::lyt::Pane* pane2 = self->mLayout->GetRootPane()->FindPaneByName(str2, true);
            PaneSetTexPalette(pane2, (TPLPalette*)tex2);
            if (pane2 != 0) setPaneVisible(pane2, 1);
        }

        char* str3 = (char*)BdatTouchStringCell("JNL_PClinelist", "txt_pain", id);
        setLayoutTextBoxNumber(self->mLayout, str3, val);
        nw4r::lyt::Pane* pane3 = self->mLayout->GetRootPane()->FindPaneByName(str3, true);
        if (pane3 != 0) setPaneVisible(pane3, 1);
    }
}

int KizunagramCheckMappedRowValid(CPcKizunagram* self, const void* table, int val) {
    // Map the input through two row-order tables, then score the mapped row
    // through the standard BDAT range check.
    u8 t1[8] = {0, 1, 4, 3, 6, 7, 2, 5};
    u8 t2[8] = {0, 1, 7, 6, 3, 4, 2, 5};
    u8 idx = t1[val - 1];
    return KizunagramCheckRowAvailable(self, table, (u8)(t2[idx] + 1));
}

// BDAT range check: random row must fall between two bounded column values.
// Retail callers emit a real bl (KizunagramCheckMappedRowValid etc).
int KizunagramCheckRowAvailable(CPcKizunagram* self, const void* table, int id) {
    u16 v1 = BdatGetU16Direct(table, "flg_s1", id);
    u16 v2 = BdatGetU16Direct(table, "flg_e1", id);
    u16 check = (u16)CtrlRemote_TouchBitByArg(0x20);
    int result = 0;
    if ((u32)v1 <= (u32)check && (u32)check <= (u32)v2) result = 1;
    return result;
}

int KizunagramCheckRowHighlight(CPcKizunagram* self, const void* table, int id) {
    u16 v1 = BdatGetU16Direct(table, "flg_s2", id);
    u16 v2 = BdatGetU16Direct(table, "flg_e2", id);
    u16 check = (u16)CtrlRemote_TouchBitByArg(0x20);
    int result = 0;
    if ((u32)v1 <= (u32)check && (u32)check <= (u32)v2) result = 1;
    return result;
}

// File-load completion callback: build the affinity-chart layout from the
// freshly-loaded arc, bind the font, construct the embedded cursor, and mark
// the window ready for use.
bool CPcKizunagram::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x12000,
                                "CPcKizunagram", 0);
        // RAII scratch-region guard; typed local so MWCC scopes the dtor like
        // retail (CLoad/CTitle idiom).
        Class_8045F858 regionGuard(&mMemRegion);
        void* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcRes = CLibLayout::createArcResourceAccessor();
        mArcRes->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcRes, "mf40_kiz_pcline.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform, mArcRes, "mf40_kiz_pcline_in.brlan");

        // Bind the font handle into the layout's root pane.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* font = (IDeviceFontInfo*)CDeviceFont::getFontInfo(1, mLayout);
        u32 fontResult = (u32)font->getFont();
        ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)fontResult);
        CUICfManager_getPackedFont9C();

        mLayout->SetAnimationEnable(mAnimTransform, true);
        mLayout->Animate(0);

        mKizunaCur = CPcKizunaCur(mArcRes);
        KizunaCurInitLayout(&mKizunaCur);

        mIsHidden = 1;
        mStateByte1 = 1;
        KizunagramRefreshRows(this);
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
