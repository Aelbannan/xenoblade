// code_803BFD20.c - serial number of the Sofdec handles

#include <types.h>

volatile u32 sfd_serial_counter; // volatile-ok: read again after the increment

u32 criware_803BFD20(void) {
    u32 ret = sfd_serial_counter++;
    (void)sfd_serial_counter;
    return ret;
}
