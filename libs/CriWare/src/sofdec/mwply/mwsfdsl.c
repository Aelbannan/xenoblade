// Auto-scaffolded catalog TU for CriWare/src/sofdec/mwply/mwsfdsl
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

typedef struct TraceRec TraceRec;
struct TraceRec {
    const char* name;        /* 0x00 */
    u32 field_0x04;          /* 0x04 (entry sub-record) */
    u32 field_0x08;          /* 0x08 */
    u32 self;                /* 0x0c (MWSFDPLY* stored as u32) */
    u32 field_0x10;          /* 0x10 */
    const char* field_0x14;  /* 0x14 */
    u32 arg;                 /* 0x18 (argument pointer stored as u32) */
    u32 field_0x1c;          /* 0x1c */
    const char* field_0x20;  /* 0x20 */
    u8 pad_0x24[0x48];       /* 0x24..0x6b */
    u32 field_0x6c;          /* 0x6c (exit sub-record) */
    u32 field_0x70;          /* 0x70 */
    u32 field_0x74;          /* 0x74 */
    u32 field_0x78;          /* 0x78 */
    const char* field_0x7c;  /* 0x7c */
    u8 pad_0x80[0x54];       /* 0x80..0xd3 */
};

extern TraceRec sTraceStartFnameLp;
extern TraceRec sTraceReleaseLp;
extern TraceRec sTraceReleaseSeamless;
extern TraceRec sTraceEntryFname;
extern TraceRec sTraceStartSeamless;
extern TraceRec sTraceSetSeamlessLp;


/* ---- Shared types for the Sofdec movie player (MWSFDPLY) ---- */

typedef struct LscHandle LscHandle;
typedef struct MwsfplySjArg MwsfplySjArg;
typedef struct MwsfplyCbObj MwsfplyCbObj;

/* Object held in MWSFDPLY::field_0x500; its vtable exposes a method at 0x14. */
typedef struct MwsfplyCbVtable {
    u8 pad_0x00[0x14];
    void (*method)(MwsfplyCbObj* self);
} MwsfplyCbVtable;

struct MwsfplyCbObj {
    const MwsfplyCbVtable* vtable;
};

/* MWSFDPLY movie-player handle. Partial layout covering the fields touched by
 * the seamless-loop / entry helpers in this TU. */
typedef struct MWSFDPLY {
    u32 field_0x0;            /* enable flag (MWSFD_IsEnableHndl) */
    u32 field_0x4;            /* error/status code */
    s32 field_0x8;            /* mode (compared to 0xa, signed cmpi) */
    u8 field_0xc[0x4c];       /* 0x0c..0x57 */
    void* field_0x58;         /* SFD handle for SFD_GetFps */
    u8 field_0x5c[0x8];       /* 0x5c..0x63 */
    LscHandle* field_0x64;    /* LSC stream handle */
    u8 field_0x68[0x28];      /* 0x68..0x8f */
    s8 field_0x90;            /* link-stm flag */
    u8 field_0x91;            /* link-stm auto-restore flag */
    u8 field_0x92[0x2];       /* 0x92..0x93 */
    u32 field_0x94;           /* entry counter */
    u8 field_0x98[0x450];     /* 0x98..0x4e7 */
    char* field_0x4e8;        /* recorded file-name buffer */
    u8 field_0x4ec[0x14];     /* 0x4ec..0x4ff */
    MwsfplyCbObj* field_0x500;
    MwsfplySjArg* field_0x504;
    u8 field_0x508[0x130];    /* 0x508..0x637 */
    u32 field_0x638;
    u32 field_0x63c;
    u32 field_0x640;
    u32 field_0x644;
    s32 field_0x648;
    s32 field_0x64c;
    s32 field_0x650;          /* range pid */
    s32 field_0x654;          /* range fid */
    u32 field_0x658;
    u32 field_0x65c;
    s32 field_0x660;
    u32 field_0x664;
} MWSFDPLY;

/* ---- SVM trace callback infrastructure ----
 * gpMwPlyTraceCb is a global pointer to an optional trace object whose
 * vtable exposes a "trace" method at offset 0x24. Each instrumented helper
 * records its arguments into a per-function trace record (lbl_eu_80566*) and
 * invokes the callback on entry (sub-record at +0x04) and exit (+0x6c). */

typedef struct TraceCb TraceCb;

typedef struct TraceCbVtable {
    u8 pad_0x00[0x24];
    void (*trace)(TraceCb* self, u32* rec);
} TraceCbVtable;

struct TraceCb {
    const TraceCbVtable* vtable;
};

extern TraceCb* gpMwPlyTraceCb;

/* ---- External symbols / helpers ---- */


s32 MWSFD_IsEnableHndl(MWSFDPLY* self);
void MWSFSVM_Error(const char* message, ...);
void MWSFPLY_RecordFname(MWSFDPLY* player, const char* name);
void MWSFPLY_SetFlowLimit(MWSFDPLY* player);
void MWSFCRE_SetSupplySj(MWSFDPLY* player);
void mwPlyStartSj(MWSFDPLY* self, MwsfplySjArg* arg);
void mwPlyStartSeamless(MWSFDPLY* self);
void mwPlyStartFnameLp(MWSFDPLY* self, const char* fname);
void mwPlyStartFnameRangeLp(MWSFDPLY* self, const char* fname, s32 arg5, s32 arg6);
int mwPlyGetStat(MWSFDPLY* self);
s32 mwPlyGetRareStat(MWSFDPLY* self);
int mwPlyGetTotalFrmNum(MWSFDPLY* self);
void mwPlyGetTime(MWSFDPLY* self, s32* out1, s32* out2);
u32 MWSFD_GetCond(MWSFDPLY* self, s32 cond_no, s32* out);
s32 SFD_GetFps(void* sfd, s32* fps);
int ADXF_GetFnameRangeEx(s32 pid, s32 fid, const void* namebuf, u32* a, u32* b, u32* c);
char* ADXF_GetFnameFromPt(s32 idx);

void LSC_SetLpFlg(LscHandle* handle, s32 flag);
void LSC_Start(LscHandle* handle);
void LSC_Stop(LscHandle* handle);
s32 LSC_EntryFname(LscHandle* handle, const char* fname);
void LSC_EntryFileRange(LscHandle* handle, const char* fname, s32 a, s32 b, s32 c);

/* ---- Target implementations ---- */

/* Register a file name with the LSC stream. Skips the actual entry while the
 * player is in mode 0xa, otherwise hands the name to LSC and bumps the entry
 * counter on success or records an error on failure. */
void mwPlyEntryFname(MWSFDPLY* self, const char* fname) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122633 mwPlyEntryFname: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E10915B mwPlyEntryFname: fname is NULL.");
        return;
    }
    {
        TraceCb* cb = gpMwPlyTraceCb;
        if (cb != NULL) {
            sTraceEntryFname.self = (u32)self;
            sTraceEntryFname.arg = (u32)fname;
            cb->vtable->trace(cb, &sTraceEntryFname.field_0x04);
        }
    }
    if (self->field_0x8 != 0xa) {
        if (LSC_EntryFname(self->field_0x64, fname) < 0) {
            self->field_0x4 = 4;
            MWSFSVM_Error("E204021: mwPlyEntryFname: Can't entry file'%s'", fname);
        } else {
            self->field_0x94 += 1;
        }
    }
    {
        TraceCb* cb = gpMwPlyTraceCb;
        if (cb != NULL) {
            cb->vtable->trace(cb, &sTraceEntryFname.field_0x6c);
        }
    }
}


/* Begin seamless playback: trace entry, re-arm the link flag, kick off the
 * Sj/flow/decode pipeline, invoke the optional supply callback, and trace
 * exit. The second enable check only guards the link-flag store and falls
 * through to the rest of the pipeline on failure. */
void mwPlyStartSeamless(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122634 mwPlyStartSeamless: handle is invalid.");
        return;
    }
    {
        TraceCb* cb = gpMwPlyTraceCb;
        if (cb != NULL) {
            sTraceStartSeamless.self = (u32)self;
            cb->vtable->trace(cb, &sTraceStartSeamless.field_0x04);
        }
    }
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122642 mwPlyLinkStm: handle is invalid.");
    } else {
        self->field_0x90 = 1;
    }
    mwPlyStartSj(self, self->field_0x504);
    MWSFPLY_SetFlowLimit(self);
    LSC_Start(self->field_0x64);
    {
        MwsfplyCbObj* cb = self->field_0x500;
        if (cb != NULL) {
            cb->vtable->method(cb);
        }
    }
    MWSFCRE_SetSupplySj(self);
    self->field_0x638 = 0;
    {
        TraceCb* cb = gpMwPlyTraceCb;
        if (cb != NULL) {
            cb->vtable->trace(cb, &sTraceStartSeamless.field_0x6c);
        }
    }
}


/* Set the seamless-loop flag on the LSC stream, surrounded by SVM trace
 * enter/exit callbacks. */
void mwPlySetSeamlessLp(MWSFDPLY* self, s32 lpFlag) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122641 mwPlySetLpFlg: handle is invalid.");
        return;
    }
    {
        TraceCb* cb = gpMwPlyTraceCb;
        if (cb != NULL) {
            sTraceSetSeamlessLp.self = (u32)self;
            sTraceSetSeamlessLp.arg = (u32)&lpFlag;
            cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x04);
        }
    }
    LSC_SetLpFlg(self->field_0x64, lpFlag);
    {
        TraceCb* cb = gpMwPlyTraceCb;
        if (cb != NULL) {
            cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x6c);
        }
    }
}


/* ---- Non-target stubs preserved from the scaffold ---- */

/* Start loop playback of a file: validate, trace entry, record the name,
 * stop the stream and enter the file (unless in mode 0xa), arm the loop
 * flag, delegate to mwPlyStartSeamless, publish the loop parameters, and
 * trace exit. */
void mwPlyStartFnameLp(MWSFDPLY* self, const char* fname) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122630 mwPlyStartFnameLp: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E10915A mwPlyStartFnameLp: fname is NULL.");
        return;
    }
    {
        TraceCb* cb = gpMwPlyTraceCb;
        if (cb != NULL) {
            sTraceStartFnameLp.self = (u32)self;
            sTraceStartFnameLp.arg = (u32)fname;
            cb->vtable->trace(cb, &sTraceStartFnameLp.field_0x04);
        }
    }
    MWSFPLY_RecordFname(self, fname);
    if (self->field_0x8 != 0xa) {
        LSC_Stop(self->field_0x64);
        mwPlyEntryFname(self, self->field_0x4e8);
        {
            s32 lpFlag = 1;
            if (MWSFD_IsEnableHndl(self) != 1) {
                MWSFSVM_Error("E1122641 mwPlySetLpFlg: handle is invalid.");
            } else {
                TraceCb* cb = gpMwPlyTraceCb;
                if (cb != NULL) {
                    sTraceSetSeamlessLp.self = (u32)self;
                    sTraceSetSeamlessLp.arg = (u32)&lpFlag;
                    cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x04);
                }
                LSC_SetLpFlg(self->field_0x64, lpFlag);
                cb = gpMwPlyTraceCb;
                if (cb != NULL) {
                    cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x6c);
                }
            }
        }
        mwPlyStartSeamless(self);
        self->field_0x648 = 1;
        self->field_0x640 = 1;
        if (self->field_0x644 == 0) {
            self->field_0x64c = 1;
        }
    }
    {
        TraceCb* cb = gpMwPlyTraceCb;
        if (cb != NULL) {
            cb->vtable->trace(cb, &sTraceStartFnameLp.field_0x6c);
        }
    }
}


// Name recovered from the retail error text E1122631.
void mwPlyReleaseLp(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122631 mwPlyReleaseLp: handle is invalid.");
    }
}

// Name recovered from the retail error text E1122635.
void mwPlyReleaseSeamless(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122635 mwPlyReleaseSeamless: handle is invalid.");
    }
}

// Names recovered from the retail error texts E1122636 / E008311.
void mwPlyEntryAfs(MWSFDPLY* self, s32 pid, s32 fid) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122636 mwPlyEntryAfs: handle is invalid.");
    }
    MWSFSVM_Error("E008311 mwPlyEntryAfs: can't entry pid=%d fid=%d", pid, fid);
}

// Name recovered from the retail error text E1122632.
void mwPlyStartAfsLp(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122632 mwPlyStartAfsLp: handle is invalid.");
    }
}

// Name recovered from the retail error text E407023.
void mwPlyEntryFnameRange(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E407023 mwPlyEntryFnameRange: handle is invalid.");
    }
}

/* Start a seamless looping range playback: record the file name, stop the
 * current stream, (optionally) enter the file range, arm the loop flag, then
 * delegate to mwPlyStartSeamless. Finally publish the range parameters. */
void mwPlyStartFnameRangeLp(MWSFDPLY* self, const char* fname, s32 arg5, s32 arg6) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E407024 mwPlyStartFnameRangeLp: handle is invalid.");
        return;
    }
    MWSFPLY_RecordFname(self, fname);
    LSC_Stop(self->field_0x64);
    {
        const char* recorded = self->field_0x4e8;
        if (MWSFD_IsEnableHndl(self) != 1) {
            MWSFSVM_Error("E407023 mwPlyEntryFnameRange: handle is invalid.");
        } else {
            LSC_EntryFileRange(self->field_0x64, recorded, 0, arg5, arg6);
        }
    }
    {
        s32 lpFlag = 1;
        if (MWSFD_IsEnableHndl(self) != 1) {
            MWSFSVM_Error("E1122641 mwPlySetLpFlg: handle is invalid.");
        } else {
            TraceCb* cb = gpMwPlyTraceCb;
            if (cb != NULL) {
                sTraceSetSeamlessLp.self = (u32)self;
                sTraceSetSeamlessLp.arg = (u32)&lpFlag;
                cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x04);
            }
            LSC_SetLpFlg(self->field_0x64, lpFlag);
            cb = gpMwPlyTraceCb;
            if (cb != NULL) {
                cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x6c);
            }
        }
    }
    mwPlyStartSeamless(self);
    self->field_0x648 = 3;
    self->field_0x658 = arg5;
    self->field_0x65c = arg6;
    self->field_0x640 = 1;
    if (self->field_0x644 == 0) {
        self->field_0x64c = 1;
    }
}


int MWSFLSC_IsFsStatErr(void) { extern int LSC_GetStat(void); return (LSC_GetStat() == 3) ? 1 : 0; }


void LSC_SetFlowLimit(LscHandle* a);
void MWSFLSC_SetFlowLimit(MWSFDPLY* self) {
    LscHandle* obj = self->field_0x64;
    if (obj != NULL) {
        LSC_SetFlowLimit(obj);
    }
}


void LSC_Pause(LscHandle* a);
void MWSFLSC_Pause(MWSFDPLY* self) {
    LscHandle* obj = self->field_0x64;
    if (obj != NULL) {
        LSC_Pause(obj);
    }
}


/* Link another stream to the player. When the existing link flag is already
 * "linked" (1) and the new request clears it (0), set the auto-restore flag
 * before overwriting the link flag. */
void mwPlyLinkStm(MWSFDPLY* self, s32 linkStm) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122642 mwPlyLinkStm: handle is invalid.");
        return;
    }
    if (self->field_0x90 == 1 && linkStm == 0) {
        self->field_0x91 = 1;
    }
    self->field_0x90 = (u8)linkStm;
}


// Name recovered from the retail error text E1122637.
void mwPlyGetSlFname(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122637 mwPlyGetSlFname: handle is invalid.");
    }
}

// name-guess: the two orphan retail strings name an stm-number formatter.
void mwPlyFormatStmNo(s32 stmNo, u32 hi, u32 lo) {
    if ((u32)stmNo > 0xf) {
        MWSFSVM_Error("E10821B : Invalid value of stm_no : %d", stmNo);
        return;
    }
    MWSFSVM_Error("%08x.%08x", hi, lo);
}

/* Infinite-loop handler: when loop mode is armed (0x64c == 1) and playback
 * has started (stat == 2), compute the remaining loop time from the total
 * frame count and framerate. Otherwise dispatch on the loop state (0x64c):
 * with rare-stat 3, start/enter the requested loop form selected by 0x648,
 * then run the tail bookkeeping (counter, timeout check, loop-flag and
 * link-flag maintenance) surrounded by SVM trace enter/exit callbacks. */
void mwPlyExecInfiniteLoopHandle(MWSFDPLY* self) {
    LscHandle* hnd;
    s32 fps;
    s32 cond;
    u32 rangeC;
    u32 rangeB;
    u32 rangeA;
    s32 lpFlag;
    s32 dummy2;
    s32 dummy1;
    s32 lpFlag2;
    s32 t2;
    s32 t1;
    if (self->field_0x63c == 0) {
        return;
    }
    if (self->field_0x640 == 0) {
        return;
    }
    if (self->field_0x64c == 1 && mwPlyGetStat(self) == 2) {
        s32 r;
        MWSFD_GetCond(self, 54, &cond);
        SFD_GetFps(self->field_0x58, &fps);
        if (fps <= 0) {
            MWSFSVM_Error("E05080801 framerate of movie is invalid.");
            self->field_0x660 = cond;
            r = -1;
        } else {
            s32 total = mwPlyGetTotalFrmNum(self);
            r = cond - ((total * 1000 / fps) * 3000) / 2;
            self->field_0x660 = r;
        }
        if (r >= 0) {
            self->field_0x64c = 2;
        } else {
            return;
        }
    }
    if ((u32)(self->field_0x64c - 2) > 1) {
        return;
    }
    if (mwPlyGetRareStat(self) == 3) {
        mwPlyGetTime(self, &dummy1, &dummy2);
        self->field_0x644 = 1;
        switch (self->field_0x648) {
        case 1:
            mwPlyStartFnameLp(self, self->field_0x4e8);
            break;
        case 2: {
            s32 fid = self->field_0x654;
            s32 pid = self->field_0x650;
            if (MWSFD_IsEnableHndl(self) != 1) {
                MWSFSVM_Error("E1122632 mwPlyStartAfsLp: handle is invalid.");
                break;
            }
            LSC_Stop(self->field_0x64);
            if (MWSFD_IsEnableHndl(self) != 1) {
                MWSFSVM_Error("E1122636 mwPlyEntryAfs: handle is invalid.");
            } else {
                hnd = self->field_0x64;
                if (ADXF_GetFnameRangeEx(pid, fid, self->field_0x4e8, &rangeA, &rangeB, &rangeC) == 0) {
                    LSC_EntryFileRange(hnd, ADXF_GetFnameFromPt(pid), rangeA, rangeB, rangeC);
            } else {
                MWSFSVM_Error("E008311 mwPlyEntryAfs: can't entry pid=%d fid=%d", pid, fid);
            }
            }
            {
                lpFlag = 1;
                if (MWSFD_IsEnableHndl(self) != 1) {
                    MWSFSVM_Error("E1122641 mwPlySetLpFlg: handle is invalid.");
                } else {
                    TraceCb* cb = gpMwPlyTraceCb;
                    if (cb != NULL) {
                        sTraceSetSeamlessLp.self = (u32)self;
                        sTraceSetSeamlessLp.arg = (u32)&lpFlag;
                        cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x04);
                    }
                    LSC_SetLpFlg(self->field_0x64, lpFlag);
                    cb = gpMwPlyTraceCb;
                    if (cb != NULL) {
                        cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x6c);
                    }
                }
            }
            mwPlyStartSeamless(self);
            self->field_0x648 = 2;
            self->field_0x650 = pid;
            self->field_0x654 = fid;
            self->field_0x640 = 1;
            if (self->field_0x644 == 0) {
                self->field_0x64c = 1;
            }
            break;
        }
        case 3:
            mwPlyStartFnameRangeLp(self, self->field_0x4e8, self->field_0x658, self->field_0x65c);
            break;
        }
        self->field_0x644 = 0;
        self->field_0x664 += 1;
    }
    mwPlyGetTime(self, &t1, &t2);
    if (self->field_0x660 / 1000 > t1 / t2) {
        return;
    }
    if (self->field_0x64c != 2) {
        return;
    }
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122631 mwPlyReleaseLp: handle is invalid.");
    } else {
        {
            TraceCb* cb = gpMwPlyTraceCb;
            if (cb != NULL) {
                sTraceReleaseLp.self = (u32)self;
                cb->vtable->trace(cb, &sTraceReleaseLp.field_0x04);
            }
        }
        {
            lpFlag2 = 0;
            if (MWSFD_IsEnableHndl(self) != 1) {
                MWSFSVM_Error("E1122641 mwPlySetLpFlg: handle is invalid.");
            } else {
                TraceCb* cb = gpMwPlyTraceCb;
                if (cb != NULL) {
                    sTraceSetSeamlessLp.self = (u32)self;
                    sTraceSetSeamlessLp.arg = (u32)&lpFlag2;
                    cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x04);
                }
                LSC_SetLpFlg(self->field_0x64, lpFlag2);
                cb = gpMwPlyTraceCb;
                if (cb != NULL) {
                    cb->vtable->trace(cb, &sTraceSetSeamlessLp.field_0x6c);
                }
            }
        }
        if (MWSFD_IsEnableHndl(self) != 1) {
            MWSFSVM_Error("E1122635 mwPlyReleaseSeamless: handle is invalid.");
        } else {
            {
                TraceCb* cb = gpMwPlyTraceCb;
                if (cb != NULL) {
                    sTraceReleaseSeamless.self = (u32)self;
                    cb->vtable->trace(cb, &sTraceReleaseSeamless.field_0x04);
                }
            }
            if (MWSFD_IsEnableHndl(self) != 1) {
                MWSFSVM_Error("E1122642 mwPlyLinkStm: handle is invalid.");
            } else {
                if (self->field_0x90 == 1) {
                    self->field_0x91 = 1;
                }
                self->field_0x90 = 0;
            }
            {
                TraceCb* cb = gpMwPlyTraceCb;
                if (cb != NULL) {
                    cb->vtable->trace(cb, &sTraceReleaseSeamless.field_0x6c);
                }
            }
        }
        self->field_0x64c = 4;
        {
            TraceCb* cb = gpMwPlyTraceCb;
            if (cb != NULL) {
                cb->vtable->trace(cb, &sTraceReleaseLp.field_0x6c);
            }
        }
    }
    self->field_0x64c = 3;
}
