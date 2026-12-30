#include "pwm.h"

static uint16_t prescaler_divider(PwmPrescaler p) {
    switch (p) {
        case PWM_PRESCALER_1:    return 1U;
        case PWM_PRESCALER_8:    return 8U;
        case PWM_PRESCALER_64:   return 64U;
        case PWM_PRESCALER_256:  return 256U;
        case PWM_PRESCALER_1024: return 1024U;
        default:                 return 0U;
    }
}

int pwm0_init(PwmPrescaler prescaler) {
    if (prescaler_divider(prescaler) == 0U) {
        return -1;
    }

    /* Configure PB3 (OC0) as output */
    BIT_SET(DDRB, 3);

    /* Fast PWM (WGM01:0 = 3), non-inverting (COM01 = 1, COM00 = 0) */
    TCCR0 = (uint8_t)((1U << WGM00) | (1U << WGM01) | (1U << COM01));
    OCR0 = 0U;
    TCNT0 = 0U;

    /* Apply clock prescaler CS0[2:0] */
    TCCR0 = (uint8_t)((TCCR0 & ~0x07U) | ((uint8_t)prescaler & 0x07U));
    return 0;
}

void pwm0_set_duty_permille(uint16_t duty_permille) {
    if (duty_permille >= 1000U) {
        OCR0 = 255U;
        return;
    }
    OCR0 = (uint8_t)(((uint32_t)duty_permille * 255U + 500U) / 1000U);
}

void pwm0_stop(void) {
    TCCR0 &= (uint8_t)~0x07U;
    BIT_CLEAR(TCCR0, COM01);
    BIT_CLEAR(PORTB, 3);
}

int pwm1_init(Pwm1Channel channel, uint32_t target_hz) {
    static const PwmPrescaler cands[] = {
        PWM_PRESCALER_1,
        PWM_PRESCALER_8,
        PWM_PRESCALER_64,
        PWM_PRESCALER_256,
        PWM_PRESCALER_1024
    };
    PwmPrescaler chosen = PWM_PRESCALER_1;
    uint32_t top = 0U;
    int found = 0;

    if (target_hz == 0U || (channel != PWM1_CH_A && channel != PWM1_CH_B)) {
        return -1;
    }

    for (uint8_t i = 0U; i < (uint8_t)(sizeof(cands) / sizeof(cands[0])); ++i) {
        uint16_t div = prescaler_divider(cands[i]);
        uint32_t denom = (uint32_t)div * target_hz;
        uint32_t cand_top = (F_CPU + (denom / 2U)) / denom;
        if (cand_top >= 2U && cand_top <= 65536U) {
            chosen = cands[i];
            top = cand_top - 1U;
            found = 1;
            break;
        }
    }

    if (!found) {
        return -1;
    }

    /* Configure PD5 (OC1A) or PD4 (OC1B) as output */
    if (channel == PWM1_CH_A) {
        BIT_SET(DDRD, 5);
        TCCR1A = (uint8_t)((TCCR1A & ~((1U << COM1A1) | (1U << COM1A0))) | (1U << COM1A1));
        OCR1A = 0U;
    } else {
        BIT_SET(DDRD, 4);
        TCCR1A = (uint8_t)((TCCR1A & ~((1U << COM1B1) | (1U << COM1B0))) | (1U << COM1B1));
        OCR1B = 0U;
    }

    /* Mode 14: Fast PWM with TOP = ICR1 (WGM13=1, WGM12=1, WGM11=1, WGM10=0) */
    TCCR1A = (uint8_t)((TCCR1A & ~((1U << WGM11) | (1U << WGM10))) | (1U << WGM11));
    TCCR1B = (uint8_t)((1U << WGM13) | (1U << WGM12) | ((uint8_t)chosen & 0x07U));
    ICR1 = (uint16_t)top;
    TCNT1 = 0U;
    return 0;
}

int pwm1_set_duty_permille(Pwm1Channel channel, uint16_t duty_permille) {
    uint16_t val;
    if (channel != PWM1_CH_A && channel != PWM1_CH_B) {
        return -1;
    }
    if (duty_permille >= 1000U) {
        val = ICR1;
    } else {
        val = (uint16_t)(((uint32_t)duty_permille * (uint32_t)ICR1 + 500U) / 1000U);
    }

    if (channel == PWM1_CH_A) {
        OCR1A = val;
    } else {
        OCR1B = val;
    }
    return 0;
}

uint32_t pwm1_get_frequency_hz(void) {
    uint8_t cs = (uint8_t)(TCCR1B & 0x07U);
    uint16_t div = prescaler_divider((PwmPrescaler)cs);
    if (div == 0U || ICR1 == 0U) {
        return 0U;
    }
    return F_CPU / ((uint32_t)div * ((uint32_t)ICR1 + 1U));
}
