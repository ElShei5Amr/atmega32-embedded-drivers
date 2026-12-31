#ifndef ATMEGA32_ADC_H
#define ATMEGA32_ADC_H

#include <stdint.h>
#include "atmega32_regs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ADC_VREF_AREF          = 0, /* External AREF pin */
    ADC_VREF_AVCC          = 1, /* AVCC with external capacitor at AREF */
    ADC_VREF_INTERNAL_2V56 = 3  /* Internal 2.56V voltage reference */
} AdcVref;

typedef enum {
    ADC_PRESCALER_2   = 1,
    ADC_PRESCALER_4   = 2,
    ADC_PRESCALER_8   = 3,
    ADC_PRESCALER_16  = 4,
    ADC_PRESCALER_32  = 5,
    ADC_PRESCALER_64  = 6,
    ADC_PRESCALER_128 = 7
} AdcPrescaler;

/**
 * Initialize ATmega32 10-bit ADC with reference selection and clock prescaler.
 * Configures PORTA pins as needed when channels are sampled and enables ADC.
 * @return 0 on success, -1 on invalid vref or prescaler.
 */
int adc_init(AdcVref vref, AdcPrescaler prescaler);

/**
 * Perform single-ended blocking 10-bit conversion on ADC channel [0..7].
 * @return 10-bit sample [0..1023], or -1 if channel > 7 or ADC disabled.
 */
int32_t adc_read_raw(uint8_t channel);

/**
 * Sample ADC channel num_samples times [1..64] and return arithmetic mean [0..1023].
 * @return averaged 10-bit count, or -1 on invalid arguments.
 */
int32_t adc_read_averaged(uint8_t channel, uint8_t num_samples);

/**
 * Convert 10-bit ADC count to millivolts using AVR datasheet formula (raw * vref_mv / 1024).
 */
uint32_t adc_counts_to_millivolts(uint16_t raw_counts, uint32_t vref_mv);

/**
 * Read ADC channel and return scaled voltage in millivolts, or -1 on error.
 */
int32_t adc_read_millivolts(uint8_t channel, uint32_t vref_mv);

#if !defined(__AVR_ATmega32__)
/**
 * Host test hook invoked when ADSC triggers a conversion.
 * Lets host harness inject deterministic per-channel 10-bit ADC counts.
 */
void avr_host_set_adc_channel_value(uint8_t channel, uint16_t raw_10bit);
uint16_t avr_host_get_adc_channel_value(uint8_t channel);
#endif

#ifdef __cplusplus
}
#endif

#endif /* ATMEGA32_ADC_H */
