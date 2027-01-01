#include <stdio.h>
#include <stdint.h>

#include "adc.h"
#include "encoder.h"
#include "pwm.h"
#include "uart.h"

/*
 * Closed-loop DC motor speed controller demonstration:
 * - Reads target throttle command from ADC channel 0 (0..1023 -> 0..1200 RPM)
 * - Measures shaft speed from 400 CPR quadrature encoder over 50 ms control ticks
 * - Drives 20 kHz Timer1 Fast PWM (OC1A / PD5) via proportional-integral control
 * - Streams CSV telemetry over USART at 115200 bps (drained each 50 ms control tick)
 */
int main(void) {
    int32_t integral_err = 0;
    int32_t sim_rpm = 0;
    uint16_t pwm_duty = 0U;
    char line_buf[96];
    uint8_t uart_rx_line[96];

    avr_regs_reset();
    avr_host_uart_reset();

    adc_init(ADC_VREF_AVCC, ADC_PRESCALER_128);
    pwm1_init(PWM1_CH_A, 20000U);
    uart_init(115200U, UART_PARITY_NONE);
    encoder_init(1U);

    /* Simulate 60% throttle pedal command on ADC0 (~614 counts -> 720 RPM setpoint) */
    avr_host_set_adc_channel_value(0U, 614U);

    for (uint8_t tick = 0U; tick < 12U; ++tick) {
        int32_t raw_cmd = adc_read_averaged(0U, 4U);
        int32_t target_rpm = (raw_cmd * 1200) / 1023;

        /* Simulate plant quadrature edges generated over 50 ms window */
        int32_t prev_ticks = encoder_get_count();
        int32_t expected_delta = (sim_rpm * 400 * 50) / 60000;
        int32_t cycles = expected_delta / 4;
        for (int32_t c = 0; c < cycles; ++c) {
            encoder_step_ab(1U, 0U);
            encoder_step_ab(1U, 1U);
            encoder_step_ab(0U, 1U);
            encoder_step_ab(0U, 0U);
        }
        int32_t meas_rpm = encoder_compute_rpm(encoder_get_count() - prev_ticks, 50U, 400U);

        /* Integer PI controller (Kp = 0.6 permille/RPM, Ki*dt = 0.25 permille/RPM) */
        int32_t err = target_rpm - meas_rpm;
        integral_err += err;
        int32_t u_permille = (err * 6) / 10 + (integral_err * 25) / 100;
        if (u_permille < 0) {
            u_permille = 0;
        } else if (u_permille > 1000) {
            u_permille = 1000;
        }
        pwm_duty = (uint16_t)u_permille;
        pwm1_set_duty_permille(PWM1_CH_A, pwm_duty);

        /* First-order motor plant update toward steady-state no-load speed (1500 RPM @ 100%) */
        int32_t steady_rpm = ((int32_t)pwm_duty * 1500) / 1000;
        sim_rpm += (steady_rpm - sim_rpm) / 2;

        snprintf(
            line_buf,
            sizeof(line_buf),
            "t=%03ums,target=%ld,meas=%ld,duty=%u,ocr1a=%u\n",
            (unsigned)(tick * 50U),
            (long)target_rpm,
            (long)meas_rpm,
            (unsigned)pwm_duty,
            (unsigned)OCR1A
        );
        uart_write_str(line_buf);

        size_t n = avr_host_uart_tx_pop_all(uart_rx_line, sizeof(uart_rx_line) - 1U);
        uart_rx_line[n] = '\0';
        printf("%s", (const char *)uart_rx_line);
    }

    return 0;
}
