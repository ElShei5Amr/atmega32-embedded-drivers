#include "uart.h"

#define UPM0_BIT 4U

typedef struct {
    uint8_t buf[UART_RING_SIZE];
    volatile uint8_t head;
    volatile uint8_t tail;
} UartRingBuffer;

static UartRingBuffer g_rx_ring = {{0}, 0U, 0U};

#if !defined(__AVR_ATmega32__)
static UartRingBuffer g_host_tx_ring = {{0}, 0U, 0U};

void avr_host_uart_reset(void) {
    g_rx_ring.head = 0U;
    g_rx_ring.tail = 0U;
    g_host_tx_ring.head = 0U;
    g_host_tx_ring.tail = 0U;
}

size_t avr_host_uart_tx_pop_all(uint8_t *out_buf, size_t max_len) {
    size_t count = 0U;
    if (out_buf == NULL) {
        return 0U;
    }
    while (count < max_len && g_host_tx_ring.tail != g_host_tx_ring.head) {
        out_buf[count++] = g_host_tx_ring.buf[g_host_tx_ring.tail];
        g_host_tx_ring.tail = (uint8_t)((g_host_tx_ring.tail + 1U) % UART_RING_SIZE);
    }
    return count;
}
#endif

int32_t uart_ubrr_for_baud(uint32_t baud_rate) {
    uint32_t denom;
    uint32_t ubrr;
    if (baud_rate == 0U) {
        return -1;
    }
    denom = 16UL * baud_rate;
    if (F_CPU < denom) {
        return -1;
    }
    ubrr = ((F_CPU + (denom / 2UL)) / denom) - 1UL;
    if (ubrr > 4095UL) {
        return -1;
    }
    return (int32_t)ubrr;
}

int uart_init(uint32_t baud_rate, UartParity parity) {
    int32_t ubrr = uart_ubrr_for_baud(baud_rate);
    if (ubrr < 0) {
        return -1;
    }
    if (parity != UART_PARITY_NONE && parity != UART_PARITY_EVEN && parity != UART_PARITY_ODD) {
        return -1;
    }

    g_rx_ring.head = 0U;
    g_rx_ring.tail = 0U;

    /* URSEL=0 when writing UBRRH, then write UBRRL */
    UBRRH = (uint8_t)(((uint32_t)ubrr >> 8) & 0x0FU);
    UBRRL = (uint8_t)((uint32_t)ubrr & 0xFFU);

    /* Enable receiver and transmitter */
    UCSRB = (uint8_t)((1U << RXEN) | (1U << TXEN));

    /* URSEL=1 selects UCSRC on ATmega32; 8-bit char size (UCSZ1:0 = 3) + parity */
    UCSRC = (uint8_t)((1U << URSEL) | (1U << UCSZ1) | (1U << UCSZ0) | (((uint8_t)parity & 0x03U) << UPM0_BIT));
    UCSRA = (uint8_t)(1U << UDRE);
    return 0;
}

void uart_write_byte(uint8_t byte) {
#if defined(__AVR_ATmega32__)
    while (BIT_READ(UCSRA, UDRE) == 0U) {
        /* Wait until transmit data register is empty */
    }
    UDR = byte;
#else
    uint8_t next = (uint8_t)((g_host_tx_ring.head + 1U) % UART_RING_SIZE);
    UDR = byte;
    BIT_SET(UCSRA, UDRE);
    BIT_SET(UCSRA, TXC);
    if (next != g_host_tx_ring.tail) {
        g_host_tx_ring.buf[g_host_tx_ring.head] = byte;
        g_host_tx_ring.head = next;
    }
#endif
}

size_t uart_write_str(const char *str) {
    size_t count = 0U;
    if (str == NULL) {
        return 0U;
    }
    while (str[count] != '\0') {
        uart_write_byte((uint8_t)str[count]);
        ++count;
    }
    return count;
}

int uart_rx_push_isr(uint8_t byte) {
    uint8_t next = (uint8_t)((g_rx_ring.head + 1U) % UART_RING_SIZE);
    if (next == g_rx_ring.tail) {
        return -1;
    }
    g_rx_ring.buf[g_rx_ring.head] = byte;
    g_rx_ring.head = next;
    return 0;
}

size_t uart_rx_available(void) {
    if (g_rx_ring.head >= g_rx_ring.tail) {
        return (size_t)(g_rx_ring.head - g_rx_ring.tail);
    }
    return (size_t)(UART_RING_SIZE - g_rx_ring.tail + g_rx_ring.head);
}

int uart_read_byte(uint8_t *out_byte) {
    if (out_byte == NULL) {
        return -1;
    }
    if (g_rx_ring.tail != g_rx_ring.head) {
        *out_byte = g_rx_ring.buf[g_rx_ring.tail];
        g_rx_ring.tail = (uint8_t)((g_rx_ring.tail + 1U) % UART_RING_SIZE);
        return 0;
    }
    if (BIT_READ(UCSRA, RXC) != 0U) {
        *out_byte = UDR;
        BIT_CLEAR(UCSRA, RXC);
        return 0;
    }
    return -1;
}
