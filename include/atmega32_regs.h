#ifndef ATMEGA32_REGS_H
#define ATMEGA32_REGS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Bit-manipulation macros used across all ATmega32 peripheral drivers */
#define BIT_SET(reg, bit)       ((reg) |= (uint8_t)(1U << (bit)))
#define BIT_CLEAR(reg, bit)     ((reg) &= (uint8_t)~(1U << (bit)))
#define BIT_TOGGLE(reg, bit)    ((reg) ^= (uint8_t)(1U << (bit)))
#define BIT_READ(reg, bit)      (((reg) >> (bit)) & 1U)

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#if defined(__AVR_ATmega32__)
#include <avr/io.h>
#include <avr/interrupt.h>
#else
/* Host-side memory-mapped virtual register bank for unit testing via C/Python */
typedef struct {
    /* GPIO Ports A, B, C, D */
    volatile uint8_t ddra, porta, pina;
    volatile uint8_t ddrb, portb, pinb;
    volatile uint8_t ddrc, portc, pinc;
    volatile uint8_t ddrd, portd, pind;

    /* Timer/Counter 0 (8-bit Fast PWM) */
    volatile uint8_t tccr0;
    volatile uint8_t tcnt0;
    volatile uint8_t ocr0;

    /* Timer/Counter 1 (16-bit Fast PWM / ICU) */
    volatile uint8_t tccr1a;
    volatile uint8_t tccr1b;
    volatile uint16_t tcnt1;
    volatile uint16_t ocr1a;
    volatile uint16_t ocr1b;
    volatile uint16_t icr1;

    /* Timer Interrupt Mask / Flags */
    volatile uint8_t timsk;
    volatile uint8_t tifr;

    /* 10-bit ADC */
    volatile uint8_t admux;
    volatile uint8_t adcsra;
    volatile uint16_t adc;
    volatile uint8_t sfior;

    /* USART */
    volatile uint8_t ucsra;
    volatile uint8_t ucsrb;
    volatile uint8_t ucsrc;
    volatile uint8_t ubrrl;
    volatile uint8_t ubrrh;
    volatile uint8_t udr;

    /* External Interrupts (Quadrature / Speed Encoder) */
    volatile uint8_t mcucr;
    volatile uint8_t mcucsr;
    volatile uint8_t gicr;
    volatile uint8_t gifr;
} ATmega32_VirtualRegs;

extern ATmega32_VirtualRegs g_avr_regs;

/* Register aliases matching AVR-libc naming */
#define DDRA   (g_avr_regs.ddra)
#define PORTA  (g_avr_regs.porta)
#define PINA   (g_avr_regs.pina)
#define DDRB   (g_avr_regs.ddrb)
#define PORTB  (g_avr_regs.portb)
#define PINB   (g_avr_regs.pinb)
#define DDRC   (g_avr_regs.ddrc)
#define PORTC  (g_avr_regs.portc)
#define PINC   (g_avr_regs.pinc)
#define DDRD   (g_avr_regs.ddrd)
#define PORTD  (g_avr_regs.portd)
#define PIND   (g_avr_regs.pind)

#define TCCR0  (g_avr_regs.tccr0)
#define TCNT0  (g_avr_regs.tcnt0)
#define OCR0   (g_avr_regs.ocr0)
#define TCCR1A (g_avr_regs.tccr1a)
#define TCCR1B (g_avr_regs.tccr1b)
#define TCNT1  (g_avr_regs.tcnt1)
#define OCR1A  (g_avr_regs.ocr1a)
#define OCR1B  (g_avr_regs.ocr1b)
#define ICR1   (g_avr_regs.icr1)
#define TIMSK  (g_avr_regs.timsk)
#define TIFR   (g_avr_regs.tifr)

#define ADMUX  (g_avr_regs.admux)
#define ADCSRA (g_avr_regs.adcsra)
#define ADC    (g_avr_regs.adc)
#define SFIOR  (g_avr_regs.sfior)

#define UCSRA  (g_avr_regs.ucsra)
#define UCSRB  (g_avr_regs.ucsrb)
#define UCSRC  (g_avr_regs.ucsrc)
#define UBRRL  (g_avr_regs.ubrrl)
#define UBRRH  (g_avr_regs.ubrrh)
#define UDR    (g_avr_regs.udr)

#define MCUCR  (g_avr_regs.mcucr)
#define MCUCSR (g_avr_regs.mcucsr)
#define GICR   (g_avr_regs.gicr)
#define GIFR   (g_avr_regs.gifr)

/* Standard ATmega32 bit positions */
#define WGM00  6
#define WGM01  3
#define COM01  5
#define COM00  4
#define CS02   2
#define CS01   1
#define CS00   0

#define COM1A1 7
#define COM1A0 6
#define COM1B1 5
#define COM1B0 4
#define WGM11  1
#define WGM10  0
#define WGM13  4
#define WGM12  3
#define CS12   2
#define CS11   1
#define CS10   0

#define REFS1  7
#define REFS0  6
#define ADLAR  5
#define ADEN   7
#define ADSC   6
#define ADIF   4
#define ADPS2  2
#define ADPS1  1
#define ADPS0  0

#define RXC    7
#define TXC    6
#define UDRE   5
#define RXEN   4
#define TXEN   3
#define URSEL  7
#define UCSZ1  2
#define UCSZ0  1

#define ISC00  0
#define ISC01  1
#define ISC10  2
#define ISC11  3
#define INT0   6
#define INT1   7

void avr_regs_reset(void);
#endif /* __AVR_ATmega32__ */

#ifdef __cplusplus
}
#endif

#endif /* ATMEGA32_REGS_H */
