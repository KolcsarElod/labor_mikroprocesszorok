#ifndef ADC_POT_H
#define ADC_POT_H

#include <stdint.h>

void AdcPot_Init(void);
void AdcPot_StartSample(void);
void AdcPot_OnConvCplt(uint16_t raw_value);
uint8_t AdcPot_GetPaddleY(void);

#endif /* ADC_POT_H */
