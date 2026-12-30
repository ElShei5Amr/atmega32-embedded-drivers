#ifndef ATMEGA32_PWM_H
#define ATMEGA32_PWM_H

#include <stdint.h>
#include "atmega32_regs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PWM_PRESCALER_1    = 1,
    PWM_PRESCALER_8    = 2,
    PWM_PRESCALER_64   = 3,
    PWM_PRESCALER_256  = 4,
    PWM_PRESCALER_1024 = 5
} PwmPrescaler;

typedef enum {
    PWM1_CH_A = 0, /* PD5 / OC1A */
    PWM1_CH_B = 1  /* PD4 / OC1B */
} Pwm1Channel;

/**
 * Configure Timer0 (8-bit Fast PWM, non-inverting on OC0/PB3).
 * @return 0 on success, -1 on invalid prescaler.
 */
int pwm0_init(PwmPrescaler prescaler);

/**
 * Set Timer0 duty cycle in permille [0..1000] (0.0% .. 100.0%).
 */
void pwm0_set_duty_permille(uint16_t duty_permille);

/**
 * Stop Timer0 PWM clock and clear OC0 output.
 */
void pwm0_stop(void);

/**
 * Configure Timer1 (16-bit Fast PWM, Mode 14 with ICR1 TOP) for exact frequency.
 * Automatically selects optimal prescaler for F_CPU and target_hz.
 * @return 0 on success, -1 if target_hz is unreachable or channel invalid.
 */
int pwm1_init(Pwm1Channel channel, uint32_t target_hz);

/**
 * Set Timer1 channel duty cycle in permille [0..1000] relative to ICR1 TOP.
 */
int pwm1_set_duty_permille(Pwm1Channel channel, uint16_t duty_permille);

/**
 * Compute actual Timer1 PWM frequency [Hz] from current ICR1 and CS1[2:0] bits.
 */
uint32_t pwm1_get_frequency_hz(void);

#ifdef __cplusplus
}
#endif

#endif /* ATMEGA32_PWM_H */
