//UNUSED FILE IN CODE.

#include "currentsensor.h"
#include <math.h>
#include <stdio.h>
#include "stm32f4xx_hal.h"

extern UART_HandleTypeDef huart2;
extern ADC_HandleTypeDef hadc1;  // Make sure hadc1 is defined in main.c

// Redirect printf to UART2
int __io_putchar(int ch)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

float read_current(void)
{
    uint32_t adc_val = 0;
    float voltage, sum_sq = 0.0f;

    for (int i = 0; i < CT_NUM_SAMPLES; i++) {
        HAL_ADC_Start(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
            adc_val = HAL_ADC_GetValue(&hadc1);
            voltage = (adc_val * CT_VREF) / CT_ADC_RESOLUTION;
            float centered_voltage = voltage - CT_VOLTAGE_OFFSET;
            sum_sq += centered_voltage * centered_voltage;
        }
        HAL_ADC_Stop(&hadc1);
    }

    float rms_voltage = sqrtf(sum_sq / CT_NUM_SAMPLES);
    float current = rms_voltage / CT_SENSITIVITY;
    return current;
}
