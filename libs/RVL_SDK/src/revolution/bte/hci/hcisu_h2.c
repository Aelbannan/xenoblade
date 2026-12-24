// hcisu_h2.c - HCI transport over USB

#include <types.h>

#include <revolution/bte/gki/common/gki.h>
#include <revolution/bte/include/bt_trace.h>
#include <revolution/bte/include/bte_common.h>
#include <revolution/bte/main/bte_hcisu.h>
#include <revolution/bte/rvl/uusb_ppc.h>
#include <revolution/bte/stack/include/btu.h>
#include <revolution/bte/stack/l2cap/l2c_int.h>

/* The arrays have one entry per channel: HCI events, ACL, SCO. Except for the
   names of the variables, the names are guesses (name-guess). */
typedef struct {
    BT_HDR *msg[3];        /* 0x00 buffer that is being filled */
    UINT16  len[3];        /* 0x0C bytes that are missing */
    UINT16  first_event;   /* 0x12 */
    UINT8   msgtype[3];    /* 0x14 HCIT_TYPE_* */
    UINT8   last_byte[3];  /* 0x17 */
    UINT8   state[3];      /* 0x1A HCISU_H2_STATE_* */
    UINT8   field_0x1d;
    UINT8   open;          /* 0x1E 2 = open */
    UINT8   task_id;       /* 0x1F receives the messages */
    UINT8   channel;       /* 0x20 */
} tHCISU_H2_CB;            /* 0x24 */

/* tHCISU_H2_CB.state */
#define HCISU_H2_STATE_IDLE   0
#define HCISU_H2_STATE_HEADER 1
#define HCISU_H2_STATE_DISC   2
#define HCISU_H2_STATE_DATA   3
#define HCISU_H2_STATE_BAD    4

/* Header sizes and events, by message type */
const UINT8 hcisu_preamble_table[4] = {3, 4, 3, 2};
const UINT16 hcisu_msg_evt_table[4] = {0x1300, BT_EVT_TO_BTU_HCI_ACL, BT_EVT_TO_BTU_HCI_SCO, BT_EVT_TO_BTU_HCI_EVT};

tHCISU_H2_CB hcisu_h2_cb;

void hcisu_h2_usb_cback(int type, s8 event) {
    if (type == UUSB_CLOSE_REASON_CLOSED) {
        bta_usb_close_evt(event);
    }
}

/* Receive loop for one HCI USB stream. Reads header bytes one at a time
   until the preamble length is collected, then streams the payload into the
   GKI buffer and forwards complete messages to the BTU task. */
UINT16 hcisu_h2_receive_msg(UINT16 hcisu_event, tHCISU_H2_CB *cb) {
    UINT16 total = 0;
    UINT8 byte;
    UINT16 payload_len;
    UINT8 send_now;
    UINT16 ch;
    UINT16 n;
    UINT16 mlen;
    BT_HDR *p_msg;

    if (cb->open != 2) {
        return 0;
    }

    ch = (UINT16)(hcisu_event + 1);
    for (;;) {
        if (UUSB_Read((UINT8)ch, &byte, 1) == 0) {
            break;
        }

        send_now = 0;
        total++;

        switch (cb->state[hcisu_event]) {
        case HCISU_H2_STATE_IDLE:
            if (ch == 1) {
                cb->msg[hcisu_event] = GKI_getpoolbuf(2);
                cb->msgtype[hcisu_event] = HCIT_TYPE_EVENT;
            } else if (ch == 2) {
                cb->msg[hcisu_event] = GKI_getpoolbuf(3);
                cb->msgtype[hcisu_event] = HCIT_TYPE_ACL_DATA;
            } else if (ch == 3) {
                cb->msg[hcisu_event] = GKI_getpoolbuf(1);
                cb->msgtype[hcisu_event] = HCIT_TYPE_SCO_DATA;
            } else {
                break;
            }

            if (cb->msg[hcisu_event] != NULL) {
                cb->msg[hcisu_event]->len = 0;
                cb->msg[hcisu_event]->event =
                    hcisu_msg_evt_table[cb->msgtype[hcisu_event] - 1];
                cb->msg[hcisu_event]->offset = 0;
                cb->state[hcisu_event] = HCISU_H2_STATE_HEADER;
            } else {
                LogMsg_0(TRACE_LAYER_HCI,
                         "HCIS: Unable to allocate buffer for incoming HCI "
                         "message.");
                cb->state[hcisu_event] = HCISU_H2_STATE_DISC;
            }
            cb->len[hcisu_event] =
                hcisu_preamble_table[cb->msgtype[hcisu_event] - 1];
            /* fall through to the header state */
        case HCISU_H2_STATE_HEADER:
            p_msg = cb->msg[hcisu_event];
            *((UINT8 *)(p_msg + 1) + p_msg->len++) = byte;
            if (--cb->len[hcisu_event] == 0) {
                payload_len = byte;
                if (cb->msgtype[hcisu_event] == HCIT_TYPE_ACL_DATA) {
                    payload_len = (payload_len << 8) + cb->last_byte[hcisu_event];
                    p_msg = l2cap_link_chk_pkt_start(cb->msg[hcisu_event]);
                    cb->msg[hcisu_event] = p_msg;
                    if (p_msg == NULL) {
                        cb->len[hcisu_event] = (UINT16)payload_len;
                        if (payload_len == 0) {
                            cb->state[hcisu_event] = HCISU_H2_STATE_IDLE;
                            break;
                        }
                        cb->state[hcisu_event] = HCISU_H2_STATE_BAD;
                        break;
                    }
                }
                cb->len[hcisu_event] = (UINT16)payload_len;
                if ((UINT32)(payload_len +
                             hcisu_preamble_table[cb->msgtype[hcisu_event] - 1] +
                             8) > (UINT32)GKI_get_buf_size(cb->msg[hcisu_event])) {
                    GKI_freebuf(cb->msg[hcisu_event]);
                    cb->msg[hcisu_event] = NULL;
                    cb->state[hcisu_event] = HCISU_H2_STATE_BAD;
                    LogMsg_0(TRACE_LAYER_HCI,
                             "HCIS: Invalid length for incoming HCI "
                             "message.");
                    break;
                }
                if (payload_len != 0) {
                    cb->state[hcisu_event] = HCISU_H2_STATE_DATA;
                    break;
                }
                cb->state[hcisu_event] = HCISU_H2_STATE_IDLE;
                send_now = 1;
                break;
            }
            cb->last_byte[hcisu_event] = byte;
            break;
        case HCISU_H2_STATE_DISC:
            if (--cb->len[hcisu_event] == 0) {
                payload_len = byte;
                if (cb->msgtype[hcisu_event] == HCIT_TYPE_ACL_DATA) {
                    payload_len = (payload_len << 8) + cb->last_byte[hcisu_event];
                }
                cb->len[hcisu_event] = (UINT16)payload_len;
                cb->state[hcisu_event] = HCISU_H2_STATE_BAD;
                break;
            }
            cb->last_byte[hcisu_event] = byte;
            break;
        case HCISU_H2_STATE_DATA:
            p_msg = cb->msg[hcisu_event];
            *((UINT8 *)(p_msg + 1) + p_msg->len++) = byte;
            cb->len[hcisu_event] -= 1;
            mlen = UUSB_Read((UINT8)(hcisu_event + 1),
                             (UINT8 *)cb->msg[hcisu_event] + BT_HDR_SIZE +
                                 cb->msg[hcisu_event]->len,
                             cb->len[hcisu_event]);
            total += mlen;
            cb->msg[hcisu_event]->len += mlen;
            cb->len[hcisu_event] -= mlen;
            if (cb->len[hcisu_event] != 0) {
                break;
            }
            if (cb->msgtype[hcisu_event] == HCIT_TYPE_ACL_DATA && !l2cap_link_chk_pkt_end()) {
                cb->state[hcisu_event] = HCISU_H2_STATE_IDLE;
                break;
            }
            cb->state[hcisu_event] = HCISU_H2_STATE_IDLE;
            send_now = 1;
            break;
        case HCISU_H2_STATE_BAD:
            if (--cb->len[hcisu_event] != 0) {
                break;
            }
            cb->state[hcisu_event] = HCISU_H2_STATE_IDLE;
            break;
        }

        if (send_now) {
            GKI_send_msg(hcisu_h2_cb.task_id, 0, cb->msg[hcisu_event]);
            cb->msg[hcisu_event] = NULL;
        }
    }

    return total;
}

void hcisu_h2_send_msg_now(tHCISU_H2_CB *p_cb, BT_HDR *p_buf)
{
    UINT16 raw;
    UINT8 type;
    UINT8 *p_data;
    UINT8 *p;
    UINT16 event;

    event = p_buf->event;
    p_data = (UINT8 *)(p_buf + 1) + p_buf->offset;

    if (event == BT_EVT_TO_LM_HCI_ACL) {
        type = HCIT_TYPE_ACL_DATA;
    } else if (event == BT_EVT_TO_LM_HCI_SCO) {
        type = HCIT_TYPE_SCO_DATA;
    } else if (event == BT_EVT_TO_LM_HCI_CMD) {
        type = 0;
    }

    if (event == BT_EVT_TO_LM_HCI_ACL) {
        if (p_buf->len > btu_cb.hcit_acl_pkt_size) {
            /* connection handle rewrite: preserve the PB/BC flags boundary
             * while forcing the handle into the ACL range */
            raw = (UINT16)(p_data[0] + ((p_data[1] << 8) & 0xff00));
            p_data += 2;
            raw = (raw & 0xCFFF) | 0x1000;

            while (p_buf->len > btu_cb.hcit_acl_pkt_size) {
                UUSB_Write(type, p_data, btu_cb.hcit_acl_pkt_size, p_buf);

                p_buf->offset += btu_cb.hcit_acl_data_size;
                p_buf->len -= btu_cb.hcit_acl_data_size;
                p = (UINT8 *)(p_buf + 1) + p_buf->offset;

                p[0] = (UINT8)raw;
                p[1] = (UINT8)(raw >> 8);
                p_data = p + 2;

                if (p_buf->len > btu_cb.hcit_acl_pkt_size) {
                    p_data[0] = (UINT8)btu_cb.hcit_acl_data_size;
                    p_data[1] = (UINT8)(btu_cb.hcit_acl_data_size >> 8);
                    p_data += 2;
                } else {
                    p_data[0] = (UINT8)(p_buf->len - 4);
                    p_data[1] = (UINT8)((p_buf->len - 4) >> 8);
                    p_data += 2;
                }

                if (p_buf->layer_specific != 0) {
                    p_buf->layer_specific--;
                    if (p_buf->layer_specific == 0) {
                        p_buf->event = 0x1900;
                        GKI_send_msg(hcisu_h2_cb.task_id, 0, p_buf);
                        return;
                    }
                }
            }
        }
    }

    UUSB_Write(type, p_data, p_buf->len, p_buf);
    GKI_freebuf(p_buf);
}

void hcisu_h2_init(UINT8 task_id, UINT8 channel, UINT16 first_event) {
    tHCISU_H2_CB *p_cb = &hcisu_h2_cb;

    p_cb->open = 0;
    p_cb->state[0] = HCISU_H2_STATE_IDLE;
    p_cb->state[1] = HCISU_H2_STATE_IDLE;
    p_cb->state[2] = HCISU_H2_STATE_IDLE;
    p_cb->task_id = task_id;
    p_cb->channel = channel;
    p_cb->first_event = first_event;
}

BOOLEAN hcisu_h2_open(tHCI_CFG *p_cfg) {
    tHCISU_H2_CB *p_cb = &hcisu_h2_cb;
    tUUSB_CFG cfg;

    cfg.field_0x0B = 0;
    cfg.vid = p_cfg->vid;
    cfg.pid = p_cfg->pid;
    cfg.task_id = p_cb->task_id;
    p_cb->open = 2;

    UUSB_Register(&cfg);
    UUSB_Open(&cfg, hcisu_h2_usb_cback);

    return TRUE;
}

void hcisu_h2_close(void) {
    hcisu_h2_cb.open = 0;
    UUSB_Close();
    UUSB_Unregister();
}

BOOLEAN hcisu_h2_send(HC_BT_HDR *p_buf) {
    hcisu_h2_send_msg_now(&hcisu_h2_cb, (BT_HDR *)p_buf);
    return TRUE;
}

BOOLEAN hcisu_h2_handle_event(UINT16 hcisu_event) {
    UINT16 event = (UINT16)((hcisu_event - 8) - hcisu_h2_cb.first_event);

    hcisu_h2_receive_msg(event, &hcisu_h2_cb);
    return FALSE;
}

const tHCI_IF hcisu_h2 = {
    hcisu_h2_init,
    hcisu_h2_open,
    hcisu_h2_close,
    hcisu_h2_send,
    hcisu_h2_handle_event,
    NULL,
};
