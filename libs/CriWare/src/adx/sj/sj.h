#ifndef CRIWARE_SJ_H
#define CRIWARE_SJ_H

#include <types.h>

/* Stream joint (SJ): the byte queue every CRI library passes data through.
 * The slot order is the one of the sjrbf_vtbl / sjmem_vtbl / sjuni_vtbl tables. */

/* One contiguous piece of a stream joint's buffer. */
typedef struct SJCK {
    u8* data;              /* 0x00 */
    s32 len;               /* 0x04 */
} SJCK;                    /* 0x08 */

typedef struct SJ_OBJ* SJ;

typedef struct SJ_IF {
    void* field_0x00[3];   /* 0x00 always NULL */
    void (*Destroy)(SJ sj);                                     /* 0x0c */
    const void* (*GetUuid)(SJ sj);                              /* 0x10 */
    void (*Reset)(SJ sj);                                       /* 0x14 */
    void (*GetChunk)(SJ sj, s32 id, s32 nbyte, SJCK* ck);       /* 0x18 */
    void (*UngetChunk)(SJ sj, s32 id, SJCK* ck);                /* 0x1c */
    void (*PutChunk)(SJ sj, s32 id, SJCK* ck);                  /* 0x20 */
    s32 (*GetNumData)(SJ sj, s32 id);                           /* 0x24 */
    s32 (*IsGetChunk)(SJ sj, s32 id, s32 nbyte, s32* rbyte);    /* 0x28 */
    void (*EntryErrFunc)(SJ sj, void (*func)(void* obj, s32 ec), void* obj); /* 0x2c */
} SJ_IF;                   /* 0x30 */

typedef struct SJ_OBJ {
    const SJ_IF* vtbl;     /* 0x00 */
} SJ_OBJ;

/* The two lines of a stream joint: free space and data. */
#define SJ_FREE 0
#define SJ_DATA 1

/* sj_rbf.c, sj_mem.c, sj_uni.c */
void SJRBF_Init(void);
void SJRBF_Finish(void);
void SJMEM_Init(void);
void SJMEM_Finish(void);
void SJUNI_Init(void);
void SJUNI_Finish(void);
SJ SJRBF_Create(u8* buf, s32 size, s32 extra);
SJ SJMEM_Create(u8* buf, s32 size);
SJ SJUNI_Create(s32 mode, u8* work, s32 size);
u8* SJRBF_GetBufPtr(SJ sj);
s32 SJRBF_GetBufSize(SJ sj);
s32 SJRBF_GetXtrSize(SJ sj); /* bytes behind the buffer that repeat its start */
s32 SJMEM_GetBufSize(SJ sj);
s32 SJUNI_GetNumChunk(SJ sj, s32 id);

/* sj_err.c */
void SJERR_CallErr(const char* msg);

/* sj_utl.c */
void SJ_SplitChunk(SJCK* ck, s32 size, SJCK* ck1, SJCK* ck2);
u8* SJ_SearchTag(SJCK* ck, const char* tag, const char* endTag, SJCK* out);

#endif
