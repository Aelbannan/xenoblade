// bte_logmsg.c - trace output of the Bluetooth stack

#include <types.h>
#include <stdarg.h>
#include <stdio.h>
#include <revolution/os/OSError.h>
#include <revolution/bte/include/bt_target.h>
#include <revolution/bte/include/bt_trace.h>
#include <revolution/bte/include/bte.h>

void LogMsg(UINT32 trace_set_mask, const char *fmt_str, ...)
{
    static char tmp[0x7D0];
    va_list vl;
    va_start(vl, fmt_str);
    vsprintf(tmp, fmt_str, vl);
    va_end(vl);
    sprintf(tmp, "%s\n", tmp);
    OSReport(tmp);
}

void LogMsg_0(u32 trace_set_mask, const char *p_str)
{
    if (bte_target_mode != 0)
        return;
    LogMsg(trace_set_mask, p_str);
}

void LogMsg_1(u32 trace_set_mask, const char *fmt_str, u32 p1)
{
    if (bte_target_mode != 0)
        return;
    LogMsg(trace_set_mask, fmt_str, p1);
}

void LogMsg_2(u32 trace_set_mask, const char *fmt_str, u32 p1, u32 p2)
{
    if (bte_target_mode != 0)
        return;
    LogMsg(trace_set_mask, fmt_str, p1, p2);
}

void LogMsg_3(u32 trace_set_mask, const char *fmt_str, u32 p1, u32 p2,
              u32 p3)
{
    if (bte_target_mode != 0)
        return;
    LogMsg(trace_set_mask, fmt_str, p1, p2, p3);
}

void LogMsg_4(u32 trace_set_mask, const char *fmt_str, u32 p1, u32 p2,
              u32 p3, u32 p4)
{
    if (bte_target_mode != 0)
        return;
    LogMsg(trace_set_mask, fmt_str, p1, p2, p3, p4);
}

void LogMsg_5(u32 trace_set_mask, const char *fmt_str, u32 p1, u32 p2,
              u32 p3, u32 p4, u32 p5)
{
    if (bte_target_mode != 0)
        return;
    LogMsg(trace_set_mask, fmt_str, p1, p2, p3, p4, p5);
}

void LogMsg_6(u32 trace_set_mask, const char *fmt_str, u32 p1, u32 p2,
              u32 p3, u32 p4, u32 p5, u32 p6)
{
    if (bte_target_mode != 0)
        return;
    LogMsg(trace_set_mask, fmt_str, p1, p2, p3, p4, p5, p6);
}
