#include "BME280.h"

// Fonctions helper
static inline uint16_t uint16_from_bytes(
	uint8_t msb,
	uint8_t lsb)
{
	return (uint16_t)((msb << 8) | lsb);
}

static inline int16_t int16_from_bytes(
	uint8_t msb,
	uint8_t lsb)
{
	return (int16_t)((msb << 8) | lsb);
}

/**
 * @brief Check if the sensor BME280 is connected.
 *
 * read the registre and compare if it's the same registre
 *
 * @param sensor_addr Adresse sensor I2C.
 * @param i2c_port Number of I2C port used.
 * @param timeout_ms Timer max to wait the communication (in millisecondes).
 *
 * @return bme280_status_t return status code if fail or success.
 */

bme280_status_t	bme280_check_connect(
	const uint8_t sensor,
	const uint8_t i2c_port,
	const uint32_t timeout)
{
	esp_err_t	err = 0U;
	uint8_t		sensor_id;
	uint8_t		reg = REG_CONNECTED;

	/* Check if the sensor is not  */
	if (sensor == NULL)
		return BME280_FAIL;

	/* READ id sensor */
	err = i2c_master_write_read_device(
		i2c_port,
		sensor,
		&reg,
		1U,
		&sensor_id,
		1U,
		timeout / portTICK_PERIOD_MS
	);

	/* Erreur communication I2C */
	if (err != ESP_OK) {
		return BME280_ERR_COMM;
	}

	/* Sensor diff */
	if (sensor_id != BME280_CHIP_ID) {
		return BME280_FAIL;
	}

	return BME280_OK;
}

/**
 * @brief init compensate value BME280.
 *
 * read the registre and compare if it's the same registre
 *
 * @param sensor_addr Adresse sensor I2C.
 * @param i2c_port Number of I2C port used.
 * @param timeout_ms Timer max to wait the communication (in millisecondes).
 *
 * @return bme280_compensate_value_t return struct compensate value.
 */

bme280_compensate_value_t	bme280_init_compensate_value(
	const uint8_t sensor,
	const uint8_t i2c_port,
	const uint32_t timeout)
{
	uint8_t						reg_comp[26];
	bme280_compensate_value_t	comp;
	uint8_t						reg = 0x88U;

	memset(&comp, 0, sizeof(bme280_compensate_value_t));
	comp.err = i2c_master_write_read_device(
		i2c_port,
		sensor,
		&reg,
		1U,
		reg_comp,
		26U,
		timeout / portTICK_PERIOD_MS
	);

	if (comp.err != ESP_OK) {
		return (comp);
	}

	/* Temperature */
	comp.dig_T1 = uint16_from_bytes(reg_comp[1], reg_comp[0]);
	comp.dig_T2 = int16_from_bytes(reg_comp[3], reg_comp[2]);
	comp.dig_T3 = int16_from_bytes(reg_comp[5], reg_comp[4]);
	/* Humidity */
	comp.dig_P1 = uint16_from_bytes(reg_comp[7], reg_comp[6]);
	comp.dig_P2 = int16_from_bytes(reg_comp[9], reg_comp[8]);
	comp.dig_P3 = int16_from_bytes(reg_comp[11], reg_comp[10]);
	comp.dig_P4 = int16_from_bytes(reg_comp[13], reg_comp[12]);
	comp.dig_P5 = int16_from_bytes(reg_comp[15], reg_comp[14]);
	comp.dig_P6 = int16_from_bytes(reg_comp[17], reg_comp[16]);
	comp.dig_P7 = int16_from_bytes(reg_comp[19], reg_comp[18]);
	comp.dig_P8 = int16_from_bytes(reg_comp[21], reg_comp[20]);
	comp.dig_P9 = int16_from_bytes(reg_comp[23], reg_comp[22]);
	// Humidity
	comp.dig_H1 = reg_comp[25];

	uint8_t	registre_hum[7];
	reg = 0xE1U;

	comp.err = i2c_master_write_read_device(
		i2c_port,
		sensor,
		&reg,
		1U,
		registre_hum,
		7U,
		timeout / portTICK_PERIOD_MS
	);

	comp.dig_H2 = uint16_from_bytes(registre_hum[1], registre_hum[0]);
	comp.dig_H3 = (uint8_t)registre_hum[2];
	comp.dig_H4 = (int16_t)((registre_hum[3] << 4) | (registre_hum[4] & 0x0F));
	comp.dig_H5 = (int16_t)((registre_hum[5] << 5) | (registre_hum[4] >> 4));
	comp.dig_H6 = (int8_t)registre_hum[6];
	return (comp);
}

/**
 * @brief Get value temperature of BME280.
 *
 *  Get only temperature
 *
 * @param sensor_addr Adresse sensor I2C.
 * @param i2c_port Number of I2C port used.
 * @param timeout_ms Timer max to wait the communication (in millisecondes).
 * @param comp_value compensate value
 * 
 * @return bme280_compensate_value_t return struct compensate value.
 */

bme280_info_t bme280_get_temperature(
	const uint8_t sensor,
	const uint8_t i2c_port,
	const uint32_t timeout,
	const bme280_compensate_value_t comp_value)
{
	bme280_info_t	data;
	uint8_t			raw_data[3];
	uint8_t			start_mesure[2] = {0xF4, 0x25}; // START TO READ + OVERLAP
	uint8_t			reg_temp = 0xFA; // READ DATA temperature]
	int32_t			raw_temp;

	memset(&data, 0, sizeof(data));
	memset(&raw_data, 0, sizeof(raw_data));
	data.err = i2c_master_write_to_device(
		i2c_port,
		sensor,
		start_mesure,
		2,
		timeout / portTICK_PERIOD_MS
	);

	if (data.err != ESP_OK)
		return (data);
	vTaskDelay(pdMS_TO_TICKS(10));
	data.err = i2c_master_write_read_device(
		i2c_port,
		sensor,
		&reg_temp,
		1,
		raw_data,
		3,
		timeout / portTICK_PERIOD_MS
	);

	if (data.err != ESP_OK)
		return (data);
	
	raw_temp = ((int32_t)raw_data[0] << 12) | \
	((int32_t)raw_data[1] << 4) | (raw_data[2] >> 4);
	// formule de compensation
	data.temperature = bme280_compensate_temperature(raw_temp, comp_value);
	return (data);
}

/**
 * @brief Function compensate temperature.
 *
 *  Get only temperature
 *
 * @param raw_temp raw temperature.
 * @param comp_value struct of compasente value.
 * 
 * @return return a real temperature 1000 d°C = 10°C.
 */
int32_t	bme280_compensate_temperature(
	const int32_t raw_temp,
	bme280_compensate_value_t comp_value)
{
	int32_t	var1;
	int32_t	var2;
	int32_t	T;

	int32_t	adc_T = raw_temp;

	int32_t	dig_T1 = comp_value.dig_T1;
	int32_t	dig_T2 = comp_value.dig_T2;
	int32_t	dig_T3 = comp_value.dig_T3;

	var1 = (((adc_T >> 3) - (dig_T1 << 1)) * dig_T2) >> 11;

	int32_t	temp_diff = (adc_T >> 4) - dig_T1;
	var2 = (((temp_diff * temp_diff) >> 12) * dig_T3) >> 14;
	comp_value.t_fine = (var1 + var2);
	T = (comp_value.t_fine * 5 + 128) >> 8;
	return (T);
}

/**
 * @brief Get value pression of BME280.
 *
 *  Get only pression
 *
 * @param sensor_addr Adresse sensor I2C.
 * @param i2c_port Number of I2C port used.
 * @param timeout_ms Timer max to wait the communication (in millisecondes).
 * @param comp_value compensate value
 * 
 * @return return value of pression.
 */

bme280_info_t bme280_get_pression(
	const uint8_t sensor,
	const uint8_t i2c_port,
	const uint32_t timeout,
	const bme280_compensate_value_t comp_value)
{
	bme280_info_t	data;
	uint8_t			start_mesure[2] = {0xF4, 0x25};
	uint8_t			reg_press = 0xF7;
	uint8_t			raw_data[3];
	int32_t			raw_pression;

	memset(&data, 0, sizeof(data));
	memset(&raw_data, 0, sizeof(raw_data));
	data.err = i2c_master_write_to_device(
		i2c_port,
		sensor,
		start_mesure, 2,
		timeout / portTICK_PERIOD_MS
	);

	if (data.err != ESP_OK)
		return (data);

	vTaskDelay(pdMS_TO_TICKS(10));
	data.err = i2c_master_write_read_device(
		i2c_port,
		sensor,
		&reg_press,
		1,
		raw_data,
		3,
		timeout / portTICK_PERIOD_MS
	);

	if (data.err != ESP_OK)
		return (data);

	raw_pression = ((int32_t)raw_data[0] << 12) |
				((int32_t)raw_data[1] << 4) |
				(raw_data[2] >> 4);
	data.pression = bme280_compensate_pression(raw_pression, comp_value);
	return (data);
}

uint32_t	bme280_compensate_pression(
	const int32_t raw_pression,
	const bme280_compensate_value_t comp_value)
{
	uint64_t	var1;
	uint64_t	var2;
	uint64_t	p;
	int32_t		adc_P = raw_pression;

	var1 = ((int64_t)(comp_value.t_fine)) - 128000;
	var2 = var1 * var1 * (int64_t)comp_value.dig_P6;
	var2 = var2 + ((var1 * (int64_t)comp_value.dig_P5) << 17);
	var2 = var2 + (((int64_t)comp_value.dig_P4) << 35);
	var1 = ((var1 * var1 * (int64_t)comp_value.dig_P3) >> 8) +
			((var1 * (int64_t)comp_value.dig_P2) << 12);
	var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)comp_value.dig_P1) >> 33;
	if (var1 == 0)
		return (0);
	p = 1048576 - adc_P;
	p = (((p << 31) - var2) * 3125) / var1;
	var1 = (((int64_t)comp_value.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
	var2 = (((int64_t)comp_value.dig_P8) * p) >> 19;
	p = ((p + var1 + var2) >> 8) + (((int64_t)comp_value.dig_P7) << 4);
	return (p);
}

bme280_info_t bme280_get_humidity(
	const uint8_t sensor,
	const uint8_t i2c_port,
	const uint32_t timeout,
	const bme280_compensate_value_t comp_value)
{
	bme280_info_t	data;
	uint8_t			start_mesure[2] = {0xF4, 0x25}; // START TO READ + OVERLAP
	uint8_t			reg_hum = 0xFD;
	uint8_t			raw_data[2];
	int32_t			raw_humidity;

	memset(&raw_data, 0, sizeof(raw_data));
	memset(&data, 0, sizeof(data));
	data.err = i2c_master_write_to_device(
		i2c_port,
		sensor,
		start_mesure,
		2,
		timeout / portTICK_PERIOD_MS
	);

	if (data.err != ESP_OK)
		return (data);

	vTaskDelay(pdMS_TO_TICKS(10));
	data.err = i2c_master_write_read_device(
		i2c_port,
		sensor,
		&reg_hum,
		1,
		raw_data,
		3,
		timeout / portTICK_PERIOD_MS
	);

	if (data.err != ESP_OK)
		return (data);

	raw_humidity = ((int32_t)raw_data[0] << 8) | raw_data[1];
	data.humidity = bme280_compensate_humidity(raw_humidity, comp_values);
	return (data);
}

uint32_t	bme280_compensate_humidity(
	const int32_t	raw_hum,
	const bme280_compensate_value_t comp_value)
{
	int32_t	v_x1_u32r;

	int32_t	adc_H = raw_hum;
	v_x1_u32r = (comp_value.t_fine - ((int32_t)76800));
	v_x1_u32r = (((((adc_H << 14) - (((int32_t)comp_value.dig_H4) << 20) - 
	              (((int32_t)comp_value.dig_H5) * v_x1_u32r)) + 
	              ((int32_t)16384)) >> 15) * 
	            (((((((v_x1_u32r * ((int32_t)comp_value.dig_H6)) >> 10) * 
	              (((v_x1_u32r * ((int32_t)comp_value.dig_H3)) >> 11) + 
	              ((int32_t)32768))) >> 10) + ((int32_t)2097152)) * 
	              ((int32_t)comp_value.dig_H2) + 8192) >> 14));
	v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * 
	            ((int32_t)comp_value.dig_H1)) >> 4));
	v_x1_u32r = (v_x1_u32r < 0) ? 0 : v_x1_u32r;
	v_x1_u32r = (v_x1_u32r > 419430400) ? 419430400 : v_x1_u32r;
	return (v_x1_u32r >> 12);
}

bme280_info_t	bme280_read_all_data(
	const uint8_t sensor,
	const uint8_t i2c_port,
	const uint32_t timeout,
	const bme280_compensate_value_t comp_value)
{
	bme280_info_t	data;
	uint8_t			start_mesure[2] = {0xF4, 0x25};
	uint8_t			reg_data = 0xF7;
	uint8_t			raw_data[8];
	int32_t			raw_temp;

	memset(&raw_data, 0, sizeof(raw_data));
	memset(&data, 0, sizeof(data));
	data.err = i2c_master_write_to_device(
		i2c_port,
		sensor,
		start_mesure,
		2,
		timeout / portTICK_PERIOD_MS
	);

	if (data.err != ESP_OK)
		return (data);

	vTaskDelay(pdMS_TO_TICKS(10));
	data.err = i2c_master_write_read_device(
		i2c_port,
		sensor,
		&reg_data,
		1,
		raw_data,
		8,
		timeout / portTICK_PERIOD_MS
	);

	if (data.err != ESP_OK)
		return (data);

	raw_press = ((int32_t)raw_data[0] << 12) |
				((int32_t)raw_data[1] << 4) |
				(raw_data[2] >> 4);
	raw_temp = ((int32_t)raw_data[3] << 12) |
				((int32_t)raw_data[4] << 4) |
				(raw_data[5] >> 4);
	raw_hum = ((int32_t)raw_data[6] << 8) |
				raw_data[7];

				data.temperature = bme280_compensate_temperature();
	data.humidity = bme280_compensate_humidity();
	data.pression = bme280_compensate_pression();
	return (data);
}
