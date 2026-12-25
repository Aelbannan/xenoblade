// zlib 1.2.3 (http://www.zlib.net), the part that inflates: zlib.h, zconf.h, inftrees.h,
// inflate.h and inffast.h in one file.

#include <harness_catalog.h>
#include <string.h>

typedef unsigned char Byte;
typedef unsigned int  uInt;
typedef unsigned long uLong;

typedef void* (*alloc_func)(void* opaque, uInt items, uInt size);
typedef void  (*free_func)(void* opaque, void* address);

#define ZLIB_VERSION "1.2.3"

#define Z_OK            0
#define Z_STREAM_END    1
#define Z_NEED_DICT     2
#define Z_ERRNO        (-1)
#define Z_STREAM_ERROR (-2)
#define Z_DATA_ERROR   (-3)
#define Z_MEM_ERROR    (-4)
#define Z_BUF_ERROR    (-5)
#define Z_VERSION_ERROR (-6)

#define Z_NO_FLUSH      0
#define Z_FINISH        4
#define Z_BLOCK         5

#define Z_DEFLATED      8

typedef struct {
    Byte op;    // 0x00 operation, extra bits, table bits
    Byte bits;  // 0x01 bits in this part of the code
    unsigned short val;  // 0x02 offset in table or code value
} code;          // sizeof = 4

struct inflate_state;

typedef struct z_stream_s {
    Byte* next_in;            // 0x00
    uInt   avail_in;           // 0x04
    uLong  total_in;           // 0x08
    Byte* next_out;           // 0x0C
    uInt   avail_out;          // 0x10
    uLong  total_out;          // 0x14
    char*    msg;                // 0x18
    inflate_state* state;      // 0x1C
    alloc_func zalloc;         // 0x20
    free_func  zfree;          // 0x24
    void*    opaque;             // 0x28
    int      data_type;          // 0x2C
    uLong  adler;              // 0x30
    uLong  reserved;           // 0x34
} z_stream;                      // sizeof = 0x38

typedef enum {
    HEAD, FLAGS, TIME, OS, EXLEN, EXTRA, NAME, COMMENT, HCRC,
    DICTID, DICT, TYPE, TYPEDO, STORED, COPY, TABLE, LENLENS, CODELENS,
    LEN, LENEXT, DIST, DISTEXT, MATCH, LIT, CHECK, LENGTH, DONE, BAD, MEM, SYNC
} inflate_mode;

#define ENOUGH 2048

struct inflate_state {
    inflate_mode mode;   // 0x00
    int   last;            // 0x04
    int   wrap;            // 0x08
    int   havedict;        // 0x0C
    int   flags;           // 0x10
    uInt dmax;           // 0x14
    uLong check;         // 0x18
    uLong total;         // 0x1C
    void* head;            // 0x20: gzip header, not used
    uInt wbits;          // 0x24
    uInt wsize;          // 0x28
    uInt whave;          // 0x2C
    uInt write;          // 0x30
    Byte* window;       // 0x34
    uLong hold;          // 0x38
    uInt bits;           // 0x3C
    uInt length;         // 0x40
    uInt offset;         // 0x44
    uInt extra;          // 0x48
    const code* lencode; // 0x4C
    const code* distcode;// 0x50
    uInt lenbits;        // 0x54
    uInt distbits;       // 0x58
    uInt ncode;          // 0x5C
    uInt nlen;           // 0x60
    uInt ndist;          // 0x64
    uInt have;           // 0x68
    code* next;          // 0x6C
    unsigned short lens[320];    // 0x070 .. 0x2F0
    unsigned short work[288];    // 0x2F0 .. 0x530
    code codes[ENOUGH];// 0x530 .. 0x2530
};

extern "C" {
uLong adler32(uLong adler, const Byte* buf, uInt len);
void    inflate_fast(z_stream* strm, uInt out);

int inflateInit_(z_stream* strm, const char* version, int stream_size);
int inflate(z_stream* strm, int flush);
int inflateEnd(z_stream* strm);
}

typedef enum { CODES, LENS, DISTS } codetype;
int inflate_table(codetype type, unsigned short* lens, uInt codes, code** table, uInt* bits, unsigned short* work);
