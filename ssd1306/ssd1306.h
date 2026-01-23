#pragma once

# include "driver/i2c.h"
# include "IIC_protocole.h"
# include <string.h>

# define SSD1306_SCREEN 0x3C

# define COMMAND 0x00
# define ADDR_PAGE_0 0xB0
# define LOWER_COLUMN 0x00
# define UPPER_COLUMN 0x10

extern const uint8_t font5x7[96][5];
// Font 5x7 ASCII (32-127), chaque caractère = 5 colonnes (5 bytes)

esp_err_t ssd1306_send_command(
	uint8_t command,
	gpio_num_t i2c_num_port);

esp_err_t ssd1306_send_data(
	uint8_t *data,
	size_t len,
	i2c_port_t i2c_num_port);

esp_err_t ssd1306_init(gpio_num_t i2c_num_port);

esp_err_t ssd1306_clear_screen(
	uint8_t fill,
	gpio_num_t i2c_num_port);

esp_err_t ssd1306_draw_char(
	uint8_t x,
	uint8_t page,
	gpio_num_t i2c_num_port,
	char c);

esp_err_t ssd1306_draw_string(
	uint8_t x,
	uint8_t page,
	const char *str,
	gpio_num_t i2c_num_port);