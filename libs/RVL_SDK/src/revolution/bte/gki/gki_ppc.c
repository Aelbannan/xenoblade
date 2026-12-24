// gki_ppc.c - GKI on the main processor: interrupt nesting and memory

#include <types.h>
#include <string.h>
#include <revolution/OS.h>
#include <revolution/BTE/gki/platform/gki_int.h>
#include <revolution/WUD/WUDInternal.h>

tGKI_CB gki_cb;

void GKI_init(void) {
    memset(&gki_cb, 0, sizeof(tGKI_CB));
    gki_buffer_init();
    gki_timers_init();

    /* There is one task, and it needs no stack */
    gki_cb.com.OSRdyTbl[BTU_TASK] = TASK_READY;
    gki_cb.com.OSTName[BTU_TASK] = NULL;
    gki_cb.com.OSWaitTmr[BTU_TASK] = 0;
    gki_cb.com.OSWaitEvt[BTU_TASK] = 0;
    gki_cb.os.int_index = 0;

    gki_cb.os.int_state[gki_cb.os.int_index] = OSEnableInterrupts();
    gki_cb.os.int_index++;
}

void GKI_shutdown(void) {
    GKI_disable();
    gki_cb.com.OSRdyTbl[BTU_TASK] = TASK_DEAD;
    GKI_enable();
    while (gki_cb.os.int_index != 0) {
        GKI_enable();
    }
}

void GKI_run(void *p_task_id) {
}

void GKI_sched_lock(void) {
}

void GKI_sched_unlock(void) {
}

void GKI_delay(UINT32 timeout) {
}

UINT8 GKI_send_event(UINT8 task_id, UINT16 event) {
    if (task_id >= GKI_MAX_TASKS) {
        return GKI_FAILURE;
    }

    GKI_disable();

    gki_cb.com.OSWaitEvt[task_id] |= event;

    GKI_enable();

    return GKI_SUCCESS;
}

UINT8 GKI_get_taskid(void) { return BTU_TASK; }

/*******************************************************************************
**
** Function         GKI_enable
**
** Description      This function allows re-entrancy of the GKI.
**
** Returns          void
**
*******************************************************************************/
void GKI_enable(void)
{
    gki_cb.os.int_index--;
    OSRestoreInterrupts (gki_cb.os.int_state[gki_cb.os.int_index]);
}

/*******************************************************************************
**
** Function         GKI_disable
**
** Description      This function disables GKI re-entrancy.
**
** Returns          void
**
*******************************************************************************/
void GKI_disable(void)
{
    gki_cb.os.int_state[gki_cb.os.int_index] = OSDisableInterrupts();
    gki_cb.os.int_index++;
}

void GKI_exception(UINT16 code, char *msg) {}

void* GKI_os_malloc(UINT32 size) {
    void* result = App_MEMalloc(size);
    if (result == NULL) return NULL;
    return result;
}

void GKI_os_free(void *p_mem) { App_MEMfree(p_mem); }
