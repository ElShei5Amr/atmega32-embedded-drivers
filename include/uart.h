#ifndef ATMEGA32_UART_H
#define ATMEGA32_UART_H

#include <stddef.h>
#include <stdint.h>
#include "atmega32_regs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UART_RING_SIZE 64U

typedef enum {
    UART_PARITY_NONE = 0,
    UART_PARITY_EVEN = 2,
    UART_PARITY_ODD  = 3
} UartParity;

/**
 * Compute rounded ATmega32 UBRR value for normal asynchronous mode (16x divider).
 * @return UBRR [0..4095], or -1 if baud_rate is zero or unreachable at F_CPU.
 */
int32_t uart_ubrr_for_baud(uint32_t baud_rate);

/**
 * Initialize ATmega32 USART (8 data bits, 1 stop bit, configurable parity).
 * @return 0 on success, -1 on invalid baud rate or parity.
 */
int uart_init(uint32_t baud_rate, UartParity parity);

/**
 * Transmit a single byte (blocking on UDRE in AVR mode, buffered on host).
 */
void uart_write_byte(uint8_t byte);

/**
 * Transmit a NUL-terminated string over USART.
 * @return number of bytes written.
 */
size_t uart_write_str(const char *str);

/**
 * Non-blocking check for bytes available in RX ring buffer.
 */
size_t uart_rx_available(void);

/**
 * Read one byte from RX ring buffer (or UDR on AVR if ring empty).
 * @return 0 on success, -1 if no byte is available or out_byte is NULL.
 */
int uart_read_byte(uint8_t *out_byte);

/**
 * Feed one received byte into the RX ring buffer (called from USART_RXC_vect or host test).
 * @return 0 on success, -1 if ring buffer is full (byte dropped).
 */
int uart_rx_push_isr(uint8_t byte);

#if !defined(__AVR_ATmega32__)
/**
 * Host test helpers to inspect bytes transmitted by uart_write_byte/uart_write_str.
 */
void avr_host_uart_reset(void);
size_t avr_host_uart_tx_pop_all(uint8_t *out_buf, size_t max_len);
#endif

#ifdef __cplusplus
}
#endif

#endif /* ATMEGA32_UART_H */
