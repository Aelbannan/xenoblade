#ifndef CRIWARE_ADXF_H
#define CRIWARE_ADXF_H

#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/adx/adxt/adx_stmc.h"

/* ADXF: files and AFS archives ("partitions") on top of ADXSTM */

#define ADXF_MAX_HN 16
#define ADXF_MAX_PT 256
#define ADXF_MAX_LOG 16
#define ADXF_SCT_SIZE 0x800
#define ADXF_NSCT_ALL 0xFFFFF      /* size not known yet */

/* ADXF.stat and adxf_ldptnw_last_stat */
#define ADXF_STAT_STOP 1
#define ADXF_STAT_READING 2
#define ADXF_STAT_READEND 3
#define ADXF_STAT_ERROR 4

/* One open file */
typedef struct ADXF {
    s8 used;               /* 0x00 */
    s8 stat;               /* 0x01 ADXF_STAT_* */
    s8 sjFlg;              /* 0x02 sj belongs to the caller; the retail code only stores 0 */
    s8 stopReq;            /* 0x03 becomes STOP once stm has stopped */
    ADXSTM* stm;           /* 0x04 */
    SJ sj;                 /* 0x08 ring over the caller's buffer while reading */
    s32 fnsct;             /* 0x0C size of the file, ADXF_NSCT_ALL = ask stm */
    s32 pos;               /* 0x10 */
    s32 rdPos;             /* 0x14 absolute position the last read began at */
    s32 reqSct;            /* 0x18 sectors asked for ... */
    s32 rdSct;             /* 0x1C ... and read */
    u8* buf;               /* 0x20 */
    s32 bufSize;           /* 0x24 */
    s32 reqRdSct;          /* 0x28 sectors read at once */
    s32 ofst;              /* 0x2C sector the file begins at, in an archive */
    void* dir;             /* 0x30 */
} ADXF;                    /* 0x34 */

/* An archive.  The sizes of its files follow, in one of two forms. */
typedef struct ADXF_PTINFO {
    u32 field_0x00;        /* 0x00 */
    s32 size;              /* 0x04 bytes of this structure in use */
    s32 nfile;             /* 0x08 0 until the first part of the header has been read */
    u16 nentry;            /* 0x0C */
    s8 field_0x0e;         /* 0x0E */
    s8 type;               /* 0x0F 1: sizes in bytes, else in sectors */
    char fname[0x100];     /* 0x10 */
    void* dir;             /* 0x110 */
    s32 ofst;              /* 0x114 sector the archive begins at */
    union {
        struct {
            s32 top;       /* 0x118 where the first file begins */
            s32 size[1];   /* 0x11C */
        } byte;
        struct {
            u16 top;       /* 0x118 */
            u16 size[1];   /* 0x11A */
        } sct;
    } tbl;
} ADXF_PTINFO;             /* 0x120 with one file */

/* Log of the last calls */
typedef struct ADXF_LOG {
    s8 cmd;                /* 0x00 ADXF_CMD_* */
    s8 end;                /* 0x01 0 = entering, 1 = leaving */
    u16 cnt;               /* 0x02 calls of this function so far */
    const void* obj;       /* 0x04 handle or name; number of the archive for OPENAFS */
    s32 prm1;              /* 0x08 */
    s32 prm2;              /* 0x0C */
} ADXF_LOG;                /* 0x10 */

#define ADXF_CMD_OPEN 1
#define ADXF_CMD_OPENAFS 2
#define ADXF_CMD_CLOSE 3
#define ADXF_CMD_READ 4
#define ADXF_CMD_STOP 5
#define ADXF_CMD_SEEK 6

#define ADXF_SEEK_SET 0
#define ADXF_SEEK_CUR 1
#define ADXF_SEEK_END 2

/* adx_fini.c */
extern ADXF adxf_obj[ADXF_MAX_HN];
extern ADXF_PTINFO* adxf_ptinfo[ADXF_MAX_PT];
extern ADXF_LOG adxf_cmd_hstry[ADXF_MAX_LOG];
extern u16 adxf_cmd_ncall[16];        /* calls of every function */
extern s32 adxf_hstry_no;            /* next entry of the log */
extern s32 adxf_ocbi_fg;         /* 1 = throw the cache away after reading */
extern s32 adxf_flno;          /* files of the archive found so far */
extern ADXF* adxf_ldptnw_hn;           /* archive being loaded ... */
extern s32 adxf_ldptnw_ptid;             /* ... its number, -1 = none */
extern s32 adxf_ldptnw_last_stat;           /* ... and state */
void ADXF_Init(void);
void ADXF_Finish(void);

/* adx_fs.c */
s32 ADXF_LoadPartitionNw(s32 ptid, const char* fname, void* dir, ADXF_PTINFO* ptinfo);
s32 ADXF_GetPtStat(s32 ptid);
ADXF* ADXF_OpenNw(const char* fname, void* dir);
s32 ADXF_IsOpened(ADXF* adxf);
void ADXF_Close(ADXF* adxf);
void ADXF_CloseAll(void);
s32 ADXF_ReadNw(ADXF* adxf, s32 nsct, void* buf);
s32 ADXF_Stop(ADXF* adxf);
void ADXF_ExecServer(void);
s32 ADXF_Seek(ADXF* adxf, s32 pos, s32 type);
s32 ADXF_GetFsizeSct(ADXF* adxf);
s32 ADXF_GetFsizeByte(ADXF* adxf);
s32 ADXF_GetNumReqSct(ADXF* adxf); /* the state in spite of the name */
s32 ADXF_GetFnameRangeEx(s32 ptid, s32 flid, char* fname, void** dir, s32* ofst, s32* nsct);
char* ADXF_GetFnameFromPt(s32 ptid);

#endif
