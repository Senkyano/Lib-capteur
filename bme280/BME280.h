#pragma once

# include "driver/i2c.h"
# include "IIC_protocole.h"
# include <string.h>

# define BME280_ADDR_1  (0x76U)  // SDO = GND
# define BME280_ADDR_2  (0x77U)  // SDO = VDD

# define REG_CONNECTED (0xD0U)
# define BME280_CHIP_ID (0x60U)

typedef enum {
	BME280_OK = 0,
	BME280_FAIL = 1,
	BME280_ERR_COMM = 2,
} bme280_status_t;

typedef struct {
	int32_t		temperature;
	int32_t		humidity;
	int32_t		pression;
	esp_err_t 	err;
} bme280_info_t;

typedef struct {
	uint16_t	dig_T1;
	int16_t		dig_T2;
	int16_t		dig_T3;
	uint16_t	dig_P1;
	int16_t		dig_P2;
	int16_t		dig_P3;
	int16_t		dig_P4;
	int16_t		dig_P5;
	int16_t		dig_P6;
	int16_t		dig_P7;
	int16_t		dig_P8;
	int16_t		dig_P9;
	uint8_t		dig_H1;
	int16_t		dig_H2;
	uint8_t		dig_H3;
	int16_t		dig_H4;
	int16_t		dig_H5;
	int8_t		dig_H6;
	int32_t		t_fine;
	esp_err_t		err;
} bme280_compensate_value_t;

static inline uint16_t uint16_from_bytes(uint8_t msb, uint8_t lsb);
static inline int16_t int16_from_bytes(uint8_t msb, uint8_t lsb);

esp_err_t	bme280_check_connect(
	const uint8_t sensor,
	const uint8_t i2c_port,
	const uint32_t timeout);

bme280_compensate_value_t	bme280_init_compensate_value(
	uint8_t sensor,
	uint8_t i2c_port,
	uint32_t timeout);


bme280_info_t bme280_get_temperature(
	uint8_t sensor,
	uint8_t i2c_port,
	uint32_t timeout,
	bme280_compensate_value_t comp_value);
int32_t	bme280_compensate_temperature(
	int32_t raw_temp,
	bme280_compensate_value_t comp_value);
bme280_info_t	bme280_get_humidity(
	uint8_t sensor,
	uint8_t i2c_port,
	uint32_t timeout,
	bme280_compensate_value_t comp_value);
bme280_info_t	bme280_get_pression(
	uint8_t sensor,
	uint8_t i2c_port,
	uint32_t timeout,
	bme280_compensate_value_t comp_value);
bme280_info_t	bme280_read_all_data(
	uint8_t sensor,
	uint8_t i2c_port,
	uint32_t timeout,
	bme280_compensate_value_t comp_value);
