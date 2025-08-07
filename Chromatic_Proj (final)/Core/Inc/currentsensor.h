
#ifndef SRC_CURRENTSENSOR_H_
#define SRC_CURRENTSENSOR_H_

#include "stm32f4xx_hal.h"

float read_current(void);

#define CT_ADC_INSTANCE hadc1
#define CT_NUM_SAMPLES 1000
#define CT_VREF 3.3f
#define CT_ADC_RESOLUTION 4096.0f
#define CT_VOLTAGE_OFFSET 1.65f
#define CT_SENSITIVITY 0.066f

#endif /* SRC_CURRENTSENSOR_H_ */
