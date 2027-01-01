#include "atmega32_regs.h"

#if !defined(__AVR_ATmega32__)
ATmega32_VirtualRegs g_avr_regs;

void avr_regs_reset(void) {
    g_avr_regs = (ATmega32_VirtualRegs){0};
}
#endif
