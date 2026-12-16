#include "adc_pot.h"
#include "app_config.h"
#include "adc.h"

static volatile uint16_t s_raw_adc = 2048U;
static uint32_t s_filtered_adc = 2048U;

void AdcPot_Init(void)
{
    s_raw_adc = 2048U;
    s_filtered_adc = 2048U;
    AdcPot_StartSample();
}

void AdcPot_StartSample(void)
{
    (void)HAL_ADC_Start_IT(&hadc1);
}

void AdcPot_OnConvCplt(uint16_t raw_value)
{
    s_raw_adc = raw_value;
}

uint8_t AdcPot_GetPaddleY(void)
{
    uint16_t raw = s_raw_adc;
    if (raw > 4095U) {
        raw = 4095U;
    }

    /* Exponential Moving Average filter to suppress potentiometer ADC jitter */
    s_filtered_adc = (3U * s_filtered_adc + raw) >> 2U;

    uint32_t travel = (uint32_t)(PONG_PLAY_BOTTOM - PONG_PADDLE_H + 1 - PONG_PLAY_TOP);
    uint32_t offset = (s_filtered_adc * travel + 2047U) / 4095U;
    return (uint8_t)(PONG_PLAY_TOP + offset);
}
