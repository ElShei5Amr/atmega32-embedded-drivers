#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "adc.h"
#include "encoder.h"
#include "pwm.h"
#include "uart.h"

static void test_pwm_driver(void) {
    avr_regs_reset();
    assert(pwm0_init((PwmPrescaler)9) == -1);
    assert(pwm0_init(PWM_PRESCALER_64) == 0);
    assert(BIT_READ(DDRB, 3) == 1U);
    assert((TCCR0 & 0x07U) == PWM_PRESCALER_64);
    pwm0_set_duty_permille(500U);
    assert(OCR0 == 128U);
    pwm0_set_duty_permille(1000U);
    assert(OCR0 == 255U);
    pwm0_stop();
    assert((TCCR0 & 0x07U) == 0U);

    avr_regs_reset();
    assert(pwm1_init(PWM1_CH_A, 50U) == 0);
    assert(BIT_READ(DDRD, 5) == 1U);
    assert(ICR1 == 39999U);
    assert(pwm1_get_frequency_hz() == 50U);
    assert(pwm1_set_duty_permille(PWM1_CH_A, 75U) == 0);
    assert(OCR1A == 3000U);

    assert(pwm1_init(PWM1_CH_B, 20000U) == 0);
    assert(BIT_READ(DDRD, 4) == 1U);
    assert(ICR1 == 799U);
    assert(pwm1_get_frequency_hz() == 20000U);
    assert(pwm1_set_duty_permille(PWM1_CH_B, 500U) == 0);
    assert(OCR1B == 400U);
}

static void test_adc_driver(void) {
    avr_regs_reset();
    assert(adc_read_raw(0U) == -1);
    assert(adc_init((AdcVref)2, ADC_PRESCALER_128) == -1);
    assert(adc_init(ADC_VREF_AVCC, ADC_PRESCALER_128) == 0);
    assert((ADMUX >> REFS0) == ADC_VREF_AVCC);
    assert(BIT_READ(ADCSRA, ADEN) == 1U);

    avr_host_set_adc_channel_value(2U, 512U);
    assert(adc_read_raw(2U) == 512);
    assert(BIT_READ(DDRA, 2U) == 0U);
    assert(adc_read_millivolts(2U, 5000U) == 2500);

    avr_host_set_adc_channel_value(5U, 1023U);
    assert(adc_read_averaged(5U, 8U) == 1023);
    assert(adc_read_raw(8U) == -1);
    assert(adc_read_averaged(0U, 0U) == -1);
}

static void test_uart_driver(void) {
    uint8_t tx_buf[64] = {0};
    uint8_t ch = 0U;

    avr_regs_reset();
    avr_host_uart_reset();
    assert(uart_ubrr_for_baud(0U) == -1);
    assert(uart_ubrr_for_baud(9600U) == 103);
    assert(uart_ubrr_for_baud(115200U) == 8);

    assert(uart_init(9600U, UART_PARITY_EVEN) == 0);
    assert(UBRRL == 103U);
    assert((UCSRC & (1U << URSEL)) != 0U);

    assert(uart_write_str("RPM=4200\n") == 9U);
    assert(avr_host_uart_tx_pop_all(tx_buf, sizeof(tx_buf)) == 9U);
    assert(memcmp(tx_buf, "RPM=4200\n", 9) == 0);

    assert(uart_read_byte(&ch) == -1);
    assert(uart_rx_push_isr('O') == 0);
    assert(uart_rx_push_isr('K') == 0);
    assert(uart_rx_available() == 2U);
    assert(uart_read_byte(&ch) == 0 && ch == 'O');
    assert(uart_read_byte(&ch) == 0 && ch == 'K');
}

static void drive_pind_ab(uint8_t a, uint8_t b) {
    if (a) BIT_SET(PIND, 2); else BIT_CLEAR(PIND, 2);
    if (b) BIT_SET(PIND, 3); else BIT_CLEAR(PIND, 3);
    encoder_isr_poll_pind();
}

static void test_encoder_driver(void) {
    avr_regs_reset();
    encoder_init(1U);
    assert(BIT_READ(DDRD, 2) == 0U && BIT_READ(DDRD, 3) == 0U);
    assert((GICR & ((1U << INT0) | (1U << INT1))) == ((1U << INT0) | (1U << INT1)));

    for (int i = 0; i < 2; ++i) {
        drive_pind_ab(1U, 0U);
        drive_pind_ab(1U, 1U);
        drive_pind_ab(0U, 1U);
        drive_pind_ab(0U, 0U);
    }
    assert(encoder_get_count() == 8);
    assert(encoder_get_error_count() == 0U);

    drive_pind_ab(0U, 1U);
    drive_pind_ab(1U, 1U);
    drive_pind_ab(1U, 0U);
    drive_pind_ab(0U, 0U);
    assert(encoder_get_count() == 4);

    drive_pind_ab(1U, 1U); /* Illegal jump 00 -> 11 */
    assert(encoder_get_count() == 4);
    assert(encoder_get_error_count() == 1U);
    assert(encoder_compute_rpm(1000, 500U, 400U) == 300);
    assert(encoder_compute_rpm(-1000, 500U, 400U) == -300);
}

int main(void) {
    test_pwm_driver();
    test_adc_driver();
    test_uart_driver();
    test_encoder_driver();
    printf("test_hal: ALL 4 DRIVER SUITES PASSED\n");
    return 0;
}
