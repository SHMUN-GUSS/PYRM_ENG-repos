#ifndef TEMPSENSOR_H
#define TEMPSENSOR_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

#define MAX_SENSORS 6


float DS18B20_ReadTemp(uint8_t *rom);
float DS18B20_ReadTempByIndex(uint8_t index);

void DS18B20_StartAll(void);
void DS18B20_Search_Sensors(void);

extern uint8_t DS18B20_Sensor_Count;
extern uint8_t DS18B20_roms[MAX_SENSORS][8];



#endif // TEMPSENSOR_H
