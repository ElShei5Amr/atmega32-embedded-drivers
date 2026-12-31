#ifndef ATMEGA32_ENCODER_H
#define ATMEGA32_ENCODER_H

#include <stdint.h>
#include "atmega32_regs.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize ATmega32 INT0 (PD2, Channel A) and INT1 (PD3, Channel B)
 * for 4x quadrature decoding on any logical edge.
 * @param enable_pullups non-zero to enable internal PORTD pull-up resistors.
 */
void encoder_init(uint8_t enable_pullups);

/**
 * Reset cumulative 4x quadrature tick count and invalid-transition error counter.
 */
void encoder_reset(void);

/**
 * Sample PIND[3:2] and advance the 4x Gray-code state machine (called from INT0/INT1 ISRs).
 */
void encoder_isr_poll_pind(void);

/**
 * Deterministic step helper taking explicit digital A/B levels (0 or 1).
 */
void encoder_step_ab(uint8_t ch_a, uint8_t ch_b);

/**
 * Return cumulative signed 4x quadrature tick count.
 */
int32_t encoder_get_count(void);

/**
 * Return count of illegal 2-bit diagonal state jumps (noise/missed-edge diagnostics).
 */
uint32_t encoder_get_error_count(void);

/**
 * Compute signed rotational speed [RPM] from delta_ticks over dt_ms with 4x CPR.
 * @return signed RPM, or 0 if dt_ms == 0 or counts_per_rev == 0.
 */
int32_t encoder_compute_rpm(int32_t delta_ticks, uint32_t dt_ms, uint16_t counts_per_rev);

#ifdef __cplusplus
}
#endif

#endif /* ATMEGA32_ENCODER_H */
