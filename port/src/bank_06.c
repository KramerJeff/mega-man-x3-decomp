#include "helpers.h"

ROUTINE(ram_nmi_stub) {
    nmi_handler(g);
}

ROUTINE(ram_irq_stub) {
    irq_idle(g);
}

ROUTINE(ram_crash_stub) {
    crash_loop(g);
}
