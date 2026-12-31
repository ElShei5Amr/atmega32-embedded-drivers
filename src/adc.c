#include "adc.h"

#if !defined(__AVR_ATmega32__)
static uint16_t g_host_adc_channels[8] = {0};

void avr_host_set_adc_channel_value(uint8_t channel, uint16_t raw_10bit) {
    if (channel < 8U) {
        g_host_adc_channels[channel] = (uint16_t)(raw_10bit & 0x03FFU);
    }
}

uint16_t avr_host_get_adc_channel_value(uint8_t channel) {
    if (channel < 8U) {
        return g_host_adc_channels[channel];
    }
    return 0U;
}
#endif

int adc_init(AdcVref vref, AdcPrescaler prescaler) {
    if (vref != ADC_VREF_AREF && vref != ADC_VREF_AVCC && vref != ADC_VREF_INTERNAL_2V56) {
        return -1;
    }
    if (prescaler < ADC_PRESCALER_2 || prescaler > ADC_PRESCALER_128) {
        return -1;
    }

    /* Select reference REFS1:0 in ADMUX, right-adjust result (ADLAR=0), clear MUX[4:0] */
    ADMUX = (uint8_t)(((uint8_t)vref & 0x03U) << REFS0);

    /* Enable ADC (ADEN=1) and set ADC clock prescaler ADPS[2:0] */
    ADCSRA = (uint8_t)((1U << ADEN) | ((uint8_t)prescaler & 0x07U));
    return 0;
}

int32_t adc_read_raw(uint8_t channel) {
    if (channel > 7U || BIT_READ(ADCSRA, ADEN) == 0U) {
        return -1;
    }

    /* Configure target PA[channel] as input and select single-ended MUX[4:0] */
    BIT_CLEAR(DDRA, channel);
    ADMUX = (uint8_t)((ADMUX & 0xE0U) | (channel & 0x07U));

    /* Start conversion */
    BIT_SET(ADCSRA, ADSC);

#if defined(__AVR_ATmega32__)
    while (BIT_READ(ADCSRA, ADSC) != 0U) {
        /* Wait for SAR conversion completion */
    }
#else
    ADC = g_host_adc_channels[channel];
    BIT_CLEAR(ADCSRA, ADSC);
    BIT_SET(ADCSRA, ADIF);
#endif

    return (int32_t)(ADC & 0x03FFU);
}

int32_t adc_read_averaged(uint8_t channel, uint8_t num_samples) {
    uint32_t acc = 0U;
    if (num_samples == 0U || num_samples > 64U) {
        return -1;
    }

    for (uint8_t i = 0U; i < num_samples; ++i) {
        int32_t sample = adc_read_raw(channel);
        if (sample < 0) {
            return -1;
        }
        acc += (uint32_t)sample;
    }
    return (int32_t)((acc + (uint32_t)(num_samples / 2U)) / (uint32_t)num_samples);
}

uint32_t adc_counts_to_millivolts(uint16_t raw_counts, uint32_t vref_mv) {
    uint16_t clamped = (uint16_t)(raw_counts & 0x03FFU);
    return ((uint32_t)clamped * vref_mv + 512U) / 1024U;
}

int32_t adc_read_millivolts(uint8_t channel, uint32_t vref_mv) {
    int32_t raw = adc_read_raw(channel);
    if (raw < 0) {
        return -1;
    }
    return (int32_t)adc_counts_to_millivolts((uint16_t)raw, vref_mv);
}
