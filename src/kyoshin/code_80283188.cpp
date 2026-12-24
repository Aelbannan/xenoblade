// Scenario log checks of affinity, arts and skill link levels.
//
// The counter helpers of code_8028130C.cpp are inlined everywhere in that file
// and called here, so this is another file.

#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// ---------------------------------------------------------------------------
// SysWinLog_AdvanceTiers (us-80283188)
// Progress the scenario-log sequence through its tiers. Each gate closes an
// earlier tier before later tiers can advance (1 / 100 / 1000, then, once
// value reaches 5, a nested 1 / 20 / 50 ladder).
// ---------------------------------------------------------------------------
void SysWinLog_AdvanceTiers(s32 value) {
    u32 v = SysWinLog_BumpEventValue(0x1D, value);
    if (v >= 1) {
        SysWinLog_QueueEvent(0x1D);
    }
    if (v >= 0x64) {
        SysWinLog_QueueEvent(0x1E);
    }
    if (v >= 0x3E8) {
        SysWinLog_QueueEvent(0x1F);
    }
    if (value >= 5) {
        u32 w = SysWinLog_BumpEventValue(0x20, 1);
        if (w >= 1) {
            SysWinLog_QueueEvent(0x20);
        }
        if (w >= 0x14) {
            SysWinLog_QueueEvent(0x21);
        }
        if (w >= 0x32) {
            SysWinLog_QueueEvent(0x22);
        }
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_ScanGrid (us-80283240)
// Scan the first 16 arts levels of both arts rows (two 8-arts halves each)
// and notify the scenario log at ascending severities; count how many levels
// are >= 10 and emit a summary gate at 5 / 10 / 16.
// ---------------------------------------------------------------------------
void SysWinLog_ScanGrid(cf::CtrlObjectParamArtsRow* rows) {
    // Declaration order drives MWCC callee-saved coloring (first -> r31);
    // this order reproduces retail's register assignment.
    u8 val;
    // Alias keeps the parameter in the declaration stream so MWCC colors it
    // r30 like retail (params otherwise color last).
    cf::CtrlObjectParamArtsRow* p = rows;
    cf::CtrlObjectParamArtsState* p1;
    cf::CtrlObjectParamArtsState* p2;
    int count;
    int o;
    int m;
    int i;
    count = 0;
    for (o = 0; o < 2; o++) {
        p1 = p->arts;
        for (m = 0; m < 2; m++) {
            p2 = p1;
            for (i = 0; i < 8; i++) {
                val = p2->mLevel;
                if (val >= 2) {
                    SysWinLog_QueueEvent(0x48);
                }
                if (val >= 5) {
                    SysWinLog_QueueEvent(0x49);
                }
                if (val >= 10) {
                    SysWinLog_QueueEvent(0x4A);
                }
                if (val >= 10) {
                    count++;
                }
                p2++;
            }
            p1 += 8;
        }
        p++;
    }
    if (count >= 5) {
        SysWinLog_QueueEvent(0x4B);
    }
    if (count >= 10) {
        SysWinLog_QueueEvent(0x4C);
    }
    if (count >= 0x10) {
        SysWinLog_QueueEvent(0x4D);
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_ScanSegmentSlots (us-80283320)
// Walk 2 segments of 3 runs; each run scans 5 slots (stride 0x20) for any
// taken slot at +0x24. Returns early when a whole run is free; otherwise
// closes the sequence for 0x4E once all segments have at least one taken
// slot. The three run-scans are written out inline (retail unrolls them),
// and the segment stride is +0x24C (3 * 0xC4).
// ---------------------------------------------------------------------------
void SysWinLog_ScanSegmentSlots(cf::CActorParamStatusTable* table) {
    CPcKizunaSlot* p;
    CPcKizunaSlotEntry* s;
    int k;
    int i;
    // Six per-character slots of five skill entries after the head; any slot
    // with no taken entry (field04 id) aborts. MWCC unrolls the slot loop by three.
    p = table->charSlots;
    for (k = 0; k < 6; k++) {
        s = p->entries;
        for (i = 0;; i++) {
            if (i >= 5)
                return;
            if (s[1].field04 != 0)
                break;
            s++;
        }
        p++;
    }
    SysWinLog_QueueEvent(0x4E);
}


// ---------------------------------------------------------------------------
// SysWinLog_SweepSlotPressure (us-802833c8)
// Character-slot pressure sweep: for each character id 1..7 count how many of
// the 5 party-slot entries are fully occupied, emit sequence gates at 1 / 3
// (per-id 0x50..0x56 ladder) / 5 occupied entries, and close with a summary
// gate once 7 characters reached the >= 5 threshold.
// ---------------------------------------------------------------------------
void SysWinLog_SweepSlotPressure() {
    // Trip-count holders: constant-propagated to `li 5` and hoisted by LICM to
    // the function entry, where each colors into a callee-saved register that
    // feeds `mtctr` at every inner-loop entry (retail r31/r30/r29).
    int n8 = 5;
    int n3 = 5;
    int nN = 5;
    // Declaration order drives callee-saved coloring (first -> r31):
    // n8/n3/nN -> r31/r30/r29, c3 -> r28, count -> r27, total -> r26, i -> r25.
    int c3;
    int count;
    int total = 0;
    int i;
    for (i = 1; i <= 7; i++) {
        if (i != 3) {
            CPcKizunaSlot* p = CtrlObjectParam_GetCharEntry((u16)i)->mStatusTable.linkSlots;
            count = 0;
            for (int k = nN; k > 0; k--) {
                if (p->FindFreeEntry() == -1) {
                    count++;
                }
                p++;
            }
        } else {
            CPcKizunaSlot* p3 = CtrlObjectParam_GetCharEntry(3)->mStatusTable.linkSlots;
            c3 = 0;
            for (int k = n3; k > 0; k--) {
                if (p3->FindFreeEntry() == -1) {
                    c3++;
                }
                p3++;
            }
            CPcKizunaSlot* p8 = CtrlObjectParam_GetCharEntry(8)->mStatusTable.linkSlots;
            count = 0;
            for (int k = n8; k > 0; k--) {
                if (p8->FindFreeEntry() == -1) {
                    count++;
                }
                p8++;
            }
            if (count < c3) {
                count = c3;
            }
        }
        if (count >= 1) {
            SysWinLog_QueueEvent(0x4f);
        }
        if (count >= 3) {
            if (i == 1) {
                SysWinLog_QueueEvent(0x50);
            }
            if (i == 2) {
                SysWinLog_QueueEvent(0x51);
            }
            if (i == 3) {
                SysWinLog_QueueEvent(0x52);
            }
            if (i == 4) {
                SysWinLog_QueueEvent(0x53);
            }
            if (i == 5) {
                SysWinLog_QueueEvent(0x54);
            }
            if (i == 6) {
                SysWinLog_QueueEvent(0x55);
            }
            if (i == 7) {
                SysWinLog_QueueEvent(0x56);
            }
        }
        if (count >= 5) {
            SysWinLog_QueueEvent(0x58);
            total++;
        }
    }
    if (total >= 7) {
        SysWinLog_QueueEvent(0x59);
    }
}
