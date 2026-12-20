#include <harness_catalog.h>

const char sjrbf_uuid[0x10] = {
    0x3B, 0x9A, 0x9E, 0x81, 0x0D, 0xBB, 0x11, 0xD2, 0xA6, 0xBF, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00
};

extern void SJRBF_Destroy();
extern const void *SJRBF_GetUuid();
extern void SJRBF_Reset();
extern int SJRBF_GetChunk();
extern int SJRBF_UngetChunk();
extern int SJRBF_PutChunk();
extern int SJRBF_GetNumData();
extern int SJRBF_IsGetChunk();
extern void SJRBF_EntryErrFunc();

__attribute__((aligned(8))) void *sjrbf_vtbl[12] = {
    0, 0, 0,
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
u8 sjrbf_obj[0x4800];

extern void SJCRS_Init(void);
extern void SJCRS_Finish(void);
extern void SJCRS_Lock(void);
extern void SJCRS_Unlock(void);
extern void SJERR_CallErr(const char *msg);
extern void CRICRW_Strcpy(char *dst, int maxlen, const char *src);
extern void CRICRW_Strcat(char *dst, int maxlen, const char *src);
extern void SJRBF_Error(void);

typedef struct {
    void *vtable;      /* +0x00 */
    u32 valid;         /* +0x04 */
    const void *uuid;  /* +0x08 */
    u32 put_avail;     /* +0x0C */
    u32 get_avail;     /* +0x10 */
    u32 get_pos;       /* +0x14 */
    u32 put_pos;       /* +0x18 */
    u8 *pool_mem;      /* +0x1C */
    u32 buf_size;      /* +0x20 */
    u32 xtr_size;      /* +0x24 */
    u32 flow_cnt[4];   /* +0x28 */
    void (*err_func)(void *, int); /* +0x38 */
    void *err_arg;     /* +0x3C */
    void (*put_func)(void *, void *); /* +0x40 */
    void *put_arg;     /* +0x44 */
} SJRBF; /* size 0x48 */

typedef struct {
    unsigned char *ptr;
    int size;
} SJ_CHUNK;

/* --- Internal forward declarations --- */
void *sjrbf_Create(void *pool_mem, u32 buf_size, u32 xtr_size);
void  sjrbf_Reset(SJRBF *self);
void  sjrbf_GetChunk(SJRBF *self, int mode, int size, SJ_CHUNK *out);
void  sjrbf_PutChunk(SJRBF *self, int mode, SJ_CHUNK *chunk);
void  sjrbf_UngetChunk(SJRBF *self, int mode, SJ_CHUNK *chunk);
int   sjrbf_IsGetChunk(SJRBF *self, int mode, int size, int *out);

/* --- SJRBF_Error --- */
void SJRBF_Error(void) {
    SJERR_CallErr("SJRBF Error");
}

/* --- SJRBF_Init --- */
void SJRBF_Init(void) {
    SJCRS_Init();
    SJCRS_Lock();
    if (sjrbf_init_cnt[0] == 0) {
        memset(sjrbf_obj, 0, 0x4800);
    }
    sjrbf_init_cnt[0]++;
    SJCRS_Unlock();
}

/* --- SJRBF_Finish --- */
void SJRBF_Finish(void) {
    SJCRS_Lock();
    if (--sjrbf_init_cnt[0] == 0) {
        memset(sjrbf_obj, 0, 0x4800);
    }
    SJCRS_Unlock();
    SJCRS_Finish();
}

/* --- SJRBF_Create --- */
void *SJRBF_Create(void *pool_mem, u32 buf_size, u32 xtr_size) {
    void *r;
    SJCRS_Lock();
    r = sjrbf_Create(pool_mem, buf_size, xtr_size);
    SJCRS_Unlock();
    return r;
}

/* --- sjrbf_Create (internal) --- */
void *sjrbf_Create(void *pool_mem, u32 buf_size, u32 xtr_size) {
    int i;
    void *r;

    for (i = 0; i < 0x100; i++) {
        if (((SJRBF *)sjrbf_obj)[i].valid == 0) break;
    }
    if (i == 0x100) {
        r = NULL;
    } else {
        SJRBF *self = &((SJRBF *)sjrbf_obj)[i];
        self->valid = 1;
        self->vtable = sjrbf_vtbl;
        self->pool_mem = (u8 *)pool_mem;
        self->buf_size = buf_size;
        self->xtr_size = xtr_size;
        self->uuid = sjrbf_uuid;
        self->err_func = (void (*)(void *, int))SJRBF_Error;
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
void *SJRBF_CreateEx(void *work, int work_size, u32 buf_size, u32 xtr_size) {
    char buf[64];
    if (work == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2005120201");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return NULL;
    }
    if ((u32)work_size < buf_size + xtr_size) {
        const char *suffix = " : Work area size is too short.";
        CRICRW_Strcpy(buf, 0x40, "E2005120202");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return NULL;
    }
    if (buf_size == 0) {
        const char *suffix = " : Work area size is too short.";
        CRICRW_Strcpy(buf, 0x40, "E2005120203");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return NULL;
    }
    return SJRBF_Create(work, buf_size, xtr_size);
}

/* --- SJRBF_Destroy --- */
void SJRBF_Destroy(void *self_ptr) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf2[64];
    char buf1[64];
    SJCRS_Lock();
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090201");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090202");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        memset(self, 0, 0x48);
        self->valid = 0;
    }
    SJCRS_Unlock();
}

/* --- SJRBF_GetUuid --- */
const void *SJRBF_GetUuid(void *self_ptr) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf2[64];
    char buf1[64];
    const void *r;
    SJCRS_Lock();
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090203");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = NULL;
    } else if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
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
void SJRBF_EntryErrFunc(void *self_ptr, void *cbfunc, void *cbarg) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf2[64];
    char buf1[64];
    SJCRS_Lock();
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090205");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090206");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        self->err_func = (void (*)(void *, int))cbfunc;
        self->err_arg = cbarg;
    }
    SJCRS_Unlock();
}

// name-guess: retail's string table keeps E2006120701/E2006120702 between
// SJRBF_EntryErrFunc and SJRBF_Reset's codes, with no linked reference (JP
// strips it too). The put_func/put_arg pair at +0x40 is the only callback
// with no setter; this registration call was dead-stripped from the game.
void SJRBF_EntryPutFunc(void *self_ptr, void *cbfunc, void *cbarg) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf[64];
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2006120701");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return;
    }
    if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2006120702");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return;
    }
    self->put_func = (void (*)(void *, void *))cbfunc;
    self->put_arg = cbarg;
}

/* --- SJRBF_Reset --- */
void SJRBF_Reset(void *self) {
    SJCRS_Lock();
    sjrbf_Reset((SJRBF *)self);
    SJCRS_Unlock();
}

/* --- sjrbf_Reset (internal) --- */
void sjrbf_Reset(SJRBF *self) {
    if (self == NULL) {
        char buf[64];
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090207");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->valid == 0) {
        char buf[64];
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090208");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else {
        self->put_avail = 0;
        self->get_avail = self->buf_size;
        self->get_pos = 0;
        self->put_pos = 0;
        self->flow_cnt[0] = 0;
        self->flow_cnt[1] = 0;
        self->flow_cnt[2] = 0;
        self->flow_cnt[3] = 0;
    }
}

/* --- SJRBF_GetNumData --- */
int SJRBF_GetNumData(void *self_ptr, int mode) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf2[64];
    char buf1[64];
    int r;
    SJCRS_Lock();
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090209");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090210");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else if (mode == 1) {
        r = self->put_avail;
    } else if (mode == 0) {
        r = self->get_avail;
    } else {
        if (self->err_func) self->err_func(self->err_arg, -3);
        r = 0;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJRBF_GetChunk --- */
int SJRBF_GetChunk(void *self, int mode, int size, SJ_CHUNK *out) {
    SJCRS_Lock();
    sjrbf_GetChunk((SJRBF *)self, mode, size, out);
    SJCRS_Unlock();
}

/* --- sjrbf_GetChunk (internal) --- */
void sjrbf_GetChunk(SJRBF *self, int mode, int size, SJ_CHUNK *out) {
    if (self == NULL) {
        char buf[64];
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090211");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->valid == 0) {
        char buf[64];
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090212");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->buf_size == 0) {
        char buf[64];
        const char *suffix = " : Illegal buffer size.";
        CRICRW_Strcpy(buf, 0x40, "E2004090219");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (mode == 0) {
        int get_avail = self->get_avail;
        int avail = self->xtr_size + (self->buf_size - self->get_pos);
        if (get_avail < avail) avail = get_avail;
        out->size = avail;
        if (avail < size) size = avail;
        out->size = size;
        out->ptr = self->pool_mem + self->get_pos;
        {
            int new_pos = self->get_pos + size;
            self->get_pos = new_pos % (int)self->buf_size;
        }
        self->get_avail -= out->size;
        self->flow_cnt[0] += out->size;
    } else if (mode == 1) {
        int put_avail = self->put_avail;
        int avail = self->xtr_size + (self->buf_size - self->put_pos);
        if (put_avail < avail) avail = put_avail;
        out->size = avail;
        if (avail < size) size = avail;
        out->size = size;
        out->ptr = self->pool_mem + self->put_pos;
        {
            int new_pos = self->put_pos + size;
            self->put_pos = new_pos % (int)self->buf_size;
        }
        self->put_avail -= out->size;
        self->flow_cnt[2] += out->size;
    } else {
        out->size = 0;
        out->ptr = NULL;
        if (self->err_func) self->err_func(self->err_arg, -3);
    }
}

/* --- SJRBF_PutChunk --- */
int SJRBF_PutChunk(void *self, int mode, SJ_CHUNK *chunk) {
    SJCRS_Lock();
    sjrbf_PutChunk((SJRBF *)self, mode, chunk);
    SJCRS_Unlock();
}

/* --- sjrbf_PutChunk (internal) --- */
void sjrbf_PutChunk(SJRBF *self, int mode, SJ_CHUNK *chunk) {
    if (self == NULL) {
        char buf[64];
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090213");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (self->valid == 0) {
        char buf[64];
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090214");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (chunk->size > 0 && chunk->ptr != NULL) goto body;
    goto exit;
exit:
    return;
body:
    if (mode == 1) {
        if (self->put_func) self->put_func(self->put_arg, chunk);
        {
            unsigned char *pool = self->pool_mem;
            unsigned char *src = chunk->ptr;
            int offset = src - pool;
            if (offset < (int)self->xtr_size) {
                unsigned char *dst = pool + offset + self->buf_size;
                int copy_len = self->xtr_size - offset;
                if (chunk->size < copy_len) copy_len = chunk->size;
                memcpy(dst, src, copy_len);
            }
        }
        {
            unsigned char *pool = self->pool_mem;
            int end_offset = chunk->size + (chunk->ptr - pool);
            if (end_offset > (int)self->buf_size) {
                int copy_len = end_offset - self->buf_size;
                if (chunk->size < copy_len) copy_len = chunk->size;
                memcpy(pool, pool + (end_offset - copy_len), copy_len);
            }
        }
        self->put_avail += chunk->size;
        self->flow_cnt[3] += chunk->size;
        return;
    }
    if (mode == 0) {
        self->get_avail += chunk->size;
        self->flow_cnt[1] += chunk->size;
        return;
    }
    chunk->size = 0;
    chunk->ptr = NULL;
    if (self->err_func) self->err_func(self->err_arg, -3);
end:
    return;
}

/* --- SJRBF_UngetChunk --- */
int SJRBF_UngetChunk(void *self, int mode, SJ_CHUNK *chunk) {
    SJCRS_Lock();
    sjrbf_UngetChunk((SJRBF *)self, mode, chunk);
    SJCRS_Unlock();
}

/* --- sjrbf_UngetChunk (internal) --- */
void sjrbf_UngetChunk(SJRBF *self, int mode, SJ_CHUNK *chunk) {
    if (self == NULL) {
        char buf[64];
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090215");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (self->valid == 0) {
        char buf[64];
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090216");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (self->buf_size == 0) {
        char buf[64];
        const char *suffix = " : Illegal buffer size.";
        CRICRW_Strcpy(buf, 0x40, "E2004090220");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (chunk->size > 0 && chunk->ptr != NULL) goto body;
    goto exit;
exit:
    return;
body:
    if (mode == 0) {
        int new_pos = (int)(self->get_pos + self->buf_size - chunk->size) % (int)self->buf_size;
        int expected = (int)(chunk->ptr - self->pool_mem) % (int)self->buf_size;
        if (new_pos == expected) {
            self->get_pos = new_pos;
            self->get_avail += chunk->size;
        } else {
            if (self->err_func) self->err_func(self->err_arg, -3);
        }
        self->flow_cnt[0] -= chunk->size;
        return;
    }
    if (mode == 1) {
        int new_pos = (int)(self->put_pos + self->buf_size - chunk->size) % (int)self->buf_size;
        int expected = (int)(chunk->ptr - self->pool_mem) % (int)self->buf_size;
        if (new_pos == expected) {
            self->put_pos = new_pos;
            self->put_avail += chunk->size;
        } else {
            if (self->err_func) self->err_func(self->err_arg, -3);
        }
        self->flow_cnt[2] -= chunk->size;
        return;
    }
    chunk->size = 0;
    chunk->ptr = NULL;
    if (self->err_func) self->err_func(self->err_arg, -3);
end:
    return;
}

/* --- SJRBF_IsGetChunk --- */
int SJRBF_IsGetChunk(void *self, int mode, int size, int *out) {
    int r;
    SJCRS_Lock();
    r = sjrbf_IsGetChunk((SJRBF *)self, mode, size, out);
    SJCRS_Unlock();
    return r;
}

/* --- sjrbf_IsGetChunk (internal) --- */
int sjrbf_IsGetChunk(SJRBF *self, int mode, int size, int *out) {
    int result;
    if (self == NULL) {
        char buf[64];
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090217");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if (self->valid == 0) {
        char buf[64];
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090218");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if (mode == 0) {
        int get_avail = self->get_avail;
        int avail = self->xtr_size + (self->buf_size - self->get_pos);
        if (get_avail < avail) avail = get_avail;
        result = size;
        if (avail < size) result = avail;
    } else if (mode == 1) {
        int put_avail = self->put_avail;
        int avail = self->xtr_size + (self->buf_size - self->put_pos);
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
void *SJRBF_GetBufPtr(void *self_ptr) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf2[64];
    char buf1[64];
    void *r;
    SJCRS_Lock();
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090221");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = NULL;
    } else if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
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
int SJRBF_GetBufSize(void *self_ptr) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf2[64];
    char buf1[64];
    int r;
    SJCRS_Lock();
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090223");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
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
int SJRBF_GetXtrSize(void *self_ptr) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf2[64];
    char buf1[64];
    int r;
    SJCRS_Lock();
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090225");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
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
void SJRBF_ResetFlowCnt(void *self_ptr) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf[64];
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090227");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return;
    }
    if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090228");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return;
    }
    memset(self->flow_cnt, 0, sizeof(self->flow_cnt));
}

/* --- SJRBF_GetFlowCnt --- */
int SJRBF_GetFlowCnt(void *self_ptr, int a, int b) {
    SJRBF *self = (SJRBF *)self_ptr;
    char buf2[64];
    char buf1[64];
    int r;
    SJCRS_Lock();
    if (self == NULL) {
        const char *suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090229");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char *suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090230");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else {
        int row = a * 8;
        r = *(int *)((char *)self->flow_cnt + row + b * 4);
    }
    SJCRS_Unlock();
    return r;
}
