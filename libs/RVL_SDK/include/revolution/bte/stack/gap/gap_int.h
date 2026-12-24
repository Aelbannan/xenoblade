/* GAP internal definitions */
#ifndef GAP_INT_H
#define GAP_INT_H

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/include/bt_trace.h"
#include "revolution/BTE/gki/common/gki.h"
#include "revolution/BTE/stack/include/btm_api.h"
#include "revolution/BTE/stack/include/l2c_api.h"

/* GAP return codes */
#define BT_PASS                 0x0000
#define GAP_DEVICE_DISCOVERY     0x0111
#define GAP_EOINQDB             0x0102
#define GAP_ERR_BUSY            0x0103
#define GAP_ERR_ILL_PARM        0x0109
#define GAP_CMD_INITIATED       0x010B
#define GAP_DEVICE_NOT_UP       0x010C
#define GAP_BAD_BD_ADDR         0x010D
#define GAP_ERR_PROCESSING      0x0114
#define GAP_ERR_TIMEOUT         0x0115

/* FindAddr completion event passed to the upper-layer callback. */
#define GAP_EVT_FIND_ADDR_COMPLETE 0x0005

typedef void (tGAP_CALLBACK)(UINT16 event, void *p_data);

/* Result block filled in by the FindAddr-by-name search. */
typedef struct
{
    UINT16      status;         /* 0x00 */
    BD_ADDR     bd_addr;        /* 0x02 */
    UINT8       devname[0x41];  /* 0x08 */
} tGAP_FINDADDR_RESULTS;        /* 0x4A total */

/* FindAddr control block (gap_cb+0x2C). */
typedef struct
{
    tGAP_CALLBACK *p_cback;     /* 0x00 */
    tBTM_INQ_INFO *p_cur_inq;   /* 0x04 */
    tGAP_FINDADDR_RESULTS results; /* 0x08 */
    BOOLEAN       in_use;       /* 0x52 */
} tGAP_FINDADDR_CB;             /* 0x54 total */

/* GAP client control block (16 bytes each; indexed by BTM callback id). */
typedef struct
{
    UINT16          gap_handle;  /* 0x00 */
    UINT16          pad0;        /* 0x02 */
    tGAP_CALLBACK  *p_cback;     /* 0x04 */
    UINT16          ccb_idx;     /* 0x08 */
    UINT16          pad1;        /* 0x0A */
    UINT16          event;       /* 0x0C */
    UINT8           pad2;        /* 0x0E */
    BOOLEAN         in_use;      /* 0x0F */
} tGAP_CCB;                      /* 0x10 */

/* Mini result record built for the Inquiry Complete callback. */
typedef struct
{
    UINT16          status;      /* 0x00 */
    UINT8           num_resp;    /* 0x02 */
} tGAP_INQ_CMPL;                 /* 0x04 */

#define GAP_MAX_CONNECTIONS     8

/* Connection states */
#define GAP_CONN_STATE_IDLE         0
#define GAP_CONN_STATE_LISTENING    1
#define GAP_CONN_STATE_CONNECTING   2
#define GAP_CONN_STATE_CONFIGURING  3
#define GAP_CONN_STATE_CONNECTED    4

/* Configuration flags */
#define GAP_CFG_FLAGS_CFG_DONE_IND  0x02
#define GAP_CFG_FLAGS_CFG_DONE_CFM  0x04

/* Connection events delivered to the upper layer callback */
#define GAP_EVT_CONN_OPENED         0x0100
#define GAP_EVT_CONN_CLOSED         0x0101
#define GAP_EVT_CONN_DATA_AVAIL     0x0102
#define GAP_EVT_CONN_CONGESTED      0x0103
#define GAP_EVT_CONN_UNCONGESTED    0x0104

/* Largest MTU we are willing to accept from the peer */
#define GAP_DATA_MAX_MTU_SIZE       0x69B

typedef void (tGAP_CONN_CBACK)(UINT16 gap_handle, UINT16 event);

/* Connection control block. 0x60 bytes per entry. */
typedef struct
{
    UINT8   state;                  /* 0x00: connection state           */
    UINT8   cfg_flags;              /* 0x01: configuration flags        */
    UINT8   reserved1[2];           /* 0x02                             */
    UINT16  handle;                 /* 0x04: GAP handle                 */
    UINT16  cid;                    /* 0x06: L2CAP channel ID           */
    UINT8   bd_addr_any;            /* 0x08: zero = accept any address  */
    BD_ADDR bd_addr;                /* 0x09: remote BD address          */
    UINT8   reserved2;              /* 0x0F                             */
    UINT16  psm;                    /* 0x10: PSM for the connection     */
    UINT16  rem_mtu_size;           /* 0x12: MTU of the remote device   */
    BUFFER_Q tx_queue;              /* 0x14: transmit queue             */
    tGAP_CONN_CBACK *p_callback;    /* 0x20: upper layer callback       */
    tL2CAP_CFG_INFO cfg;            /* 0x24                             */
} tGAP_CONN_CB;

typedef struct
{
    tL2CAP_APPL_INFO reg_info;                      /* 0x00 */
    tGAP_CONN_CB ccb[GAP_MAX_CONNECTIONS];          /* 0x28 */
} tGAP_CONN;

#define GAP_MAX_BLOCKS          2

typedef struct
{
    tGAP_CCB    blk[GAP_MAX_BLOCKS];            /* 0x000 */
    tBTM_CMPL_CB *btm_cback[GAP_MAX_BLOCKS];    /* 0x020 */
    UINT8       trace_level;                    /* 0x028 */
    tGAP_FINDADDR_CB findaddr_cb;               /* 0x02C */
    tBTM_INQ_INFO *cur_inqptr;                  /* 0x080 */
    tGAP_CONN   conn;                           /* 0x084 */
} tGAP_CB;                                      /* 0x3AC */

#ifdef __cplusplus
extern "C" {
#endif

extern tGAP_CB gap_cb;

/* gap_api.c */
extern void GAP_Init(void);

/* gap_conn.c */
extern void gap_conn_init(void);

/* gap_utils.c */
extern void gap_btm_cback0(void *p1);
extern void gap_btm_cback1(void *p1);

#ifdef __cplusplus
}
#endif

#endif /* GAP_INT_H */
