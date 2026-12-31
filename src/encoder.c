#include "encoder.h"

/*
 * 4x Quadrature state-transition table indexed by (prev_ab << 2) | curr_ab,
 * where AB = (ch_a << 1) | ch_b.
 * Forward Gray cycle: 00 (0) -> 10 (2) -> 11 (3) -> 01 (1) -> 00 (0) => +1 per step.
 * Reverse Gray cycle: 00 (0) -> 01 (1) -> 11 (3) -> 10 (2) -> 00 (0) => -1 per step.
 * Diagonal jumps (00<->11, 01<->10) return 0 and increment error count.
 */
static const int8_t QUAD_LUT[16] = {
     0, -1, +1,  0,
    +1,  0,  0, -1,
    -1,  0,  0, +1,
     0, +1, -1,  0
};

static volatile int32_t g_enc_count = 0;
static volatile uint32_t g_enc_errors = 0U;
static volatile uint8_t g_prev_ab = 0U;

static uint8_t read_pind_ab(void) {
    uint8_t ch_a = (uint8_t)BIT_READ(PIND, 2);
    uint8_t ch_b = (uint8_t)BIT_READ(PIND, 3);
    return (uint8_t)((ch_a << 1) | ch_b);
}

void encoder_init(uint8_t enable_pullups) {
    /* PD2 (INT0) and PD3 (INT1) as inputs */
    BIT_CLEAR(DDRD, 2);
    BIT_CLEAR(DDRD, 3);
    if (enable_pullups != 0U) {
        BIT_SET(PORTD, 2);
        BIT_SET(PORTD, 3);
    } else {
        BIT_CLEAR(PORTD, 2);
        BIT_CLEAR(PORTD, 3);
    }

    /* Trigger INT0 and INT1 on any logical edge: ISC01=0, ISC00=1; ISC11=0, ISC10=1 */
    MCUCR = (uint8_t)((MCUCR & ~((1U << ISC01) | (1U << ISC00) | (1U << ISC11) | (1U << ISC10)))
                      | (1U << ISC00) | (1U << ISC10));

    /* Enable INT0 and INT1 in GICR */
    GICR |= (uint8_t)((1U << INT0) | (1U << INT1));

    g_prev_ab = read_pind_ab();
    g_enc_count = 0;
    g_enc_errors = 0U;
}

void encoder_reset(void) {
    g_enc_count = 0;
    g_enc_errors = 0U;
    g_prev_ab = read_pind_ab();
}

void encoder_step_ab(uint8_t ch_a, uint8_t ch_b) {
    uint8_t curr_ab = (uint8_t)(((ch_a ? 1U : 0U) << 1) | (ch_b ? 1U : 0U));
    uint8_t idx = (uint8_t)((g_prev_ab << 2) | curr_ab);
    int8_t delta = QUAD_LUT[idx];

    if (delta != 0) {
        g_enc_count += (int32_t)delta;
    } else if (curr_ab != g_prev_ab) {
        g_enc_errors += 1U;
    }
    g_prev_ab = curr_ab;
}

void encoder_isr_poll_pind(void) {
    uint8_t ch_a = (uint8_t)BIT_READ(PIND, 2);
    uint8_t ch_b = (uint8_t)BIT_READ(PIND, 3);
    encoder_step_ab(ch_a, ch_b);
}

int32_t encoder_get_count(void) {
    return g_enc_count;
}

uint32_t encoder_get_error_count(void) {
    return g_enc_errors;
}

int32_t encoder_compute_rpm(int32_t delta_ticks, uint32_t dt_ms, uint16_t counts_per_rev) {
    int64_t num;
    int64_t denom;
    if (dt_ms == 0U || counts_per_rev == 0U) {
        return 0;
    }
    num = (int64_t)delta_ticks * 60000LL;
    denom = (int64_t)dt_ms * (int64_t)counts_per_rev;
    if (num >= 0) {
        return (int32_t)((num + (denom / 2LL)) / denom);
    }
    return (int32_t)((num - (denom / 2LL)) / denom);
}
