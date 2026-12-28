// Driver for a 16x2 LCD with an I2C backpack (PCF8574 chip).
//
// The backpack turns one I2C byte into 8 wires on the LCD:
//   bit 0 = RS         0: this is a command, 1: this is a letter
//   bit 1 = RW         always 0, because we only write
//   bit 2 = EN         the LCD reads its data when this goes from 1 to 0
//   bit 3 = backlight
//   bits 4-7 = data    only 4 wires, so each byte is sent as two halves

#include "lcd.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PIN_SDA   GPIO_NUM_41
#define PIN_SCL   GPIO_NUM_42

#define RS        0x01
#define EN        0x04
#define BACKLIGHT 0x08

static i2c_master_dev_handle_t lcd = NULL;

// Send the top 4 bits of value, then pulse EN so the LCD reads them.
static void send_half(uint8_t value, uint8_t rs) {
    uint8_t wires = (value & 0xF0) | BACKLIGHT | rs;
    uint8_t steps[2] = { wires | EN, wires };
    i2c_master_transmit(lcd, steps, 2, 100);
}

static void send_byte(uint8_t value, uint8_t rs) {
    send_half(value, rs);          // top 4 bits first
    send_half(value << 4, rs);     // then the bottom 4
}

esp_err_t lcd_init(void) {
    // Its own bus, so its 5V stays away from the STM32's 3.3V wires.
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_1,
        .sda_io_num = PIN_SDA,
        .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
    };
    i2c_master_bus_handle_t bus;
    esp_err_t result = i2c_new_master_bus(&bus_config, &bus);
    if (result != ESP_OK) return result;

    // Backpacks come with one of two addresses, so try both.
    uint8_t address = 0x27;
    if (i2c_master_probe(bus, address, 100) != ESP_OK) {
        address = 0x3F;
        result = i2c_master_probe(bus, address, 100);
        if (result != ESP_OK) return result;
    }

    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = 100000,
    };
    result = i2c_master_bus_add_device(bus, &device_config, &lcd);
    if (result != ESP_OK) return result;

    // The wake-up sequence from the LCD's datasheet.
    vTaskDelay(pdMS_TO_TICKS(50));
    for (int i = 0; i < 3; i++) {
        send_half(0x30, 0);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    send_half(0x20, 0);            // use 4 data wires from now on
    vTaskDelay(pdMS_TO_TICKS(20));
    send_byte(0x28, 0);            // 2 rows, small letters
    send_byte(0x0C, 0);            // screen on, no cursor
    send_byte(0x06, 0);            // move right after each letter
    send_byte(0x01, 0);            // clear the screen
    vTaskDelay(pdMS_TO_TICKS(20));
    return ESP_OK;
}

void lcd_print(int column, int row, const char *text) {
    if (lcd == NULL) return;       // no LCD found, so do nothing

    // Row 0 starts at position 0x00 in the LCD's memory, row 1 at 0x40.
    uint8_t position = (row == 0 ? 0x00 : 0x40) + column;
    send_byte(0x80 | position, 0);

    // A C string ends with a hidden 0, so stop when we reach it.
    while (*text != '\0') {
        send_byte((uint8_t)*text, RS);
        text++;                    // move the pointer to the next letter
    }
}