#include "tempsensor.h"
#include "string.h"
#include <stdbool.h>

#define DS18B20_GPIO_PORT GPIOA
#define DS18B20_PIN GPIO_PIN_1
#define MAX_SENSORS 6

// Forward declarations
static void delay_us(uint16_t us);
static void DS18B20_WriteBit(uint8_t bit);
static void DS18B20_WriteByte(uint8_t data);
static uint8_t DS18B20_ReadBit(void);
static uint8_t DS18B20_ReadByte(void);
static uint8_t DS18B20_Reset(void);

uint8_t DS18B20_roms[MAX_SENSORS][8];
uint8_t DS18B20_Sensor_Count = 0;



void DS18B20_StartAll(void)
{
	if (!DS18B20_Reset()) return;


		DS18B20_WriteByte(0xCC); // skip ROM (broadcast)
		DS18B20_WriteByte(0x44); // Convert T

}

float DS18B20_ReadTemp(uint8_t *rom)
{
	uint8_t scratchpad[9];

	if (!DS18B20_Reset()) return -1000;

	DS18B20_WriteByte(0x55);
	for (int i = 0; i < 8; i++) {
		DS18B20_WriteByte(rom[i]);
	}

	DS18B20_WriteByte(0xBE);

	for (int i = 0; i < 9; i++) {
		scratchpad[i] = DS18B20_ReadByte();
	}

	int16_t rawTemp = (scratchpad[1] << 8) | scratchpad[0];
	return (float)rawTemp * 0.0625f;
}

static uint8_t DS18B20_Reset(void)
{
    uint8_t presence;

    // Drive line low for 480 us
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_PIN, GPIO_PIN_RESET);
    delay_us(480);

    // Release line (set pin high)
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_PIN, GPIO_PIN_SET);

    // Switch PA1 to input mode (floating)
    DS18B20_GPIO_PORT->MODER &= ~(GPIO_MODER_MODER1); // input mode

    delay_us(70);

    // Read presence pulse
    presence = (HAL_GPIO_ReadPin(DS18B20_GPIO_PORT, DS18B20_PIN) == GPIO_PIN_RESET) ? 1 : 0;

    delay_us(410);

    // Switch back to output open-drain mode
    DS18B20_GPIO_PORT->MODER &= ~(GPIO_MODER_MODER1);
    DS18B20_GPIO_PORT->MODER |= (GPIO_MODER_MODER1_0);

    return presence;
}

static void DS18B20_WriteBit(uint8_t bit)
{
    // Drive line low
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_PIN, GPIO_PIN_RESET);

    if (bit)
    {
        delay_us(8);
        // Release line
        HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_PIN, GPIO_PIN_SET);
        delay_us(72);
    }
    else
    {
        delay_us(80);
        HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_PIN, GPIO_PIN_SET);
        delay_us(8);
    }
}

static uint8_t DS18B20_ReadBit(void)
{
    uint8_t bit = 0;

    // Drive line low for 2 us
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_PIN, GPIO_PIN_RESET);
    delay_us(2);

    // Release line
    HAL_GPIO_WritePin(DS18B20_GPIO_PORT, DS18B20_PIN, GPIO_PIN_SET);

    // Switch to input mode to read bit
    DS18B20_GPIO_PORT->MODER &= ~(GPIO_MODER_MODER1); // input mode

    delay_us(8);

    if (HAL_GPIO_ReadPin(DS18B20_GPIO_PORT, DS18B20_PIN) == GPIO_PIN_SET)
        bit = 1;

    delay_us(50);

    // Switch back to output mode
    DS18B20_GPIO_PORT->MODER &= ~(GPIO_MODER_MODER1);
    DS18B20_GPIO_PORT->MODER |= (GPIO_MODER_MODER1_0);

    return bit;
}

static void DS18B20_WriteByte(uint8_t data)
{
    for (uint8_t i = 0; i < 8; i++)
    {
        DS18B20_WriteBit(data & 0x01);
        data >>= 1;
    }
}

float DS18B20_ReadTempByIndex(uint8_t index)
{
    if(index >= DS18B20_Sensor_Count) {
        // Invalid index, return some error value or NaN
        return -127.0;  // DS18B20 error temperature code (or use NAN if you prefer)
    }
    return DS18B20_ReadTemp(DS18B20_roms[index]);
}


static uint8_t DS18B20_ReadByte(void)
{
    uint8_t value = 0;
    for (uint8_t i = 0; i < 8; i++)
    {
        value >>= 1;
        if (DS18B20_ReadBit())
            value |= 0x80;
    }
    return value;
}

static void delay_us(uint16_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = (SystemCoreClock / 1000000) * us;
    while ((DWT->CYCCNT - start) < cycles);
}

#include <string.h>

// Static variables to maintain state across searches
static uint8_t LastDiscrepancy = 0;
static uint8_t LastDeviceFlag = 0;
static uint8_t LastFamilyDiscrepancy = 0;

void DS18B20_Search_Sensors(void)
{
    uint8_t id_bit_number;
    uint8_t last_zero, rom_byte_number, rom_byte_mask;
    uint8_t id_bit, cmp_id_bit;
    uint8_t rom[8];

    DS18B20_Sensor_Count = 0;
    memset(DS18B20_roms, 0, sizeof(DS18B20_roms));

    LastDiscrepancy = 0;
    LastDeviceFlag = 0;
    LastFamilyDiscrepancy = 0;

    do
    {
        if (!DS18B20_Reset()) {
            // No devices found on bus
            LastDiscrepancy = 0;
            LastDeviceFlag = 0;
            LastFamilyDiscrepancy = 0;
            DS18B20_Sensor_Count = 0;
            return;
        }

        DS18B20_WriteByte(0xF0); // SEARCH ROM command

        last_zero = 0;
        rom_byte_number = 0;
        rom_byte_mask = 1;
        memset(rom, 0, sizeof(rom));



        for (id_bit_number = 1; id_bit_number <= 64; id_bit_number++)
        {
            id_bit = DS18B20_ReadBit();
            cmp_id_bit = DS18B20_ReadBit();

            if ((id_bit == 1) && (cmp_id_bit == 1)) {
                // No device responding, abort search
                break;
            } else {
                uint8_t bit_to_write;

                if (id_bit != cmp_id_bit) {
                    bit_to_write = id_bit;  // No discrepancy, bit write is id_bit
                } else {
                    // Both bits are 0: discrepancy detected
                    if (id_bit_number < LastDiscrepancy) {
                        bit_to_write = ((DS18B20_roms[DS18B20_Sensor_Count][rom_byte_number] & rom_byte_mask) > 0) ? 1 : 0;
                    } else if (id_bit_number == LastDiscrepancy) {
                        bit_to_write = 1;
                    } else {
                        bit_to_write = 0;
                    }

                    if (bit_to_write == 0) {
                        last_zero = id_bit_number;
                        if (last_zero < 9) {
                            LastFamilyDiscrepancy = last_zero;
                        }
                    }
                }

                // Set or clear bit in ROM byte
                if (bit_to_write == 1) {
                    rom[rom_byte_number] |= rom_byte_mask;
                } else {
                    rom[rom_byte_number] &= ~rom_byte_mask;
                }

                DS18B20_WriteBit(bit_to_write);

                // Move to next bit
                rom_byte_mask <<= 1;
                if (rom_byte_mask == 0) {
                    rom_byte_number++;
                    rom_byte_mask = 1;
                }
            }
        }

        if (id_bit_number >= 65) {
            // Search successful, save ROM
            memcpy(DS18B20_roms[DS18B20_Sensor_Count], rom, 8);

            // Check for duplicate ROMs (optional but recommended)
            bool duplicate = false;
            for (uint8_t i = 0; i < DS18B20_Sensor_Count; i++) {
                if (memcmp(DS18B20_roms[i], rom, 8) == 0) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate) {
                DS18B20_Sensor_Count++;

            }
        }

        LastDiscrepancy = last_zero;

        if (LastDiscrepancy == 0) {
            LastDeviceFlag = 1;
        }

    } while (!LastDeviceFlag && DS18B20_Sensor_Count < MAX_SENSORS);
}





