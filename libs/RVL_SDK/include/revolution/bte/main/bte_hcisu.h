#ifndef BTE_HCISU_H
#define BTE_HCISU_H

#include "revolution/BTE/stack/include/bt_types.h"

/* HC_BT_HDR - HCI buffer header (size 0x08) */
typedef struct {
    UINT16 event;
    UINT16 len;
    UINT16 offset;
    UINT16 layer_specific;
} HC_BT_HDR;

/* tHCI_CFG - ids of the USB device (size 0x04) */
typedef struct {
    UINT16 vid;
    UINT16 pid;
} tHCI_CFG;

/* HCI interface function types */
typedef void tHCI_INIT(UINT8, UINT8, UINT16);
typedef BOOLEAN tHCI_OPEN(tHCI_CFG *);
typedef void tHCI_CLOSE(void);
typedef BOOLEAN tHCI_SEND(HC_BT_HDR *);
typedef BOOLEAN tHCI_HANDLE_EVENT(UINT16);

/* tHCI_IF - HCI interface (size 0x18) */
typedef struct {
    tHCI_INIT           *init;
    tHCI_OPEN           *open;
    tHCI_CLOSE          *close;
    tHCI_SEND           *send;
    tHCI_HANDLE_EVENT   *handle_event;
    void                *field_0x14;
} tHCI_IF;

/* bte_hcisu.c */
extern void bte_hcisu_send(HC_BT_HDR *p_msg, UINT16 event);
extern void bte_hcisu_task(UINT32 params);
extern void bte_hcisu_close(void);
extern void bta_ci_hci_msg_handler(void *p_data);

extern const tHCI_IF *p_hcisu_if;
extern tHCI_CFG *p_hcisu_cfg;

/* hcisu_h2.c */
extern const tHCI_IF hcisu_h2;

#endif /* BTE_HCISU_H */
