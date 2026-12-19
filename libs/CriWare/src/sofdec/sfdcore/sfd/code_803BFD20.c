// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/sfd/code_803BFD20
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

// Absorbed from criware_data (retail bytes) - generated
volatile u32 sfd_serial_counter; // bss off 0x0 (scalar, spec 0x8)
unsigned char __bss_fill_0[0x4]; // trailing filler for .bss

u32 criware_803BFD20(void) {
    u32 ret = sfd_serial_counter++;
    (void)sfd_serial_counter;
    return ret;
}
