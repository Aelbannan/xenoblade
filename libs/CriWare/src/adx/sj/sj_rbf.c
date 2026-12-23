#include <harness_catalog.h>
#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/adx/sj/sj_crs.h"
#include "libs/CriWare/src/adx/std/cri_crw_std.h"

typedef struct {
    SJ_OBJ base;     /* +0x00 */
    u32 valid;         /* +0x04 */
    const void* uuid;  /* +0x08 */
    s32 put_avail;     /* +0x0C */
    s32 get_avail;     /* +0x10 */
    s32 get_pos;       /* +0x14 */
    s32 put_pos;       /* +0x18 */
    u8* pool_mem;      /* +0x1C */
    s32 buf_size;      /* +0x20 */
    s32 xtr_size;      /* +0x24 */
    s32 flow_cnt[2][2]; /* +0x28 */
    void (*err_func)(void* obj, s32 ec); /* +0x38 */
    void* err_arg;     /* +0x3C */
    void (*put_func)(void* obj, SJCK* ck); /* +0x40 */
    void* put_arg;     /* +0x44 */
} SJRBF; /* size 0x48 */

void SJRBF_Destroy(SJ sj);
const void* SJRBF_GetUuid(SJ sj);
void SJRBF_EntryErrFunc(SJ sj, void (*func)(void* obj, s32 ec), void* obj);
void SJRBF_Reset(SJ sj);
s32 SJRBF_GetNumData(SJ sj, s32 id);
void SJRBF_GetChunk(SJ sj, s32 id, s32 nbyte, SJCK* ck);
void SJRBF_PutChunk(SJ sj, s32 id, SJCK* ck);
void SJRBF_UngetChunk(SJ sj, s32 id, SJCK* ck);
s32 SJRBF_IsGetChunk(SJ sj, s32 id, s32 nbyte, s32* rbyte);

const char sjrbf_uuid[0x10] = {
    0x3B, 0x9A, 0x9E, 0x81, 0x0D, 0xBB, 0x11, 0xD2, 0xA6, 0xBF, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00
};

SJ_IF sjrbf_vtbl = {
    { NULL, NULL, NULL },
    SJRBF_Destroy,
    SJRBF_GetUuid,
    SJRBF_Reset,
    SJRBF_GetChunk,
    SJRBF_UngetChunk,
    SJRBF_PutChunk,
    SJRBF_GetNumData,
    SJRBF_IsGetChunk,
    SJRBF_EntryErrFunc
};

u32 sjrbf_init_cnt[2];
SJRBF sjrbf_obj[0x100];

/* --- Internal forward declarations --- */
SJRBF* sjrbf_Create(u8* pool_mem, s32 buf_size, s32 xtr_size);
void  sjrbf_Reset(SJRBF* self);
void  sjrbf_GetChunk(SJRBF* self, s32 id, s32 size, SJCK* out);
void  sjrbf_PutChunk(SJRBF* self, s32 id, SJCK* chunk);
void  sjrbf_UngetChunk(SJRBF* self, s32 id, SJCK* chunk);
s32   sjrbf_IsGetChunk(SJRBF* self, s32 id, s32 size, s32* out);

/* The default error function */
void SJRBF_Error(void* obj, s32 ec) {
    SJERR_CallErr("SJRBF Error");
}

/* --- SJRBF_Init --- */
void SJRBF_Init(void) {
    SJCRS_Init();
    SJCRS_Lock();
    if (sjrbf_init_cnt[0] == 0) {
        memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
    }
    sjrbf_init_cnt[0]++;
    SJCRS_Unlock();
}

/* --- SJRBF_Finish --- */
void SJRBF_Finish(void) {
    SJCRS_Lock();
    if (--sjrbf_init_cnt[0] == 0) {
        memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
    }
    SJCRS_Unlock();
    SJCRS_Finish();
}

/* --- SJRBF_Create --- */
SJ SJRBF_Create(u8* pool_mem, s32 buf_size, s32 xtr_size) {
    SJ r;
    SJCRS_Lock();
    r = (SJ)sjrbf_Create(pool_mem, buf_size, xtr_size);
    SJCRS_Unlock();
    return r;
}

/* --- sjrbf_Create (internal) --- */
SJRBF* sjrbf_Create(u8* pool_mem, s32 buf_size, s32 xtr_size) {
    s32 i;
    SJRBF* r;

    for (i = 0; i < 0x100; i++) {
        if (sjrbf_obj[i].valid == 0) break;
    }
    if (i == 0x100) {
        r = NULL;
    } else {
        SJRBF* self = &sjrbf_obj[i];
        self->valid = 1;
        self->base.vtbl = &sjrbf_vtbl;
        self->pool_mem = pool_mem;
        self->buf_size = buf_size;
        self->xtr_size = xtr_size;
        self->uuid = sjrbf_uuid;
        self->err_func = SJRBF_Error;
        self->err_arg = self;
        self->put_func = NULL;
        self->put_arg = NULL;
        sjrbf_Reset(self);
        r = self;
    }
    return r;
}

// name-guess: retail's string table keeps E2005120201..E2005120203 (NULL
// pointer / work area too short) between SJRBF_Error and SJRBF_Destroy's
// codes, with no linked reference. This work-area creation check was
// dead-stripped from the game link; its literals remain in this TU.
SJ SJRBF_CreateEx(u8* work, s32 work_size, s32 buf_size, s32 xtr_size) {
    char buf[64];
    if (work == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2005120201");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return NULL;
    }
    if (work_size < buf_size + xtr_size) {
        const char* suffix = " : Work area size is too short.";
        CRICRW_Strcpy(buf, 0x40, "E2005120202");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return NULL;
    }
    if (buf_size == 0) {
        const char* suffix = " : Work area size is too short.";
        CRICRW_Strcpy(buf, 0x40, "E2005120203");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return NULL;
    }
    return SJRBF_Create(work, buf_size, xtr_size);
}

/* --- SJRBF_Destroy --- */
void SJRBF_Destroy(SJ sj) {
    SJRBF* self = (SJRBF*)sj;
    char buf2[64];
    char buf1[64];
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090201");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090202");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        memset(self, 0, sizeof(*self));
        self->valid = 0;
    }
    SJCRS_Unlock();
}

/* --- SJRBF_GetUuid --- */
const void* SJRBF_GetUuid(SJ sj) {
    SJRBF* self = (SJRBF*)sj;
    char buf2[64];
    char buf1[64];
    const void* r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090203");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = NULL;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090204");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = NULL;
    } else {
        r = self->uuid;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJRBF_EntryErrFunc --- */
void SJRBF_EntryErrFunc(SJ sj, void (*func)(void* obj, s32 ec), void* obj) {
    SJRBF* self = (SJRBF*)sj;
    char buf2[64];
    char buf1[64];
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090205");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090206");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        self->err_func = func;
        self->err_arg = obj;
    }
    SJCRS_Unlock();
}

// name-guess: retail's string table keeps E2006120701/E2006120702 between
// SJRBF_EntryErrFunc and SJRBF_Reset's codes, with no linked reference (JP
// strips it too). The put_func/put_arg pair at +0x40 is the only callback
// with no setter; this registration call was dead-stripped from the game.
void SJRBF_EntryPutFunc(SJ sj, void (*func)(void* obj, SJCK* ck), void* obj) {
    SJRBF* self = (SJRBF*)sj;
    char buf[64];
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2006120701");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return;
    }
    if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2006120702");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return;
    }
    self->put_func = func;
    self->put_arg = obj;
}

/* --- SJRBF_Reset --- */
void SJRBF_Reset(SJ sj) {
    SJCRS_Lock();
    sjrbf_Reset((SJRBF*)sj);
    SJCRS_Unlock();
}

/* --- sjrbf_Reset (internal) --- */
void sjrbf_Reset(SJRBF* self) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090207");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090208");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else {
        self->put_avail = 0;
        self->get_avail = self->buf_size;
        self->get_pos = 0;
        self->put_pos = 0;
        self->flow_cnt[0][0] = 0;
        self->flow_cnt[0][1] = 0;
        self->flow_cnt[1][0] = 0;
        self->flow_cnt[1][1] = 0;
    }
}

/* --- SJRBF_GetNumData --- */
s32 SJRBF_GetNumData(SJ sj, s32 id) {
    SJRBF* self = (SJRBF*)sj;
    char buf2[64];
    char buf1[64];
    s32 r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090209");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090210");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else if (id == 1) {
        r = self->put_avail;
    } else if (id == 0) {
        r = self->get_avail;
    } else {
        if (self->err_func) self->err_func(self->err_arg, -3);
        r = 0;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJRBF_GetChunk --- */
void SJRBF_GetChunk(SJ sj, s32 id, s32 size, SJCK* out) {
    SJCRS_Lock();
    sjrbf_GetChunk((SJRBF*)sj, id, size, out);
    SJCRS_Unlock();
}

/* --- sjrbf_GetChunk (internal) --- */
void sjrbf_GetChunk(SJRBF* self, s32 id, s32 size, SJCK* out) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090211");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090212");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->buf_size == 0) {
        char buf[64];
        const char* suffix = " : Illegal buffer size.";
        CRICRW_Strcpy(buf, 0x40, "E2004090219");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (id == 0) {
        s32 get_avail = self->get_avail;
        s32 avail = self->xtr_size + (self->buf_size - self->get_pos);
        if (get_avail < avail) avail = get_avail;
        out->len = avail;
        if (avail < size) size = avail;
        out->len = size;
        out->data = self->pool_mem + self->get_pos;
        {
            s32 new_pos = self->get_pos + size;
            self->get_pos = new_pos % self->buf_size;
        }
        self->get_avail -= out->len;
        self->flow_cnt[0][0] += out->len;
    } else if (id == 1) {
        s32 put_avail = self->put_avail;
        s32 avail = self->xtr_size + (self->buf_size - self->put_pos);
        if (put_avail < avail) avail = put_avail;
        out->len = avail;
        if (avail < size) size = avail;
        out->len = size;
        out->data = self->pool_mem + self->put_pos;
        {
            s32 new_pos = self->put_pos + size;
            self->put_pos = new_pos % self->buf_size;
        }
        self->put_avail -= out->len;
        self->flow_cnt[1][0] += out->len;
    } else {
        out->len = 0;
        out->data = NULL;
        if (self->err_func) self->err_func(self->err_arg, -3);
    }
}

/* --- SJRBF_PutChunk --- */
void SJRBF_PutChunk(SJ sj, s32 id, SJCK* chunk) {
    SJCRS_Lock();
    sjrbf_PutChunk((SJRBF*)sj, id, chunk);
    SJCRS_Unlock();
}

/* --- sjrbf_PutChunk (internal) --- */
void sjrbf_PutChunk(SJRBF* self, s32 id, SJCK* chunk) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090213");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090214");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (chunk->len > 0 && chunk->data != NULL) goto body;
    goto exit;
exit:
    return;
body:
    if (id == 1) {
        if (self->put_func) self->put_func(self->put_arg, chunk);
        {
            u8* pool = self->pool_mem;
            u8* src = chunk->data;
            s32 offset = src - pool;
            if (offset < self->xtr_size) {
                u8* dst = pool + offset + self->buf_size;
                s32 copy_len = self->xtr_size - offset;
                if (chunk->len < copy_len) copy_len = chunk->len;
                memcpy(dst, src, copy_len);
            }
        }
        {
            u8* pool = self->pool_mem;
            s32 end_offset = chunk->len + (chunk->data - pool);
            if (end_offset > self->buf_size) {
                s32 copy_len = end_offset - self->buf_size;
                if (chunk->len < copy_len) copy_len = chunk->len;
                memcpy(pool, pool + (end_offset - copy_len), copy_len);
            }
        }
        self->put_avail += chunk->len;
        self->flow_cnt[1][1] += chunk->len;
        return;
    }
    if (id == 0) {
        self->get_avail += chunk->len;
        self->flow_cnt[0][1] += chunk->len;
        return;
    }
    chunk->len = 0;
    chunk->data = NULL;
    if (self->err_func) self->err_func(self->err_arg, -3);
end:
    return;
}

/* --- SJRBF_UngetChunk --- */
void SJRBF_UngetChunk(SJ sj, s32 id, SJCK* chunk) {
    SJCRS_Lock();
    sjrbf_UngetChunk((SJRBF*)sj, id, chunk);
    SJCRS_Unlock();
}

/* --- sjrbf_UngetChunk (internal) --- */
void sjrbf_UngetChunk(SJRBF* self, s32 id, SJCK* chunk) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090215");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090216");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (self->buf_size == 0) {
        char buf[64];
        const char* suffix = " : Illegal buffer size.";
        CRICRW_Strcpy(buf, 0x40, "E2004090220");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (chunk->len > 0 && chunk->data != NULL) goto body;
    goto exit;
exit:
    return;
body:
    if (id == 0) {
        s32 new_pos = (self->get_pos + self->buf_size - chunk->len) % self->buf_size;
        s32 expected = (chunk->data - self->pool_mem) % self->buf_size;
        if (new_pos == expected) {
            self->get_pos = new_pos;
            self->get_avail += chunk->len;
        } else {
            if (self->err_func) self->err_func(self->err_arg, -3);
        }
        self->flow_cnt[0][0] -= chunk->len;
        return;
    }
    if (id == 1) {
        s32 new_pos = (self->put_pos + self->buf_size - chunk->len) % self->buf_size;
        s32 expected = (chunk->data - self->pool_mem) % self->buf_size;
        if (new_pos == expected) {
            self->put_pos = new_pos;
            self->put_avail += chunk->len;
        } else {
            if (self->err_func) self->err_func(self->err_arg, -3);
        }
        self->flow_cnt[1][0] -= chunk->len;
        return;
    }
    chunk->len = 0;
    chunk->data = NULL;
    if (self->err_func) self->err_func(self->err_arg, -3);
end:
    return;
}

/* --- SJRBF_IsGetChunk --- */
s32 SJRBF_IsGetChunk(SJ sj, s32 id, s32 size, s32* out) {
    s32 r;
    SJCRS_Lock();
    r = sjrbf_IsGetChunk((SJRBF*)sj, id, size, out);
    SJCRS_Unlock();
    return r;
}

/* --- sjrbf_IsGetChunk (internal) --- */
s32 sjrbf_IsGetChunk(SJRBF* self, s32 id, s32 size, s32* out) {
    s32 result;
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090217");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090218");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if (id == 0) {
        s32 get_avail = self->get_avail;
        s32 avail = self->xtr_size + (self->buf_size - self->get_pos);
        if (get_avail < avail) avail = get_avail;
        result = size;
        if (avail < size) result = avail;
    } else if (id == 1) {
        s32 put_avail = self->put_avail;
        s32 avail = self->xtr_size + (self->buf_size - self->put_pos);
        if (put_avail < avail) avail = put_avail;
        result = size;
        if (avail < size) result = avail;
    } else {
        result = 0;
        if (self->err_func) self->err_func(self->err_arg, -3);
    }
    *out = result;
    return result == size;
}

/* --- SJRBF_GetBufPtr --- */
u8* SJRBF_GetBufPtr(SJ sj) {
    SJRBF* self = (SJRBF*)sj;
    char buf2[64];
    char buf1[64];
    u8* r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090221");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = NULL;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090222");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = NULL;
    } else {
        r = self->pool_mem;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJRBF_GetBufSize --- */
s32 SJRBF_GetBufSize(SJ sj) {
    SJRBF* self = (SJRBF*)sj;
    char buf2[64];
    char buf1[64];
    s32 r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090223");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090224");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else {
        r = self->buf_size;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJRBF_GetXtrSize --- */
s32 SJRBF_GetXtrSize(SJ sj) {
    SJRBF* self = (SJRBF*)sj;
    char buf2[64];
    char buf1[64];
    s32 r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090225");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090226");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else {
        r = self->xtr_size;
    }
    SJCRS_Unlock();
    return r;
}

// name-guess: retail's string table keeps E2004090227/E2004090228 between
// SJRBF_GetXtrSize and SJRBF_GetFlowCnt's codes, with no linked reference.
// This flow-counter reset was dead-stripped from the game link.
void SJRBF_ResetFlowCnt(SJ sj) {
    SJRBF* self = (SJRBF*)sj;
    char buf[64];
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090227");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return;
    }
    if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090228");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return;
    }
    memset(self->flow_cnt, 0, sizeof(self->flow_cnt));
}

/* --- SJRBF_GetFlowCnt --- */
s32 SJRBF_GetFlowCnt(SJ sj, s32 a, s32 b) {
    SJRBF* self = (SJRBF*)sj;
    char buf2[64];
    char buf1[64];
    s32 r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090229");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090230");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else {
        r = self->flow_cnt[a][b];
    }
    SJCRS_Unlock();
    return r;
}
